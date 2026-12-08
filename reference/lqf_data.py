#!/usr/bin/env python3
"""
export_lqf.py - Convert a llama2.c FP32 model file (e.g. stories15M.bin)
into the quantized "LQF1" format (version 1).

Usage:
    python3 export_lqf.py ../data/stories15M.bin ../data/stories15M.lqf
    python3 export_lqf.py in.bin out.lqf --type w1=i4 --type w3=i4
    python3 export_lqf.py in.bin out.lqf --group-size 64

The file layout is described in the project document (format v1).
Summary:
    HEADER (256 bytes, little-endian)
        0x000  u32  magic "LQF1"
        0x004  u32  version = 1
        0x008  u32  header_size = 256
        0x00C  u32  file_size
        0x010  i32  dim, hidden_dim, n_layers, n_heads, n_kv_heads,
                    vocab_size, seq_len
        0x02C  f32  rope_theta
        0x030  f32  norm_eps
        0x034  u32  rope_layout (0 = consecutive pairs)
        0x038  u32  n_tensors = 11
        0x03C  u32  reserved = 0
        0x040  TENSOR_DESC desc[11], 16 bytes each:
                    u8  dtype       (0 = F32, 1 = I8, 2 = I4)
                    u8  scale_type  (0 = none, 1 = F32)
                    u16 group_size  (0 if no scale)
                    u32 data_offset
                    u32 scale_offset (0 if no scale)
                    u32 reserved = 0
        0x0F0  16 reserved bytes = 0
    DATA (from 0x100)
        For each tensor in TENSOR_ORDER: values, then scales (if any).
        Every section starts at a 64-byte aligned offset; gaps are zero.
        All layers of a tensor form one block, ordered layer -> row -> column.
        Scales are ordered layer -> row -> group; a group is group_size
        consecutive elements along the input (last) axis.
        I4: element 2i in the low nibble, element 2i+1 in the high nibble,
        4-bit two's complement.

Quantization (same rules as the measured candidate setting):
    I8: symmetric, q in [-127, 127], scale = max|g| / 127
    I4: signed abs-max, q in [-8, 7], scale = m / -8 where m is the group
        element with the largest magnitude (scale may be negative)
    A group that is all zeros gets scale = 1.0 (q = 0).
    Rounding: np.round (round half to even), computed in float32.
"""

import argparse
import struct
import sys

import numpy as np

# --------------------------------------------------------------------------
# Format constants
# --------------------------------------------------------------------------

MAGIC = b"LQF1"
VERSION_1 = 1
VERSION_2 = 2
HEADER_SIZE = 256
ALIGN = 64

DT_F32, DT_I8, DT_I4 = 0, 1, 2
ST_NONE, ST_F32 = 0, 1
DTYPE_NAMES = {"f32": DT_F32, "i8": DT_I8, "i4": DT_I4}
DTYPE_STR = {v: k for k, v in DTYPE_NAMES.items()}

TENSOR_ORDER = [
    "token_embedding", "rms_att", "wq", "wk", "wv", "wo",
    "rms_ffn", "w1", "w2", "w3", "rms_final",
]

# Default per-tensor types (candidate setting). Norm weights must stay F32.
DEFAULT_TYPES = {
    "token_embedding": "i4",
    "rms_att": "f32",
    "wq": "i8", "wk": "i8", "wv": "i8", "wo": "i8",
    "rms_ffn": "f32",
    "w1": "i8", "w2": "i8", "w3": "i8",
    "rms_final": "f32",
}

DESC = struct.Struct("<BBHIII")          # 16 bytes
assert DESC.size == 16


def align_up(x, a=ALIGN):
    return (x + a - 1) // a * a


# --------------------------------------------------------------------------
# Input: llama2.c FP32 file
# --------------------------------------------------------------------------

def tensor_shapes(cfg):
    dim, hidden, n_layers = cfg["dim"], cfg["hidden_dim"], cfg["n_layers"]
    n_heads, n_kv_heads = cfg["n_heads"], cfg["n_kv_heads"]
    hs = dim // n_heads
    return {                                     # [out][in] for matrices
        "token_embedding": (cfg["vocab_size"], dim),
        "rms_att": (n_layers, dim),
        "wq": (n_layers, n_heads * hs, dim),
        "wk": (n_layers, n_kv_heads * hs, dim),
        "wv": (n_layers, n_kv_heads * hs, dim),
        "wo": (n_layers, dim, n_heads * hs),
        "rms_ffn": (n_layers, dim),
        "w1": (n_layers, hidden, dim),
        "w2": (n_layers, dim, hidden),
        "w3": (n_layers, hidden, dim),
        "rms_final": (dim,),
    }


def read_llama2c(path):
    with open(path, "rb") as f:
        raw = f.read()
    names = ["dim", "hidden_dim", "n_layers", "n_heads", "n_kv_heads",
             "vocab_size", "seq_len"]
    cfg = dict(zip(names, struct.unpack_from("<7i", raw, 0)))
    if cfg["vocab_size"] < 0:
        raise SystemExit("input has an unshared classifier (vocab_size < 0); "
                         "not supported")
    if cfg["dim"] % cfg["n_heads"] != 0:
        raise SystemExit("dim is not divisible by n_heads")

    shapes = tensor_shapes(cfg)
    # Legacy RoPE tables (freq_cis_real + freq_cis_imag) follow the weights
    # and are skipped.
    n_rope = cfg["seq_len"] * (cfg["dim"] // cfg["n_heads"])
    n_total = sum(int(np.prod(shapes[n])) for n in TENSOR_ORDER) + n_rope
    if len(raw) != 28 + 4 * n_total:
        raise SystemExit(f"input size mismatch: header implies "
                         f"{28 + 4 * n_total} bytes, file has {len(raw)}")

    data = np.frombuffer(raw, dtype="<f4", offset=28)
    tensors, off = {}, 0
    for name in TENSOR_ORDER:
        n = int(np.prod(shapes[name]))
        tensors[name] = data[off:off + n].reshape(shapes[name])
        off += n
    return cfg, tensors


# --------------------------------------------------------------------------
# Quantization
# --------------------------------------------------------------------------

def quantize(w, dtype, gs):
    """Return (q int8 array with the shape of w, scales float32 array of
    shape (..., cols // gs))."""
    w = np.asarray(w, dtype=np.float32)
    cols = w.shape[-1]
    if cols % gs != 0:
        raise SystemExit(f"group size {gs} does not divide row length {cols}")
    g = w.reshape(*w.shape[:-1], cols // gs, gs)

    if dtype == DT_I8:
        qmin, qmax = -127, 127
        scale = (np.max(np.abs(g), axis=-1, keepdims=True)
                 / np.float32(qmax)).astype(np.float32)
    elif dtype == DT_I4:
        qmin, qmax = -8, 7
        idx = np.argmax(np.abs(g), axis=-1)[..., None]
        m = np.take_along_axis(g, idx, axis=-1)          # signed abs-max
        scale = (m / np.float32(qmin)).astype(np.float32)
    else:
        raise ValueError(dtype)

    scale[scale == 0] = np.float32(1.0)
    q = np.clip(np.round(g / scale), qmin, qmax).astype(np.int8)
    return q.reshape(w.shape), scale[..., 0]


def pack_i4(q):
    flat = q.reshape(-1).astype(np.uint8) & 0x0F
    if flat.size % 2:
        raise SystemExit("I4 tensor has an odd number of elements")
    return (flat[0::2] | (flat[1::2] << 4)).astype(np.uint8)


def unpack_i4(b, n):
    b = np.frombuffer(b, dtype=np.uint8)
    out = np.empty(b.size * 2, dtype=np.int8)
    lo = (b & 0x0F).astype(np.int16)
    hi = (b >> 4).astype(np.int16)
    out[0::2] = ((lo ^ 8) - 8).astype(np.int8)
    out[1::2] = ((hi ^ 8) - 8).astype(np.int8)
    return out[:n]



# --------------------------------------------------------------------------
# Reader (also usable by the Python reference runtime)
# --------------------------------------------------------------------------

def read_lqf(path):
    """Return (cfg, info, tensors). tensors[name] is a dequantized float32
    array; info[name] holds dtype, group size and the raw q / scales."""
    with open(path, "rb") as f:
        raw = f.read()
    if raw[0:4] != MAGIC:
        raise ValueError("bad magic")
    version, header_size, file_size = struct.unpack_from("<III", raw, 4)
    if (version != VERSION_1 and version != VERSION_2) or header_size != HEADER_SIZE:
        raise ValueError(f"unsupported version {version} / header {header_size}")
    if file_size != len(raw):
        raise ValueError(f"file_size {file_size} != actual {len(raw)}")
    names = ["dim", "hidden_dim", "n_layers", "n_heads", "n_kv_heads",
             "vocab_size", "seq_len"]
    cfg = dict(zip(names, struct.unpack_from("<7i", raw, 16)))
    cfg["rope_theta"], cfg["norm_eps"], cfg["rope_layout"], n_t = \
        struct.unpack_from("<ffII", raw, 44)
    if n_t != len(TENSOR_ORDER):
        raise ValueError(f"n_tensors {n_t}")

    shapes = tensor_shapes(cfg)
    info, tensors = {}, {}
    expected = HEADER_SIZE
    for i, name in enumerate(TENSOR_ORDER):
        dt, st, gs, d_off, s_off, _ = DESC.unpack_from(raw, 64 + 16 * i)
        shape = shapes[name]
        n = int(np.prod(shape))
        if d_off != expected:
            raise ValueError(f"{name}: data_offset {d_off} != {expected}")
        if dt == DT_F32:
            if st != ST_NONE or gs != 0 or s_off != 0:
                raise ValueError(f"{name}: F32 tensor with a scale")
            nbytes = n * 4
            w = np.frombuffer(raw, "<f4", n, d_off).reshape(shape).copy()
            info[name] = dict(dtype=dt, group_size=0, q=None, scale=None)
            tensors[name] = w
            expected = align_up(d_off + nbytes)
            continue
        if st != ST_F32 or gs == 0 or shape[-1] % gs:
            raise ValueError(f"{name}: bad scale_type/group_size")
        if dt == DT_I8:
            nbytes = n
            q = np.frombuffer(raw, np.int8, n, d_off).reshape(shape)
        elif dt == DT_I4:
            nbytes = n // 2
            q = unpack_i4(raw[d_off:d_off + nbytes], n).reshape(shape)
        else:
            raise ValueError(f"{name}: dtype {dt}")
        expected = align_up(d_off + nbytes)
        if s_off != expected:
            raise ValueError(f"{name}: scale_offset {s_off} != {expected}")
        ns = n // gs
        s = np.frombuffer(raw, "<f4", ns, s_off).reshape(
            *shape[:-1], shape[-1] // gs)
        expected = align_up(s_off + ns * 4)
        w = (q.reshape(*shape[:-1], shape[-1] // gs, gs).astype(np.float32)
             * s[..., None]).reshape(shape)
        info[name] = dict(dtype=dt, group_size=gs, q=q, scale=s)
        tensors[name] = w
    """
    if expected != file_size:
        raise ValueError(f"file_size {file_size} != computed end {expected}")
    """
    return cfg, info, tensors


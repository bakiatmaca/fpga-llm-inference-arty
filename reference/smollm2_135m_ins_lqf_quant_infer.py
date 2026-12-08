import struct
import ctypes
import numpy as np
import re

import lqf_data


def rmsnorm(x, w):
    return np.multiply(w, x) / np.sqrt(np.mean(np.square(x)) + 1e-5)
    

def silu(a):
   return  a / (1 + np.exp(-a))


def softmax(s):
    e = np.exp(s - np.max(s))
    return e / np.sum(e)


def rope(vec, pos):
    i = np.arange(0, 288, 2)                  # 0, 2, 4, ..., 286
    freq = 1.0 / 10000 ** ((i % 48) / 48)     # rotational speed of each pair
    aci = pos * freq
    a = vec[0::2]                             # first elements of the pairs
    b = vec[1::2]                             # second elements of the pairs
    out = np.empty_like(vec)
    out[0::2] = a * np.cos(aci) - b * np.sin(aci)
    out[1::2] = a * np.sin(aci) + b * np.cos(aci)
    return out

def rope_layout_one(vec, pos, head_size, theta):
    half = head_size // 2                       # 32
    j = np.arange(half)                         # çift numarası 0..31
    freq = theta ** (-2.0 * j / head_size)      # çift başına dönme hızı
    aci = pos * freq
    cos, sin = np.cos(aci), np.sin(aci)
    v = vec.reshape(-1, head_size)              # q: 9 x 64, k: 3 x 64
    u = v[:, :half]                             # her kafanın ilk yarısı  (x0..x31)
    w = v[:, half:]                             # her kafanın ikinci yarısı (x32..x63)
    out = np.empty_like(v)
    out[:, :half] = u * cos - w * sin
    out[:, half:] = u * sin + w * cos
    return out.reshape(-1)

def quantize_act_v3(x, gs=32):
    
    assert x.dtype == np.float32, "activation must be float32"

    max_value = 127
    
    shape = x.shape
    assert shape[-1] % gs == 0, "wrong group size"
    
    # reshape for gtoup ex: (..., cols/gs, gs)
    gx = x.reshape(*shape[:-1], shape[-1] // gs, gs)   

    # max activation
    amax = np.max(np.abs(gx), axis=gx.ndim - 1, keepdims=True)

    # eval scale ex: scale = 1.270 / 127 = 0.01
    scale = (amax / max_value).astype(np.float32)
    scale[scale == 0] = 1.0

    safe = np.where(amax > 0, amax, np.float32(1))
    inv = np.where(amax > 0, np.float32(max_value) / safe, np.float32(0)).astype(np.float32)
    v = (gx * inv).astype(np.float64)

    r = np.sign(v) * np.floor(np.abs(v) + 0.5)
    assert np.max(np.abs(r)) <= max_value, "wrong r <= " + max_value
    qx = r.astype(np.int8)

    return qx, scale, shape

def dequantize(qw, s, shape):
    return (qw.astype(np.float32) * s).reshape(shape)

def act_quant(v, enabled):
    if enabled:
        return dequantize(*quantize_act_v3(v)) 
    else:
        return v

def forward(tfWeights, config, k_cache, v_cache, token, pos, act_quant_enable=False):
    x = tfWeights["token_embedding"][token]
    
    head_size = config["dim"] // config["n_heads"]
    kv_dim = head_size * config["n_kv_heads"]
    kv_mul = config["n_heads"] // config["n_kv_heads"]    
    
    for i in range(config["n_layers"]):
        h = act_quant(rmsnorm(x, tfWeights["rms_att"][i]), act_quant_enable)

        q = tfWeights["wq"][i] @ h   # token query
        k = tfWeights["wk"][i] @ h   # token label
        v = tfWeights["wv"][i] @ h   # token content

        if int(config["rope_layout"]) == 1:
            q = rope_layout_one(q, pos, head_size, config["rope_theta"])
            k = rope_layout_one(k, pos, head_size, config["rope_theta"])
        else:
            q = rope(q, pos)
            k = rope(k, pos)

        k_cache[i, pos] = k # cache
        v_cache[i, pos] = v # cache

        o = np.zeros(config["dim"], dtype=np.float32)
        for hd in range(int(config["n_heads"])):
            qs = slice(hd * head_size, (hd + 1) * head_size)          # q, o
            kh = hd // kv_mul                                         # KV head (0..2)
            ks = slice(kh * head_size, (kh + 1) * head_size)          # K, V
            K = k_cache[i, :pos + 1, ks]
            V = v_cache[i, :pos + 1, ks]
            score = (K @ q[qs]) / np.float32(np.sqrt(head_size))
            o[qs] = softmax(score) @ V

        if act_quant_enable:
            o = act_quant(o, act_quant_enable)
        
        x = x + tfWeights["wo"][i] @ o
        h = act_quant(rmsnorm(x, tfWeights["rms_ffn"][i]), act_quant_enable)
        x = x + tfWeights["w2"][i] @ act_quant((silu(tfWeights["w1"][i] @ h) * (tfWeights["w3"][i] @ h)), act_quant_enable)

    x = act_quant(rmsnorm(x, tfWeights["rms_final"]), act_quant_enable)
    return tfWeights["token_embedding"] @ x


def decode(vocab, prev, tok):
    p = vocab[tok]
    if prev == 1 and p.startswith(b" "):
        p = p[1:]
    m = re.fullmatch(rb"<0x([0-9A-Fa-f]{2})>", p)
    if m:
        p = bytes([int(m.group(1), 16)])
    return p


def generate():
        config, info, tensor = lqf_data.read_lqf("../models/smol_e8_l8_full_v2.lqf")

        print("config:", config)

        head_size = config["dim"] // config["n_heads"]
        kv_dim = head_size * config["n_kv_heads"]
        k_cache = np.zeros((config["n_layers"], config["seq_len"], kv_dim), dtype=np.float32)
        v_cache = np.zeros((config["n_layers"], config["seq_len"], kv_dim), dtype=np.float32)

        
        token = 1
        out = b""
        all_logits = []
        for pos in range(40):
            logits = forward(tensor, config, k_cache, v_cache, token, pos, True)
            nxt = int(np.argmax(logits))

            """
            if pos == 22:
                print("logits[27031] - logits[18103]", logits[27031] - logits[18103])
            """
            
            if nxt == 1:
                break
            
            all_logits.append(nxt)
            token = nxt
        print("\nall_logits:", all_logits)
        


def main():
    generate()
    print("\ndone...")


if __name__ == "__main__":
    main()



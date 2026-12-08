import struct
import ctypes
import numpy as np
import re

class Config(ctypes.Structure):
  _fields_ = [
      ("dim", ctypes.c_int),
      ("hidden_dim", ctypes.c_int),
      ("n_layers", ctypes.c_int),
      ("n_heads", ctypes.c_int),
      ("n_kv_heads", ctypes.c_int),
      ("vocab_size", ctypes.c_int),
      ("seq_len", ctypes.c_int),
  ]

class TransformerWeights:
    SHAPES = {
        "token_embedding": (32000, 288),
        "rms_att":   (6, 288),
        "wq":        (6, 288, 288),
        "wk":        (6, 288, 288),
        "wv":        (6, 288, 288),
        "wo":        (6, 288, 288),
        "rms_ffn":   (6, 288),
        "w1":        (6, 768, 288),
        "w2":        (6, 288, 768),
        "w3":        (6, 768, 288),
        "rms_final": (288,),
        "skip":      (256, 48),
    }


    def __init__(self, flat_buffer=None):
        self.buffer = flat_buffer
        self.offset = 0
        for ad in self.SHAPES:
            setattr(self, ad, None)


    def _next(self, shape):
        size = int(np.prod(shape))
        view = self.buffer[self.offset : self.offset + size].reshape(shape)
        self.offset += size
        return view


    def load_weights(self, flat_buffer=None):
        if flat_buffer is not None:
            self.buffer = flat_buffer
        if self.buffer is None:
            raise ValueError("buffer not set")
        self.offset = 0
        for name, shape in self.SHAPES.items():
            setattr(self, name, self._next(shape))
        assert self.offset == self.buffer.size, "size mismatch"

    def getByName(self, name):
        return getattr(self, name, np.array)

    def setByName(self, name, val):
        setattr(self, name, val)

# ---------------------------------------------------------------------------


def quantize(w, bits=8, gs=32):
    assert 2 <= bits <= 8, "wrong bits value"
    # max scaled weight value ex: 127 
    max_value = (2 ** (bits - 1)) - 1
    
    shape = w.shape
    assert shape[-1] % gs == 0, "wrong group size"
    
    # reshape for gtoup ex: (..., cols/gs, gs)
    qw = w.reshape(*shape[:-1], shape[-1] // gs, gs)   
    # print("w:", qw[0,0,0])

    # max weights
    wmax = np.max(np.abs(qw), axis=qw.ndim - 1, keepdims=True)

    # eval scale ex: scale = 1.270 / 127 = 0.01
    scale = (wmax / max_value).astype(np.float32)
    scale[scale == 0] = 1.0

    # eval quantize weights ex: q = round(w / 0.01) = [50, -20, 3, 127]
    qw = np.round(qw / scale).astype(np.int8)
    # print("s:", scale[0,0,0])

    return qw, scale, shape


def quantize_clip(w, bits=8, gs=32):
    assert 2 <= bits <= 8, "wrong bits value"
    # max scaled weight value ex: 127 
    qmin, qmax = -(2 ** (bits - 1)), 2 ** (bits - 1) - 1   # 4 bit: -8, 7. 8 bit -128, 127
        
    shape = w.shape
    assert shape[-1] % gs == 0, "wrong group size"

    # reshape for gtoup ex: (..., cols/gs, gs)
    qw = w.reshape(*shape[:-1], shape[-1] // gs, gs)
    
    # print("w:", qw[0,0,0])

    # max weights
    idx = np.argmax(np.abs(qw), axis=-1, keepdims=True)
    m = np.take_along_axis(qw, idx, axis=-1)

    # eval scale ex: scale = 1.270 / 127 = 0.01
    scale = (m / qmin).astype(np.float32)
    scale[scale == 0] = 1.0

    # eval quantize weights ex: q = round(w / 0.01) = [50, -20, 3, 127]
    qw = np.clip(np.round(qw / scale), qmin, qmax).astype(np.int8)
    # print("s:", scale[0,0,0])
    # print(qw.min(), qw.max()) 

    return qw, scale, shape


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

def evalkl(ref_logits, q_logits):
    lp = ref_logits - np.max(ref_logits); lp = lp - np.log(np.sum(np.exp(lp)))  # log p
    lq = q_logits  - np.max(q_logits);   lq = lq - np.log(np.sum(np.exp(lq)))   # log q
    return float(np.sum(np.exp(lp) * (lp - lq)))

def log_softmax(z):
    z = z.astype(np.float64)          # float32 sensitive at small KL values
    z = z - np.max(z)
    return z - np.log(np.sum(np.exp(z)))

# ---------------------------------------------------------------------------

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

def act_quant(v, enabled):
    return dequantize(*quantize_act_v3(v)) if enabled else v

def forward(tfWeights, k_cache, v_cache, token, pos, act_quant_enable=False):
    x = tfWeights.token_embedding[token]
    
    for i in range(6):
        h = act_quant(rmsnorm(x, tfWeights.rms_att[i]), act_quant_enable)

        q = tfWeights.wq[i] @ h   # bu token query
        k = tfWeights.wk[i] @ h   # bu token label
        v = tfWeights.wv[i] @ h   # bu token content

        q = rope(q, pos)
        k = rope(k, pos)

        k_cache[i, pos] = k # cache
        v_cache[i, pos] = v # cache

        o = np.zeros(288, dtype=np.float32)
        for hd in range(6):
            s = slice(hd * 48, (hd + 1) * 48)
            K = k_cache[i, :pos + 1, s]          # (pos+1, 48)
            V = v_cache[i, :pos + 1, s]          # (pos+1, 48)
            # score = (K @ q[s]) / np.sqrt(48)     # (pos+1,)
            score = (K @ q[s]) / np.float32(np.sqrt(48))     # (pos+1,)
            weight = softmax(score)
            o[s] = weight @ V                   # (48,)

        o = act_quant(o, act_quant_enable)
        
        x = x + tfWeights.wo[i] @ o
        h = act_quant(rmsnorm(x, tfWeights.rms_ffn[i]), act_quant_enable)
        x = x + tfWeights.w2[i] @ act_quant(silu(tfWeights.w1[i] @ h) * (tfWeights.w3[i] @ h), act_quant_enable)

    x = act_quant(rmsnorm(x, tfWeights.rms_final), act_quant_enable)
    return tfWeights.token_embedding @ x


def forward_orj(tfWeights,  k_cache, v_cache, token, pos):
    x = tfWeights.token_embedding[token]
    
    for i in range(6):
        h = rmsnorm(x, tfWeights.rms_att[i])

        q = tfWeights.wq[i] @ h   # token query
        k = tfWeights.wk[i] @ h   # token label
        v = tfWeights.wv[i] @ h   # token content

        q = rope(q, pos)
        k = rope(k, pos)

        k_cache[i, pos] = k # cache
        v_cache[i, pos] = v # cache

        o = np.zeros(288, dtype=np.float32)
        for hd in range(6):
            s = slice(hd * 48, (hd + 1) * 48)
            K = k_cache[i, :pos + 1, s]          # (pos+1, 48)
            V = v_cache[i, :pos + 1, s]          # (pos+1, 48)
            # score = (K @ q[s]) / np.sqrt(48)     # (pos+1,)
            score = (K @ q[s]) / np.float32(np.sqrt(48))     # (pos+1,)
            weight = softmax(score)
            o[s] = weight @ V                   # (48,)
        
        x = x + tfWeights.wo[i] @ o
        h = rmsnorm(x, tfWeights.rms_ffn[i])
        x = x + tfWeights.w2[i] @ (silu(tfWeights.w1[i] @ h) * (tfWeights.w3[i] @ h))

    x = rmsnorm(x, tfWeights.rms_final)
    return tfWeights.token_embedding @ x


def decode(vocab, prev, tok):
    p = vocab[tok]
    if prev == 1 and p.startswith(b" "):
        p = p[1:]
    m = re.fullmatch(rb"<0x([0-9A-Fa-f]{2})>", p)
    if m:
        p = bytes([int(m.group(1), 16)])
    return p

def show_evel_diff(weight):
    for gs in (32, 48, 96):
        for n in ("wq", "w1", "w2", "token_embedding"):
            w = weight.getByName(n)
            qw, s, sh = quantize(w, gs=gs)
            deq = dequantize(qw, s, sh)
            sval = np.broadcast_to(s / 2 + 1e-7, qw.shape).reshape(sh)
            diff_abs = np.abs(w - deq)

            print(f"weight:{n} -> gs:{gs} int8")
            print("check sval:", np.sum(diff_abs  > sval))
            print("max diff:", np.max(diff_abs))
            print("mean diff:", np.mean(diff_abs))
            print("relative mean diff:", np.mean(diff_abs) / np.mean(np.abs(w)))
            print("\n")    

def generate():
    with open('../models/stories15M.bin', 'rb') as f:
        header_data = f.read(28)
        # Format : Little-endian (<) -> 4 byte int (I)               
        #header_data = struct.unpack("<7i", f.read(header_chunk_size))

        # header data: (288, 768, 6, 6, 6, 32000, 256)
        # dim, hidden_dim, n_layers, n_heads, n_kv_heads, vocab_size, seq_len
        # dim 288, hidden_dim 768, n_layers 6, n_heads 6, n_kv_heads 6, vocab_size 32000, seq_len 256
        config = Config.from_buffer_copy(header_data)

        print("config:", config.dim, config.hidden_dim, config.n_layers, config.n_heads, 
              config.n_kv_heads, config.vocab_size, config.seq_len)

        # load weight
        flat_data = np.fromfile(f, dtype=np.float32)
        tfWeights = TransformerWeights()
        tfWeights.load_weights(flat_data)

        k_cache = np.zeros((6, 256, 288), dtype=np.float32)
        v_cache = np.zeros((6, 256, 288), dtype=np.float32)

        vocab = []
        with open("../models/tokenizer.bin", "rb") as f:
            max_len = struct.unpack("<I", f.read(4))[0]
            for _ in range(32000):
                score, n = struct.unpack("<fi", f.read(8))
                vocab.append(f.read(n)) # save as byte
        
        """
        token = 1
        out = b""
        for pos in range(222):
            logits = forward(tfWeights, k_cache, v_cache, token, pos)
            nxt = int(np.argmax(logits))
            if nxt == 1:
                break
            out += decode(vocab, token, nxt)
            token = nxt
        print("\ntfWeights out:", out.decode("utf-8", errors="replace"))
        """

        # show_evel_diff(tfWeights)

        # ------------------------- checking quantized model

        saved_logits = []
        token = 1        
        for pos in range(222):
            logits = forward(tfWeights, k_cache, v_cache, token, pos)

            # save token and logits
            
            saved_logits.append((pos, token, logits))

            nxt = int(np.argmax(logits))
            if nxt == 1:
                break
            token = nxt
        
        # print("saved_logits:", saved_logits[0])

        bits = 8
        for gs in (32,):
            k_cache = np.zeros((6, 256, 288), dtype=np.float32)
            v_cache = np.zeros((6, 256, 288), dtype=np.float32)

            q_model = TransformerWeights()
            q_model.load_weights(flat_data)

            
            for n in ("wq", "wk", "wv", "wo", "w1", "w2", "w3"):
            # for n in ("wq", "wk", "wv", "wo", "w1", "w2", "w3", "token_embedding"):
                qw, s, sh = quantize(q_model.getByName(n), bits=bits, gs=gs)
                q_model.setByName(n, dequantize(qw, s, sh))
            

            qw, s, sh = quantize_clip(q_model.getByName("token_embedding"), bits=4, gs=gs)
            deq = dequantize(qw, s, sh)
            q_model.setByName("token_embedding", deq)

            e = tfWeights.token_embedding - deq
            mae = np.mean(np.abs(e))
            mse = np.mean(e ** 2)
            print("np.mean(w - deq)", mae)
            print("np.mean(w - deq)²", mse)

            # checking quantized q_model
            matched, max_diff, first_unmatch_token_pos, first_unmatch_token_diff, kl_max, kl_sum = 0, 0.0, -1, 0, 0.0, 0.0
            for pos, token, ref_logits in saved_logits:
                logits = forward(q_model, k_cache, v_cache, token, pos)

                max_diff = max(max_diff, float(np.max(np.abs(logits - ref_logits))))
                same = int(np.argmax(logits)) == int(np.argmax(ref_logits))
                matched += same

                # kl = evalkl(ref_logits, logits)
                # kl_max = max(kl_max, kl)

                lp, lq = log_softmax(ref_logits), log_softmax(logits)
                kl = float(np.sum(np.exp(lp) * (lp - lq)))
                kl_sum += kl
                kl_max = max(kl_max, kl)

                if not same and first_unmatch_token_pos == -1:
                    first_unmatch_token_diff = (np.sort(ref_logits)[-1] - np.sort(ref_logits)[-2])
                    first_unmatch_token_pos = pos

            print(f"check gs:{gs} bits:{bits} -> matched: {matched}, max_diff: {max_diff}, first_unmatch_token_pos: {first_unmatch_token_pos}, first_unmatch_token_diff: {first_unmatch_token_diff}, kl_max:{kl_max}, kl_mean:{kl_sum / len(saved_logits)}")

            
            """
            def board_test_data(n=768):
                st = 12345
                x = np.empty(n, dtype=np.float32)
                for i in range(n):
                    st = (st * 1664525 + 1013904223) & 0xFFFFFFFF
                    x[i] = np.float32(st >> 8) / np.float32(16777216.0) * np.float32(8.0) - np.float32(4.0)
                return x

            q, s, _ = quantize_act_v3(board_test_data())
            print(int(q.astype(np.int64).sum()))   # expected: 2874
            """

        """
        token = 1
        out = b""
        for pos in range(222):
            logits = forward(q_model, k_cache, v_cache, token, pos)
            nxt = int(np.argmax(logits))
            if nxt == 1:
                break
            out += decode(vocab, token, nxt)
            token = nxt
        print("\nq_model out:", out.decode("utf-8", errors="replace"))
        """
        

        # ------------------------- checking quantized model


def main():
    generate()
    print("\ndone...")


if __name__ == "__main__":
    main()

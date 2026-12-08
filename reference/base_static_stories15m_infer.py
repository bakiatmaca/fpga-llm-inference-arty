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
        for ad, shape in self.SHAPES.items():
            setattr(self, ad, self._next(shape))
        assert self.offset == self.buffer.size, "size mismatch"

# ---------------------------------------------------------------------------

def rmsnorm(x, w):
    return np.multiply(w, x) / np.sqrt(np.mean(np.square(x)) + 1e-5)
    

def silu(a):
   return  a / (1 + np.exp(-a))


def softmax(s):
    e = np.exp(s - np.max(s))
    return e / np.sum(e)

def log_softmax(z):
    z = z - np.max(z)
    return z - np.log(np.sum(np.exp(z)))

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

def forward(tfWeights, k_cache, v_cache, token, pos):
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

        token = 1
        all_logits = []
        for pos in range(40):
            logits = forward(tfWeights, k_cache, v_cache, token, pos)
            nxt = int(np.argmax(logits))
            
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


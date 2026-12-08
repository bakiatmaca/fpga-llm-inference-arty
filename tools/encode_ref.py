# Python port of llama2.c run.c encode() (commit 350e04f), same order of operations.
import struct, sys
def load(path):
    vocab, scores = [], []
    with open(path, "rb") as f:
        max_len = struct.unpack("<I", f.read(4))[0]
        for _ in range(32000):
            score, n = struct.unpack("<fi", f.read(8))
            scores.append(score); vocab.append(f.read(n))
    lookup = {p: i for i, p in enumerate(vocab)}          # = sorted_vocab + bsearch
    return vocab, scores, lookup

def encode(vocab, scores, lookup, text, bos=True, eos=False):
    toks = [1] if bos else []
    if text:
        toks.append(lookup[b" "])                          # dummy prefix (29871)
    # 1) UTF-8 code points -> token, else byte fallback (byte + 3)
    buf = b""
    for i, b in enumerate(text):
        if (b & 0xC0) != 0x80:
            buf = b""                                      # ASCII or leading byte
        buf += bytes([b])
        nxt = text[i + 1] if i + 1 < len(text) else 0
        if (nxt & 0xC0) == 0x80 and len(buf) < 4:
            continue                                       # continuation follows
        if buf in lookup:
            toks.append(lookup[buf])
        else:
            toks.extend(c + 3 for c in buf)
        buf = b""
    # 2) repeatedly merge the adjacent pair with the highest score
    while True:
        best_score, best_id, best_idx = -1e10, -1, -1
        for i in range(len(toks) - 1):
            pid = lookup.get(vocab[toks[i]] + vocab[toks[i + 1]], -1)
            if pid != -1 and scores[pid] > best_score:     # strict '>': first wins on ties
                best_score, best_id, best_idx = scores[pid], pid, i
        if best_idx == -1:
            break
        toks[best_idx:best_idx + 2] = [best_id]
    if eos:
        toks.append(2)
    return toks

# Usage:
#   python3 encode_ref.py tokenizer.bin          one UTF-8 text per line (only the line end is removed)
#   python3 encode_ref.py tokenizer.bin --hex    one hex byte string per line (for \n, \t, invalid UTF-8)
if __name__ == "__main__":
    vocab, scores, lookup = load(sys.argv[1])
    hexmode = "--hex" in sys.argv[2:]
    for line in sys.stdin.buffer:
        line = line.rstrip(b"\r\n")
        text = bytes.fromhex(line.decode("ascii")) if hexmode else line
        print(" ".join(map(str, encode(vocab, scores, lookup, text))))

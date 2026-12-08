/*
 * tok2.c - see tok2.h. Reference implementation of LQT1 type 2.
 */
#include <string.h>
#include "tok2.h"

#define CL_O 0u        /* other */
#define CL_L 1u        /* \p{L} */
#define CL_N 2u        /* \p{N} (Nd Nl No) */
#define CL_S 3u        /* \s */
#define CP_BAD 0xFFFFFFFFu

static uint32_t rd32(const uint8_t *p) { uint32_t v; memcpy(&v, p, 4); return v; }

int tok2_init(tok2_t *t, const void *section, uint32_t size, int32_t vocab_size)
{
    const uint8_t *s = (const uint8_t *)section;
    if (((uintptr_t)s) & 3u) return -4;
    if (size < 64 || memcmp(s, "LQT1", 4) != 0 || rd32(s + 4) != 1 ||
        rd32(s + 8) != 64 || rd32(s + 0x10) != 2)
        return -1;
    if (rd32(s + 0x0C) != size || (int32_t)rd32(s + 0x14) != vocab_size || vocab_size < 2)
        return -2;
    t->vocab_size = rd32(s + 0x14);
    t->max_token_length = rd32(s + 0x18);
    t->bos_id = (int32_t)rd32(s + 0x1C);
    t->eos_id = (int32_t)rd32(s + 0x20);
    t->n_special = rd32(s + 0x24);
    t->n_merges = rd32(s + 0x28);
    if (t->n_special == 0 || t->n_special >= t->vocab_size ||
        t->bos_id < 0 || (uint32_t)t->bos_id >= t->n_special ||
        t->eos_id < 0 || (uint32_t)t->eos_id >= t->n_special)
        return -2;

    const uint32_t o_so = rd32(s + 0x2C), o_st = rd32(s + 0x30), o_bm = rd32(s + 0x34),
                   o_mg = rd32(s + 0x38), o_uc = rd32(s + 0x3C);
    /* tables in order, 64-byte aligned, inside the section */
    if (o_so != 64 || (o_st | o_bm | o_mg | o_uc) & 63u ||
        !(o_so < o_st && o_st < o_bm && o_bm < o_mg && o_mg < o_uc) ||
        o_uc + 16u > size)
        return -3;
    if ((uint64_t)o_so + 4ull * (t->vocab_size + 1u) > o_st) return -3;
    t->str_off = (const uint32_t *)(s + o_so);
    if ((uint64_t)o_st + t->str_off[t->vocab_size] > o_bm) return -3;
    if (o_bm + 1024u > o_mg) return -3;
    if ((uint64_t)o_mg + 8ull * t->n_merges > o_uc) return -3;
    t->strings = s + o_st;
    t->byte_map = (const int32_t *)(s + o_bm);
    t->merges = (const uint32_t *)(s + o_mg);
    t->n_ucls = rd32(s + o_uc);
    t->max_cp = rd32(s + o_uc + 4);
    if ((uint64_t)o_uc + 16u + 8ull * t->n_ucls > size) return -3;
    t->ucls = (const uint32_t *)(s + o_uc + 16);
    return 0;
}

const uint8_t *tok2_token(const tok2_t *t, int32_t id, uint32_t *len)
{
    if (id < 0 || (uint32_t)id >= t->vocab_size) return 0;
    *len = t->str_off[id + 1] - t->str_off[id] - 1u;
    return t->strings + t->str_off[id];
}

/* ---- characters ------------------------------------------------------- */

/* One character at s[i] (i < n): returns its byte length, *cp the code
   point or CP_BAD for a byte that does not start a valid sequence. */
static int utf8_char(const uint8_t *s, int n, int i, uint32_t *cp)
{
    const uint32_t c = s[i];
    int k;
    uint32_t v, mn;
    if (c < 0x80u) { *cp = c; return 1; }
    if (c >= 0xC2u && c <= 0xDFu)      { k = 1; v = c & 0x1Fu; mn = 0x80u; }
    else if (c >= 0xE0u && c <= 0xEFu) { k = 2; v = c & 0x0Fu; mn = 0x800u; }
    else if (c >= 0xF0u && c <= 0xF4u) { k = 3; v = c & 0x07u; mn = 0x10000u; }
    else { *cp = CP_BAD; return 1; }
    if (i + k >= n) { *cp = CP_BAD; return 1; }
    for (int j = 1; j <= k; j++) {
        const uint32_t d = s[i + j];
        if ((d & 0xC0u) != 0x80u) { *cp = CP_BAD; return 1; }
        v = (v << 6) | (d & 0x3Fu);
    }
    if (v < mn || v > 0x10FFFFu || (v >= 0xD800u && v <= 0xDFFFu)) { *cp = CP_BAD; return 1; }
    *cp = v;
    return k + 1;
}

static uint32_t char_class(const tok2_t *t, uint32_t cp)
{
    if (cp == CP_BAD || cp > t->max_cp) return CL_O;
    uint32_t lo = 0, hi = t->n_ucls;            /* last range with start <= cp */
    while (lo < hi) {
        const uint32_t mid = (lo + hi) / 2u;
        if (t->ucls[2u * mid] <= cp) lo = mid + 1u; else hi = mid;
    }
    if (lo == 0) return CL_O;
    const uint32_t w = t->ucls[2u * (lo - 1u) + 1u];
    return (cp <= (w & 0xFFFFFFu)) ? (w >> 24) : CL_O;
}

/* class and length of the character at s[i] */
static uint32_t cls_at(const tok2_t *t, const uint8_t *s, int n, int i, int *len)
{
    uint32_t cp;
    *len = utf8_char(s, n, i, &cp);
    return char_class(t, cp);
}

/* ---- BPE --------------------------------------------------------------- */

/* rank and result of the pair (a, b); 0 if not a merge */
static int merge_find(const tok2_t *t, int32_t a, int32_t b, uint32_t *rank, int32_t *res)
{
    const uint32_t key = ((uint32_t)a << 16) | (uint32_t)b;
    uint32_t lo = 0, hi = t->n_merges;
    while (lo < hi) {
        const uint32_t mid = (lo + hi) / 2u, k = t->merges[2u * mid];
        if (k == key) {
            const uint32_t w = t->merges[2u * mid + 1u];
            *rank = w & 0xFFFFu;
            *res = (int32_t)(w >> 16);
            return 1;
        }
        if (k < key) lo = mid + 1u; else hi = mid;
    }
    return 0;
}

/* bytes s[a..e) -> ids[n..), then BPE in place. Returns the new count or -1. */
static int encode_piece(const tok2_t *t, const uint8_t *s, int a, int e,
                        int32_t *ids, int n, int max_ids)
{
    const int start = n;
    for (int i = a; i < e; i++) {
        const int32_t id = t->byte_map[s[i]];
        if (id < 0) continue;                       /* no token: dropped (as HF) */
        if (n >= max_ids) return -1;
        ids[n++] = id;
    }
    for (;;) {                                      /* lowest rank, leftmost */
        uint32_t best_rank = 0xFFFFFFFFu, r;
        int32_t best_res = 0, res;
        int best_p = -1;
        for (int p = start; p + 1 < n; p++) {
            if (merge_find(t, ids[p], ids[p + 1], &r, &res) && r < best_rank) {
                best_rank = r; best_res = res; best_p = p;
            }
        }
        if (best_p < 0) break;
        ids[best_p] = best_res;
        memmove(&ids[best_p + 1], &ids[best_p + 2], (size_t)(n - best_p - 2) * sizeof(int32_t));
        n--;
    }
    return n;
}

/* ---- pre-tokenizer ------------------------------------------------------ */

/* GPT-2 regex on the segment s[a..seg) (contains no N character). */
static int regex_segment(const tok2_t *t, const uint8_t *s, int a, int seg,
                         int32_t *ids, int n, int max_ids)
{
    int i = a;
    while (i < seg && n >= 0) {
        int len0, e;
        const uint32_t c = s[i];
        /* 's 't 'm 'd | 're 've 'll (ASCII, lower case) */
        if (c == 0x27u && i + 1 < seg) {
            const uint8_t c1 = s[i + 1], c2 = (i + 2 < seg) ? s[i + 2] : 0;
            if (c1 == 's' || c1 == 't' || c1 == 'm' || c1 == 'd') {
                n = encode_piece(t, s, i, i + 2, ids, n, max_ids); i += 2; continue;
            }
            if ((c1 == 'r' && c2 == 'e') || (c1 == 'v' && c2 == 'e') || (c1 == 'l' && c2 == 'l')) {
                n = encode_piece(t, s, i, i + 3, ids, n, max_ids); i += 3; continue;
            }
        }
        const uint32_t cl0 = cls_at(t, s, seg, i, &len0);
        /* ' ?\p{L}+' | ' ?\p{N}+' | ' ?[^\s\p{L}\p{N}]+' */
        uint32_t want = 0xFFu;
        int run = i;
        if (cl0 != CL_S) {
            want = cl0; run = i;
        } else if (c == 0x20u && i + 1 < seg) {
            int l1;
            const uint32_t cl1 = cls_at(t, s, seg, i + 1, &l1);
            if (cl1 != CL_S) { want = cl1; run = i + 1; }
        }
        if (want != 0xFFu) {
            e = run;
            while (e < seg) {
                int l;
                if (cls_at(t, s, seg, e, &l) != want) break;
                e += l;
            }
            n = encode_piece(t, s, i, e, ids, n, max_ids); i = e; continue;
        }
        /* '\s+(?!\S)' | '\s+' */
        int last = i, cnt = 0;
        e = i;
        while (e < seg) {
            int l;
            if (cls_at(t, s, seg, e, &l) != CL_S) break;
            last = e; e += l; cnt++;
        }
        if (e < seg && cnt >= 2) e = last;          /* leave the last one before \S */
        n = encode_piece(t, s, i, e, ids, n, max_ids); i = e;
    }
    return n;
}

int tok2_encode(const tok2_t *t, const uint8_t *text, int len,
                int32_t *ids, int n0, int max_ids)
{
    int n = n0, seg = 0, i = 0;
    while (i < len && n >= 0) {
        int l;
        if (cls_at(t, text, len, i, &l) == CL_N) {  /* Digits: isolated */
            if (i > seg) n = regex_segment(t, text, seg, i, ids, n, max_ids);
            if (n >= 0) n = encode_piece(t, text, i, i + l, ids, n, max_ids);
            i += l;
            seg = i;
        } else {
            i += l;
        }
    }
    if (n >= 0 && len > seg) n = regex_segment(t, text, seg, len, ids, n, max_ids);
    return n;
}

/* ---- ChatML -------------------------------------------------------------- */

static int put(int32_t *ids, int n, int max_ids, int32_t id)
{
    if (n < 0 || n >= max_ids) return -1;
    ids[n] = id;
    return n + 1;
}

static int encode_cat(const tok2_t *t, const char *head, const uint8_t *text, int len,
                      uint8_t *scratch, int scratch_size, int32_t *ids, int n, int max_ids)
{
    const int hl = (int)strlen(head);
    if (n < 0 || hl + len > scratch_size) return -1;
    memcpy(scratch, head, (size_t)hl);
    if (len > 0) memcpy(scratch + hl, text, (size_t)len);
    return tok2_encode(t, scratch, hl + len, ids, n, max_ids);
}

int tok2_chat_prompt(const tok2_t *t, const uint8_t *text, int len, int flags,
                     uint8_t *scratch, int scratch_size,
                     int32_t *ids, int n0, int max_ids)
{
    static const char sys[] = "system\n" TOK2_DEFAULT_SYSTEM;
    int n = n0;
    if ((flags & TOK2_CHAT_CLOSE_NL) && (flags & TOK2_CHAT_CLOSE_EOS)) return -1;
    if (flags & TOK2_CHAT_CLOSE_EOS) n = put(ids, n, max_ids, t->eos_id);
    if (flags & (TOK2_CHAT_CLOSE_NL | TOK2_CHAT_CLOSE_EOS))
        if (n >= 0) n = tok2_encode(t, (const uint8_t *)"\n", 1, ids, n, max_ids);
    if (flags & TOK2_CHAT_FIRST) {
        n = put(ids, n, max_ids, t->bos_id);
        if (n >= 0) n = tok2_encode(t, (const uint8_t *)sys, (int)sizeof sys - 1, ids, n, max_ids);
        n = put(ids, n, max_ids, t->eos_id);
        if (n >= 0) n = tok2_encode(t, (const uint8_t *)"\n", 1, ids, n, max_ids);
    }
    n = put(ids, n, max_ids, t->bos_id);
    n = encode_cat(t, "user\n", text, len, scratch, scratch_size, ids, n, max_ids);
    n = put(ids, n, max_ids, t->eos_id);
    if (n >= 0) n = tok2_encode(t, (const uint8_t *)"\n", 1, ids, n, max_ids);
    n = put(ids, n, max_ids, t->bos_id);
    if (n >= 0) n = tok2_encode(t, (const uint8_t *)"assistant\n", 10, ids, n, max_ids);
    return n;
}

int tok2_chat_system(const tok2_t *t, int32_t *ids, int n0, int max_ids)
{
    static const char sys[] = "system\n" TOK2_DEFAULT_SYSTEM;
    int n = put(ids, n0, max_ids, t->bos_id);
    if (n >= 0) n = tok2_encode(t, (const uint8_t *)sys, (int)sizeof sys - 1, ids, n, max_ids);
    n = put(ids, n, max_ids, t->eos_id);
    if (n >= 0) n = tok2_encode(t, (const uint8_t *)"\n", 1, ids, n, max_ids);
    return n;
}
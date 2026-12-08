// matvec_i8.cpp - HLS kernel: matvec with int8 activations and per-group
// float32 scales, for int8 weights (layer matrices, fmt = 0) and int4 weights
// (classifier, fmt = 1). Bit-identical to the C runtime's matmul_i8_qx /
// matmul_i4_qx with partial sums (see matvec_i8.h for the exact definition).
// fmt = 2 (FFN, v4.0): int8 matvec with w3, then y = silu(y_in) * y, where
// y_in is the w1 result left in y by the previous call; bit-identical to the
// C swiglu() with fexp.h compiled without FMA.
// fmt = 3 (attention of one layer, v5.0): scores, softmax and weighted sum of
// V for all heads and positions 0..pos; bit-identical to the C runtime's
// attention loop and softmax() (no FMA). See attention() below.
// fmt | 0x10 (float input, v6.0): x is float32 and quantized in the IP as the
// C quant_i8 (bit-identical); see quant_x() below.
//
// Partial sums: the float add takes about 3 cycles at 81.25 MHz.
//   I8: one group = 2 words, II = 2; 4 partial sums -> same add every 8 cycles.
//   I4: one group = 1 word,  II = 1; 8 partial sums -> same add every 8 cycles.
// Multiply and add are rounded separately (no FMA).
//
// Flow per call:
//   1. load qx and sx into on-chip memory
//   2. per chunk of rows: load the chunk's scales, stream its weights,
//      write its part of y
//   2b. fmt = 2 only: read y_in for the chunk, apply silu(y_in) * y
// Return value: argmax of y (index of the first maximum), computed while y is
// written. Used for the classifier; ignored for the layer matrices.
//
// Target: Vivado IP flow, xc7a100tcsg324-1, ap_clk = MIG ui_clk (81.25 MHz).

#include "matvec_i8.h"

static float bits_to_float(uint32_t u)
{
    union { uint32_t u; float f; } c;
    c.u = u;
    return c.f;
}

static uint32_t float_to_bits(float f)
{
    union { uint32_t u; float f; } c;
    c.f = f;
    return c.u;
}

// 32-bit lane i (0..3) of a word, as float. Fixed 4-way select.
static float lane_f32(word_t v, uint32_t i)
{
#pragma HLS INLINE
    uint32_t u0 = (uint32_t)v.range(31, 0);
    uint32_t u1 = (uint32_t)v.range(63, 32);
    uint32_t u2 = (uint32_t)v.range(95, 64);
    uint32_t u3 = (uint32_t)v.range(127, 96);
    uint32_t u = (i & 2u) ? ((i & 1u) ? u3 : u2) : ((i & 1u) ? u1 : u0);
    return bits_to_float(u);
}

// End of row, 4 chains: after the last group (g = ng-1) the shift registers
// hold s0 = chain (ng-1)%4, s1 = chain (ng-2)%4, ... so chain c sits in
// s[(ng-1-c) % 4]. A chain that received no group (c >= ng) is 0, as in C.
static float chain4(float s0, float s1, float s2, float s3,
                    uint32_t ng, uint32_t c)
{
#pragma HLS INLINE
    uint32_t k = ((ng - 1u) - c) & 3u;
    float v = (k & 2u) ? ((k & 1u) ? s3 : s2) : ((k & 1u) ? s1 : s0);
    return (c < ng) ? v : 0.0f;
}

// Project exp, same operations in the same order as fexp.h (C) / fexp.py:
//   x < -87 -> 0, x > 88 -> +inf, NaN -> NaN, otherwise
//   k = floor(x*log2(e) + 0.5), r = (x - k*C1) - k*C2,
//   p = ((((P0*r + P1)*r + P2)*r + P3)*r + P4)*r + P5,
//   e = ((p*r)*r + r) + 1, result = e * 2^k.
// The C version returns early for the edge cases; here everything is computed
// on a clamped input (xc, so k stays in range) and the edges are selected at
// the end. Same result for every input.
static float fexp_hw(float x)
{
#pragma HLS INLINE
    const bool  in_range = (x >= -87.0f) && (x <= 88.0f);     // false for NaN
    const float xc = in_range ? x : 0.0f;

    float   t = xc * 1.44269504088896341f + 0.5f;
    int32_t k = (int32_t)t;                                   // truncation toward 0
    if ((float)k > t) k -= 1;                                 // floor
    float   fk = (float)k;

    float r = xc - fk * 0.693359375f;
    r = r - fk * -2.12194440e-4f;

    float p = 1.9875691500e-4f;
    p = p * r + 1.3981999507e-3f;
    p = p * r + 8.3334519073e-3f;
    p = p * r + 4.1665795894e-2f;
    p = p * r + 1.6666665459e-1f;
    p = p * r + 5.0000001201e-1f;
    float e = (p * r) * r;
    e = e + r;
    e = e + 1.0f;
    float res = e * bits_to_float((uint32_t)(k + 127) << 23);  // k in [-126, 127]

    if (x > 88.0f)  res = bits_to_float(0x7F800000u);          // +inf
    if (x < -87.0f) res = 0.0f;
    if (x != x)     res = x;                                    // NaN
    return res;
}

// I4 loop II: 1 = one group per cycle (DDR3 rate). Fallback if the HLS report
// shows the float add chain does not fit at II = 1: change the PIPELINE II in
// i4_loop to 2 (half the classifier rate; timing then as in i8_loop).

// 16 int8 x int8 products of one word, summed (int32).
static int32_t dot16_i8(word_t a, word_t b)
{
#pragma HLS INLINE
    int32_t s = 0;
    for (int k = 0; k < 16; k++) {
#pragma HLS UNROLL
        int8_t wa = (int8_t)(uint32_t)a.range(8 * k + 7, 8 * k);
        int8_t xb = (int8_t)(uint32_t)b.range(8 * k + 7, 8 * k);
        s += (int32_t)wa * (int32_t)xb;
    }
    return s;
}

// 32 int4 x int8 products of one weight word and two x words, summed.
// Nibble j (bits 4j+3..4j) is element j of the group.
static int32_t dot32_i4(word_t wv, word_t x0, word_t x1)
{
#pragma HLS INLINE
    int32_t s = 0;
    for (int j = 0; j < 32; j++) {
#pragma HLS UNROLL
        int32_t q = (int32_t)(((uint32_t)wv.range(4 * j + 3, 4 * j) ^ 8u)) - 8;   // -8..7
        word_t  xw = (j < 16) ? x0 : x1;
        int     jj = j & 15;
        int8_t  xb = (int8_t)(uint32_t)xw.range(8 * jj + 7, 8 * jj);
        s += q * (int32_t)xb;
    }
    return s;
}

// ---- float input quantization (fmt flag MV_FMT_XF) ----------------------------
// C quant_i8, per group of MV_GS:
//   m = fabsf(max-abs element); if m == 0: q = 0, s = 1.0f
//   inv = 127.0f / m; q = rmm(x * inv) (fcvt.w.s rmm); s = m / 127.0f

// Round to nearest, ties away from zero (RISC-V rmm, C roundf/lroundf), for
// |v| < 2^8 (here |v| <= 127.0x). Integer logic only, exact:
//   k = floor(2|v|) by shifting the mantissa, r = (k + 1) >> 1 = floor(|v| + 0.5).
static int32_t rmm_small(float v)
{
#pragma HLS INLINE
    const uint32_t u   = float_to_bits(v);
    const uint32_t e   = (u >> 23) & 0xFFu;
    const uint32_t man = (u & 0x7FFFFFu) | 0x800000u;     // 1.f in 24 bits
    // 2|v| = man * 2^(e - 149); |v| < 256 -> e <= 134 -> shift >= 15
    const uint32_t sh  = 149u - e;
    const uint32_t k   = (e < 125u) ? 0u : (man >> sh);   // |v| < 0.25 -> 0
    const int32_t  r   = (int32_t)((k + 1u) >> 1);
    return (u >> 31) ? -r : r;
}

static_assert(MV_GS % 16 == 0, "MV_GS must be a multiple of 16");

// x (n floats) -> qx_buf (n int8, 16 per word), sx_buf (n/MV_GS floats, 4 per word)
static void quant_x(const word_t *xs, word_t *qx_buf, word_t *sx_buf, uint32_t n)
{
#pragma HLS INLINE off
    const uint32_t XW = MV_GS / 4;             // x words per group
    word_t   xf_buf[MV_MAX_N / 4];
    uint32_t mbits[MV_MAX_N / MV_GS];
    float    inv_buf[MV_MAX_N / MV_GS];
    const uint32_t nw = n / 4;
    const uint32_t ng = n / MV_GS;

    // load x, max |x| per group (abs bit patterns compare like the values)
    {
        uint32_t gmax = 0, c = 0, g = 0;
    qx_load:
        for (uint32_t i = 0; i < nw; i++) {
#pragma HLS PIPELINE II=1
#pragma HLS LOOP_TRIPCOUNT min=72 max=384
            word_t w = xs[i];
            xf_buf[i] = w;
            uint32_t a0 = (uint32_t)w.range(30, 0),  a1 = (uint32_t)w.range(62, 32);
            uint32_t a2 = (uint32_t)w.range(94, 64), a3 = (uint32_t)w.range(126, 96);
            uint32_t m01 = (a1 > a0) ? a1 : a0, m23 = (a3 > a2) ? a3 : a2;
            uint32_t m4  = (m23 > m01) ? m23 : m01;
            uint32_t base = (c == 0) ? 0u : gmax;
            gmax = (m4 > base) ? m4 : base;
            if (c == XW - 1) { mbits[g] = gmax; g++; c = 0; } else { c++; }
        }
    }
    // per group: inv and s (C: inv = 127/m; s = m/127; m == 0 -> s = 1)
    {
        word_t cur = 0;
    qx_scale:
        for (uint32_t g = 0; g < ng; g++) {
#pragma HLS PIPELINE II=1
#pragma HLS LOOP_TRIPCOUNT min=9 max=48
            const bool  zero = (mbits[g] == 0u);
            const float m    = bits_to_float(mbits[g]);
            const float inv  = MV_QMAX / m;
            const float sc   = zero ? 1.0f : m / MV_QMAX;
            inv_buf[g] = zero ? 0.0f : inv;
            switch (g & 3u) {
            case 0:  cur.range(31, 0)   = float_to_bits(sc); break;
            case 1:  cur.range(63, 32)  = float_to_bits(sc); break;
            case 2:  cur.range(95, 64)  = float_to_bits(sc); break;
            default: cur.range(127, 96) = float_to_bits(sc); break;
            }
            if ((g & 3u) == 3u || g == ng - 1u) sx_buf[g / 4] = cur;
        }
    }
    // q = rmm(x * inv) (m == 0: x = +-0 and inv = 0 -> q = 0, as C)
    {
        word_t   qw = 0;
        uint32_t c = 0, g = 0;
    qx_quant:
        for (uint32_t i = 0; i < nw; i++) {
#pragma HLS PIPELINE II=1
#pragma HLS LOOP_TRIPCOUNT min=72 max=384
            const word_t w   = xf_buf[i];
            const float  inv = inv_buf[g];
            for (int k = 0; k < 4; k++) {
#pragma HLS UNROLL
                float   v = lane_f32(w, (uint32_t)k) * inv;
                int32_t r = rmm_small(v);
                const int b = 32 * (int)(i & 3u) + 8 * k;          // byte in qx word
                qw.range(b + 7, b) = (uint32_t)r & 0xFFu;
            }
            if ((i & 3u) == 3u) qx_buf[i / 4] = qw;
            if (c == XW - 1) { c = 0; g++; } else { c++; }
        }
    }
}

// ---- attention (fmt 3) ------------------------------------------------------
// v5.0: simple version. Recurrences (score sum, max, softmax sum, output sum)
// are interleaved over "slots" so that the same accumulator is used again
// only after >= 8 iterations (the float add takes ~5 cycles):
//   slots = max(n_heads, 8); slots >= n_heads are dummies (computed, not
//   stored; they read head 0's data). The DEPENDENCE distance=8 pragmas state
//   this: the real distance is the slot count (>= 8) or dim/4 (>= 8).
// Cycles per position t (one layer): K row kv_dim/4 + scores head_size*slots
// + softmax ~(2*slots + n_heads) + V row kv_dim/4 + dim/4.
static void attention(const word_t *kc, const word_t *vc, const word_t *qv,
                      word_t *out, uint32_t n_t, uint32_t kv_dim,
                      uint32_t hs, uint32_t nh, uint32_t kvm, uint32_t scale_bits)
{
#pragma HLS INLINE off
    word_t q_w[AT_MAX_DIM / 4];                // q, 4 floats per word
    word_t row_w[AT_MAX_DIM / 4];              // one K or V row
    float  att[AT_MAX_ATT];                    // att[h * n_t + t]
    // v6.1: 9 banks of 2048 (18 RAMB36 instead of 32 for one 18432-deep array);
    // bank = index / 2048. Storage layout only, values unchanged.
#pragma HLS ARRAY_PARTITION variable=att type=block factor=9
    float  o_buf[AT_MAX_DIM];
#pragma HLS ARRAY_PARTITION variable=o_buf type=cyclic factor=4
    uint32_t qbase[AT_MAX_HEADS], kbase[AT_MAX_HEADS], abase[AT_MAX_HEADS];
#pragma HLS ARRAY_PARTITION variable=qbase type=complete
#pragma HLS ARRAY_PARTITION variable=kbase type=complete
#pragma HLS ARRAY_PARTITION variable=abase type=complete
    float acc[AT_MAX_HEADS];                   // per-slot running values
    float mx[AT_MAX_HEADS];
    float sm[AT_MAX_HEADS];

    const float    hsq  = bits_to_float(scale_bits);      // hs_sqrtf of the C code
    const uint32_t dim  = nh * hs;
    const uint32_t sl   = (nh < 8u) ? 8u : nh;            // slots
    const uint32_t kv_w = kv_dim / 4;                     // words per K/V row
    const uint32_t dw   = dim / 4;

    // per head: q offset h*hs, K/V offset (h / kv_mul)*hs, score offset h*n_t
    {
        uint32_t kh = 0, kcnt = 0;
    init_tab:
        for (uint32_t h = 0; h < AT_MAX_HEADS; h++) {
#pragma HLS PIPELINE II=1
            qbase[h] = h * hs;
            kbase[h] = kh * hs;
            abase[h] = h * n_t;
            if (++kcnt == kvm) { kcnt = 0; kh++; }
        }
    }
load_q:
    for (uint32_t i = 0; i < dw; i++) {
#pragma HLS PIPELINE II=1
#pragma HLS LOOP_TRIPCOUNT min=72 max=192
        q_w[i] = qv[i];
    }

    // ---- scores: att[h][t] = (sum_y q[h][y] * k[t][kh][y]) / hs_sqrtf --------
k_rows:
    for (uint32_t t = 0; t < n_t; t++) {
#pragma HLS LOOP_TRIPCOUNT min=1 max=256
    load_k:
        for (uint32_t i = 0; i < kv_w; i++) {
#pragma HLS PIPELINE II=1
#pragma HLS LOOP_TRIPCOUNT min=48 max=72
            row_w[i] = kc[t * kv_w + i];
        }
        uint32_t yy = 0, s = 0;
    score_loop:
        for (uint32_t j = 0; j < hs * sl; j++) {
#pragma HLS PIPELINE II=1
#pragma HLS LOOP_TRIPCOUNT min=384 max=576
#pragma HLS DEPENDENCE variable=acc type=inter dependent=true distance=8
            const bool     valid = s < nh;
            const uint32_t hq = valid ? s : 0u;
            const uint32_t qi = qbase[hq] + yy;
            const uint32_t ki = kbase[hq] + yy;
            float a  = lane_f32(q_w[qi >> 2], qi & 3u);
            float b  = lane_f32(row_w[ki >> 2], ki & 3u);
            float pr = a * b;
            float base = (yy == 0) ? 0.0f : acc[s];   // C: score = 0.0f
            float nv = base + pr;                     // C: score += q * k
            acc[s] = nv;
            if (valid && yy == hs - 1u)
                att[abase[s] + t] = nv / hsq;         // C: score /= hs_sqrtf
            if (++s == sl) { s = 0; yy++; }
        }
    }

    // ---- softmax per head over t = 0..n_t-1 ----------------------------------
    {
        uint32_t i = 0, s = 0;
    sm_max:                                    // C: m = v[0]; if (v[i] > m) m = v[i]
        for (uint32_t j = 0; j < n_t * sl; j++) {
#pragma HLS PIPELINE II=1
#pragma HLS LOOP_TRIPCOUNT min=2048 max=4096
#pragma HLS DEPENDENCE variable=mx type=inter dependent=true distance=8
            const uint32_t hq = (s < nh) ? s : 0u;
            float v  = att[abase[hq] + i];
            float pv = mx[s];
            mx[s] = (i == 0) ? v : ((v > pv) ? v : pv);
            if (++s == sl) { s = 0; i++; }
        }
    }
    {
        uint32_t i = 0, s = 0;
    sm_exp:                                    // C: v[i] = fexp(v[i] - m); s += v[i]
        for (uint32_t j = 0; j < n_t * sl; j++) {
#pragma HLS PIPELINE II=1
#pragma HLS LOOP_TRIPCOUNT min=2048 max=4096
#pragma HLS DEPENDENCE variable=sm type=inter dependent=true distance=8
#pragma HLS DEPENDENCE variable=att type=inter dependent=false
            const bool     valid = s < nh;
            const uint32_t hq = valid ? s : 0u;
            const uint32_t a  = abase[hq] + i;
            float e = fexp_hw(att[a] - mx[hq]);
            float base = (i == 0) ? 0.0f : sm[s];     // C: s = 0.0f
            sm[s] = base + e;
            if (valid) att[a] = e;
            if (++s == sl) { s = 0; i++; }
        }
    }
    {
        uint32_t i = 0, h = 0;
    sm_div:                                    // C: v[i] /= s
        for (uint32_t j = 0; j < n_t * nh; j++) {
#pragma HLS PIPELINE II=1
#pragma HLS LOOP_TRIPCOUNT min=1536 max=2304
#pragma HLS DEPENDENCE variable=att type=inter dependent=false
            const uint32_t a = abase[h] + i;
            att[a] = att[a] / sm[h];
            if (++h == nh) { h = 0; i++; }
        }
    }

    // ---- out[h][y] = sum_t att[h][t] * v[t][kh][y] -----------------------------
init_o:
    for (uint32_t i = 0; i < dw; i++) {
#pragma HLS PIPELINE II=1
#pragma HLS LOOP_TRIPCOUNT min=72 max=192
        for (int k = 0; k < 4; k++) {
#pragma HLS UNROLL
            o_buf[4 * i + k] = 0.0f;           // C: memset(cxb, 0, ...)
        }
    }
v_rows:
    for (uint32_t t = 0; t < n_t; t++) {
#pragma HLS LOOP_TRIPCOUNT min=1 max=256
    load_v:
        for (uint32_t i = 0; i < kv_w; i++) {
#pragma HLS PIPELINE II=1
#pragma HLS LOOP_TRIPCOUNT min=48 max=72
            row_w[i] = vc[t * kv_w + i];
        }
        uint32_t h = 0, yy = 0;
    v_loop:                                    // 4 outputs (one head) per cycle
        for (uint32_t i = 0; i < dw; i++) {
#pragma HLS PIPELINE II=1
#pragma HLS LOOP_TRIPCOUNT min=72 max=192
#pragma HLS DEPENDENCE variable=o_buf type=inter dependent=true distance=8
            float  a  = att[abase[h] + t];
            word_t vw = row_w[(kbase[h] + yy) >> 2];
            for (int k = 0; k < 4; k++) {
#pragma HLS UNROLL
                o_buf[4 * i + k] = o_buf[4 * i + k] + a * lane_f32(vw, (uint32_t)k);
            }
            yy += 4;
            if (yy == hs) { yy = 0; h++; }
        }
    }
store_o:
    for (uint32_t i = 0; i < dw; i++) {
#pragma HLS PIPELINE II=1
#pragma HLS LOOP_TRIPCOUNT min=72 max=192
        word_t o = 0;
        o.range(31, 0)   = float_to_bits(o_buf[4 * i + 0]);
        o.range(63, 32)  = float_to_bits(o_buf[4 * i + 1]);
        o.range(95, 64)  = float_to_bits(o_buf[4 * i + 2]);
        o.range(127, 96) = float_to_bits(o_buf[4 * i + 3]);
        out[i] = o;
    }
}

uint32_t matvec_i8(const word_t *w, const word_t *w_scale,
                   const word_t *qx, const word_t *sx,
                   word_t *y, uint32_t d, uint32_t n, uint32_t fmt,
                   uint32_t att_hs, uint32_t att_nh, uint32_t att_kvm,
                   uint32_t att_scale)
{
    // One AXI master for everything (no extra SmartConnect port).
    // depth values are only for C/RTL co-simulation (classifier size).
#pragma HLS INTERFACE mode=m_axi port=w       offset=slave bundle=gmem depth=288000 \
    max_read_burst_length=256 num_read_outstanding=4 \
    max_write_burst_length=64 num_write_outstanding=2
#pragma HLS INTERFACE mode=m_axi port=w_scale offset=slave bundle=gmem depth=72000
#pragma HLS INTERFACE mode=m_axi port=qx      offset=slave bundle=gmem depth=384   // XF: float x (n <= 1536)
#pragma HLS INTERFACE mode=m_axi port=sx      offset=slave bundle=gmem depth=12
#pragma HLS INTERFACE mode=m_axi port=y       offset=slave bundle=gmem depth=8000   // fmt 2 also reads it
#pragma HLS INTERFACE mode=s_axilite port=w       bundle=control
#pragma HLS INTERFACE mode=s_axilite port=w_scale bundle=control
#pragma HLS INTERFACE mode=s_axilite port=qx      bundle=control
#pragma HLS INTERFACE mode=s_axilite port=sx      bundle=control
#pragma HLS INTERFACE mode=s_axilite port=y       bundle=control
#pragma HLS INTERFACE mode=s_axilite port=d       bundle=control
#pragma HLS INTERFACE mode=s_axilite port=n       bundle=control
#pragma HLS INTERFACE mode=s_axilite port=fmt     bundle=control
#pragma HLS INTERFACE mode=s_axilite port=att_hs    bundle=control
#pragma HLS INTERFACE mode=s_axilite port=att_nh    bundle=control
#pragma HLS INTERFACE mode=s_axilite port=att_kvm   bundle=control
#pragma HLS INTERFACE mode=s_axilite port=att_scale bundle=control
#pragma HLS INTERFACE mode=s_axilite port=return  bundle=control

    const uint32_t mode = fmt & MV_FMT_MASK;
    if (mode == MV_FMT_ATT) {                  // attention: K = w, V = w_scale, q = qx
        attention(w, w_scale, qx, y, d, n, att_hs, att_nh, att_kvm, att_scale);
        return 0;
    }

    word_t qx_buf[MV_MAX_N / 16];              // 96 words
#pragma HLS ARRAY_PARTITION variable=qx_buf type=cyclic factor=2
    word_t sx_buf[MV_MAX_N / MV_GS / 4];       // 12 words (48 floats)
    word_t sc_buf[MV_MAX_SCALES / 4];          // 1728 words (6912 floats)
    float  y_buf[MV_MAX_D];
#pragma HLS ARRAY_PARTITION variable=y_buf type=cyclic factor=4
    word_t h1_buf[MV_MAX_D / 4];               // 192 words: y_in of the chunk (fmt 2)

    const uint32_t ng   = n / MV_GS;           // groups per row
    const uint32_t n_qx = n / 16;              // qx words
    const uint32_t n_sx = (ng + 3) / 4;        // sx words (rounded up)
    const bool     is_i4 = (mode == MV_FMT_I4);
    const uint32_t wpg  = is_i4 ? 1u : 2u;     // weight words per group

    uint32_t chunk = MV_MAX_SCALES / ng;       // rows per chunk
    if (chunk > MV_MAX_D) chunk = MV_MAX_D;
    chunk &= ~3u;

    // ---- 1. input ------------------------------------------------------------
    if (fmt & MV_FMT_XF) {                     // float x, quantized here
        quant_x(qx, qx_buf, sx_buf, n);
    } else {
    load_qx:
        for (uint32_t i = 0; i < n_qx; i++) {
#pragma HLS PIPELINE II=1
#pragma HLS LOOP_TRIPCOUNT min=18 max=96
            qx_buf[i] = qx[i];
        }
    load_sx:
        for (uint32_t i = 0; i < n_sx; i++) {
#pragma HLS PIPELINE II=1
#pragma HLS LOOP_TRIPCOUNT min=3 max=12
            sx_buf[i] = sx[i];
        }
    }

    // ---- 2. chunks of rows ---------------------------------------------------
    float    best_v = 0.0f;                    // argmax over y (all chunks)
    uint32_t best_i = 0;
chunk_loop:
    for (uint32_t row0 = 0; row0 < d; row0 += chunk) {
#pragma HLS LOOP_TRIPCOUNT min=1 max=42
        const uint32_t rows   = (d - row0 < chunk) ? (d - row0) : chunk;
        const uint32_t n_grp  = rows * ng;                 // groups in this chunk
        const uint32_t sc_off = (row0 * ng) / 4;           // scale words before chunk
        const uint32_t w_off  = row0 * ng * wpg;           // weight words before chunk

    load_scales:
        for (uint32_t i = 0; i < n_grp / 4; i++) {
#pragma HLS PIPELINE II=1
#pragma HLS LOOP_TRIPCOUNT min=648 max=1728
            sc_buf[i] = w_scale[sc_off + i];
        }

        if (!is_i4) {                          // I8 and I8 + SwiGLU
            uint32_t r = 0, g = 0;
            float s0 = 0.0f, s1 = 0.0f, s2 = 0.0f, s3 = 0.0f;
        i8_loop:
            for (uint32_t t = 0; t < n_grp; t++) {
#pragma HLS PIPELINE II=2
#pragma HLS LOOP_TRIPCOUNT min=2592 max=6912
                word_t w0 = w[w_off + 2 * t];
                word_t w1 = w[w_off + 2 * t + 1];
                int32_t acc = dot16_i8(w0, qx_buf[2 * g]) + dot16_i8(w1, qx_buf[2 * g + 1]);

                float s_w = lane_f32(sc_buf[t / 4], t % 4);
                float s_x = lane_f32(sx_buf[g / 4], g % 4);

                float term = ((float)acc * s_w) * s_x;
                float base = (g < 4) ? 0.0f : s3;          // C: p[c] = 0 at row start
                float nv   = base + term;                  // p[g % 4] += term
                s3 = s2; s2 = s1; s1 = s0; s0 = nv;

                if (g == ng - 1) {
                    float c0 = chain4(s0, s1, s2, s3, ng, 0);
                    float c1 = chain4(s0, s1, s2, s3, ng, 1);
                    float c2 = chain4(s0, s1, s2, s3, ng, 2);
                    float c3 = chain4(s0, s1, s2, s3, ng, 3);
                    y_buf[r] = (c0 + c1) + (c2 + c3);
                    g = 0;
                    r++;
                } else {
                    g++;
                }
            }
        } else {
            uint32_t r = 0, g = 0;
            // hist: partial sums in a ring indexed by t % 8. The entry read at
            // iteration t was written at t - 8, which (when g >= 8) is the same
            // row and the same chain g % 8. The distance is exactly 8 for every
            // t, so the DEPENDENCE pragma below is a true statement; it lets the
            // float add take up to 8 cycles at II = 1.
            // fin: last value of each chain (index g % 8), read only by the
            // end-of-row combine; normal dependences apply to it.
            float hist[8];
#pragma HLS DEPENDENCE variable=hist type=inter dependent=true distance=8
            float fin[8];
#pragma HLS ARRAY_PARTITION variable=fin type=complete
        init_i4:
            for (int k = 0; k < 8; k++) {
#pragma HLS UNROLL
                hist[k] = 0.0f;
                fin[k]  = 0.0f;
            }
        i4_loop:
            for (uint32_t t = 0; t < n_grp; t++) {
#pragma HLS PIPELINE II=1
#pragma HLS LOOP_TRIPCOUNT min=6912 max=6912
                word_t wv = w[w_off + t];
                int32_t acc = dot32_i4(wv, qx_buf[2 * g], qx_buf[2 * g + 1]);

                float s_w = lane_f32(sc_buf[t / 4], t % 4);
                float s_x = lane_f32(sx_buf[g / 4], g % 4);

                float term = ((float)acc * s_w) * s_x;
                float prev = hist[t & 7u];
                float base = (g < 8) ? 0.0f : prev;        // C: p[c] = 0 at row start
                float nv   = base + term;                  // p[g % 8] += term
                hist[t & 7u] = nv;
                fin[g & 7u]  = nv;

                if (g == ng - 1) {
                    float c0 = (0u < ng) ? fin[0] : 0.0f;
                    float c1 = (1u < ng) ? fin[1] : 0.0f;
                    float c2 = (2u < ng) ? fin[2] : 0.0f;
                    float c3 = (3u < ng) ? fin[3] : 0.0f;
                    float c4 = (4u < ng) ? fin[4] : 0.0f;
                    float c5 = (5u < ng) ? fin[5] : 0.0f;
                    float c6 = (6u < ng) ? fin[6] : 0.0f;
                    float c7 = (7u < ng) ? fin[7] : 0.0f;
                    y_buf[r] = ((c0 + c1) + (c2 + c3)) + ((c4 + c5) + (c6 + c7));
                    g = 0;
                    r++;
                } else {
                    g++;
                }
            }
        }

        if (mode == MV_FMT_I8_SWIGLU) {
            // y_in (w1 result of the previous call) for these rows. Read before
            // store_y writes the same addresses.
        load_h1:
            for (uint32_t i = 0; i < rows / 4; i++) {
#pragma HLS PIPELINE II=1
#pragma HLS LOOP_TRIPCOUNT min=192 max=192
                h1_buf[i] = y[row0 / 4 + i];
            }
            // C: a[i] = (v / (1.0f + fexp(-v))) * b[i];  v = y_in, b = W3 x
        silu_loop:
            for (uint32_t i = 0; i < rows; i++) {
#pragma HLS PIPELINE II=1
#pragma HLS LOOP_TRIPCOUNT min=768 max=768
#pragma HLS DEPENDENCE variable=y_buf type=inter dependent=false
                float h = lane_f32(h1_buf[i / 4], i % 4);
                float b = y_buf[i];
                float s = h / (1.0f + fexp_hw(-h));
                y_buf[i] = s * b;
            }
        }

    store_y:
        // II = 2: the running max (best_v -> fcmp -> select -> best_v) then has
        // two cycles; at II = 1 HLS estimated 11.96 ns (Fmax 83.6 MHz), too close
        // to the 12.3 ns clock. Cost: ~0.1 ms per classifier call.
        for (uint32_t i = 0; i < rows / 4; i++) {
#pragma HLS PIPELINE II=2
#pragma HLS LOOP_TRIPCOUNT min=72 max=192
            float v0 = y_buf[4 * i + 0], v1 = y_buf[4 * i + 1];
            float v2 = y_buf[4 * i + 2], v3 = y_buf[4 * i + 3];
            word_t o = 0;
            o.range(31, 0)   = float_to_bits(v0);
            o.range(63, 32)  = float_to_bits(v1);
            o.range(95, 64)  = float_to_bits(v2);
            o.range(127, 96) = float_to_bits(v3);
            y[row0 / 4 + i] = o;

            // Argmax, same rule as C: best = y[0]; if (y[j] > best) take j.
            // Ties keep the earlier index (strict >, earlier lane first).
            bool  t01 = v1 > v0;
            float m01 = t01 ? v1 : v0;
            uint32_t i01 = t01 ? 1u : 0u;
            bool  t23 = v3 > v2;
            float m23 = t23 ? v3 : v2;
            uint32_t i23 = t23 ? 3u : 2u;
            bool  th  = m23 > m01;
            float m   = th ? m23 : m01;
            uint32_t li = th ? i23 : i01;
            if ((row0 == 0 && i == 0) || m > best_v) {
                best_v = m;
                best_i = row0 + 4 * i + li;
            }
        }
    }
    return best_i;
}

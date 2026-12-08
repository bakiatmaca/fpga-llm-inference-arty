// matvec_i8_tb.cpp - C simulation testbench for matvec_i8 (I8 and I4).
//
// References = the C runtime's matmul_i8_qx / matmul_i4_qx with partial sums:
//   I8: p[g % 4] += acc * *scale++ * *qxs++;   y = (p0+p1)+(p2+p3)
//   I4: p[g % 8] += acc * *scale++ * *qxs++;   y = ((p0+p1)+(p2+p3))+((p4+p5)+(p6+p7))
// The kernel output must be bit-identical (compared as raw 32-bit patterns).
//
// I8 shapes of stories15M: 288x288, 768x288, 288x768, plus small edges.
// I4: the classifier 32000x288 (42 chunks of 768 rows, last chunk 512 rows),
// a 1540x288 case (last chunk of 4 rows) and a small edge (2 groups per row).
// The kernel's return value (argmax of y, first maximum) is checked in every
// case; the classifier case has deliberate ties (rows 9, 10, 20000).
// SwiGLU (fmt 2): two calls as in the runtime (w1 with fmt 0, then w3 with
// fmt 2 on the same y), checked against C swiglu() with fexp.h; plus a sweep
// of y_in values (wide range, fexp edges) written directly into y.
// Attention (fmt 3): the runtime's attention loop and softmax() as reference,
// stories15M and SmolLM2-135M shapes (GQA), limit cases and large scores
// (exp underflow).
// Float input (fmt | MV_FMT_XF, v6.0): the runtime's quant_i8 as reference
// (rmm = lroundf: ties away from zero), all modes, zero groups (m == 0),
// exact .5 cases, in place (x read from y and y overwritten).
// Returns 0 on success.
//
// Note: the references must be compiled without FMA contraction (default on
// x86-64 without -mfma; the HLS C simulation uses such defaults).

#include <stdio.h>
#include <string.h>
#include <math.h>
#include "matvec_i8.h"
#include "fexp.h"                      // the runtime's fexp (static inline)

#define TB_MAX_D 49152                 // SmolLM2 vocabulary
#define TB_W_BYTES (49152L * 576 / 2)  // largest weight case: I4 49152 x 576 (14 MB)

static uint32_t st = 12345u;
static uint32_t lcg(void) { st = st * 1664525u + 1013904223u; return st; }
static int8_t   rnd_i8(void) { return (int8_t)((int)(lcg() >> 8) % 255 - 127); }
static int8_t   rnd_i4(void) { return (int8_t)((int)(lcg() >> 8) % 16 - 8); }   // -8..7
static float    rnd_scale(int allow_neg)                 // ~1e-4 .. ~1e-1
{
    float m = 1.0f + (float)(lcg() >> 8) / 16777216.0f;          // [1, 2)
    float s = ldexpf(m, -14 + (int)((lcg() >> 8) % 11));
    return (allow_neg && (lcg() & 0x100u)) ? -s : s;
}

// get_i4(t, 0) = low nibble, get_i4(t, 1) = high nibble, signed (LQF1).
static int get_i4(const uint8_t *t, int hi)
{
    int v = hi ? (t[0] >> 4) : (t[0] & 15);
    return (v ^ 8) - 8;
}

static void ref_i8(float *xout, const int8_t *qx, const float *sx,
                   const int8_t *w, const float *scale, int n, int d)
{
    const int n_groups = n / MV_GS;
    const int8_t *p = w;
    for (int i = 0; i < d; i++) {
        const int8_t *xp = qx;
        const float *qxs = sx;
        float part[4] = {0, 0, 0, 0};
        for (int g = 0; g < n_groups; g++) {
            int32_t acc = 0;
            for (int k = 0; k < MV_GS; k++) acc += p[k] * xp[k];
            part[g % 4] += acc * *scale++ * *qxs++;
            p += MV_GS;
            xp += MV_GS;
        }
        xout[i] = (part[0] + part[1]) + (part[2] + part[3]);
    }
}

// matmul_i4_qx with 8 partial sums; w is the packed byte array.
static void ref_i4(float *xout, const int8_t *qx, const float *sx,
                   const uint8_t *w, const float *scale, int n, int d)
{
    const int n_groups = n / MV_GS;
    const int half = MV_GS / 2;
    const uint8_t *t = w;
    for (int i = 0; i < d; i++) {
        const int8_t *xp = qx;
        const float *qxs = sx;
        float part[8] = {0, 0, 0, 0, 0, 0, 0, 0};
        for (int g = 0; g < n_groups; g++) {
            int32_t acc = 0;
            for (int k = 0; k < half; k++) {
                acc += get_i4(t, 0) * xp[0];
                acc += get_i4(t, 1) * xp[1];
                t++;
                xp += 2;
            }
            part[g % 8] += acc * *scale++ * *qxs++;
        }
        xout[i] = ((part[0] + part[1]) + (part[2] + part[3])) +
                  ((part[4] + part[5]) + (part[6] + part[7]));
    }
}

static void pack_bytes(word_t *dst, const uint8_t *src, long count)
{
    for (long i = 0; i < count / 16; i++) {
        word_t v = 0;
        for (int k = 0; k < 16; k++) v.range(8 * k + 7, 8 * k) = src[16 * i + k];
        dst[i] = v;
    }
}

static void pack_f32(word_t *dst, const float *src, long count)  // pads with 0
{
    for (long i = 0; i < (count + 3) / 4; i++) {
        word_t v = 0;
        for (int k = 0; k < 4; k++) {
            uint32_t u = 0;
            if (4 * i + k < count) memcpy(&u, &src[4 * i + k], 4);
            v.range(32 * k + 31, 32 * k) = u;
        }
        dst[i] = v;
    }
}

static uint8_t w8[TB_W_BYTES];
static float   sc[TB_MAX_D * 18];       // 49152 x 576 / 32
static int8_t  qx[MV_MAX_N];
static float   sx[MV_MAX_N / MV_GS], yref[TB_MAX_D];
static word_t  w_m[sizeof(w8) / 16], sc_m[sizeof(sc) / 16];
static word_t  qx_m[MV_MAX_N / 16], sx_m[MV_MAX_N / MV_GS / 4], y_m[TB_MAX_D / 4];

static int run_case(uint32_t fmt, int d, int n)
{
    const int ng = n / MV_GS;
    const long wbytes = (fmt == MV_FMT_I8) ? (long)d * n : (long)d * n / 2;
    if (wbytes > TB_W_BYTES || (long)d * ng > TB_MAX_D * 18L) { printf("TB size error\n"); return 1; }

    if (fmt == MV_FMT_I8) {
        for (long i = 0; i < wbytes; i++) w8[i] = (uint8_t)rnd_i8();
    } else {
        for (long i = 0; i < wbytes; i++)
            w8[i] = (uint8_t)((rnd_i4() & 15) | ((rnd_i4() & 15) << 4));
    }
    for (int i = 0; i < n; i++)            qx[i] = rnd_i8();
    for (long i = 0; i < (long)d * ng; i++) sc[i] = rnd_scale(fmt == MV_FMT_I4);
    for (int i = 0; i < ng; i++)           sx[i] = rnd_scale(0);
    // edge cases: zero activation group; extreme values in the second group
    for (int k = 0; k < MV_GS; k++) qx[k] = 0;
    if (ng > 1) {
        for (int k = 0; k < MV_GS; k++) qx[MV_GS + k] = -127;
        if (fmt == MV_FMT_I8) for (int k = 0; k < MV_GS; k++) w8[MV_GS + k] = (uint8_t)(int8_t)-127;
        else                  for (int k = 0; k < MV_GS / 2; k++) w8[MV_GS / 2 + k] = 0x88;   // -8, -8
    }

    // I4 classifier: rows 9, 10 and 20000 identical and largest -> argmax ties
    // inside one 4-row word (9, 10) and across chunks (20000); expected 9.
    if (fmt == MV_FMT_I4 && d > 20000) {
        const int tie_rows[3] = {9, 10, 20000};
        for (int t = 0; t < 3; t++) {
            int r = tie_rows[t];
            for (int k = 0; k < n; k += 2) {
                int q0 = (qx[k] >= 0) ? 7 : -8, q1 = (qx[k + 1] >= 0) ? 7 : -8;
                w8[(long)r * n / 2 + k / 2] = (uint8_t)((q0 & 15) | ((q1 & 15) << 4));
            }
            for (int g = 0; g < ng; g++) sc[(long)r * ng + g] = 1.0f;
        }
    }

    if (fmt == MV_FMT_I8) ref_i8(yref, qx, sx, (const int8_t *)w8, sc, n, d);
    else                  ref_i4(yref, qx, sx, w8, sc, n, d);

    pack_bytes(w_m, w8, wbytes);
    pack_bytes(qx_m, (const uint8_t *)qx, n);
    pack_f32(sc_m, sc, (long)d * ng);
    pack_f32(sx_m, sx, ng);
    for (int i = 0; i < d / 4; i++) y_m[i] = 0;

    uint32_t am = matvec_i8(w_m, sc_m, qx_m, sx_m, y_m, (uint32_t)d, (uint32_t)n, fmt, 0, 0, 0, 0);

    // reference argmax, C rule
    int am_ref = 0;
    float best = yref[0];
    for (int i = 1; i < d; i++) if (yref[i] > best) { best = yref[i]; am_ref = i; }

    int bad = 0;
    for (int i = 0; i < d; i++) {
        uint32_t got = (uint32_t)y_m[i / 4].range(32 * (i % 4) + 31, 32 * (i % 4));
        uint32_t exp; memcpy(&exp, &yref[i], 4);
        if (got != exp) {
            if (bad < 5) printf("  row %d: got 0x%08x  ref 0x%08x\n", i, (unsigned)got, (unsigned)exp);
            bad++;
        }
    }
    int am_bad = ((int)am != am_ref);
    printf("%s d=%5d n=%3d : %s (%d / %d mismatches), argmax %u ref %d %s\n",
           fmt == MV_FMT_I8 ? "I8" : "I4", d, n, bad ? "FAIL" : "OK", bad, d,
           (unsigned)am, am_ref, am_bad ? "FAIL" : "OK");
    return bad + am_bad;
}

// C runtime swiglu (a = w1 result, b = w3 result)
static void ref_swiglu(float *a, const float *b, int n)
{
    for (int i = 0; i < n; i++) {
        float v = a[i];
        a[i] = (v / (1.0f + fexp(-v))) * b[i];
    }
}

static int8_t  w1b[MV_MAX_D * MV_MAX_N];
static float   sc1[1536 * 48], h1ref[1536], h_in[1536];
static word_t  w1_m[MV_MAX_D * MV_MAX_N / 16], sc1_m[1536 * 48 / 4];

static int check_y(const char *name, int d, int n)
{
    int bad = 0;
    for (int i = 0; i < d; i++) {
        uint32_t got = (uint32_t)y_m[i / 4].range(32 * (i % 4) + 31, 32 * (i % 4));
        uint32_t exp; memcpy(&exp, &yref[i], 4);
        if (got != exp) {
            if (bad < 5) printf("  row %d: got 0x%08x  ref 0x%08x\n", i, (unsigned)got, (unsigned)exp);
            bad++;
        }
    }
    printf("%s d=%5d n=%3d : %s (%d / %d mismatches)\n", name, d, n, bad ? "FAIL" : "OK", bad, d);
    return bad;
}

// Runtime order: h1 = W1 x (fmt 0), then y = silu(h1) * (W3 x) (fmt 2), same y.
static int run_swiglu(int d, int n)
{
    const int ng = n / MV_GS;
    for (long i = 0; i < (long)d * n; i++) { w1b[i] = rnd_i8(); w8[i] = (uint8_t)rnd_i8(); }
    for (int i = 0; i < n; i++)             qx[i] = rnd_i8();
    for (long i = 0; i < (long)d * ng; i++) { sc1[i] = rnd_scale(0); sc[i] = rnd_scale(0); }
    for (int i = 0; i < ng; i++)            sx[i] = rnd_scale(0);

    ref_i8(h1ref, qx, sx, w1b, sc1, n, d);
    ref_i8(yref, qx, sx, (const int8_t *)w8, sc, n, d);       // b = W3 x
    ref_swiglu(h1ref, yref, d);                                 // h1ref = result
    memcpy(yref, h1ref, sizeof(float) * d);

    pack_bytes(w1_m, (const uint8_t *)w1b, (long)d * n);
    pack_bytes(w_m, w8, (long)d * n);
    pack_bytes(qx_m, (const uint8_t *)qx, n);
    pack_f32(sc1_m, sc1, (long)d * ng);
    pack_f32(sc_m, sc, (long)d * ng);
    pack_f32(sx_m, sx, ng);
    for (int i = 0; i < d / 4; i++) y_m[i] = 0;

    matvec_i8(w1_m, sc1_m, qx_m, sx_m, y_m, (uint32_t)d, (uint32_t)n, MV_FMT_I8, 0, 0, 0, 0);
    matvec_i8(w_m,  sc_m,  qx_m, sx_m, y_m, (uint32_t)d, (uint32_t)n, MV_FMT_I8_SWIGLU, 0, 0, 0, 0);
    return check_y("SwiGLU", d, n);
}

// y_in written directly (wide range and fexp edges), d = 768, n = 32.
// Excluded: NaN, inf (never produced by the matvec) and denormals (the AMD
// float cores flush them, the PC does not; the matvec does not produce them).
static float rnd_h(void)
{
    static const float edge[] = {0.0f, -0.0f, 87.0f, -87.0f, 88.0f, -88.0f,
        87.00001f, -87.00001f, 88.00001f, -88.00001f, 86.99999f, -86.99999f,
        87.99999f, -87.99999f, 100.0f, -100.0f, 1e30f, -1e30f, 1e-30f, -1e-30f,
        0.5f, -0.5f, 1.0f, -1.0f};
    uint32_t c = lcg() >> 24;
    if (c < 8) return edge[lcg() % (sizeof(edge) / sizeof(edge[0]))];
    float u = (float)(lcg() >> 8) / 16777216.0f;                 // [0, 1)
    float sgn = (lcg() & 0x100u) ? -1.0f : 1.0f;
    if (c < 128) return sgn * 20.0f * u;                         // typical
    if (c < 192) return sgn * (85.0f + 5.0f * u);                // near the edges
    return sgn * ldexpf(1.0f + u, (int)(lcg() % 201u) - 100);    // 2^-100 .. 2^101
}

static int run_swiglu_sweep(int iters)
{
    const int d = 768, n = 32, ng = 1;
    int bad = 0;
    for (int it = 0; it < iters; it++) {
        for (long i = 0; i < (long)d * n; i++) w8[i] = (uint8_t)rnd_i8();
        for (int i = 0; i < n; i++)  qx[i] = rnd_i8();
        for (int i = 0; i < d; i++)  sc[i] = rnd_scale(1);
        sx[0] = rnd_scale(0);
        for (int i = 0; i < d; i++)  { h_in[i] = rnd_h(); h1ref[i] = h_in[i]; }

        ref_i8(yref, qx, sx, (const int8_t *)w8, sc, n, d);
        ref_swiglu(h1ref, yref, d);
        memcpy(yref, h1ref, sizeof(float) * d);

        pack_bytes(w_m, w8, (long)d * n);
        pack_bytes(qx_m, (const uint8_t *)qx, n);
        pack_f32(sc_m, sc, (long)d * ng);
        pack_f32(sx_m, sx, ng);
        // y_in = h_in, as if left in y by a w1 call
        for (int i = 0; i < d / 4; i++) {
            word_t v = 0;
            for (int k = 0; k < 4; k++) { uint32_t u; memcpy(&u, &h_in[4 * i + k], 4); v.range(32 * k + 31, 32 * k) = u; }
            y_m[i] = v;
        }
        matvec_i8(w_m, sc_m, qx_m, sx_m, y_m, (uint32_t)d, (uint32_t)n, MV_FMT_I8_SWIGLU, 0, 0, 0, 0);
        for (int i = 0; i < d; i++) {
            uint32_t got = (uint32_t)y_m[i / 4].range(32 * (i % 4) + 31, 32 * (i % 4));
            uint32_t exp; memcpy(&exp, &yref[i], 4);
            if (got != exp) {
                if (bad < 5) printf("  h %.9g: got 0x%08x  ref 0x%08x\n", h_in[i], (unsigned)got, (unsigned)exp);
                bad++;
            }
        }
    }
    printf("SwiGLU sweep: %d values : %s (%d mismatches)\n", iters * d, bad ? "FAIL" : "OK", bad);
    return bad;
}

// ---- attention reference: the runtime's code (forward() and softmax()) -----
static void ref_softmax(float *v, int n)
{
    float m = v[0];
    for (int i = 1; i < n; i++) if (v[i] > m) m = v[i];
    float s = 0.0f;
    for (int i = 0; i < n; i++) { v[i] = fexp(v[i] - m); s += v[i]; }
    for (int i = 0; i < n; i++) v[i] /= s;
}

static float att_ref[AT_MAX_ATT];
static void ref_attention(float *xbf, const float *q, const float *kL, const float *vL,
                          int pos, int n_heads, int head_size, int kv_mul, float hs_sqrtf)
{
    const int kv_dim = n_heads / kv_mul * head_size;
    float *att = att_ref;
    for (int h = 0; h < n_heads; h++) {
        for (int t = 0; t <= pos; t++) {
            const float *cq = q + h * head_size;
            const float *ck = kL + t * kv_dim + (h / kv_mul) * head_size;
            float score = 0.0f;
            for (int y = 0; y < head_size; y++) score += cq[y] * ck[y];
            score /= hs_sqrtf;
            att[t] = score;
        }
        ref_softmax(att, pos + 1);
        float *cxb = xbf + h * head_size;
        memset(cxb, 0, head_size * sizeof(float));
        for (int t = 0; t <= pos; t++) {
            const float *cv = vL + t * kv_dim + (h / kv_mul) * head_size;
            for (int y = 0; y < head_size; y++) cxb[y] += att[t] * cv[y];
        }
    }
}

#define TB_KV_MAX 393216               // 2048 * 192 floats
static float  kf[TB_KV_MAX], vf[TB_KV_MAX], qf[AT_MAX_DIM], oref[AT_MAX_DIM];
static word_t k_m[TB_KV_MAX / 4], v_m[TB_KV_MAX / 4], q_m[AT_MAX_DIM / 4];

static float rnd_amp(float a) { return a * (2.0f * (float)(lcg() >> 8) / 16777216.0f - 1.0f); }

static int run_att(const char *name, int nh, int hs, int kvm, int pos, float amp)
{
    const int dim = nh * hs, kv_dim = nh / kvm * hs, n_t = pos + 1;
    const float hs_sqrtf = sqrtf(hs);                 // as in forward()
    for (long i = 0; i < (long)n_t * kv_dim; i++) { kf[i] = rnd_amp(amp); vf[i] = rnd_amp(1.0f); }
    for (int i = 0; i < dim; i++) qf[i] = rnd_amp(amp);
    if (n_t > 3) memcpy(&kf[2 * kv_dim], &kf[1 * kv_dim], sizeof(float) * kv_dim);   // equal scores (ties)

    ref_attention(oref, qf, kf, vf, pos, nh, hs, kvm, hs_sqrtf);

    pack_f32(k_m, kf, (long)n_t * kv_dim);
    pack_f32(v_m, vf, (long)n_t * kv_dim);
    pack_f32(q_m, qf, dim);
    for (int i = 0; i < dim / 4; i++) y_m[i] = 0;
    uint32_t sb; memcpy(&sb, &hs_sqrtf, 4);
    matvec_i8(k_m, v_m, q_m, sx_m, y_m, (uint32_t)n_t, (uint32_t)kv_dim, MV_FMT_ATT,
              (uint32_t)hs, (uint32_t)nh, (uint32_t)kvm, sb);

    int bad = 0;
    for (int i = 0; i < dim; i++) {
        uint32_t got = (uint32_t)y_m[i / 4].range(32 * (i % 4) + 31, 32 * (i % 4));
        uint32_t exp; memcpy(&exp, &oref[i], 4);
        if (got != exp) {
            if (bad < 5) printf("  out %d: got 0x%08x  ref 0x%08x\n", i, (unsigned)got, (unsigned)exp);
            bad++;
        }
    }
    printf("ATT %-9s nh=%2d hs=%2d kv_mul=%d pos=%4d : %s (%d / %d mismatches)\n",
           name, nh, hs, kvm, pos, bad ? "FAIL" : "OK", bad, dim);
    return bad;
}

// ---- float input: the runtime's quant_i8 (fcvt.w.s rmm == lroundf) ---------
static void ref_quant(int8_t *qxout, float *sout, const float *x, int d)
{
    const int n_groups = d / MV_GS;
    const float *p = x;
    for (int g = 0; g < n_groups; g++) {
        float m = 0.0f;
        for (int k = 0; k < MV_GS; k++) if (fabsf(p[k]) > m) m = fabsf(p[k]);
        if (m == 0.0f) {
            for (int j = 0; j < MV_GS; j++) *(qxout++) = 0;
            *(sout++) = 1.0f;
            p += MV_GS;
            continue;
        }
        float inv = 127.0f / m;
        for (int k = 0; k < MV_GS; k++) {
            float v = *p * inv;
            *(qxout++) = (int8_t)lroundf(v);
            p++;
        }
        *(sout++) = m / 127.0f;
    }
}

static float xin[MV_MAX_N];
static word_t xin_m[MV_MAX_N / 4];

// x: mixed magnitudes; group 0 all zero (+0/-0), group 1 holds +-127 so that
// inv = 1 and the exact halves 0.5, 1.5, 2.5, -0.5, -2.5 and 0.49999997 are
// rounded as given.
static void gen_x(int n)
{
    for (int i = 0; i < n; i++) xin[i] = rnd_amp(1.0f) * ldexpf(1.0f, (int)(lcg() % 9u) - 4);
    for (int k = 0; k < MV_GS; k++) xin[k] = (k & 1) ? -0.0f : 0.0f;
    if (n >= 2 * MV_GS) {
        static const float hv[] = {127.0f, -127.0f, 0.5f, 1.5f, 2.5f, -0.5f, -2.5f,
                                   0.49999997f, -0.49999997f, 126.5f, -126.5f, 63.5f};
        for (int k = 0; k < (int)(sizeof(hv) / sizeof(hv[0])); k++) xin[MV_GS + k] = hv[k];
    }
}

// mode: MV_FMT_I8 / MV_FMT_I4 / MV_FMT_I8_SWIGLU; inplace: x in y_m (qx == y)
static int run_xf(uint32_t mode, int d, int n, int inplace)
{
    const int ng = n / MV_GS;
    const long wbytes = (mode == MV_FMT_I4) ? (long)d * n / 2 : (long)d * n;
    gen_x(n);
    ref_quant(qx, sx, xin, n);
    for (long i = 0; i < wbytes; i++)
        w8[i] = (mode == MV_FMT_I4) ? (uint8_t)((rnd_i4() & 15) | ((rnd_i4() & 15) << 4)) : (uint8_t)rnd_i8();
    for (long i = 0; i < (long)d * ng; i++) sc[i] = rnd_scale(mode == MV_FMT_I4);

    if (mode == MV_FMT_I4) ref_i4(yref, qx, sx, w8, sc, n, d);
    else                   ref_i8(yref, qx, sx, (const int8_t *)w8, sc, n, d);
    if (mode == MV_FMT_I8_SWIGLU) {                       // y_in = h1 values
        for (int i = 0; i < d; i++) h_in[i] = rnd_h();
        memcpy(h1ref, h_in, sizeof(float) * d);
        ref_swiglu(h1ref, yref, d);
        memcpy(yref, h1ref, sizeof(float) * d);
    }

    pack_bytes(w_m, w8, wbytes);
    pack_f32(sc_m, sc, (long)d * ng);
    pack_f32(xin_m, xin, n);
    for (int i = 0; i < d / 4; i++) y_m[i] = 0;
    if (mode == MV_FMT_I8_SWIGLU) pack_f32(y_m, h_in, d);
    const word_t *xp = xin_m;
    if (inplace) { pack_f32(y_m, xin, n); xp = y_m; }    // qx == y
    for (int i = 0; i < MV_MAX_N / MV_GS / 4; i++) sx_m[i] = 0;   // must not be used

    uint32_t am = matvec_i8(w_m, sc_m, xp, sx_m, y_m, (uint32_t)d, (uint32_t)n,
                            mode | MV_FMT_XF, 0, 0, 0, 0);
    int bad = 0;
    for (int i = 0; i < d; i++) {
        uint32_t got = (uint32_t)y_m[i / 4].range(32 * (i % 4) + 31, 32 * (i % 4));
        uint32_t exp; memcpy(&exp, &yref[i], 4);
        if (got != exp) {
            if (bad < 5) printf("  row %d: got 0x%08x  ref 0x%08x\n", i, (unsigned)got, (unsigned)exp);
            bad++;
        }
    }
    int am_ref = 0; float best = yref[0];
    for (int i = 1; i < d; i++) if (yref[i] > best) { best = yref[i]; am_ref = i; }
    int am_bad = (mode == MV_FMT_I4) && ((int)am != am_ref);
    printf("XF %s d=%5d n=%3d%s : %s (%d / %d mismatches)%s\n",
           mode == MV_FMT_I4 ? "I4    " : mode == MV_FMT_I8 ? "I8    " : "SwiGLU", d, n,
           inplace ? " in place" : "", bad ? "FAIL" : "OK", bad, d, am_bad ? " ARGMAX FAIL" : "");
    return bad + am_bad;
}

// Values near the rounding boundaries: x = (k + 0.5) * m / 127 (+- 0..2 ulp),
// so x * inv lands within a few ulp of k + 0.5; any 1-ulp difference in inv
// or in the rounding rule changes q. d = 4 rows (any q change moves y).
static int run_xf_halves(int iters)
{
    const int d = 4, n = MV_MAX_N, ng = n / MV_GS;
    int bad = 0;
    for (int it = 0; it < iters; it++) {
        for (int g = 0; g < ng; g++) {
            float m = ldexpf(1.0f + (float)(lcg() >> 8) / 16777216.0f, (int)(lcg() % 40u) - 20);
            float *p = &xin[g * MV_GS];
            p[0] = (lcg() & 1u) ? m : -m;
            for (int k = 1; k < MV_GS; k++) {
                float v = (float)((((double)(lcg() % 127u) + 0.5) * (double)m) / 127.0);
                int du = (int)(lcg() % 5u) - 2;
                uint32_t u; memcpy(&u, &v, 4); u = (uint32_t)((int32_t)u + du); memcpy(&v, &u, 4);
                if (fabsf(v) > m) v = m;
                p[k] = (lcg() & 1u) ? -v : v;
            }
        }
        ref_quant(qx, sx, xin, n);
        for (long i = 0; i < (long)d * n; i++) w8[i] = (uint8_t)rnd_i8();
        for (long i = 0; i < (long)d * ng; i++) sc[i] = rnd_scale(0);
        ref_i8(yref, qx, sx, (const int8_t *)w8, sc, n, d);
        pack_bytes(w_m, w8, (long)d * n);
        pack_f32(sc_m, sc, (long)d * ng);
        pack_f32(xin_m, xin, n);
        matvec_i8(w_m, sc_m, xin_m, sx_m, y_m, (uint32_t)d, (uint32_t)n, MV_FMT_I8 | MV_FMT_XF, 0, 0, 0, 0);
        for (int i = 0; i < d; i++) {
            uint32_t got = (uint32_t)y_m[i / 4].range(32 * (i % 4) + 31, 32 * (i % 4));
            uint32_t exp; memcpy(&exp, &yref[i], 4);
            if (got != exp) bad++;
        }
    }
    printf("XF halves sweep: %d groups near .5 : %s (%d / %d rows differ)\n",
           iters * ng, bad ? "FAIL" : "OK", bad, iters * d);
    return bad;
}

int main(void)
{
    int bad = 0;
    bad += run_case(MV_FMT_I8, 288, 288);
    bad += run_case(MV_FMT_I8, 768, 288);
    bad += run_case(MV_FMT_I8, 288, 768);
    bad += run_case(MV_FMT_I8, 4, 128);      // 4 groups per row
    bad += run_case(MV_FMT_I8, 8, 64);       // 2 groups per row (empty chains)
    bad += run_case(MV_FMT_I4, 32000, 288);  // classifier
    bad += run_case(MV_FMT_I4, 1540, 288);   // last chunk of 4 rows
    bad += run_case(MV_FMT_I4, 8, 64);       // 2 groups per row (empty chains)
    bad += run_swiglu(768, 288);             // FFN of stories15M (w1, w3)
    bad += run_swiglu(768, 768);             // 3 chunks of 288 / 288 / 192 rows
    bad += run_swiglu(8, 64);                // small edge
    bad += run_swiglu_sweep(300);            // 230,400 y_in values
    bad += run_att("stories",  6, 48, 1,    0, 1.0f);
    bad += run_att("stories",  6, 48, 1,    1, 1.0f);
    bad += run_att("stories",  6, 48, 1,  255, 2.0f);
    bad += run_att("big",      6, 48, 1,  100, 8.0f);   // exp underflow (x < -87)
    bad += run_att("smollm2",  9, 64, 3,    0, 1.0f);
    bad += run_att("smollm2",  9, 64, 3,  300, 2.0f);
    bad += run_att("smollm2",  9, 64, 3, 2047, 2.0f);   // n_heads * n_t = 18432
    bad += run_att("1head",    1, 32, 1,   50, 2.0f);   // dim 32, 7 dummy slots
    bad += run_att("small",    4,  8, 2,    9, 2.0f);   // dim 32, GQA
    bad += run_att("16heads", 16, 48, 4, 1151, 2.0f);   // dim 768, 16 * 1152 = 18432
    bad += run_xf(MV_FMT_I8,        288, 288, 0);    // wq/wk/wv
    bad += run_xf(MV_FMT_I8,        288, 288, 1);    // wo: x = attention output in y
    bad += run_xf(MV_FMT_I8,        288, 768, 1);    // w2: x = SwiGLU output in y
    bad += run_xf(MV_FMT_I8,        768, 288, 0);    // w1
    bad += run_xf(MV_FMT_I8_SWIGLU, 768, 288, 0);    // w3 + SwiGLU
    bad += run_xf(MV_FMT_I4,      32000, 288, 0);    // classifier
    bad += run_xf(MV_FMT_I8,          8,  64, 0);    // 2 groups (zero group + halves)
    bad += run_xf(MV_FMT_I8,        576, 576, 0);    // SmolLM2 dim (18 groups)
    bad += run_xf_halves(300);                       // 300 x 48 groups near .5
    // v6.1: SmolLM2-135M shapes (MV_MAX_N 1536)
    bad += run_case(MV_FMT_I8, 576, 1536);           // w2
    bad += run_case(MV_FMT_I8, 1536, 576);           // w1 (4 chunks of 384 rows)
    bad += run_swiglu(1536, 576);                    // w1 + w3/SwiGLU, h1 per chunk
    bad += run_xf(MV_FMT_I8,        576, 1536, 1);   // w2, x = SwiGLU output in y
    bad += run_xf(MV_FMT_I8_SWIGLU, 1536, 576, 0);   // w3 + SwiGLU, float input
    bad += run_xf(MV_FMT_I8,        1536, 1536, 0);  // largest n with many rows
    bad += run_case(MV_FMT_I4, 49152, 576);          // classifier (argmax ties 9/10/20000)
    bad += run_xf(MV_FMT_I4,      49152, 576, 0);    // classifier, float input
    printf(bad ? "TEST FAILED\n" : "TEST PASSED\n");
    return bad ? 1 : 0;
}

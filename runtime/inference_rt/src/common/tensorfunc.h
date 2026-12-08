
#ifndef SLM_TENSOR_FUNCTOPNS_H
#define SLM_TENSOR_FUNCTOPNS_H

#include "constants.h"
#include "fexp.h"

static inline void rmsnorm(float *out, const float *in, const float *wt, int n)
{
    float ss = 0.0f;
    for (int j = 0; j < n; j++) ss += in[j] * in[j];
    ss /= n;
    ss += 1e-5f;
    ss = 1.0f / sqrtf(ss);
    for (int j = 0; j < n; j++) out[j] = wt[j] * (ss * in[j]);
}

static inline void rope_prep_v2(int pos, int head, float theta)
{
    for (int j = 0; j < head / 2; j++) {
        float freq = 1.0f / powf(theta, (2 * j) / (float)head);
        float val = pos * freq;
        rcos[j] = cosf(val);
        rsin[j] = sinf(val);
    }
}

static inline void rope_prep(int pos, int head)
{
    for (int j = 0; j < head / 2; j++) {
        float freq = 1.0f / powf(10000.0f, (2 * j) / (float)head);
        float val = pos * freq;
        rcos[j] = cosf(val);
        rsin[j] = sinf(val);
    }
}


/* rope_layout 1 (SmolLM2): pairs (j, j + head/2) inside each head; n = dim for q, kv_dim for k */
static inline void rope_apply_half(float *v, int n, int head)
{
    const int h2 = head / 2;
    for (int b = 0; b < n; b += head)
        for (int j = 0; j < h2; j++) {
            float c = rcos[j], s = rsin[j];
            float u = v[b + j], w = v[b + j + h2];
            v[b + j]      = u * c - w * s;
            v[b + j + h2] = u * s + w * c;
        }
}

/* rope_layout 0 (stories15M): pairs (i, i + 1) */
static inline void rope_apply_pair(float *v, int n, int head)
{
    for (int i = 0; i < n; i += 2) {
        int j = (i % head) / 2;
        float c = rcos[j], s = rsin[j];
        float a = v[i], b = v[i + 1];
        v[i] = a * c - b * s;  v[i + 1] = a * s + b * c;
    }
}

static inline void rope_trig(float *qv, float *kv, int pos, int dim, int head)
{
    for (int i = 0; i < dim; i += 2) {
        int hd = i % head;
        float freq = 1.0f / powf(10000.0f, hd / (float)head);
        float val = pos * freq;
        float c = cosf(val), s = sinf(val);
        float q0 = qv[i], q1 = qv[i + 1];
        qv[i] = q0 * c - q1 * s;  qv[i + 1] = q0 * s + q1 * c;
        float k0 = kv[i], k1 = kv[i + 1];
        kv[i] = k0 * c - k1 * s;  kv[i + 1] = k0 * s + k1 * c;
    }
}

static inline void rope_apply(float *qv, float *kv, int dim, int head)
{
    for (int i = 0; i < dim; i += 2) {
        int j = (i % head) / 2;
        float c = rcos[j], s = rsin[j];
        float q0 = qv[i], q1 = qv[i + 1];
        qv[i] = q0 * c - q1 * s;  qv[i + 1] = q0 * s + q1 * c;
        float k0 = kv[i], k1 = kv[i + 1];
        kv[i] = k0 * c - k1 * s;  kv[i + 1] = k0 * s + k1 * c;
    }
}

static inline void residual(float *acc, const float *add, int n)
{
    for (int i = 0; i < n; i++) acc[i] += add[i];
}


#ifndef HARDWARE_ACCELERATION

static inline int argmax(const float *v, int n)
{
    int mi = 0;
    float mv = v[0];
    for (int i = 1; i < n; i++) if (v[i] > mv) { mv = v[i]; mi = i; }
    return mi;
}

static inline void softmax(float *v, int n)
{
    float m = v[0];
    for (int i = 1; i < n; i++) if (v[i] > m) m = v[i];
    float s = 0.0f;
    for (int i = 0; i < n; i++) { v[i] = fexp(v[i] - m); s += v[i]; }
    for (int i = 0; i < n; i++) v[i] /= s;
}

static inline void swiglu(float *a, const float *b, int n)
{
    for (int i = 0; i < n; i++) {
        float v = a[i];
        a[i] = (v / (1.0f + fexp(-v))) * b[i];
    }
}

static inline float expf_loop(const float *in, int n)
{
    float s = 0.0f;
    for (int i = 0; i < n; i++) s += fexp(in[i]);
    return s;
}

static inline void matmul(float* xout, float* x, float* w, int n, int d) {
    // W (d,n) @ x (n,) -> xout (d,)
    int i;
    for (i = 0; i < d; i++) {
        float val = 0.0f;
        for (int j = 0; j < n; j++) {
            val += w[i * n + j] * x[j];
        }
        xout[i] = val;
    }
}
#endif // HARDWARE_ACCELERATION

#endif // SLM_TENSOR_FUNCTOPNS_H

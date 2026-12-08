/*
 * mv_hw.h - softcore driver for the matvec_i8 HLS IP (example integration).
 *
 * Simplest use: replace each matmul_i8_qx(...) call with
 * mv_hw_matmul_i8_qx(...) - same arguments, same order.
 *
 * Optional, fewer copies (same input shared by several matrices):
 *
 *   mv_hw_set_x(qx, sx, dim);                       // copy + flush once
 *   mv_hw_matmul_i8(q,  wq_l, l, wq_scale, dim, dim);
 *   mv_hw_matmul_i8(k,  wk_l, l, wk_scale, dim, kv_dim);
 *   mv_hw_matmul_i8(v,  wv_l, l, wv_scale, dim, kv_dim);
 *
 * Arguments follow matmul_i8_qx: w already points at the layer's weights
 * (caller adds the layer offset), scale is the tensor's scale base and the
 * layer offset is added here (d * (n/32) * layer floats).
 */
#ifndef MV_HW_H
#define MV_HW_H

#include <stdint.h>
#include <stddef.h>

/* work_base: 16-byte aligned DDR3 address (0x8000_0000 .. 0x8EFF_F000) of a
   MV_HW_WORK_BYTES area used only by this driver, e.g. 0x8EFFB800 (18 KB below 0x8F00_0000).
   Returns 0 on success, -1 (and prints why) if the address is not valid. */
#define MV_HW_WORK_BYTES 18432u     /* v6.1: 18 KB (v6.0: 12 KB, v5.0: 8 KB, before: 4 KB) */

int mv_hw_init(uintptr_t work_base);

/* Copy the quantized input (n int8 + n/32 float scales) to DDR3 and flush. */
void mv_hw_set_x(const int8_t *qx, const float *sx, int n);

/* xout[d] = W(d, n) @ x, using the input set by mv_hw_set_x.
   Returns 0 on success, -1 on timeout. */
int mv_hw_matmul_i8(float *xout, const int8_t *w, size_t layer,
                    const float *scale, int n, int d);

/* Drop-in replacement for matmul_i8_qx: same arguments in the same order
   (xout, qx, sx, w, layer, scale, n, d). Copies qx/sx on every call. */
void mv_hw_matmul_i8_qx(float *xout, const int8_t *qx, const float *sx,
                        const int8_t *w, size_t layer, const float *scale,
                        int n, int d);

/* FFN of one layer: hb[d] = silu(W1 x) * (W3 x), bit-identical to
     matmul(hb, w1); matmul(hb2, w3); swiglu(hb, hb2, d);
   with fexp.h compiled without FMA. Two IP runs; hb2 is not needed. w1, w3
   point at the layer's weights (caller adds the layer offset, as for
   mv_hw_matmul_i8); the layer offset of the scales is added here.
   Uses the input set by mv_hw_set_x. Returns 0, or -1 on timeout.
   mv_hw_last_cycles() then gives the time of both runs. */
int mv_hw_swiglu(float *hb, const int8_t *w1, const int8_t *w3, size_t layer,
                 const float *w1_scale, const float *w3_scale, int n, int d);

/* Attention of one layer: all heads, positions 0..pos (v5.0, fmt 3).
   Same result as the runtime's head loop (scores, softmax(), weighted sum)
   with fexp.h, compiled without FMA. Writes xout[n_heads * head_size].
   Call after k/v of position pos are written to the cache and rope applied
   (this function flushes that row). k_layer / v_layer: the layer's K / V
   cache, e.g. (float *)k_cache[l]; rows of kv_dim floats; 16-byte aligned.
   hs_sqrtf: pass the runtime's own sqrtf(head_size) variable.
   Returns 0, or -1 (prints why) on a bad argument or timeout. */
/* (v6.0) xout may be NULL: the result then stays in the IP's DDR3 output
   buffer and the next mv_hw_matmul_f(..., MV_SRC_Y) uses it (wo input). */
int mv_hw_attention(float *xout, const float *q, const float *k_layer,
                    const float *v_layer, int pos, int n_heads, int head_size,
                    int kv_mul, float hs_sqrtf);

/* ---- v6.0: float input, quantized in the IP (bit-identical to quant_i8) ----
   Use these instead of quant_i8 + mv_hw_set_x + mv_hw_matmul_i8:
     rmsnorm(xbf, x, w, dim);
     mv_hw_set_xf(xbf, dim);                         // float x -> DDR3
     mv_hw_matmul_f(q, wq_l, l, wq_scale, dim, dim, MV_SRC_XF);
   A result left in the IP's output buffer (attention or SwiGLU with a NULL
   output pointer) is used directly as the next input with MV_SRC_Y:
     mv_hw_attention(NULL, q, ...);
     mv_hw_matmul_f(xb2, wo_l, l, wo_scale, dim, dim, MV_SRC_Y);
   xout / hb may be NULL: the result then stays in DDR3 (not copied). */
#define MV_SRC_XF 0                 /* input set by mv_hw_set_xf */
#define MV_SRC_Y  1                 /* input = the previous IP result (in place) */

void mv_hw_set_xf(const float *x, int n);
int  mv_hw_matmul_f(float *xout, const int8_t *w, size_t layer, const float *scale,
                    int n, int d, int src);
int  mv_hw_swiglu_f(float *hb, const int8_t *w1, const int8_t *w3, size_t layer,
                    const float *w1_scale, const float *w3_scale, int n, int d);
/* Classifier with float input (set by mv_hw_set_xf); xout as mv_hw_matmul_i4. */
int  mv_hw_matmul_i4_f(float *xout, const int8_t *w, const float *scale, int n, int d);
/* v6.2 (driver only, bitstream v6.1): classifier with I8 weights (tied I8
   embedding, e.g. SmolLM2 49152 x 576), float input set by mv_hw_set_xf.
   w = embedding base (no layer), scale = its scales (row -> group, n/32 per
   row). xout: 16-byte aligned DDR3 buffer (logits), d % 4 == 0; 32 <= n <=
   1536, n % 32 == 0. Argmax: mv_hw_last_argmax(). Returns 0 or -1. */
int  mv_hw_matmul_i8cls_f(float *xout, const int8_t *w, const float *scale, int n, int d);

/* Checks the model sizes (LQF header) against the IP limits: group size 32, matvec input
   length 32..1536 and % 32, outputs % 4 and dim, hidden <= 1536, attention dim 32..768, n_heads <= 16,
   head_size % 4 == 0, n_heads % n_kv_heads == 0, n_heads * seq_len <= 18432.
   Prints every violation; returns their number (0 = fits). */
int mv_hw_check_config(int dim, int hidden_dim, int n_heads, int n_kv_heads,
                       int seq_len, int vocab_size, int group_size);

/* Classifier (I4 weights, no layer). The IP writes xout directly: xout must
   be a 16-byte aligned DDR3 buffer (e.g. the logits buffer) and d * 4 a
   multiple of 16. Uses the input set by mv_hw_set_x.
   Returns 0 on success, -1 on a bad buffer or timeout. */
int mv_hw_matmul_i4(float *xout, const int8_t *w, const float *scale, int n, int d);

/* Drop-in replacement for matmul_i4_qx: same arguments in the same order
   (xout, qx, sx, w, scale, n, d); xout must be a DDR3 buffer as above. */
void mv_hw_matmul_i4_qx(float *xout, const int8_t *qx, const float *sx,
                        const int8_t *w, const float *scale, int n, int d);

/* Argmax of the logits from the last classifier call (mv_hw_matmul_i4,
   mv_hw_matmul_i4_f or mv_hw_matmul_i8cls_f): index of the
   first maximum (same rule as C: best = y[0]; if (y[j] > best) ...). */
uint32_t mv_hw_last_argmax(void);

/* Profiling: total CPU cycles spent in the driver (set_x, matmul_i8,
   matmul_i4: copies, cache ops, registers, polling, IP time) since the last
   mv_hw_reset_total(). */
uint64_t mv_hw_total_cycles(void);
void     mv_hw_reset_total(void);

/* CPU cycles of the last mv_hw_matmul_i8 / mv_hw_matmul_i4 call (start .. done). */
uint32_t mv_hw_last_cycles(void);

/* 2a check: compare two float arrays bit by bit, print the result.
   Returns the number of differing elements. */
int mv_compare_bits(const float *sw, const float *hw, int d);

#endif

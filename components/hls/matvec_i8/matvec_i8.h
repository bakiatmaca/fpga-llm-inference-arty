// matvec_i8.h - shared by the HLS kernel and its C simulation testbench.
#ifndef MATVEC_I8_H
#define MATVEC_I8_H

#include <ap_int.h>
#include <stdint.h>

typedef ap_uint<128> word_t;          // one AXI beat: 16 x int8, 32 x int4 or 4 x float32

#define MV_GS          32             // group size (elements per scale)
#define MV_MAX_N       1536           // max input length  (cols); v6.1: was 768 (SmolLM2 w2: 1536)
#define MV_MAX_D       768            // max rows per chunk (y buffer)
#define MV_MAX_SCALES  6912           // max scales per chunk (27 KB buffer)

#define MV_FMT_I8      0u             // layer matrices: int8 weights, 4 partial sums
#define MV_FMT_I4      1u             // classifier: int4 weights, 8 partial sums
#define MV_FMT_I8_SWIGLU 2u           // FFN: int8 weights, then y = silu(y_in) * y
#define MV_FMT_ATT     3u             // attention of one layer (float32 q, K, V)
#define MV_FMT_MASK    0x0Fu          // low bits: one of the modes above
#define MV_FMT_XF      0x10u          // flag (modes 0..2): qx points to float32 x,
                                      // quantized in the IP (C quant_i8, V3)
#define MV_QMAX        127.0f         // C: ACT_QUANT_MAX_VALUE

// Attention limits (fmt 3). Sizes come from registers at run time; only these
// maxima are fixed at synthesis (array sizes).
#define AT_MAX_DIM     768            // n_heads * head_size  (q / output buffer)
#define AT_MAX_HEADS   16
#define AT_MAX_ATT     18432          // n_heads * (pos + 1)  (score buffer, 72 KB)

// Per row r, with term(g) = ((float)acc(r,g) * w_scale[r*ng + g]) * x_scale[g]
// and acc(r,g) = sum of 32 weight * int8 products (int32), K = 4 (I8) or 8 (I4):
//   p[0..K-1] = 0;  for g = 0 .. ng-1:  p[g % K] += term(g);
//   I8: y[r] = (p[0] + p[1]) + (p[2] + p[3]);
//   I4: y[r] = ((p[0] + p[1]) + (p[2] + p[3])) + ((p[4] + p[5]) + (p[6] + p[7]));
// I4: byte b of a row holds element 2b in the low nibble and 2b+1 in the high
// nibble, 4-bit two's complement (LQF1).
//
// All pointers are 128-bit word pointers and must be 16-byte aligned.
//   w       : d * n weights, row-major ([out][in]), as stored in LQF
//   w_scale : d * (n/32) float32, row -> group, as stored in LQF
//   qx      : n int8
//   sx      : n/32 float32 (buffer padded to a multiple of 16 bytes)
//   y       : d float32 (output)
// Rows are processed in chunks of min(768, 6912 / (n/32)) rows (rounded down
// to a multiple of 4); each chunk loads its scales, streams its weights and
// writes its part of y.
// fmt = MV_FMT_I8_SWIGLU (FFN, w = w3): the IP first reads y_in = the y that
// the previous call (fmt = MV_FMT_I8, w = w1) left at the same address, then
// writes, per row r with h = y_in[r] and b = (W x)[r] computed as for I8:
//   y[r] = (h / (1.0f + fexp(-h))) * b        (C: swiglu(), fexp.h, no FMA)
// The return value is then not used.
// fmt | MV_FMT_XF (v6.0): qx points to n float32 (x), sx is not used. The IP
// loads x and quantizes it per group of MV_GS exactly as the C quant_i8:
//   m = max |x| (group);  m == 0: q = 0, s = 1.0f;  otherwise
//   inv = 127.0f / m,  q = round_half_away(x * inv),  s = m / 127.0f
// then runs the selected mode on (q, s). x is read completely before y is
// written, so x may be the y of the previous call (qx == y).
// MV_GS is a synthesis-time constant (group size of weights and activations;
// the matvec loops assume 32).
// Limits (not checked in hardware): n % 32 == 0, 32 <= n <= MV_MAX_N (1536), d % 4 == 0.
// Returns argmax of y: index of the first maximum (C rule: best = y[0];
// if (y[j] > best) best = y[j]).
//
// fmt = MV_FMT_ATT (attention of one layer, v5.0). Registers:
//   w = K of the layer (float32, row t at t * kv_dim), w_scale = V (same),
//   qx = q (dim float32), y = output (dim float32), sx unused,
//   d = n_t = pos + 1, n = kv_dim, att_hs = head_size, att_nh = n_heads,
//   att_kvm = kv_mul (n_heads / n_kv_heads), att_scale = bits of hs_sqrtf.
// Same operations in the same order as the C runtime (dim = n_heads*head_size,
// k/v slice of head h at (h / kv_mul) * head_size):
//   score[h][t] = 0;  for y: score += q[h*hs+y] * k[t][kh*hs+y];  score /= hs_sqrtf
//   softmax per head over t = 0..pos: m = s[0], max with '>' in t order;
//     e = fexp(s - m) and sum += e in t order; s = e / sum
//   out[h*hs+y] = 0;  for t: out += att[h][t] * v[t][kh*hs+y]
// Limits (checked by the driver, mv_hw_check_config): head_size % 4 == 0,
// 32 <= dim <= AT_MAX_DIM, dim == n_heads * head_size, 1 <= n_heads <=
// AT_MAX_HEADS, n_heads % kv_mul == 0, n_heads * (pos + 1) <= AT_MAX_ATT.
// The return value is 0.
uint32_t matvec_i8(const word_t *w, const word_t *w_scale,
                   const word_t *qx, const word_t *sx,
                   word_t *y, uint32_t d, uint32_t n, uint32_t fmt,
                   uint32_t att_hs, uint32_t att_nh, uint32_t att_kvm,
                   uint32_t att_scale);

#endif

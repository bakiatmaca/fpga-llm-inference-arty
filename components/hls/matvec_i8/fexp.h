/*
 * fexp.h - project exp (float32), header-only (static inline) version.
 *
 * Include this header where fexp is used; do NOT compile fexp.c as well.
 * Same operations, same order as fexp.c / fexp.py:
 *   k = floor(x * log2(e) + 0.5)
 *   r = (x - k*C1) - k*C2
 *   p = ((((P0*r + P1)*r + P2)*r + P3)*r + P4)*r + P5
 *   e = ((p*r)*r + r) + 1,  result = e * 2^k
 * Edges: x < -87 -> 0, x > 88 -> +inf, NaN -> NaN.
 * Without -ffp-contract=off the compiler may fuse multiply-add (fmadd);
 * results then differ from fexp.py in ~0.09 % of inputs by 1 ulp
 * (accuracy unchanged: max 1 ulp).
 */
#ifndef FEXP_H
#define FEXP_H

#include <stdint.h>
#include <string.h>

static inline float fexp_bits_f(uint32_t u) { float f; memcpy(&f, &u, 4); return f; }

static inline float fexp(float x)
{
    if (x != x)       return x;                          /* NaN */
    if (x < -87.0f)   return 0.0f;
    if (x >  88.0f)   return fexp_bits_f(0x7F800000u);   /* +inf */

    float   t = x * 1.44269504088896341f + 0.5f;
    int32_t k = (int32_t)t;                              /* truncation toward 0 */
    if ((float)k > t) k -= 1;                            /* floor */
    float   fk = (float)k;

    float r = x - fk * 0.693359375f;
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

    return e * fexp_bits_f((uint32_t)(k + 127) << 23);   /* k in [-125, 127] */
}

#endif

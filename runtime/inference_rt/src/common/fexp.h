/* fexp.h - project exp: float32 only, same definition in C and (later) HLS. */
#ifndef SML_FEXP_H
#define SML_FEXP_H

#include <stdint.h>


/* exp(x) for float32.
   - x < -87.0f  -> 0.0f   (no denormal results; AMD float IP flushes them)
   - x >  88.0f  -> +inf
   - NaN         -> NaN
   - otherwise: Cephes expf method, max error about 1-2 ulp (see test).
   Bit-identical results require compiling fexp.c WITHOUT fused multiply-add
   (GCC: -ffp-contract=off), the same rule the hardware follows. */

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


#endif // SML_FEXP_H

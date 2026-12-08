#ifndef SLM_QUANT_H
#define SLM_QUANT_H

#include <math.h>
#include <xil_cache.h>
#include "constants.h"
#include "lut_q.h"

static inline int32_t i4_lo(u8 b) { 
    return (int32_t)((b & 0x0Fu) ^ 0x08u) - 8;
}

static inline int32_t i4_hi(u8 b) { 
    return (int32_t)((b >> 4)    ^ 0x08u) - 8;
}

static inline int8_t get_i4(const s8 *d, size_t i) {
    const u8 b = d[i >> 1];
    return (int8_t)((i & 1u) ? i4_hi(b) : i4_lo(b));
}

static inline size_t absargmaxidx(const float *v, int n) {
    size_t mi = 0;
    float mv = v[0] < 0.0f ? v[0] * -1 : v[0];
    for (int i = 1; i < n; i++) {
        float a_v = v[i] >= 0.0f ? v[i] :  v[i] * -1;
        if (a_v > mv) { 
            mv = a_v; mi = i; 
        }
    }
    return mi;
}

static inline void dequant_i8(float32* out, const s8* w, size_t row, const float32 *scale, /*u16 group_size,*/ u32 dim) {
    scale += (dim / GROUP_SIZE) * row;
    const u32 n_groups = dim / GROUP_SIZE;
#pragma GCC unroll 8 // compiler optimization
    for (u32 i = 0; i < n_groups; i++) {
        const float32 s = *scale++;
#pragma GCC unroll 8 // compiler optimization
        for (u32 j = 0; j < GROUP_SIZE; j++) {
            *out++ = (float32)(*w++) * s;
        }
    }
}

static inline void dequant_i4(float32* out, const s8* w, size_t row, const float32 *scale, /*u16 group_size,*/ u32 dim) {
    scale += (dim / GROUP_SIZE) * row;
    const u8 *t = (const u8 *)w;
    //const s8* t = w;
    const u32 n_groups = dim / GROUP_SIZE;
    const u32 half = GROUP_SIZE / 2u;
#pragma GCC unroll 8 // compiler optimization
    for (u32 i = 0; i < n_groups; i++) {
        const float32 s = *scale++;
#pragma GCC unroll 8 // compiler optimization
        for (u32 j = 0; j < half; j++) {
            // lookup table
            out[0] = LUT_I4[*t][0] * s;
            out[1] = LUT_I4[*t][1] * s;
            //out[0] = get_i4(t, 0) * s;
            //out[1] = get_i4(t, 1) * s;
            out += 2;
            t++;
        }
    }
}


static inline void quant_i8(s8* qxout, float32 *sout, const float32* x, /*u16 group_size,*/ int d) {
    const int n_groups = d / GROUP_SIZE;
    const float32* p = x;
    
#pragma GCC unroll 8 // compiler optimization    
    for (int g = 0; g < n_groups; g++) {
        float32 m = fabsf(p[absargmaxidx(p, GROUP_SIZE)]);
        if (m == 0.0f) {
#pragma GCC unroll 8 // compiler optimization            
            for (int j = 0; j < GROUP_SIZE; j++) {
                *(qxout++) = 0;
            }
            *(sout++) = 1.0f;
            p += GROUP_SIZE;
            continue;
        }

        float32 inv = ACT_QUANT_MAX_VALUE / m;
#pragma GCC unroll 8 // compiler optimization        
        for (u8 k = 0; k < GROUP_SIZE; k++) {       
            float32 v = *p * inv;
            /* WRONG WAY !!!
            *(qxout++) = (signbit(v) ? -1 : 1) * floorf(fabsf(v) + 0.5f);
            ex : 0,49999997 + 0,5 → 1,0
            */
            
            // performance optimization
            int32_t r;
            __asm__ ("fcvt.w.s %0, %1, rmm" : "=r"(r) : "f"(v)); 
            *(qxout++) = r;
            p++;
        }
        *(sout++) = m / ACT_QUANT_MAX_VALUE;
    }
}


#ifndef HARDWARE_ACCELERATION

static inline void matmul_i8_qx(float32* xout, const s8* qx, const float32 *sx, const s8* w, size_t layer, const float32 *scale, /*u16 group_size,*/ int n, int d) {
    // W (d,n) @ x (n,) -> xout (d,)
    const int n_groups = n / GROUP_SIZE;
    scale += d * n_groups * layer;
    const s8* p = w;
    
    for (int i = 0; i < d; i++) {
        const s8* xp = qx;
        const float32* qxs = sx;
        float32 val = 0;
        
#pragma GCC unroll 8 // compiler optimization
        for (int g = 0; g < n_groups; g++) {
            s32 acc = 0;
            
#pragma GCC unroll 8 // compiler optimization
            for (int k = 0; k < GROUP_SIZE; k++) {
                acc += p[k] * xp[k];
            }
            val += acc * *scale++ * *qxs++;
            p += GROUP_SIZE;
            xp += GROUP_SIZE;
        }
        xout[i] = val;
    }
}

static inline void matmul_i8(float32* xout, const float32* x, const s8* w, size_t layer, const float32 *scale, /*u16 group_size,*/ int n, int d) {
    // W (d,n) @ x (n,) -> xout (d,)
    const int n_groups = n / GROUP_SIZE;
    scale += d * n_groups * layer;
    const s8* p = w;
    
    for (int i = 0; i < d; i++) {
        const float32* xp = x;
        float32 val = 0.0f;
        
#pragma GCC unroll 8 // compiler optimization
        for (int g = 0; g < n_groups; g++) {
            float32 acc = 0.0f;
            
#pragma GCC unroll 8 // compiler optimization
            for (u8 k = 0; k < GROUP_SIZE; k++) {
                acc += (float32)p[k] * xp[k];
            }
            val += acc * *scale++;
            p += GROUP_SIZE;
            xp += GROUP_SIZE;
        }
        xout[i] = val;
    }
}

static inline void matmul_i4_qx(float32* xout, const s8* qx, const float32 *sx, const s8* w, const float32 *scale, /*u16 group_size,*/ int n, int d) {
    _Static_assert(GROUP_SIZE % 2 == 0, "I4 group size must be even");
    
    // W (d,n) @ x (n,) -> xout (d,)
    const int n_groups = n / GROUP_SIZE;
    const int half = GROUP_SIZE / 2;
    const u8 *t = (const u8 *)w;
    //const s8* t = w;
    
    for (int i = 0; i < d; i++) {
        const s8* xp = qx;
        const float32* qxs = sx;
        float32 val = 0.0f;
        
#pragma GCC unroll 8 // compiler optimization
        for (int g = 0; g < n_groups; g++) {
            s32 acc = 0;
            
#pragma GCC unroll 8 // compiler optimization
            for (int k = 0; k < half; k++) {
                acc += get_i4(t, 0) * xp[0];
                acc += get_i4(t, 1) * xp[1];
                t++;
                xp += 2;
            }
            val += acc * *scale++ * *qxs++;
        }
        xout[i] = val;
    }
}

static inline void matmul_i4(float32* xout, const float32* x, const s8* w, const float32 *scale, /*u16 group_size,*/ int n, int d) {
    _Static_assert(GROUP_SIZE % 2 == 0, "I4 group size must be even");
    
    // W (d,n) @ x (n,) -> xout (d,)
    const int n_groups = n / GROUP_SIZE;
    const int half = GROUP_SIZE / 2;
    const u8 *t = (const u8 *)w;
    //const s8* t = w;
    
    for (int i = 0; i < d; i++) {
        const float32* xp = x;
        float32 val = 0.0f;
        
#pragma GCC unroll 8 // compiler optimization
        for (int g = 0; g < n_groups; g++) {
            float32 acc = 0.0f;
            
#pragma GCC unroll 8 // compiler optimization
            for (int k = 0; k < half; k++) {
                // compiler optimization and lookup table                
                acc += LUT_I4[*t][0] * xp[0];
                acc += LUT_I4[*t][1] * xp[1];
                //acc += get_i4(t, 0) * xp[0];
                //acc += get_i4(t, 1) * xp[1];
                t++;
                xp += 2;
            }
            val += acc * *scale++;
        }
        xout[i] = val;
    }
}

#endif HARDWARE_ACCELERATION

#endif // SLM_QUANT_H

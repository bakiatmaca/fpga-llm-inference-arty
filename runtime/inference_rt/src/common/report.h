
#ifndef SLM_REPORT_H
#define SLM_REPORT_H

#include <stddef.h>
#include <xil_printf.h>
#include <xil_types.h>
#include <math.h>
#include "constants.h"
#include "model.h"

#define CYC_NS 11u   /* 1 tick = 11 ns (90,909 MHz = 1000/11 MHz v) */
static inline uint64_t cyc_now(void) {
    uint32_t hi, lo, hi2;
    do {
        __asm__ volatile ("csrr %0, mcycleh" : "=r"(hi)  :: "memory");
        __asm__ volatile ("csrr %0, mcycle"  : "=r"(lo)  :: "memory");
        __asm__ volatile ("csrr %0, mcycleh" : "=r"(hi2) :: "memory");
    } while (hi != hi2);
    return ((uint64_t)hi << 32) | lo;
}

/* Decimal print of a 64-bit value (xil_printf has no %llu).
   Up to 18446744073709551615. */
static void print_put_u64(uint64_t v) {
    if (v >= 1000000000000000000ull) {           /* >= 1e18 */
        xil_printf("%u%09u%09u",
                   (uint32_t)(v / 1000000000000000000ull),
                   (uint32_t)((v / 1000000000u) % 1000000000u),
                   (uint32_t)(v % 1000000000u));
    } else if (v >= 1000000000u) {               /* >= 1e9 */
        xil_printf("%u%09u", (uint32_t)(v / 1000000000u),
                   (uint32_t)(v % 1000000000u));
    } else {
        xil_printf("%u", (uint32_t)v);
    }
}

static void report_delta(const char *name, uint64_t cyc) {
    uint64_t ns      = cyc * CYC_NS;
    uint32_t s       = (uint32_t)(ns / 1000000000u);
    uint32_t s_frac  = (uint32_t)((ns % 1000000000u) / 1000u);
    uint32_t us_frac = (uint32_t)(ns % 1000u);

    xil_printf("%-18s ", name);
    print_put_u64(cyc);
    xil_printf("%-8s ", " cyc");
    print_put_u64(ns / 1000u);
    xil_printf(".%03u us  %6u.%06u s\n\r", us_frac, s, s_frac);
}


// print functions
void put_float(float x) {
    uint32_t u;
    memcpy(&u, &x, 4);
    if ((u & 0x7F800000u) == 0x7F800000u) {
        xil_printf((u & 0x007FFFFFu) ? "nan" : ((u >> 31) ? "-inf" : "inf"));
        return;
    }
    if (u >> 31) { xil_printf("-"); x = -x; }
    if (x >= 2147483648.0f) { xil_printf("big(0x%08x)", u); return; }
    int32_t a = (int32_t)x;
    float frac = x - (float)a;
    int32_t b = (int32_t)(frac * 1000000.0f + 0.5f);
    if (b >= 1000000) { a++; b = 0; }
    xil_printf("%d.%06d", a, b);
}

void print_float(float x) {
    put_float(x);
    xil_printf("~");
}

void print_float_log(const char *name, float x) {
    xil_printf("%s:", name);
    put_float(x);
    xil_printf("~ ");
}

void print_as_char(u32 d) {
    for (int i = 0; i < sizeof(d); i++)
        xil_printf("%c", (char)((d >> (i * 8)) & 0xFF));
}

void print_as_char_big(u32 d) {
    for (int i = sizeof(u32); i >= 0; i--)
        xil_printf("%c", (char)((d >> (i * 8)) & 0xFF));
}

void print_w_fl(char* name, float32 *p, size_t x, size_t y, size_t z) {
    xil_printf("%s -> first: ", name);
    print_float(p[0]);
    xil_printf(", second: ");
    print_float(p[1]);
    xil_printf(", third: ");
    print_float(p[2]);
    xil_printf(", latest: ");
    /*
        3 dimesions arrary a[D1][D2][D3]:
        a[i][j][k]  →  i * (D2 * D3) + j * D3 + k
    */
    print_float(p[ ( (x - 1 ) * (y <= 0 ? 1 : y) * ( z <= 0 ? 1 : z)) + 
                        ((y <= 0 ? 0 : y) * ( z <= 0 ? 1 : z)) + 
                        (y <= 0 ? 1 : z) - 1]);
    xil_printf("\n\r");
}

void print_raw_w_fl(char* name, s8 *p, int dtype, size_t x, size_t y, size_t z) {
    //  0=F32, 1=I8, 2=I4
    if (dtype == 0) {
        print_w_fl(name, (float32 *)p, x, y, z);
    } else if (dtype == 1) {
        xil_printf("%s -> first: %d, second: %d, latest: %d\n\r", name, p[0], p[1], 
            p[ ( (x - 1 ) * (y <= 0 ? 1 : y) * ( z <= 0 ? 1 : z)) + 
                        ((y <= 0 ? 0 : y - 1) * ( z <= 0 ? 1 : z)) + 
                        (y <= 0 ? 1 : z) - 1]);
    } else if (dtype == 2) {
        xil_printf("%s -> first: %d, second: %d, latest: %d\n\r", name, get_i4(&p[0], 0), get_i4(&p[0], 1), 
            get_i4(&p[((x - 1 ) * (y <= 0 ? 1 : y) * ( z <= 0 ? 1 : z)) / 2u + 
                ((y <= 0 ? 1 : y) * ( z <= 0 ? 1 : z)) / 2u + 
                ((y <= 0 ? 1 : z / 2u) ) - 1], 1));
    }
}

void print_all_w_fl(TransformerWeights *tfWeights, LQFConfig *config) {
    xil_printf("---- Weights first and latest values -----\n\r");
    print_raw_w_fl("token_embedding", (s8 *)tfWeights->token_embedding, config->qdesc[0].dtype, config->vocab_size, config->dim, 0);
    print_raw_w_fl("rms_att_weight", (s8 *)tfWeights->rms_att_weight, config->qdesc[1].dtype, config->n_layers, config->dim, 0);
    print_raw_w_fl("wq", (s8 *)tfWeights->wq, config->qdesc[2].dtype, config->n_layers, config->dim, config->n_heads * MODEL_CONFIG_HEAD_SIZE);
    print_raw_w_fl("wk", (s8 *)tfWeights->wk, config->qdesc[3].dtype, config->n_layers, config->dim, config->n_kv_heads * MODEL_CONFIG_HEAD_SIZE);
    print_raw_w_fl("wv", (s8 *)tfWeights->wv, config->qdesc[4].dtype, config->n_layers, config->dim, config->n_kv_heads * MODEL_CONFIG_HEAD_SIZE);
    print_raw_w_fl("wo", (s8 *)tfWeights->wo, config->qdesc[5].dtype, config->n_layers, config->n_heads * MODEL_CONFIG_HEAD_SIZE, config->dim);
    print_raw_w_fl("rms_ffn_weight", (s8 *)tfWeights->rms_ffn_weight, config->qdesc[6].dtype, config->n_layers, config->dim, 0);
    print_raw_w_fl("w1", (s8 *)tfWeights->w1, config->qdesc[7].dtype, config->n_layers, config->hidden_dim, config->dim);
    print_raw_w_fl("w2", (s8 *)tfWeights->w2, config->qdesc[8].dtype, config->n_layers, config->dim, config->hidden_dim);
    print_raw_w_fl("w3", (s8 *)tfWeights->w3, config->qdesc[9].dtype, config->n_layers, config->hidden_dim, config->dim);
    print_raw_w_fl("rms_final_weight", (s8 *)tfWeights->rms_final_weight, config->qdesc[10].dtype, config->dim, 0, 0);
    xil_printf("\n\r");
}

#endif // SLM_REPORT_H
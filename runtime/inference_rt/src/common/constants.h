
#ifndef SLM_CONFIG_H
#define SLM_CONFIG_H

#include <xil_types.h>

// re-typedef
typedef float float32;

// DDR
#ifndef DDR_BASE
#define DDR_BASE 0x80000000u
#endif
#define DDR_MAX_BYTES 0x0F000000u   // data area: 240 MB

#define ACT_QUANT_MAX_VALUE 127.0f
#define GROUP_SIZE 32u

// head_size = dim / n_heads
#define MODEL_CONFIG_HEAD_SIZE (MODEL_CONFIG_DIM / MODEL_CONFIG_N_HEADS)

// kv_dim 
#define MODEL_CONFIG_KV_DIM (MODEL_CONFIG_N_KV_HEADS * MODEL_CONFIG_HEAD_SIZE)

static float32 x[MODEL_CONFIG_DIM];
static float32 q[MODEL_CONFIG_DIM];
static float32 xb2[MODEL_CONFIG_DIM];

static float32 rcos[MODEL_CONFIG_HEAD_SIZE / 2];
static float32 rsin[MODEL_CONFIG_HEAD_SIZE / 2];


#ifdef QUOTATION_SUPPORT
static float32 xbf[MODEL_CONFIG_DIM];

#ifndef HARDWARE_ACCELERATION
static s8 xb[MODEL_CONFIG_DIM];
static float32 hb[MODEL_CONFIG_HIDDEN_DIN];
static float32 hb2[MODEL_CONFIG_HIDDEN_DIN];
static float32 sx[MODEL_CONFIG_HIDDEN_DIN / GROUP_SIZE];
static float32 att[MODEL_CONFIG_SEQ_LEN];
#endif // HARDWARE_ACCELERATION

#else // not def QUOTATION_SUPPOT
static float32 att[MODEL_CONFIG_SEQ_LEN];
static float32 hb[MODEL_CONFIG_HIDDEN_DIN];
static float32 hb2[MODEL_CONFIG_HIDDEN_DIN];
static float32 xb[MODEL_CONFIG_DIM];
#endif // QUOTATION_SUPPORT


#endif // SLM_CONFIG_H

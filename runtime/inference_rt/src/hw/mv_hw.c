/*
 * mv_hw.c - softcore driver for the matvec_i8 HLS IP (example integration).
 *
 * Fill in MV_BASEADDR (Address Editor, s_axi_control of matvec_i8_0).
 * Register offsets come from the HLS-generated header xmatvec_i8_hw.h
 * (drivers/matvec_i8_v1_0/src/ in the HLS component output). If the macro
 * names there differ, adjust the MV_REG_* lines below.
 *
 * Cache rules:
 *   - qx/sx/q: CPU writes, then Xil_DCacheFlushRange before the IP reads them.
 *   - K/V cache: the CPU writes row pos (copy + rope); mv_hw_attention flushes
 *     that row before the IP reads rows 0..pos (rows < pos were flushed when
 *     they were written).
 *   - y:     IP writes; CPU invalidates before reading and never writes it.
 *   - All three buffers are 16-byte aligned and sized in multiples of 16 B
 *     (D-cache line = 16 B), so no neighbouring data shares their lines.
 */
#include <string.h>
#include "xil_io.h"
#include "xil_cache.h"
#include "xil_printf.h"
#include "xil_types.h"
#include "xmatvec_i8_hw.h"
#include "mv_hw.h"

/* ---- fill in ------------------------------------------------------------ */
/* #define MV_BASEADDR 0x........u */
/* ------------------------------------------------------------------------- */

#define MV_BASEADDR 0x44A10000u 

#ifndef MV_BASEADDR
#error "Define MV_BASEADDR (Address Editor, matvec_i8_0 s_axi_control)"
#endif

#define MV_REG_CTRL   XMATVEC_I8_CONTROL_ADDR_AP_CTRL
#define MV_REG_W      XMATVEC_I8_CONTROL_ADDR_W_DATA        /* 64 bit: +0 lo, +4 hi */
#define MV_REG_WSC    XMATVEC_I8_CONTROL_ADDR_W_SCALE_DATA
#define MV_REG_QX     XMATVEC_I8_CONTROL_ADDR_QX_DATA
#define MV_REG_SX     XMATVEC_I8_CONTROL_ADDR_SX_DATA
#define MV_REG_Y      XMATVEC_I8_CONTROL_ADDR_Y_DATA
#define MV_REG_D      XMATVEC_I8_CONTROL_ADDR_D_DATA
#define MV_REG_N      XMATVEC_I8_CONTROL_ADDR_N_DATA
#define MV_REG_FMT    XMATVEC_I8_CONTROL_ADDR_FMT_DATA
#define MV_REG_RET    XMATVEC_I8_CONTROL_ADDR_AP_RETURN     /* argmax of y */
#define MV_REG_HS     XMATVEC_I8_CONTROL_ADDR_ATT_HS_DATA
#define MV_REG_NH     XMATVEC_I8_CONTROL_ADDR_ATT_NH_DATA
#define MV_REG_KVM    XMATVEC_I8_CONTROL_ADDR_ATT_KVM_DATA
#define MV_REG_SCALE  XMATVEC_I8_CONTROL_ADDR_ATT_SCALE_DATA

#define MV_FMT_I8     0u
#define MV_FMT_I4     1u
#define MV_FMT_I8_SWIGLU 2u
#define MV_FMT_ATT    3u
#define MV_FMT_XF     0x10u         /* flag: float input, quantized in the IP */
#define HW_GS           32          /* MV_GS of the bitstream */

/* IP limits: must match matvec_i8.h (MV_MAX_N, AT_MAX_*) of the bitstream. */
#define HW_MAX_N        1536        /* v6.1: was 768 */
#define HW_MAX_Y        1536        /* I8 / SwiGLU outputs in the work area y */
#define HW_AT_MAX_DIM   768
#define HW_AT_MAX_HEADS 16
#define HW_AT_MAX_ATT   18432

#define AP_START      0x1u
#define AP_DONE       0x2u
#define POLL_LIMIT    10000000u     /* ~0.1 s at worst; a call takes < 1 ms */

/* DDR3 work buffers (offsets inside work_base, all 16-byte aligned) */
/* v6.1 layout (18 KB): sized for n, d <= 1536 */
#define OFF_QX        0u            /* 1536 B */
#define OFF_SX        1536u         /* 192 B  (48 floats) */
#define OFF_Y         2048u         /* 6144 B (1536 floats) */
#define OFF_Q         8192u         /* 3072 B (768 floats), attention q */
#define OFF_XF        12288u        /* 6144 B (1536 floats), float matvec input */

/* Debug (define MV_HW_DEBUG): y is pre-filled with this marker (a NaN the
   IP never produces) to see which rows the IP really wrote. */
#define MV_MARK       0x7FC0DEADu

static uintptr_t qx_ddr, sx_ddr, y_ddr, q_ddr, xf_ddr;
static uint32_t  last_cycles;
static uint32_t  last_argmax;
static uint64_t  total_cycles;      /* all driver work: copies, cache ops, IP time */

#ifndef MV_HW_SIM
static inline uint64_t read_cycles(void)
{
    uint32_t hi, lo, hi2;
    do {
        __asm__ volatile ("csrr %0, 0xc80" : "=r"(hi));
        __asm__ volatile ("csrr %0, 0xc00" : "=r"(lo));
        __asm__ volatile ("csrr %0, 0xc80" : "=r"(hi2));
    } while (hi != hi2);
    return ((uint64_t)hi << 32) | lo;
}
#endif

/* Register shadow: an argument register keeps its value between IP runs,
   so a value equal to the last one written is not written again (each
   AXI-Lite write costs CPU cycles). Control (AP_CTRL) is always written.
   Define MV_HW_ALWAYS_WRITE to write every register on every call. */
#define MV_NREGS 64u
static uint32_t reg_shadow[MV_NREGS];
static uint8_t  reg_valid[MV_NREGS];

static void wr32(uint32_t off, uint32_t v)
{
#ifndef MV_HW_ALWAYS_WRITE
    uint32_t i = off / 4u;
    if (i < MV_NREGS && reg_valid[i] && reg_shadow[i] == v)
        return;
    if (i < MV_NREGS) { reg_shadow[i] = v; reg_valid[i] = 1; }
#endif
    Xil_Out32(MV_BASEADDR + off, v);
}

static void wr64(uint32_t off, uintptr_t addr)
{
    wr32(off,      (uint32_t)addr);
    wr32(off + 4u, (uint32_t)((uint64_t)addr >> 32));
}

/* Logits buffer of the classifier: the CPU no longer reads it (argmax comes
   from the IP), so its cache lines are invalidated only once, on the first
   call with a given buffer (drops any lines the CPU may have written there
   earlier). Define MV_HW_LOGITS_CPU if the CPU reads the logits (sampling,
   debugging): then the range is invalidated before and after every call. */
static uintptr_t logits_inval_done;

/* DDR3 range usable for the work buffers (inference work area ends at
   0x8EFF_FFFF; 0x8F00_0000 and above belong to the loader). */
#ifndef MV_DDR_LO
#define MV_DDR_LO 0x80000000u
#endif
#ifndef MV_DDR_HI
#define MV_DDR_HI 0x8F000000u
#endif

int mv_hw_init(uintptr_t work_base)
{
    if (work_base < MV_DDR_LO || work_base + MV_HW_WORK_BYTES > MV_DDR_HI ||
        (work_base & 15u) != 0u) {
        xil_printf("mv_hw_init: bad work_base %08x (need 16-byte aligned, "
                   "%08x..%08x)\r\n", (unsigned)work_base,
                   (unsigned)MV_DDR_LO, (unsigned)(MV_DDR_HI - MV_HW_WORK_BYTES));
        qx_ddr = sx_ddr = y_ddr = q_ddr = xf_ddr = 0;
        return -1;
    }
    xf_ddr = work_base + OFF_XF;
    q_ddr  = work_base + OFF_Q;
    qx_ddr = work_base + OFF_QX;
    sx_ddr = work_base + OFF_SX;
    y_ddr  = work_base + OFF_Y;
    memset(reg_valid, 0, sizeof(reg_valid));
    logits_inval_done = 0;
    return 0;
}

void mv_hw_set_x(const int8_t *qx, const float *sx, int n)
{
    int ng = n / 32;
    uint64_t t0 = read_cycles();
    if (qx_ddr == 0) {
        xil_printf("mv_hw_set_x: mv_hw_init not done\r\n");
        return;
    }
    memcpy((void *)qx_ddr, qx, (size_t)n);
    memcpy((void *)sx_ddr, sx, (size_t)ng * sizeof(float));
    Xil_DCacheFlushRange((UINTPTR)qx_ddr, (u32)n);
    Xil_DCacheFlushRange((UINTPTR)sx_ddr, (u32)(((ng * 4) + 15) & ~15));
    total_cycles += read_cycles() - t0;
}

int mv_hw_matmul_i8(float *xout, const int8_t *w, size_t layer,
                    const float *scale, int n, int d)
{
    const int ng = n / 32;
    const float *sc = scale + (size_t)d * (size_t)ng * layer;
    uint32_t polls = 0;
    uint64_t t0, t1;
    const uint64_t t_entry = read_cycles();

    if (y_ddr == 0) {
        xil_printf("mv_hw_matmul_i8: mv_hw_init not done\r\n");
        return -1;
    }

#ifdef MV_HW_DEBUG
    /* Fill y with a marker the IP never produces, push it to DDR3. */
    for (int i = 0; i < d; i++)
        ((volatile uint32_t *)y_ddr)[i] = MV_MARK;
    Xil_DCacheFlushRange((UINTPTR)y_ddr, (u32)(d * 4));
    xil_printf("dbg: w %08x sc %08x qx %08x sx %08x y %08x..%08x d %d n %d\r\n",
               (unsigned)(uintptr_t)w, (unsigned)(uintptr_t)sc, (unsigned)qx_ddr,
               (unsigned)sx_ddr, (unsigned)y_ddr, (unsigned)(y_ddr + (uintptr_t)d * 4u - 1u), d, n);
#endif

    t0 = read_cycles();
    wr64(MV_REG_W,   (uintptr_t)w);
    wr64(MV_REG_WSC, (uintptr_t)sc);
    wr64(MV_REG_QX,  qx_ddr);
    wr64(MV_REG_SX,  sx_ddr);
    wr64(MV_REG_Y,   y_ddr);
    wr32(MV_REG_D, (uint32_t)d);
    wr32(MV_REG_N, (uint32_t)n);
    wr32(MV_REG_FMT, MV_FMT_I8);
    Xil_Out32(MV_BASEADDR + MV_REG_CTRL, AP_START);
    while ((Xil_In32(MV_BASEADDR + MV_REG_CTRL) & AP_DONE) == 0u) {
        if (++polls >= POLL_LIMIT) {
            xil_printf("mv_hw: TIMEOUT d=%d n=%d\r\n", d, n);
            return -1;
        }
    }
    t1 = read_cycles();
    last_cycles = (uint32_t)(t1 - t0);

#ifdef MV_HW_DEBUG
    xil_printf("dbg: regs w %08x sc %08x qx %08x sx %08x y %08x d %d n %d\r\n",
               (unsigned)Xil_In32(MV_BASEADDR + MV_REG_W),
               (unsigned)Xil_In32(MV_BASEADDR + MV_REG_WSC),
               (unsigned)Xil_In32(MV_BASEADDR + MV_REG_QX),
               (unsigned)Xil_In32(MV_BASEADDR + MV_REG_SX),
               (unsigned)Xil_In32(MV_BASEADDR + MV_REG_Y),
               (int)Xil_In32(MV_BASEADDR + MV_REG_D),
               (int)Xil_In32(MV_BASEADDR + MV_REG_N));
    {
        /* Before invalidate: what the CPU cache holds for y. */
        int mark_before = 0;
        for (int i = 0; i < d; i++)
            if (((volatile uint32_t *)y_ddr)[i] == MV_MARK) mark_before++;
        xil_printf("dbg: before invalidate, %d / %d rows = marker\r\n", mark_before, d);
    }
#endif

    Xil_DCacheInvalidateRange((UINTPTR)y_ddr, (u32)(d * 4));

#ifdef MV_HW_DEBUG
    {
        int mark_after = 0;
        for (int i = 0; i < d; i++)
            if (((volatile uint32_t *)y_ddr)[i] == MV_MARK) mark_after++;
        xil_printf("dbg: after invalidate,  %d / %d rows = marker\r\n", mark_after, d);
    }
#endif

    memcpy(xout, (const void *)y_ddr, (size_t)d * sizeof(float));
    total_cycles += read_cycles() - t_entry;
    return 0;
}

/* One IP run (matrix in DDR3, input already set), y = y_ddr. Returns 0, or -1
   on timeout. Adds the IP time to last_cycles. */
static int ip_run_i8(const int8_t *w, const float *sc, int n, int d, uint32_t fmt)
{
    uint32_t polls = 0;
    uint64_t t0 = read_cycles();
    wr64(MV_REG_W,   (uintptr_t)w);
    wr64(MV_REG_WSC, (uintptr_t)sc);
    wr64(MV_REG_QX,  qx_ddr);
    wr64(MV_REG_SX,  sx_ddr);
    wr64(MV_REG_Y,   y_ddr);
    wr32(MV_REG_D, (uint32_t)d);
    wr32(MV_REG_N, (uint32_t)n);
    wr32(MV_REG_FMT, fmt);
    Xil_Out32(MV_BASEADDR + MV_REG_CTRL, AP_START);
    while ((Xil_In32(MV_BASEADDR + MV_REG_CTRL) & AP_DONE) == 0u) {
        if (++polls >= POLL_LIMIT) {
            xil_printf("mv_hw: TIMEOUT (fmt %u) d=%d n=%d\r\n", (unsigned)fmt, d, n);
            return -1;
        }
    }
    last_cycles += (uint32_t)(read_cycles() - t0);
    return 0;
}

/* FFN: hb = silu(W1 x) * (W3 x), i.e. the two matvecs and swiglu() of the
   runtime in two IP runs. The w1 result stays in DDR3 (y_ddr); the second run
   reads it, computes W3 x and writes the SwiGLU result over it. Only the final
   result is copied to hb. Uses the input set by mv_hw_set_x. */
int mv_hw_swiglu(float *hb, const int8_t *w1, const int8_t *w3, size_t layer,
                 const float *w1_scale, const float *w3_scale, int n, int d)
{
    const size_t off = (size_t)d * (size_t)(n / 32) * layer;
    const uint64_t t_entry = read_cycles();

    if (y_ddr == 0) {
        xil_printf("mv_hw_swiglu: mv_hw_init not done\r\n");
        return -1;
    }
    last_cycles = 0;
    if (ip_run_i8(w1, w1_scale + off, n, d, MV_FMT_I8) != 0) return -1;
    if (ip_run_i8(w3, w3_scale + off, n, d, MV_FMT_I8_SWIGLU) != 0) return -1;

    Xil_DCacheInvalidateRange((UINTPTR)y_ddr, (u32)(d * 4));
    memcpy(hb, (const void *)y_ddr, (size_t)d * sizeof(float));
    total_cycles += read_cycles() - t_entry;
    return 0;
}

/* Attention of one layer (all heads, positions 0..pos), same result as the
   runtime's loop over heads (scores, softmax, weighted sum of V) written to
   xout[n_heads * head_size]. Call after k/v of position pos are in the cache
   and rope has been applied.
   k_layer / v_layer: the layer's K / V cache (row t at t * kv_dim floats),
   16-byte aligned. hs_sqrtf: the runtime's sqrtf(head_size) value.
   Returns 0, or -1 on a bad argument or timeout. */
int mv_hw_attention(float *xout, const float *q, const float *k_layer,
                    const float *v_layer, int pos, int n_heads, int head_size,
                    int kv_mul, float hs_sqrtf)
{
    const int dim    = n_heads * head_size;
    const int kv_dim = (kv_mul > 0) ? n_heads / kv_mul * head_size : 0;
    uint32_t polls = 0, sbits;
    uint64_t t0;
    const uint64_t t_entry = read_cycles();

    if (q_ddr == 0) {
        xil_printf("mv_hw_attention: mv_hw_init not done\r\n");
        return -1;
    }
    if ((((uintptr_t)k_layer) & 15u) || (((uintptr_t)v_layer) & 15u) ||
        kv_mul < 1 || (n_heads % kv_mul) != 0 || (head_size & 3) != 0 ||
        dim < 32 || dim > HW_AT_MAX_DIM || n_heads > HW_AT_MAX_HEADS ||
        pos < 0 || (long)n_heads * (pos + 1) > HW_AT_MAX_ATT) {
        xil_printf("mv_hw_attention: bad args (k %08x v %08x pos %d nh %d hs %d kvm %d)\r\n",
                   (unsigned)(uintptr_t)k_layer, (unsigned)(uintptr_t)v_layer,
                   pos, n_heads, head_size, kv_mul);
        return -1;
    }

    memcpy((void *)q_ddr, q, (size_t)dim * sizeof(float));
    Xil_DCacheFlushRange((UINTPTR)q_ddr, (u32)(dim * 4));
    Xil_DCacheFlushRange((UINTPTR)(k_layer + (size_t)pos * kv_dim), (u32)(kv_dim * 4));
    Xil_DCacheFlushRange((UINTPTR)(v_layer + (size_t)pos * kv_dim), (u32)(kv_dim * 4));
    memcpy(&sbits, &hs_sqrtf, 4);

    t0 = read_cycles();
    wr64(MV_REG_W,   (uintptr_t)k_layer);
    wr64(MV_REG_WSC, (uintptr_t)v_layer);
    wr64(MV_REG_QX,  q_ddr);
    wr64(MV_REG_SX,  sx_ddr);                  /* not used by fmt 3 */
    wr64(MV_REG_Y,   y_ddr);
    wr32(MV_REG_D,   (uint32_t)(pos + 1));
    wr32(MV_REG_N,   (uint32_t)kv_dim);
    wr32(MV_REG_FMT, MV_FMT_ATT);
    wr32(MV_REG_HS,  (uint32_t)head_size);
    wr32(MV_REG_NH,  (uint32_t)n_heads);
    wr32(MV_REG_KVM, (uint32_t)kv_mul);
    wr32(MV_REG_SCALE, sbits);
    Xil_Out32(MV_BASEADDR + MV_REG_CTRL, AP_START);
    while ((Xil_In32(MV_BASEADDR + MV_REG_CTRL) & AP_DONE) == 0u) {
        if (++polls >= POLL_LIMIT) {
            xil_printf("mv_hw: TIMEOUT (attention) pos=%d\r\n", pos);
            return -1;
        }
    }
    last_cycles = (uint32_t)(read_cycles() - t0);

    if (xout != NULL) {                        /* NULL: result stays in DDR3 (y) */
        Xil_DCacheInvalidateRange((UINTPTR)y_ddr, (u32)(dim * 4));
        memcpy(xout, (const void *)y_ddr, (size_t)dim * sizeof(float));
    }
    total_cycles += read_cycles() - t_entry;
    return 0;
}

/* ---- v6.0: float input, quantized in the IP --------------------------------- */

void mv_hw_set_xf(const float *x, int n)
{
    uint64_t t0 = read_cycles();
    if (xf_ddr == 0) {
        xil_printf("mv_hw_set_xf: mv_hw_init not done\r\n");
        return;
    }
    memcpy((void *)xf_ddr, x, (size_t)n * sizeof(float));
    Xil_DCacheFlushRange((UINTPTR)xf_ddr, (u32)(n * 4));
    total_cycles += read_cycles() - t0;
}

/* One IP run with float input at xsrc, output at ydst. Adds to last_cycles. */
static int ip_run_xf(const int8_t *w, const float *sc, uintptr_t xsrc, uintptr_t ydst,
                     int n, int d, uint32_t fmt)
{
    uint32_t polls = 0;
    uint64_t t0 = read_cycles();
    wr64(MV_REG_W,   (uintptr_t)w);
    wr64(MV_REG_WSC, (uintptr_t)sc);
    wr64(MV_REG_QX,  xsrc);
    wr64(MV_REG_SX,  sx_ddr);                  /* not used with MV_FMT_XF */
    wr64(MV_REG_Y,   ydst);
    wr32(MV_REG_D, (uint32_t)d);
    wr32(MV_REG_N, (uint32_t)n);
    wr32(MV_REG_FMT, fmt | MV_FMT_XF);
    Xil_Out32(MV_BASEADDR + MV_REG_CTRL, AP_START);
    while ((Xil_In32(MV_BASEADDR + MV_REG_CTRL) & AP_DONE) == 0u) {
        if (++polls >= POLL_LIMIT) {
            xil_printf("mv_hw: TIMEOUT (fmt %u, float input) d=%d n=%d\r\n", (unsigned)fmt, d, n);
            return -1;
        }
    }
    last_cycles += (uint32_t)(read_cycles() - t0);
    return 0;
}

int mv_hw_matmul_f(float *xout, const int8_t *w, size_t layer, const float *scale,
                   int n, int d, int src)
{
    const float *sc = scale + (size_t)d * (size_t)(n / 32) * layer;
    const uint64_t t_entry = read_cycles();
    if (y_ddr == 0) {
        xil_printf("mv_hw_matmul_f: mv_hw_init not done\r\n");
        return -1;
    }
    if (d > HW_MAX_Y || n > HW_MAX_N) {
        xil_printf("mv_hw_matmul_f: d %d / n %d over the work area (%d)\r\n", d, n, HW_MAX_Y);
        return -1;
    }
    last_cycles = 0;
    if (ip_run_xf(w, sc, (src == MV_SRC_Y) ? y_ddr : xf_ddr, y_ddr, n, d, MV_FMT_I8) != 0)
        return -1;
    if (xout != NULL) {
        Xil_DCacheInvalidateRange((UINTPTR)y_ddr, (u32)(d * 4));
        memcpy(xout, (const void *)y_ddr, (size_t)d * sizeof(float));
    }
    total_cycles += read_cycles() - t_entry;
    return 0;
}

int mv_hw_swiglu_f(float *hb, const int8_t *w1, const int8_t *w3, size_t layer,
                   const float *w1_scale, const float *w3_scale, int n, int d)
{
    const size_t off = (size_t)d * (size_t)(n / 32) * layer;
    const uint64_t t_entry = read_cycles();
    if (y_ddr == 0) {
        xil_printf("mv_hw_swiglu_f: mv_hw_init not done\r\n");
        return -1;
    }
    if (d > HW_MAX_Y || n > HW_MAX_N) {
        xil_printf("mv_hw_swiglu_f: d %d / n %d over the work area (%d)\r\n", d, n, HW_MAX_Y);
        return -1;
    }
    last_cycles = 0;
    if (ip_run_xf(w1, w1_scale + off, xf_ddr, y_ddr, n, d, MV_FMT_I8) != 0) return -1;
    if (ip_run_xf(w3, w3_scale + off, xf_ddr, y_ddr, n, d, MV_FMT_I8_SWIGLU) != 0) return -1;
    if (hb != NULL) {
        Xil_DCacheInvalidateRange((UINTPTR)y_ddr, (u32)(d * 4));
        memcpy(hb, (const void *)y_ddr, (size_t)d * sizeof(float));
    }
    total_cycles += read_cycles() - t_entry;
    return 0;
}

int mv_hw_matmul_i4_f(float *xout, const int8_t *w, const float *scale, int n, int d)
{
    const uintptr_t y = (uintptr_t)xout;
    const uint64_t t_entry = read_cycles();
    if (xf_ddr == 0) {
        xil_printf("mv_hw_matmul_i4_f: mv_hw_init not done\r\n");
        return -1;
    }
    if ((y & 15u) || (((uintptr_t)w) & 15u) || (((uintptr_t)scale) & 15u) ||
        ((d * 4) & 15) || y < MV_DDR_LO || y + (uintptr_t)d * 4u > MV_DDR_HI) {
        xil_printf("mv_hw_matmul_i4_f: bad buffer (y %08x w %08x sc %08x d %d)\r\n",
                   (unsigned)y, (unsigned)(uintptr_t)w, (unsigned)(uintptr_t)scale, d);
        return -1;
    }
#ifdef MV_HW_LOGITS_CPU
    Xil_DCacheInvalidateRange((UINTPTR)y, (u32)(d * 4));
#else
    if (logits_inval_done != y) {
        Xil_DCacheInvalidateRange((UINTPTR)y, (u32)(d * 4));
        logits_inval_done = y;
    }
#endif
    last_cycles = 0;
    if (ip_run_xf(w, scale, xf_ddr, y, n, d, MV_FMT_I4) != 0) return -1;
    last_argmax = Xil_In32(MV_BASEADDR + MV_REG_RET);
#ifdef MV_HW_LOGITS_CPU
    Xil_DCacheInvalidateRange((UINTPTR)y, (u32)(d * 4));
#endif
    total_cycles += read_cycles() - t_entry;
    return 0;
}

/* v6.2 (driver only, same bitstream as v6.1): classifier with I8 weights
   (tied I8 embedding, e.g. SmolLM2). Same as mv_hw_matmul_i4_f but the IP
   runs in MV_FMT_I8 mode; the IP's chunked row loop and its argmax are the
   same for I8 and I4 (matvec_i8.cpp, store_y). */
int mv_hw_matmul_i8cls_f(float *xout, const int8_t *w, const float *scale, int n, int d)
{
    const uintptr_t y = (uintptr_t)xout;
    const uint64_t t_entry = read_cycles();
    if (xf_ddr == 0) {
        xil_printf("mv_hw_matmul_i8cls_f: mv_hw_init not done\r\n");
        return -1;
    }
    if (n < 32 || n % 32 || n > HW_MAX_N || d < 4 || d % 4) {
        xil_printf("mv_hw_matmul_i8cls_f: bad size (n %d, d %d)\r\n", n, d);
        return -1;
    }
    if ((y & 15u) || (((uintptr_t)w) & 15u) || (((uintptr_t)scale) & 15u) ||
        y < MV_DDR_LO || y + (uintptr_t)d * 4u > MV_DDR_HI) {
        xil_printf("mv_hw_matmul_i8cls_f: bad buffer (y %08x w %08x sc %08x d %d)\r\n",
                   (unsigned)y, (unsigned)(uintptr_t)w, (unsigned)(uintptr_t)scale, d);
        return -1;
    }
#ifdef MV_HW_LOGITS_CPU
    Xil_DCacheInvalidateRange((UINTPTR)y, (u32)(d * 4));
#else
    if (logits_inval_done != y) {
        Xil_DCacheInvalidateRange((UINTPTR)y, (u32)(d * 4));
        logits_inval_done = y;
    }
#endif
    last_cycles = 0;
    if (ip_run_xf(w, scale, xf_ddr, y, n, d, MV_FMT_I8) != 0) return -1;
    last_argmax = Xil_In32(MV_BASEADDR + MV_REG_RET);
#ifdef MV_HW_LOGITS_CPU
    Xil_DCacheInvalidateRange((UINTPTR)y, (u32)(d * 4));
#endif
    total_cycles += read_cycles() - t_entry;
    return 0;
}

/* Model sizes (LQF header) against the IP limits. Prints every violation.
   Returns the number of violations (0 = the model fits the bitstream). */
int mv_hw_check_config(int dim, int hidden_dim, int n_heads, int n_kv_heads,
                       int seq_len, int vocab_size, int group_size)
{
    int bad = 0;
    if (group_size != HW_GS) {
        xil_printf("config: group size %d: the IP is built for %d (MV_GS)\r\n", group_size, HW_GS);
        bad++;
    }
    const int ns[2] = {dim, hidden_dim};
    for (int i = 0; i < 2; i++) {          /* matvec inputs: dim (wq..w3, cls), hidden (w2) */
        if (ns[i] % 32 != 0 || ns[i] < 32 || ns[i] > HW_MAX_N) {
            xil_printf("config: matvec input %d: need %% 32 == 0 and 32..%d\r\n", ns[i], HW_MAX_N);
            bad++;
        }
    }
    if (dim > HW_MAX_Y || hidden_dim > HW_MAX_Y) {
        xil_printf("config: matvec outputs dim %d / hidden %d: need <= %d\r\n", dim, hidden_dim, HW_MAX_Y);
        bad++;
    }
    if (dim % 4 || hidden_dim % 4 || vocab_size % 4 || vocab_size < 4) {
        xil_printf("config: matvec outputs (dim %d, hidden %d, vocab %d) need %% 4 == 0\r\n",
                   dim, hidden_dim, vocab_size);
        bad++;
    }
    if (n_heads < 1 || n_heads > HW_AT_MAX_HEADS) {
        xil_printf("config: n_heads %d: need 1..%d\r\n", n_heads, HW_AT_MAX_HEADS);
        bad++;
    } else {
        if (n_kv_heads < 1 || n_heads % n_kv_heads != 0) {
            xil_printf("config: n_heads %d not a multiple of n_kv_heads %d\r\n", n_heads, n_kv_heads);
            bad++;
        }
        if (dim % n_heads != 0 || (dim / n_heads) % 4 != 0) {
            xil_printf("config: head_size (dim %d / n_heads %d) must be an integer, %% 4 == 0\r\n",
                       dim, n_heads);
            bad++;
        } else if (n_kv_heads >= 1 && ((dim / n_heads) * n_kv_heads) % 4 != 0) {
            xil_printf("config: kv_dim must be %% 4 == 0\r\n");
            bad++;
        }
        if ((long)n_heads * seq_len > HW_AT_MAX_ATT) {
            xil_printf("config: n_heads * seq_len = %d > %d (score buffer)\r\n",
                       n_heads * seq_len, HW_AT_MAX_ATT);
            bad++;
        }
    }
    if (dim < 32 || dim > HW_AT_MAX_DIM) {
        xil_printf("config: attention dim %d: need 32..%d\r\n", dim, HW_AT_MAX_DIM);
        bad++;
    }
    if (bad == 0) xil_printf("config: model fits the IP limits\r\n");
    return bad;
}

/* Drop-in replacement for matmul_i8_qx (same arguments, same order).
   Copies qx/sx on every call; mv_hw_set_x + mv_hw_matmul_i8 avoid the
   repeated copy when several matrices share one input. */
void mv_hw_matmul_i8_qx(float *xout, const int8_t *qx, const float *sx,
                        const int8_t *w, size_t layer, const float *scale,
                        int n, int d)
{
    mv_hw_set_x(qx, sx, n);
    (void)mv_hw_matmul_i8(xout, w, layer, scale, n, d);   /* prints on timeout */
}

/* Classifier (I4). The IP writes xout directly, so xout must be a DDR3
   buffer (e.g. the logits buffer), 16-byte aligned; d * 4 must be a multiple
   of 16. The CPU must not write xout while the IP runs. */
int mv_hw_matmul_i4(float *xout, const int8_t *w, const float *scale, int n, int d)
{
    const uintptr_t y = (uintptr_t)xout;
    uint32_t polls = 0;
    uint64_t t0, t1;
    const uint64_t t_entry = read_cycles();

    if (qx_ddr == 0) {
        xil_printf("mv_hw_matmul_i4: mv_hw_init not done\r\n");
        return -1;
    }
    if ((y & 15u) || (((uintptr_t)w) & 15u) || (((uintptr_t)scale) & 15u) ||
        ((d * 4) & 15) || y < MV_DDR_LO || y + (uintptr_t)d * 4u > MV_DDR_HI) {
        xil_printf("mv_hw_matmul_i4: bad buffer (y %08x w %08x sc %08x d %d)\r\n",
                   (unsigned)y, (unsigned)(uintptr_t)w, (unsigned)(uintptr_t)scale, d);
        return -1;
    }

    /* Drop any cached copy of xout (e.g. dirty lines from an earlier
       software write) so it cannot be written back over the IP's result. */
#ifdef MV_HW_LOGITS_CPU
    Xil_DCacheInvalidateRange((UINTPTR)y, (u32)(d * 4));
#else
    if (logits_inval_done != y) {
        Xil_DCacheInvalidateRange((UINTPTR)y, (u32)(d * 4));
        logits_inval_done = y;
    }
#endif

    t0 = read_cycles();
    wr64(MV_REG_W,   (uintptr_t)w);
    wr64(MV_REG_WSC, (uintptr_t)scale);
    wr64(MV_REG_QX,  qx_ddr);
    wr64(MV_REG_SX,  sx_ddr);
    wr64(MV_REG_Y,   y);
    wr32(MV_REG_D, (uint32_t)d);
    wr32(MV_REG_N, (uint32_t)n);
    wr32(MV_REG_FMT, MV_FMT_I4);
    Xil_Out32(MV_BASEADDR + MV_REG_CTRL, AP_START);
    while ((Xil_In32(MV_BASEADDR + MV_REG_CTRL) & AP_DONE) == 0u) {
        if (++polls >= POLL_LIMIT) {
            xil_printf("mv_hw: TIMEOUT (i4) d=%d n=%d\r\n", d, n);
            return -1;
        }
    }
    t1 = read_cycles();
    last_cycles = (uint32_t)(t1 - t0);
    last_argmax = Xil_In32(MV_BASEADDR + MV_REG_RET);

    #ifdef MV_HW_LOGITS_CPU
    Xil_DCacheInvalidateRange((UINTPTR)y, (u32)(d * 4));   /* CPU will read logits */
#endif
    total_cycles += read_cycles() - t_entry;
    return 0;
}

/* Drop-in replacement for matmul_i4_qx (same arguments, same order). */
void mv_hw_matmul_i4_qx(float *xout, const int8_t *qx, const float *sx,
                        const int8_t *w, const float *scale, int n, int d)
{
    mv_hw_set_x(qx, sx, n);
    (void)mv_hw_matmul_i4(xout, w, scale, n, d);          /* prints on error */
}

/* Profiling: CPU cycles spent in mv_hw_set_x / mv_hw_matmul_i8 /
   mv_hw_matmul_i4 since the last reset (copies, cache operations, register
   writes, polling and IP time). The *_qx wrappers are counted once. */
uint64_t mv_hw_total_cycles(void)
{
    return total_cycles;
}

void mv_hw_reset_total(void)
{
    total_cycles = 0;
}

uint32_t mv_hw_last_argmax(void)
{
    return last_argmax;
}

uint32_t mv_hw_last_cycles(void)
{
    return last_cycles;
}

int mv_compare_bits(const float *sw, const float *hw, int d)
{
    int bad = 0;
    uint32_t max_ulp = 0;
    for (int i = 0; i < d; i++) {
        uint32_t a, b;
        memcpy(&a, &sw[i], 4);
        memcpy(&b, &hw[i], 4);
        if (a != b) {
            /* ULP distance for same-sign values; large if signs differ */
            uint32_t ulp = ((a ^ b) & 0x80000000u) ? 0xFFFFFFFFu
                         : (a > b ? a - b : b - a);
            if (ulp > max_ulp) max_ulp = ulp;
            if (bad < 5)
                xil_printf("  row %d: sw %08x hw %08x\r\n", i, (unsigned)a, (unsigned)b);
            bad++;
        }
    }
    xil_printf("compare: %d / %d differ, max ulp %u\r\n", bad, d, (unsigned)max_ulp);
    if (bad > 0 && bad < d) {
        /* Equal rows: blocks of 4 (one 16-byte cache line) point to the cache. */
        int shown = 0;
        xil_printf("equal rows:");
        for (int i = 0; i < d && shown < 40; i++) {
            uint32_t a, b;
            memcpy(&a, &sw[i], 4);
            memcpy(&b, &hw[i], 4);
            if (a == b) { xil_printf(" %d", i); shown++; }
        }
        xil_printf("\r\n");
    }
    return bad;
}

/*
 * udp_rx_test.c  -  Ethernet Lite line-rate receive test (polled, bare-metal)
 *
 * Purpose: receive data sent from the PC over UDP at line rate, write it to DDR3
 *          and measure: lost frames, duration, throughput, cycles per frame, CRC32.
 *
 * Receiving is done WITHOUT the driver's XEmacLite_Recv function:
 *   - XEmacLite_Recv reads the IP length depending on the __LITTLE_ENDIAN__ macro;
 *     this macro is not defined in the RISC-V BSP build settings (could not be verified).
 *     If the wrong path is taken, the length is read incorrectly and the buffer overflows.
 *   - Also, the payload is copied directly from the Ethernet Lite buffer to DDR3
 *     (the driver first copies to LMB; the second copy is eliminated).
 *   The driver is used only for initialization, the MAC address and buffer flushing.
 *   The ping-pong buffer order is tracked with the same logic as the driver.
 *
 * Usage:
 *   - In Vitis, create a new empty application on the existing platform and add
 *     this file as its only source. Check the SETTINGS section.
 *   - Run it; when "READY" appears on the UART, run udp_send.py on the PC.
 *   - When each test ends the result is printed and the board is ready for a new test.
 *
 * Packet format (UDP data area, little-endian):
 *   ofs 0  u32 magic   = 0x314D4C4C ("LLM1")
 *   ofs 4  u32 seq     (0 .. nframes-1)
 *   ofs 8  u32 nframes
 *   ofs 12 u32 size    (total data bytes)
 *   ofs 16 u16 pad     (= 0; the payload starts at byte 60 of the frame, 4-byte aligned)
 *   ofs 18 payload     (PAYLOAD bytes; may be shorter in the last frame)
 *   The payload is written in DDR3 at address DDR_BASE + seq * PAYLOAD.
 *
 * Assumptions: CPU is little-endian (RISC-V), IPv4 header has no options (IHL=5;
 * this is checked, otherwise the frame is counted as "other").
 */

#include <stdint.h>
#include "xparameters.h"
#include "xil_types.h"
#include "xstatus.h"
#include "xil_printf.h"
#include "xemaclite.h"
#include "xemaclite_l.h"

/* ============================ SETTINGS =================================== */

/* The board's MAC address (same as in the ping example). */
static u8 LocalMac[6] = { 0x00, 0x0A, 0x35, 0x02, 0x22, 0x5E };

/* CPU clock. Must match the value in xparameters.h (90,909,090 Hz). */
#ifdef XPAR_CPU_CORE_CLOCK_FREQ_HZ
#define CPU_HZ        ((uint64_t)XPAR_CPU_CORE_CLOCK_FREQ_HZ)
#else
#define CPU_HZ        90909090ull   /* compare with xparameters.h */
#endif

#define UDP_PORT      50000u
#define MAGIC         0x314D4C4Cu
#define HDR_SIZE      18u
#define PAYLOAD       1452u         /* multiple of 4; UDP data = 18 + 1452 = 1470 */
#ifndef DDR_BASE
#define DDR_BASE      0x80000000u
#endif
#define DDR_MAX_BYTES 0x0F000000u   /* 240 MB */
#define IDLE_TIMEOUT_S 2u           /* this much silence after the first frame = test finished */

#ifdef SDT
#define EMAC_ID       XPAR_XEMACLITE_0_BASEADDR
#else
#define EMAC_ID       XPAR_EMACLITE_0_DEVICE_ID
#endif

/* ========================================================================= */

/* Frame offsets (bytes) */
#define ETH_TYPE_OFS  12u
#define IP_OFS        14u
#define UDP_OFS       34u
#define DATA_OFS      42u
#define PAY_OFS       (DATA_OFS + HDR_SIZE)   /* = 60 */
#define HDR_WORDS     (PAY_OFS / 4u)          /* = 15 words, all of the headers */

static XEmacLite Emac;
static UINTPTR EmacBase;
static int RxPingPong;
static u32 NextRx;                            /* 0 or XEL_BUFFER_OFFSET */
static u32 CrcTable[256];

/* ------------------------------------------------------------------------- */

#ifdef HOST_SIM
uint64_t cycles64(void);                      /* only for the logic test on the PC */
#else
static inline uint64_t cycles64(void)
{
    uint32_t hi, lo, hi2;
    do {
        __asm__ volatile ("csrr %0, 0xC80" : "=r"(hi));
        __asm__ volatile ("csrr %0, 0xC00" : "=r"(lo));
        __asm__ volatile ("csrr %0, 0xC80" : "=r"(hi2));
    } while (hi != hi2);
    return ((uint64_t)hi << 32) | lo;
}
#endif

static inline u32 rd16be(const u8 *p) { return ((u32)p[0] << 8) | p[1]; }
static inline u32 rd32le(const u8 *p)
{
    return (u32)p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16) | ((u32)p[3] << 24);
}

/* Returns the address of a ready RX buffer if there is one, otherwise 0.
 * Order logic of the driver's XEmacLite_Recv: first the "next" buffer; if it is
 * empty (and ping-pong is present) the other buffer, in which case the order does not change. */
static UINTPTR rx_ready(void)
{
    UINTPTR b = EmacBase + NextRx;
    if (XEmacLite_GetRxStatus(b) & XEL_RSR_RECV_DONE_MASK) {
        if (RxPingPong)
            NextRx ^= XEL_BUFFER_OFFSET;
        return b;
    }
    if (!RxPingPong)
        return 0;
    b ^= XEL_BUFFER_OFFSET;
    if (XEmacLite_GetRxStatus(b) & XEL_RSR_RECV_DONE_MASK)
        return b;
    return 0;
}

/* Give the buffer back to the MAC (same as the driver: only clear the DONE bit). */
static inline void rx_release(UINTPTR b)
{
    u32 r = XEmacLite_GetRxStatus(b);
    XEmacLite_SetRxStatus(b, r & ~XEL_RSR_RECV_DONE_MASK);
}

static void crc32_init(void)
{
    for (u32 i = 0; i < 256; i++) {
        u32 c = i;
        for (int k = 0; k < 8; k++)
            c = (c & 1u) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
        CrcTable[i] = c;
    }
}

/* Same as zlib.crc32. */
static u32 crc32_mem(const volatile u8 *p, u32 n)
{
    u32 c = 0xFFFFFFFFu;
    while (n--)
        c = CrcTable[(c ^ *p++) & 0xFFu] ^ (c >> 8);
    return c ^ 0xFFFFFFFFu;
}

/* DDR3 access test at startup. 64 KB is written (overflowing the 16 KB D-cache,
 * so lines are written back to DDR3), then read from the start (lines not in the
 * cache come from DDR3). If DDR3 is not accessible (e.g. no MIG calibration) the
 * CPU hangs here and only the "DDR3 test..." line is shown. */
static int ddr_check(void)
{
    volatile u32 *p = (volatile u32 *)DDR_BASE;
    const u32 n = (64u * 1024u) / 4u;
    xil_printf("DDR3 test (0x%08x, 64 KB)...\r\n", (u32)DDR_BASE);
    for (u32 i = 0; i < n; i++)
        p[i] = 0xA5000000u ^ (i * 2654435761u);
    u32 err = 0;
    for (u32 i = 0; i < n; i++)
        if (p[i] != (0xA5000000u ^ (i * 2654435761u)))
            err++;
    xil_printf("DDR3 test: %s (errors=%d)\r\n", err ? "ERROR" : "OK", err);
    return err ? XST_FAILURE : XST_SUCCESS;
}

/* xil_printf does not support 64 bit. */
static void print_u64(uint64_t v)
{
    char buf[21];
    int i = 20;
    buf[i] = '\0';
    do { buf[--i] = (char)('0' + (v % 10u)); v /= 10u; } while (v && i > 0);
    xil_printf("%s", &buf[i]);
}

/* ------------------------------------------------------------------------- */

typedef struct {
    u32 nframes, size;
    u32 received;               /* accepted frames */
    u32 lost;                   /* counted from sequence gaps */
    u32 out_of_order;           /* seq smaller than expected */
    u32 other;                  /* not ours (ARP, other port, etc.) */
    u32 n_not_ipv4, n_not_v4hdr, n_not_udp, n_wrong_port;   /* breakdown of "other" */
    u32 n_seen;                 /* all frames detected as ready */
    u32 n_bad_len, n_bad_magic, n_bad_first;               /* breakdown of "bad" */
    u32 gap1, gap2, gap3p;      /* loss groups: 1, 2, >=3 consecutive frames */
    u32 both_full;              /* the other buffer was also full at acceptance */
    u32 ia_min;                 /* shortest interval between consecutive accepted frames (cycles) */
    u32 ia_short;               /* intervals shorter than the processing time (frame_cyc_max) */
    u32 ia_max;                 /* longest interval (cycles) */
    u32 ia_h[5];                /* interval histogram: <300us, 300-600, 600-1000, 1000-2000, >=2000 */
    uint64_t t_prev;            /* time of the previous acceptance */
    u32 bad;                    /* malformed / out of range */
    u32 header_mismatch;        /* nframes/size does not match the first frame */
    uint64_t hdr_cyc_sum;       /* reading the 15-word header */
    uint64_t copy_cyc_sum;      /* copying the payload Ethernet Lite -> DDR3 */
    u32 frame_cyc_max;          /* ready detection -> buffer release, longest */
    uint64_t t_first, t_last;
} Stats;

static void run_one_test(void)
{
    Stats s = {0};
    u32 expected = 0;
    int started = 0;
    u32 hw[HDR_WORDS];
    const u8 *f = (const u8 *)hw;
    const uint64_t idle_cyc = (uint64_t)IDLE_TIMEOUT_S * CPU_HZ;
    uint64_t t_status = cycles64();
    int dumped = 0;

    xil_printf("READY (port %d, payload %d)\r\n", UDP_PORT, PAYLOAD);
    xil_printf("RSR ping=0x%08x pong=0x%08x\r\n",
               XEmacLite_GetRxStatus(EmacBase),
               XEmacLite_GetRxStatus(EmacBase + XEL_BUFFER_OFFSET));

    for (;;) {
        UINTPTR b = rx_ready();
        uint64_t t0 = cycles64();

        if (b == 0) {
            if (started && (t0 - s.t_last) > idle_cyc)
                break;                         /* in case the last frame was lost */
            /* A status line once per second before the test starts. Not printed
             * during the test: one line stalls the CPU for ~50 ms at 9600 baud. */
            if (!started && (t0 - t_status) > CPU_HZ) {
                t_status = t0;
                xil_printf("waiting: seen=%d other=%d (not_ipv4=%d not_v4hdr=%d "
                           "not_udp=%d wrong_port=%d) bad=%d\r\n",
                           s.n_seen, s.other, s.n_not_ipv4, s.n_not_v4hdr,
                           s.n_not_udp, s.n_wrong_port, s.bad);
            }
            continue;
        }
        s.n_seen++;

        /* --- read the headers (15 words) --- */
        volatile const u32 *rb = (volatile const u32 *)(b + XEL_RXBUFF_OFFSET);
        for (u32 i = 0; i < HDR_WORDS; i++)
            hw[i] = rb[i];
        uint64_t t1 = cycles64();

        {
            int why = 0;
            if (rd16be(f + ETH_TYPE_OFS) != 0x0800u)        { s.n_not_ipv4++;   why = 1; }
            else if (f[IP_OFS] != 0x45u)                    { s.n_not_v4hdr++;  why = 2; }
            else if (f[IP_OFS + 9] != 17u)                  { s.n_not_udp++;    why = 3; }
            else if (rd16be(f + UDP_OFS + 2) != UDP_PORT)   { s.n_wrong_port++; why = 4; }
            if (why) {
                s.other++;
                /* Diagnostics: before the test starts, the header bytes of the
                 * first frame that is IPv4 but rejected (skip expected traffic like ARP). */
                if (!started && !dumped && why >= 2) {
                    dumped = 1;
                    xil_printf("first rejected frame (reason=%d), first 48 bytes:\r\n", why);
                    for (u32 i = 0; i < 48u; i++)
                        xil_printf("%02x%s", f[i], ((i & 15u) == 15u) ? "\r\n" : " ");
                }
                rx_release(b);
                continue;
            }
        }
        u32 udp_len = rd16be(f + UDP_OFS + 4);
        if (udp_len < 8u + HDR_SIZE || udp_len > 8u + HDR_SIZE + PAYLOAD) {
            s.bad++; s.n_bad_len++;
            if (!started && s.n_bad_len == 1u)
                xil_printf("bad: udp_len=%d\r\n", udp_len);
            rx_release(b);
            continue;
        }
        if (rd32le(f + DATA_OFS) != MAGIC) {
            s.bad++; s.n_bad_magic++;
            if (!started && s.n_bad_magic == 1u)
                xil_printf("bad: magic=0x%08x\r\n", rd32le(f + DATA_OFS));
            rx_release(b);
            continue;
        }
        u32 seq     = rd32le(f + DATA_OFS + 4);
        u32 nframes = rd32le(f + DATA_OFS + 8);
        u32 size    = rd32le(f + DATA_OFS + 12);
        u32 plen    = udp_len - 8u - HDR_SIZE;

        if (!started) {
            if (size == 0 || size > DDR_MAX_BYTES ||
                nframes != (size + PAYLOAD - 1u) / PAYLOAD) {
                s.bad++; s.n_bad_first++;
                if (s.n_bad_first == 1u)
                    xil_printf("bad: first header size=%d nframes=%d\r\n", size, nframes);
                rx_release(b);
                continue;
            }
            started   = 1;
            s.nframes = nframes;
            s.size    = size;
            s.t_first = t0;
        } else if (nframes != s.nframes || size != s.size) {
            s.header_mismatch++;
            rx_release(b);
            continue;
        }

        if (seq >= s.nframes || (uint64_t)seq * PAYLOAD + plen > s.size) {
            s.bad++;
            rx_release(b);
            continue;
        }
        s.t_last = t0;

        if (seq == expected) {
            expected++;
        } else if (seq > expected) {
            u32 g = seq - expected;
            s.lost += g;
            if (g == 1u) s.gap1++; else if (g == 2u) s.gap2++; else s.gap3p++;
            expected = seq + 1u;
        } else {
            s.out_of_order++;
        }

        /* --- diagnostics: arrival interval and state of the other buffer --- */
        if (RxPingPong &&
            (XEmacLite_GetRxStatus(b ^ XEL_BUFFER_OFFSET) & XEL_RSR_RECV_DONE_MASK))
            s.both_full++;
        if (s.received > 0) {
            u32 ia = (u32)(t0 - s.t_prev);
            if (s.ia_min == 0 || ia < s.ia_min) s.ia_min = ia;
            if (ia < 23000u) s.ia_short++;   /* below the processing time (~23.7k) */
            if (ia > s.ia_max) s.ia_max = ia;
            uint64_t ia_us = ((uint64_t)ia * 1000000ull) / CPU_HZ;
            s.ia_h[ia_us < 300u ? 0 : ia_us < 600u ? 1 : ia_us < 1000u ? 2 :
                   ia_us < 2000u ? 3 : 4]++;
        }
        s.t_prev = t0;

        /* --- payload: Ethernet Lite buffer -> DDR3, word by word --- */
        volatile u32 *dst = (volatile u32 *)(DDR_BASE + seq * PAYLOAD);
        volatile const u32 *src = rb + HDR_WORDS;
        u32 nw = (plen + 3u) / 4u;
        for (u32 i = 0; i < nw; i++)
            dst[i] = src[i];
        rx_release(b);
        uint64_t t2 = cycles64();

        s.received++;
        s.hdr_cyc_sum  += (t1 - t0);
        s.copy_cyc_sum += (t2 - t1);
        u32 fc = (u32)(t2 - t0);
        if (fc > s.frame_cyc_max)
            s.frame_cyc_max = fc;

        if (seq == s.nframes - 1u)
            break;                             /* the last frame arrived */
    }

    /* --- results --- */
    uint64_t dt = s.t_last - s.t_first;        /* first -> last accepted frame */
    uint64_t us = (dt * 1000000ull) / CPU_HZ;
    uint64_t bytes_ok = (uint64_t)s.received * PAYLOAD;   /* approximate */
    u32 missing = s.nframes - s.received;

    xil_printf("---- RESULT ----\r\n");
    xil_printf("nframes=%d size=%d\r\n", s.nframes, s.size);
    xil_printf("received=%d missing=%d lost_gaps=%d out_of_order=%d\r\n",
               s.received, missing, s.lost, s.out_of_order);
    xil_printf("other=%d bad=%d header_mismatch=%d seen=%d\r\n",
               s.other, s.bad, s.header_mismatch, s.n_seen);
    xil_printf("duration_us="); print_u64(us);
    if (us > 0) {
        xil_printf(" rate_KB_s="); print_u64(bytes_ok * 1000ull / us);
    }
    xil_printf("\r\n");
    if (s.received > 0) {
        xil_printf("avg_hdr_cyc="); print_u64(s.hdr_cyc_sum / s.received);
        xil_printf(" avg_copy_cyc="); print_u64(s.copy_cyc_sum / s.received);
        xil_printf(" max_frame_cyc=%d\r\n", s.frame_cyc_max);
        xil_printf("loss_groups: 1=%d 2=%d 3+=%d  both_full=%d\r\n",
                   s.gap1, s.gap2, s.gap3p, s.both_full);
        xil_printf("arrival_interval_min_us=");
        print_u64(((uint64_t)s.ia_min * 1000000ull) / CPU_HZ);
        xil_printf(" max_us=");
        print_u64(((uint64_t)s.ia_max * 1000000ull) / CPU_HZ);
        xil_printf("\r\narrival_hist_us: <300=%d 300-600=%d 600-1000=%d 1000-2000=%d >=2000=%d\r\n",
                   s.ia_h[0], s.ia_h[1], s.ia_h[2], s.ia_h[3], s.ia_h[4]);
    }

    if (missing == 0 && s.bad == 0 && s.out_of_order == 0) {
        uint64_t k0 = cycles64();
        u32 crc = crc32_mem((const volatile u8 *)DDR_BASE, s.size);
        uint64_t k1 = cycles64();
        xil_printf("crc32=0x%08x (crc_ms=", crc);
        print_u64(((k1 - k0) * 1000ull) / CPU_HZ);
        xil_printf(")\r\n");
    } else {
        xil_printf("crc32 not computed (missing/bad frames present)\r\n");
    }
    xil_printf("---------------\r\n");
}

int main(void)
{
    XEmacLite_Config *cfg = XEmacLite_LookupConfig(EMAC_ID);
    if (cfg == NULL) {
        xil_printf("LookupConfig error\r\n");
        return XST_FAILURE;
    }
    if (XEmacLite_CfgInitialize(&Emac, cfg, cfg->BaseAddress) != XST_SUCCESS) {
        xil_printf("CfgInitialize error\r\n");
        return XST_FAILURE;
    }
    XEmacLite_SetMacAddress(&Emac, LocalMac);

    EmacBase   = cfg->BaseAddress;
    RxPingPong = cfg->RxPingPong;

    xil_printf("\r\nudp_rx_test: CPU_HZ=");
    print_u64(CPU_HZ);
    xil_printf(" base=0x%08x RxPingPong=%d TxPingPong=%d\r\n",
               (u32)EmacBase, cfg->RxPingPong, cfg->TxPingPong);

    crc32_init();

    if (ddr_check() != XST_SUCCESS)
        return XST_FAILURE;

    for (;;) {
        XEmacLite_FlushReceive(&Emac);
        NextRx = 0;
        run_one_test();
#ifdef HOST_SIM
        break;
#endif
    }
    return 0;
}

/*
 * eth_load.c  -  File loader into DDR3 over Ethernet (polled, bare-metal)
 *
 * Protocol (UDP, port 50000, all fields little-endian):
 *
 *   PC -> board  DATA : magic "LLD1" | session | seq | nframes | size | u16 pad | payload
 *                       payload is PAYLOAD (1448) bytes; may be shorter in the last frame.
 *                       The payload is written to address DDR_BASE + seq*PAYLOAD.
 *   PC -> board  QUERY: magic "LLQ1" | session | nframes | size
 *   board -> PC  NACK : magic "LLN1" | session | total_missing | u16 idx | u16 flags(bit0=last)
 *                       | u16 count | u16 pad | count x u32 seq
 *                       At most NACK_MAX_PKTS packets per QUERY; the list holds the first missing frames.
 *   board -> PC  DONE : magic "LLF1" | session | size | crc32 | crc_ms | uniq | dup | queries
 *                       Sent once nothing is missing, after the CRC32 has been computed.
 *
 * Flow: PC sends all frames -> QUERY -> board reports missing frames -> PC
 * resends only the missing ones -> ... -> 0 missing -> board computes CRC32 -> DONE.
 *
 * Receiving is done without the driver's XEmacLite_Recv function (see
 * udp_rx_test.c: __LITTLE_ENDIAN__ issue, double copy). For sending, the driver's
 * XEmacLite_Send function is used (the length is supplied by software, no
 * endian issue).
 *
 * The board's IP address is not configured: replies are built using the
 * destination IP and the source MAC/IP/port of the QUERY frame (no ARP needed;
 * a static neighbor entry on the PC is enough).
 *
 * Assumptions: CPU is little-endian (RISC-V), IPv4 header has no options (IHL=5).
 */

#include <stdint.h>
#include "xparameters.h"
#include "xil_types.h"
#include "xstatus.h"
#include "xil_printf.h"
#include "xemaclite.h"
#include "xemaclite_l.h"
#include "xil_cache.h"
#include "model_record.h"   /* load record + CRC32 (shared with model_check.c) */

/* ============================ SETTINGS =================================== */

static u8 LocalMac[6] = { 0x00, 0x0A, 0x35, 0x02, 0x22, 0x5E };

#ifdef XPAR_CPU_CORE_CLOCK_FREQ_HZ
#define CPU_HZ        ((uint64_t)XPAR_CPU_CORE_CLOCK_FREQ_HZ)
#else
#define CPU_HZ        90909090ull   /* compare with xparameters.h */
#endif

#define UDP_PORT      50000u
#define PAYLOAD       1448u         /* multiple of 4; UDP data = 22 + 1448 = 1470 */
#ifndef DDR_BASE
#define DDR_BASE      0x80000000u
#endif
#define DDR_MAX_BYTES 0x0F000000u   /* data area: 240 MB */
#define BITMAP_ADDR   (DDR_BASE + DDR_MAX_BYTES)   /* bitmap of received frames */
#define NACK_PER_PKT  360u
#define NACK_MAX_PKTS 8u

#ifdef SDT
#define EMAC_ID       XPAR_XEMACLITE_0_BASEADDR
#else
#define EMAC_ID       XPAR_EMACLITE_0_DEVICE_ID
#endif

/* ========================================================================= */

#define MAGIC_DATA    0x31444C4Cu   /* "LLD1" */
#define MAGIC_QUERY   0x31514C4Cu   /* "LLQ1" */
#define MAGIC_NACK    0x314E4C4Cu   /* "LLN1" */
#define MAGIC_DONE    0x31464C4Cu   /* "LLF1" */

#define DATA_HDR      22u
#define ETH_TYPE_OFS  12u
#define IP_OFS        14u
#define UDP_OFS       34u
#define D_OFS         42u           /* start of the UDP data area */
#define HDR_WORDS     16u           /* 64 bytes: all headers (DATA payload starts at 64) */
#define MAX_FRAMES    ((DDR_MAX_BYTES + PAYLOAD - 1u) / PAYLOAD)

static XEmacLite Emac;
static UINTPTR EmacBase;
static int RxPingPong;
static u32 NextRx;
static u32 TxBuf[1536 / 4];

typedef struct {
    int      active;
    u32      id, nframes, size;
    u32      uniq, dup, data_frames, queries;
    u32      other, bad;
    int      crc_done;
    int      announce;          /* session line not printed yet (printed on query) */
    u32      crc, crc_ms;
    uint64_t t_first, t_last;
    uint64_t data_cyc_sum;
    u32      data_cyc_max;
} Session;

static Session S;

/* ------------------------------------------------------------------------- */

#ifdef HOST_SIM
uint64_t cycles64(void);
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
static inline void wr16be(u8 *p, u32 v) { p[0] = (u8)(v >> 8); p[1] = (u8)v; }
static inline void wr16le(u8 *p, u32 v) { p[0] = (u8)v; p[1] = (u8)(v >> 8); }
static inline void wr32le(u8 *p, u32 v)
{
    p[0] = (u8)v; p[1] = (u8)(v >> 8); p[2] = (u8)(v >> 16); p[3] = (u8)(v >> 24);
}

static void print_u64(uint64_t v)
{
    char buf[21];
    int i = 20;
    buf[i] = '\0';
    do { buf[--i] = (char)('0' + (v % 10u)); v /= 10u; } while (v && i > 0);
    xil_printf("%s", &buf[i]);
}

/* ---------------------------- RX buffers --------------------------------- */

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
    b = EmacBase + (NextRx ^ XEL_BUFFER_OFFSET);     /* the other buffer */
    if (XEmacLite_GetRxStatus(b) & XEL_RSR_RECV_DONE_MASK)
        return b;
    return 0;
}

static inline void rx_release(UINTPTR b)
{
    u32 r = XEmacLite_GetRxStatus(b);
    XEmacLite_SetRxStatus(b, r & ~XEL_RSR_RECV_DONE_MASK);
}

/* ------------------------------- Sending --------------------------------- */

static u32 ip_csum(const u8 *h)
{
    u32 s = 0;
    for (u32 i = 0; i < 20u; i += 2u)
        s += rd16be(h + i);
    while (s >> 16)
        s = (s & 0xFFFFu) + (s >> 16);
    return (~s) & 0xFFFFu;
}

/* q: headers of the frame being answered (MAC/IP/port are taken from here).
 * data: UDP data area (dlen bytes). */
static void udp_reply(const u8 *q, const u8 *data, u32 dlen)
{
    u8 *f = (u8 *)TxBuf;
    u32 i;

    for (i = 0; i < 6u; i++) f[i] = q[6u + i];        /* destination MAC = requester's MAC */
    for (i = 0; i < 6u; i++) f[6u + i] = LocalMac[i];
    wr16be(f + 12, 0x0800u);

    u8 *ip = f + IP_OFS;
    ip[0] = 0x45u; ip[1] = 0;
    wr16be(ip + 2, 20u + 8u + dlen);
    wr16be(ip + 4, 0); wr16be(ip + 6, 0x4000u);       /* DF */
    ip[8] = 64u; ip[9] = 17u; wr16be(ip + 10, 0);
    for (i = 0; i < 4u; i++) ip[12u + i] = q[IP_OFS + 16u + i];   /* source = query's destination IP */
    for (i = 0; i < 4u; i++) ip[16u + i] = q[IP_OFS + 12u + i];   /* destination = query's source IP */
    wr16be(ip + 10, ip_csum(ip));

    u8 *u = f + UDP_OFS;
    wr16be(u + 0, UDP_PORT);
    wr16be(u + 2, rd16be(q + UDP_OFS));               /* query's source port */
    wr16be(u + 4, 8u + dlen);
    wr16be(u + 6, 0);                                 /* in IPv4, UDP checksum 0 = none */

    for (i = 0; i < dlen; i++) f[D_OFS + i] = data[i];

    u32 len = D_OFS + dlen;
    while (len < 60u) f[len++] = 0;                   /* minimum Ethernet frame */

    uint64_t t0 = cycles64();
    while (XEmacLite_Send(&Emac, f, len) != XST_SUCCESS) {
        if (cycles64() - t0 > CPU_HZ / 10u) {         /* 100 ms */
            xil_printf("TX timeout\r\n");
            return;
        }
    }
}

/* ------------------------------- Session --------------------------------- */

static int session_start(u32 id, u32 nframes, u32 size)
{
    if (size == 0 || size > DDR_MAX_BYTES ||
        nframes != (size + PAYLOAD - 1u) / PAYLOAD || nframes > MAX_FRAMES)
        return 0;
    Session z = {0};
    S = z;
    S.active = 1; S.id = id; S.nframes = nframes; S.size = size;
    volatile u32 *bm = (volatile u32 *)BITMAP_ADDR;
    for (u32 i = 0; i < (nframes + 31u) / 32u; i++)
        bm[i] = 0;
    /* The model in DDR3 is about to change: the old load record is no longer valid. */
    mr_invalidate();
    /* The UART line is NOT printed here: on the first data frame it would stall
     * the CPU for ~47 ms at 9600 baud, losing ~100 frames. It is printed on query. */
    S.announce = 1;
    return 1;
}

static void handle_data(UINTPTR b, const u8 *f, u32 udp_len, uint64_t t0)
{
    u32 id      = rd32le(f + D_OFS + 4);
    u32 seq     = rd32le(f + D_OFS + 8);
    u32 nframes = rd32le(f + D_OFS + 12);
    u32 size    = rd32le(f + D_OFS + 16);
    u32 plen    = udp_len - 8u - DATA_HDR;

    if (!S.active || id != S.id) {
        if (!session_start(id, nframes, size)) { S.bad++; return; }
    } else if (nframes != S.nframes || size != S.size) {
        S.bad++; return;
    }
    if (seq >= S.nframes || (uint64_t)seq * PAYLOAD + plen > S.size ||
        (seq != S.nframes - 1u && plen != PAYLOAD)) {
        S.bad++; return;
    }

    if (S.data_frames == 0) S.t_first = t0;
    S.t_last = t0;
    S.data_frames++;

    volatile u32 *dst = (volatile u32 *)(DDR_BASE + seq * PAYLOAD);
    volatile const u32 *src = (volatile const u32 *)(b + XEL_RXBUFF_OFFSET) + HDR_WORDS;
    u32 nw = (plen + 3u) / 4u;
    for (u32 i = 0; i < nw; i++)
        dst[i] = src[i];

    volatile u32 *bm = (volatile u32 *)BITMAP_ADDR;
    u32 m = 1u << (seq & 31u);
    u32 w = bm[seq >> 5];
    if (w & m) {
        S.dup++;
    } else {
        bm[seq >> 5] = w | m;
        S.uniq++;
        S.crc_done = 0;     /* new data arrived; the CRC (if any) is invalid */
    }
}

static void send_done(const u8 *q)
{
    u8 d[32];
    wr32le(d + 0,  MAGIC_DONE);
    wr32le(d + 4,  S.id);
    wr32le(d + 8,  S.size);
    wr32le(d + 12, S.crc);
    wr32le(d + 16, S.crc_ms);
    wr32le(d + 20, S.uniq);
    wr32le(d + 24, S.dup);
    wr32le(d + 28, S.queries);
    udp_reply(q, d, sizeof d);
}

static void handle_query(const u8 *f)
{
    u32 id      = rd32le(f + D_OFS + 4);
    u32 nframes = rd32le(f + D_OFS + 8);
    u32 size    = rd32le(f + D_OFS + 12);

    if (!S.active || id != S.id) {
        if (!session_start(id, nframes, size)) { S.bad++; return; }
    }
    S.queries++;

    /* Count the missing frames and collect the first NACK_PER_PKT*NACK_MAX_PKTS of them. */
    static u32 list[NACK_PER_PKT * NACK_MAX_PKTS];
    u32 total = 0, n = 0;
    volatile u32 *bm = (volatile u32 *)BITMAP_ADDR;
    u32 words = (S.nframes + 31u) / 32u;
    for (u32 wi = 0; wi < words; wi++) {
        u32 w = bm[wi];
        if (wi == words - 1u && (S.nframes & 31u))
            w |= ~((1u << (S.nframes & 31u)) - 1u);    /* excess bits in the last word */
        if (w == 0xFFFFFFFFu)
            continue;
        for (u32 k = 0; k < 32u; k++) {
            if (!(w & (1u << k))) {
                total++;
                if (n < NACK_PER_PKT * NACK_MAX_PKTS)
                    list[n++] = wi * 32u + k;
            }
        }
    }

    /* UART: printed while the PC waits for the reply (not during the transfer). */
    if (S.announce) {
        S.announce = 0;
        xil_printf("session 0x%08x: size=%d nframes=%d\r\n", S.id, S.size, S.nframes);
    }
    xil_printf("Q%d missing=%d uniq=%d dup=%d\r\n", S.queries, total, S.uniq, S.dup);

    /* NACK packets */
    static u8 d[20 + 4 * NACK_PER_PKT];
    u32 npk = (n + NACK_PER_PKT - 1u) / NACK_PER_PKT;
    if (npk == 0) npk = 1;                            /* 0 missing: a single packet with an empty list */
    for (u32 p = 0; p < npk; p++) {
        u32 c = n - p * NACK_PER_PKT;
        if (c > NACK_PER_PKT) c = NACK_PER_PKT;
        if (n == 0) c = 0;
        wr32le(d + 0, MAGIC_NACK);
        wr32le(d + 4, S.id);
        wr32le(d + 8, total);
        wr16le(d + 12, p);
        wr16le(d + 14, (p == npk - 1u) ? 1u : 0u);
        wr16le(d + 16, c);
        wr16le(d + 18, 0);
        for (u32 i = 0; i < c; i++)
            wr32le(d + 20 + 4 * i, list[p * NACK_PER_PKT + i]);
        udp_reply(f, d, 20u + 4u * c);
    }

    if (total == 0) {
        if (!S.crc_done) {
            /* First flush the D-cache to DDR3 (write-back + invalidate). This way
             * (1) the last written data does not stay in the cache, so it is not
             *     lost after a processor reset or loading a new ELF,
             * (2) the CRC below is read from DDR3 itself, not from the cache. */
            Xil_DCacheFlush();
            xil_printf("computing CRC32 (%d bytes, from DDR3)...\r\n", S.size);
            uint64_t k0 = cycles64();
            S.crc = mr_crc32((const volatile u8 *)DDR_BASE, S.size);
            S.crc_ms = (u32)(((cycles64() - k0) * 1000ull) / CPU_HZ);
            S.crc_done = 1;
            /* Load record: another application reads this after a reset. */
            mr_write((u32)DDR_BASE, S.size, S.crc, S.id);
            xil_printf("load record written (0x%08x)\r\n", (u32)MR_ADDR);

            uint64_t dt = S.t_last - S.t_first;
            xil_printf("---- DONE ----\r\n");
            xil_printf("size=%d crc32=0x%08x crc_ms=%d\r\n", S.size, S.crc, S.crc_ms);
            xil_printf("data_frames=%d uniq=%d dup=%d queries=%d other=%d bad=%d\r\n",
                       S.data_frames, S.uniq, S.dup, S.queries, S.other, S.bad);
            xil_printf("first->last data frame ms=");
            print_u64((dt * 1000ull) / CPU_HZ);
            if (S.data_frames) {
                xil_printf(" avg_data_cyc=");
                print_u64(S.data_cyc_sum / S.data_frames);
                xil_printf(" max_data_cyc=%d", S.data_cyc_max);
            }
            xil_printf("\r\n---------------\r\n");
        }
        send_done(f);
    }
}

/* ------------------------------------------------------------------------- */

static void loop(void)
{
    u32 hw[HDR_WORDS];
    const u8 *f = (const u8 *)hw;

    xil_printf("READY (port %d, payload %d)\r\n", UDP_PORT, PAYLOAD);

    for (;;) {
        UINTPTR b = rx_ready();
        if (b == 0)
            continue;
        uint64_t t0 = cycles64();

        volatile const u32 *rb = (volatile const u32 *)(b + XEL_RXBUFF_OFFSET);
        for (u32 i = 0; i < HDR_WORDS; i++)
            hw[i] = rb[i];

        if (rd16be(f + ETH_TYPE_OFS) != 0x0800u || f[IP_OFS] != 0x45u ||
            f[IP_OFS + 9] != 17u || rd16be(f + UDP_OFS + 2) != UDP_PORT) {
            S.other++;
            rx_release(b);
            continue;
        }
        u32 udp_len = rd16be(f + UDP_OFS + 4);
        u32 magic   = (udp_len >= 12u) ? rd32le(f + D_OFS) : 0;

        if (magic == MAGIC_DATA && udp_len > 8u + DATA_HDR &&
            udp_len <= 8u + DATA_HDR + PAYLOAD) {
            handle_data(b, f, udp_len, t0);
            rx_release(b);
            u32 c = (u32)(cycles64() - t0);
            S.data_cyc_sum += c;
            if (c > S.data_cyc_max) S.data_cyc_max = c;
        } else if (magic == MAGIC_QUERY && udp_len >= 8u + 16u) {
            /* The headers are in hw[]; release the buffer first so that both
             * buffers are free for frames arriving while we reply. */
            rx_release(b);
            handle_query(f);
        } else {
            S.bad++;
            rx_release(b);
        }
    }
}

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

int main(void)
{
    XEmacLite_Config *cfg = XEmacLite_LookupConfig(EMAC_ID);
    if (cfg == NULL) { xil_printf("LookupConfig error\r\n"); return XST_FAILURE; }
    if (XEmacLite_CfgInitialize(&Emac, cfg, cfg->BaseAddress) != XST_SUCCESS) {
        xil_printf("CfgInitialize error\r\n"); return XST_FAILURE;
    }
    XEmacLite_SetMacAddress(&Emac, LocalMac);
    EmacBase   = cfg->BaseAddress;
    RxPingPong = cfg->RxPingPong;

    xil_printf("\r\neth_load: CPU_HZ=");
    print_u64(CPU_HZ);
    xil_printf(" base=0x%08x RxPingPong=%d TxPingPong=%d\r\n",
               (u32)EmacBase, cfg->RxPingPong, cfg->TxPingPong);

    mr_crc32_init();
    /* The DDR3 test corrupts the first 64 KB of the model: invalidate the old record first. */
    mr_invalidate();
    if (ddr_check() != XST_SUCCESS)
        return XST_FAILURE;

    XEmacLite_FlushReceive(&Emac);
    NextRx = 0;
    loop();
    return 0;
}

/*
 * model_record.h  -  "Load record" and CRC32 for the model in DDR3.
 *
 * eth_load.c writes this record after loading the model into DDR3 and verifying it.
 * Another application (model_check.c, later the inference runtime) reads the
 * record after a processor reset to determine whether a valid model is present
 * in DDR3; optionally it recomputes the CRC32 to verify it.
 *
 * The record lies outside the model area, at the start of the last 4 KB of DDR3:
 *   MR_ADDR = 0x8FFFF000 (end of the 256 MB MIG region - 4 KB)
 * Fields (u32, little-endian): magic, version, base, size, crc32, session,
 *   reserved, rec_crc (CRC32 of the preceding 7 words).
 *
 * Assumptions: CPU is little-endian (RISC-V); data at a 4-byte aligned address.
 */
#ifndef MODEL_RECORD_H
#define MODEL_RECORD_H

#include <stdint.h>
#include "xil_types.h"
#include "xil_cache.h"

#ifndef MR_ADDR
#define MR_ADDR        0x8FFFF000u
#endif
#define MR_MAGIC       0x4345524Du    /* "MREC" */
#define MR_VERSION     1u

typedef struct {
    u32 magic, version, base, size, crc32, session, reserved, rec_crc;
} ModelRecord;

/* ------------------------------- CRC32 -----------------------------------
 * Same as zlib.crc32. Slicing-by-4, tables are 4 KB. */
static u32 MrCrcT[4][256];
static int MrCrcReady;

/* Builds the tables. Calling it is optional: the CRC functions call it themselves if needed. */
static inline void mr_crc32_init(void)
{
    if (MrCrcReady)
        return;
    for (u32 i = 0; i < 256; i++) {
        u32 c = i;
        for (int k = 0; k < 8; k++)
            c = (c & 1u) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
        MrCrcT[0][i] = c;
    }
    for (u32 i = 0; i < 256; i++)
        for (u32 t = 1; t < 4; t++)
            MrCrcT[t][i] = (MrCrcT[t - 1][i] >> 8) ^ MrCrcT[0][MrCrcT[t - 1][i] & 0xFFu];
    MrCrcReady = 1;
}

/* Resumable form: crc = mr_crc32_update(crc, p, n); initial value 0. */
static inline u32 mr_crc32_update(u32 crc, const volatile u8 *p, u32 n)
{
    mr_crc32_init();
    u32 c = crc ^ 0xFFFFFFFFu;
    u32 lead = (u32)((4u - ((uintptr_t)p & 3u)) & 3u);
    if (lead > n) lead = n;
    for (u32 i = 0; i < lead; i++)
        c = MrCrcT[0][(c ^ *p++) & 0xFFu] ^ (c >> 8);
    n -= lead;
    const volatile u32 *w = (const volatile u32 *)p;
    u32 nw = n / 4u;
    for (u32 i = 0; i < nw; i++) {
        c ^= w[i];
        c = MrCrcT[3][c & 0xFFu] ^ MrCrcT[2][(c >> 8) & 0xFFu] ^
            MrCrcT[1][(c >> 16) & 0xFFu] ^ MrCrcT[0][c >> 24];
    }
    p += nw * 4u;
    for (u32 i = 0; i < (n & 3u); i++)
        c = MrCrcT[0][(c ^ *p++) & 0xFFu] ^ (c >> 8);
    return c ^ 0xFFFFFFFFu;
}

static inline u32 mr_crc32(const volatile u8 *p, u32 n)
{
    return mr_crc32_update(0, p, n);
}

/* ------------------------------- Record ---------------------------------- */

static inline u32 mr_rec_crc(const ModelRecord *r)
{
    return mr_crc32((const volatile u8 *)r, 7u * 4u);
}

/* Write the record and flush it all the way to DDR3 (so it does not stay in the cache). */
static inline void mr_write(u32 base, u32 size, u32 crc, u32 session)
{
    ModelRecord r;
    r.magic = MR_MAGIC; r.version = MR_VERSION; r.base = base; r.size = size;
    r.crc32 = crc; r.session = session; r.reserved = 0;
    r.rec_crc = mr_rec_crc(&r);
    volatile u32 *d = (volatile u32 *)(uintptr_t)MR_ADDR;
    const u32 *s = (const u32 *)&r;
    for (u32 i = 0; i < 8u; i++)
        d[i] = s[i];
    Xil_DCacheFlushRange((UINTPTR)MR_ADDR, sizeof r);
}

/* Invalidate the record (call this first if the model in DDR3 is about to change). */
static inline void mr_invalidate(void)
{
    volatile u32 *d = (volatile u32 *)(uintptr_t)MR_ADDR;
    for (u32 i = 0; i < 8u; i++)
        d[i] = 0;
    Xil_DCacheFlushRange((UINTPTR)MR_ADDR, sizeof(ModelRecord));
}

/* 0: valid record; <0: missing/corrupt. */
static inline int mr_read(ModelRecord *out)
{
    const volatile u32 *d = (const volatile u32 *)(uintptr_t)MR_ADDR;
    u32 *o = (u32 *)out;
    for (u32 i = 0; i < 8u; i++)
        o[i] = d[i];
    if (out->magic != MR_MAGIC)     return -1;
    if (out->version != MR_VERSION) return -2;
    if (out->rec_crc != mr_rec_crc(out)) return -3;
    return 0;
}

#endif /* MODEL_RECORD_H */

/*
 * model_check.c  -  Reads the load record of the model in DDR3 and verifies it with CRC32.
 *
 * Purpose: prove that DDR3 contents are preserved in the flow
 * "load with eth_load -> reset the processor -> run another ELF".
 *
 * Usage (WITHOUT reprogramming the FPGA, WITHOUT resetting the system):
 *   1. While eth_load.elf is running, load the model from the PC with eth_load.py
 *      ("RESULT: SUCCESS" should appear, and "load record written" on the board).
 *   2. XSDB:  stop ; rst -processor ; dow model_check.elf ; con
 *   3. Expect "MODEL VERIFIED" and crc32=0xf2892ec0 (stories15M.bin) on the UART.
 *
 * This program does not write to DDR3. At startup it invalidates the D-cache so
 * that the CRC is read from DDR3 itself, not from stale lines possibly left in the cache.
 */

#include <stdint.h>
#include "xparameters.h"
#include "xil_types.h"
#include "xil_printf.h"
#include "xil_cache.h"
#include "model_record.h"

#ifdef XPAR_CPU_CORE_CLOCK_FREQ_HZ
#define CPU_HZ        ((uint64_t)XPAR_CPU_CORE_CLOCK_FREQ_HZ)
#else
#define CPU_HZ        90909090ull   /* compare with xparameters.h */
#endif

#ifndef DDR_BASE
#define DDR_BASE      0x80000000u
#endif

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

int main(void)
{
    ModelRecord r;

    xil_printf("\r\nmodel_check: record address 0x%08x\r\n", (u32)MR_ADDR);

    /* Discard any stale (clean or dirty) lines left in the cache so that reads
     * come from DDR3. eth_load already flushes the cache to DDR3 before DONE. */
    Xil_DCacheInvalidate();

    int e = mr_read(&r);
    if (e != 0) {
        xil_printf("RECORD MISSING/CORRUPT (code %d): magic=0x%08x\r\n", e, r.magic);
        xil_printf("MODEL NOT VERIFIED\r\n");
        return 1;
    }
    xil_printf("record: base=0x%08x size=%d crc32=0x%08x session=0x%08x\r\n",
               r.base, r.size, r.crc32, r.session);

    mr_crc32_init();
    uint64_t t0 = cycles64();
    u32 c = mr_crc32((const volatile u8 *)DDR_BASE, r.size);
    u32 ms = (u32)(((cycles64() - t0) * 1000ull) / CPU_HZ);

    xil_printf("computed crc32=0x%08x (%d ms)\r\n", c, ms);
    if (c == r.crc32) {
        xil_printf("MODEL VERIFIED\r\n");
        return 0;
    }
    xil_printf("MODEL NOT VERIFIED: CRC mismatch\r\n");
    return 1;
}

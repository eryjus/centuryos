//===================================================================================================================
//
//  mmu.c -- Implementation for the MMU functions for the kernel
//
//        Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2025-Sep-10   #615     0.0.0   ADCL  Initial version
//
//===================================================================================================================



#include "kernel.h"


bool debug = false;


//
// -- Map a page to the frame provided
//    --------------------------------
void MmuMapPage(addr64_t addr, uint64_t loc, uint64_t flags)
{
    addr &= (~0xfff);
    loc &= (~0xfff);
    flags |= 0x03;

    uint64_t *t1 = (uint64_t *)MmuL1Table();
    uint64_t o1 = MmuL1Offset(addr);

    if ((t1[o1] & 0x1) == 0) {
        t1[o1] = PmmAlloc(ORD_4K).pfn | flags;
    }

    uint64_t *t2 = (uint64_t *)MmuL2Table(addr);
    uint64_t o2 = MmuL2Offset(addr);

    if ((t2[o2] & 0x1) == 0) {
        t2[o2] = PmmAlloc(ORD_4K).pfn | flags;
    }

    uint64_t *t3 = (uint64_t *)MmuL3Table(addr);
    uint64_t o3 = MmuL3Offset(addr);

    if ((t3[o3] & 0x1) == 0) {
        t3[o3] = loc | flags;
    }

    DSB_ISHST();
    TLBI_VAELIS(addr);
    DSB_ISH();
    ISB();

    int core = GetCpuCore();

    if (core != 0) IpiSend(0, IPI_SHOOTDOWN, addr, 0, 0);
    if (core != 1) IpiSend(1, IPI_SHOOTDOWN, addr, 0, 0);
    if (core != 2) IpiSend(2, IPI_SHOOTDOWN, addr, 0, 0);
    if (core != 3) IpiSend(3, IPI_SHOOTDOWN, addr, 0, 0);
}


//
// -- Map a block to the frames provided
//    ----------------------------------
void MmuMapPageBlock2M(addr64_t addr, uint64_t loc, uint64_t flags)
{
    if (debug) kprintf("Mapping 2M block (L1) for address %p\n", addr);
    addr &= (~0xfff);
    loc &= (~0xfff);
    flags |= 0x03;

    uint64_t *t1 = (uint64_t *)MmuL1Table();
    if (debug) kprintf(".. the t1 table  is at %p\n", t1);
    uint64_t o1 = MmuL1Offset(addr);
    if (debug) kprintf(".. the o1 offset is at %p\n", o1 << 3);

    if (debug) MmuPrintKernelMapping(0xfffffffffffff000);
    if (debug) MmuPrintKernelMapping((addr64_t)(&t1[o1]));

    if ((t1[o1] & 0x1) == 0) {
        if (debug) kprintf(".... mapping new table at %p\n", &t1[o1]);
        t1[o1] = PmmAlloc(ORD_4K).pfn | flags;
        if (debug) kprintf(".... mapping is %p\n", t1[o1]);
        if (debug) MmuPrintKernelMapping((addr64_t)(&t1[o1]));
    }

    if (debug) kprintf("Mapping 2M block (L2)\n");
    uint64_t *t2 = (uint64_t *)MmuL2Table(addr);
    if (debug) kprintf(".. the t2 table  is at %p\n", t2);
    uint64_t o2 = MmuL2Offset(addr);
    if (debug) kprintf(".. the o2 offset is at %p\n", o2 << 3);

    if (debug) MmuPrintKernelMapping((addr64_t)(&t2[o2]));

    if ((t2[o2] & 0x1) == 0) {
        if (debug) kprintf(".... mapping new table at %p\n", &t2[o2]);
        t2[o2] = loc | (flags & ~0x02);
    }


    if (debug) kprintf("Synching caches\n");
    DSB_ISHST();
    TLBI_VAELIS(addr);
    DSB_ISH();
    ISB();

    int core = cpu->coreId;

    if (debug) kprintf("IPI Notification\n");
    if (core != 0) IpiSend(0, IPI_SHOOTDOWN, addr, 0, 0);
    if (core != 1) IpiSend(1, IPI_SHOOTDOWN, addr, 0, 0);
    if (core != 2) IpiSend(2, IPI_SHOOTDOWN, addr, 0, 0);
    if (core != 3) IpiSend(3, IPI_SHOOTDOWN, addr, 0, 0);
}



//
// -- perform cleanup of the MMU from the boot loader
//    -----------------------------------------------
void MmuBootCleanup(void)
{
    // -- disable TTBR0
    uint64_t tcr = ReadTCR_EL1();
    tcr &= ~0xffff;
    tcr |= 0b0000000000100000;
    WriteTCR_EL1(tcr);

    // -- clear the Starting address
    WriteTTBR0_EL1(0);


    // -- The 64K block at address 0x00000 to 0x30000 can now be freed
    pfn_t pfn;

    pfn.pfn = 0x00000;
    PmmFree(pfn, 6);
}


//
// -- Print the location of a kernel page
//    -----------------------------------
void MmuPrintKernelMapping(addr64_t addr)
{
    uint64_t entry;


    //
    // -- Shoot down all TLB caches to make sure all is properly represented
    //    ------------------------------------------------------------------
    DSB_ISHST();
    TLBI_VMALLE1IS();
    DSB_ISH();
    ISB();


    kprintf("\n");
    kprintf("Page Table Translation for Address: %p\n", addr);
    kprintf("\n");
    kprintf(" Level  | Table Address      | Table Index | Size | Page Frame Addr    | Entry Flags\n");
    kprintf("--------+--------------------+-------------+------+--------------------+--------------------------\n");


    entry = ((uint64_t *)MmuL1Table())[MmuL1Offset(addr)];

    kprintf(".. entry 1 contains %p\n", entry);

    if (entry & 1) {
        if (entry & 2) {
            kprintf(" Table1 | %p |      %d\t   |      | %p |\n", MmuL1Table(), MmuL1Offset(addr), entry & 0xfffffffff000);
        } else {
            kprintf(" Block1 | %p |      %d\t   |  1G  | %p | ", MmuL1Table(), MmuL1Offset(addr), entry & 0xfffffffff000);
            kprintf("%s ", entry & (1ul << 54) ? "XN" : "xn");
            kprintf("%s ", entry & (1ul << 11) ? "g" : "G");
            kprintf("%s ", entry & (1ul << 10) ? "AF" : "af");
            kprintf("SH(%x) ", (entry >> 8) & 3);
            kprintf("Attr(%x) ", (entry >> 2) & 7);
            kprintf("\n");

            kprintf(" Offset | %p\n", addr & 0x3fffffff);

            return;
        }
    } else {
        kprintf("   1    | unmapped! \n");

        return;
    }

    entry = ((uint64_t *)MmuL2Table(addr))[MmuL2Offset(addr)];

    if (entry & 1) {
        if (entry & 2) {
            kprintf(" Table2 | %p |      %d\t   |      | %p |\n", MmuL2Table(addr), MmuL2Offset(addr), entry & 0xfffffffff000);
        } else {
            kprintf(" Block2 | %p |      %d\t   |  2M  | %p | ", MmuL2Table(addr), MmuL2Offset(addr), entry & 0xfffffffff000);
            kprintf("%s ", entry & (1ul << 54) ? "XN" : "xn");
            kprintf("%s ", entry & (1ul << 11) ? "g" : "G");
            kprintf("%s ", entry & (1ul << 10) ? "AF" : "af");
            kprintf("SH(%x) ", (entry >> 8) & 3);
            kprintf("Attr(%x) ", (entry >> 2) & 7);
            kprintf("\n");

            kprintf(" Offset | %p\n", addr & 0x1fffff);

            return;
        }
    } else {
        kprintf("   2    | unmapped! \n");

        return;
    }

    entry = ((uint64_t *)MmuL3Table(addr))[MmuL3Offset(addr)];

    if (entry & 1) {
        kprintf("  Page3 | %p |      %d\t   |  4K  | %p | ", MmuL3Table(addr), MmuL3Offset(addr), entry & 0xfffffffff000);
        kprintf("%s ", entry & (1ul << 54) ? "XN" : "xn");
        kprintf("%s ", entry & (1ul << 11) ? "g" : "G");
        kprintf("%s ", entry & (1ul << 10) ? "AF" : "af");
        kprintf("SH(%x) ", (entry >> 8) & 3);
        kprintf("Attr(%x) ", (entry >> 2) & 7);
        kprintf("\n");

        kprintf(" Offset | %p\n", addr & 0xfff);
    } else {
        kprintf("   3    | unmapped! \n");

        return;
    }
}




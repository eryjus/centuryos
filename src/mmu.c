//===================================================================================================================
//
//  mmu.c -- Implementation for the MMU functions for the kernel
//
//        Copyright (c)  2025      -- Adam Clark; See LICENSE.md
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2025-Sep-10   #615     0.0.0   ADCL  Initial version
//
//===================================================================================================================



#include "kernel.h"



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
        t1[o1] = PmmAlloc(0).pfn | flags;
    }

    uint64_t *t2 = (uint64_t *)MmuL2Table(addr);
    uint64_t o2 = MmuL2Offset(addr);

    if ((t2[o2] & 0x1) == 0) {
        t2[o2] = PmmAlloc(0).pfn | flags;
    }

    uint64_t *t3 = (uint64_t *)MmuL3Table(addr);
    uint64_t o3 = MmuL3Offset(addr);

    if ((t3[o3] & 0x1) == 0) {
        t3[o3] = loc | flags;                   // when I comment this line out, the kernel does not crash
    }

    DSB_ISHST();
    TLBI_VAELIS(addr);
    DSB_ISH();
    ISB();
}


//
// -- Map a block to the frames provided
//    ----------------------------------
void MmuMapPageBlock2M(addr64_t addr, uint64_t loc, uint64_t flags)
{
    addr &= (~0xfff);
    loc &= (~0xfff);
    flags |= 0x03;

    uint64_t *t1 = (uint64_t *)MmuL1Table();
    uint64_t o1 = MmuL1Offset(addr);

    if ((t1[o1] & 0x1) == 0) {
        t1[o1] = PmmAlloc(0).pfn | flags;
    }

    uint64_t *t2 = (uint64_t *)MmuL2Table(addr);
    uint64_t o2 = MmuL2Offset(addr);

    if ((t2[o2] & 0x1) == 0) {
        t2[o2] = loc | (flags & ~0x02);
    }

    DSB_ISHST();
    TLBI_VAELIS(addr);
    DSB_ISH();
    ISB();
}


//
// -- perform cleanup of the MMU from the boot loader
//    -----------------------------------------------
void MmuBootCleanup(void)
{
    // -- disable TTBR0
    uint64_t tcr = ReadTCR_EL1();
    tcr &= ~0xffff;
    tcr |= 0b0011000010100101;
    WriteTCR_EL1(tcr);

    // -- clear the Starting address
    WriteTTBR0_EL1(0);


    // -- The 64K block at address 0x00000 to 0x30000 can now be freed
    pfn_t pfn;

    pfn.pfn = 0x00000;
    PmmFree(pfn, 6);
}



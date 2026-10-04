//===================================================================================================================
//
//! @file   mmu-user.c       Implementation for the MMU functions for user-space
//!
//! @copyright      Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//!
//! These functions can use the ollowing functions
//!     inline uint64_t MmuUserL1Offset(addr64_t addr);
//!     inline uint64_t MmuUserL2Offset(addr64_t addr);
//!     inline uint64_t MmuUserL3Offset(addr64_t addr);
//!
//! However, the corresponding "Table" functions are not allowed as they reference the kernel tables.
//!
//! |    Date     | Tracker | Version | Pgmr | Description                                                      |
//! | ----------- | ------- | ------- | ---- | ---------------------------------------------------------------- |
//! | 2026-Sep-28 |  #770   |  0.0.0  | ADCL | Initial version                                                  |
//
//===================================================================================================================



#include "kernel.h"



//
// -- helper functions for the MMU table mapping (used by the debugger)
//    -----------------------------------------------------------------
static inline uint64_t MmuUserL1Offset(addr64_t addr) { return (addr >> (30)) & 3; }        // 2 bits
static inline uint64_t MmuUserL2Offset(addr64_t addr) { return (addr >> (21)) & 511; }      // 9 bits
static inline uint64_t MmuUserL3Offset(addr64_t addr) { return (addr >> (12)) & 511; }      // 9 bits



//----------------------------------------------------------------------------------------
//! Map a 4K page to the frame provided.
//! Create a mapping for a virtual address to a frame address using the flags provided.
//! This mapping is a 4K page and will develop tables to L3 mappings.  This function
//! will walk the user table structure given the provided `ttbr0_el1` register
//! contents
//! @param      ttbr0       The Physical address of the L1 MMU Table
//! @param      addr        The virtual address to map in memory
//! @param      loc         The frame location (address) for the mapping
//! @param      flags       The flags which determine the behavior of the mapping
//! @note       The "Table" functions used in the kernel mapping functions cannot be used.
//!             However, the "Offset" functions are fair game.
//----------------------------------------------------------------------------------------
void MmuMapUserPage(addr64_t ttbr0, addr64_t addr, uint64_t loc, uint64_t flags)
{
    ttbr0 &= 0x0000fffffffff000;
    addr &= (~0xfff);
    loc &= (~0xfff);
    flags |= 0x03;

    uint64_t *t1 = (uint64_t *)PhysicalToVirtual(ttbr0);
    uint64_t o1 = MmuUserL1Offset(addr);

    if ((t1[o1] & 0x1) == 0) {
        t1[o1] = PmmAlloc(ORD_4K).frameBlock | flags;
    }

    addr64_t a1 = t1[o1] & 0x0000fffffffff000;

    uint64_t *t2 = (uint64_t *)PhysicalToVirtual(a1);
    uint64_t o2 = MmuUserL2Offset(addr);

    if ((t2[o2] & 0x1) == 0) {
        t2[o2] = PmmAlloc(ORD_4K).frameBlock | flags;
    }

    addr64_t a2 = t2[o2] & 0x0000fffffffff000;

    uint64_t *t3 = (uint64_t *)PhysicalToVirtual(a2);
    uint64_t o3 = MmuUserL3Offset(addr);

    if ((t3[o3] & 0x1) == 0) {
        t3[o3] = loc | flags;
    }

    DSB_ISHST();
    TLBI_VAAE1(addr);
    DSB_ISH();
    ISB();

    int core = GetCpuCore();

    if (core != 0) IpiSend(0, IPI_SHOOTDOWN, addr, 0, 0);
    if (core != 1) IpiSend(1, IPI_SHOOTDOWN, addr, 0, 0);
    if (core != 2) IpiSend(2, IPI_SHOOTDOWN, addr, 0, 0);
    if (core != 3) IpiSend(3, IPI_SHOOTDOWN, addr, 0, 0);
}



//--------------------------------------------------------------------
//! Print the location of a user page
//! This debugging function will print the location of a page, without
//! generating a page fault.
//! @param  ttbr0   The L1 table physical address
//! @param  addr    The address for which to print the page mappings
//--------------------------------------------------------------------
void MmuPrintUserMapping(addr64_t ttbr0, addr64_t addr)
{
    uint64_t entry;


    //
    // -- Shoot down all TLB caches to make sure all is properly represented
    //    ------------------------------------------------------------------
    MemoryVisibilityBarrier();
    DSB_ISHST();
    TLBI_VMALLE1IS();
    DSB_ISH();
    ISB();


    kprintf("\n");
    kprintf("User Page Table Translation (core %d) for Address: %p\n", GetCpuCore(), addr);
    kprintf("\n");
    kprintf(" Level  | Table Address      | Table Index | Size | Page Frame Addr    | Entry Flags\n");
    kprintf("--------+--------------------+-------------+------+--------------------+--------------------------\n");


    uint64_t *t1 = PhysicalToVirtual(ttbr0 & ~0xfff);
    uint64_t o1 = MmuUserL1Offset(addr);
    entry = t1[o1];

    if (entry & 1) {
        if (entry & 2) {
            kprintf(" Table1 | %p |      %d\t   |      | %p |\n", (addr64_t)t1 & ~(0xfff), o1, entry & 0x0000fffffffff000);
        } else {
            kprintf(" Block1 | %p |      %d\t   |  1G  | %p | ", (addr64_t)t1 & ~(0xfff), o1, entry & 0x0000fffffffff000);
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


    addr64_t a1 = entry & 0x0000fffffffff000;

    uint64_t *t2 = PhysicalToVirtual(a1);
    uint64_t o2 = MmuUserL2Offset(addr);
    entry = t2[o2];

    if (entry & 1) {
        if (entry & 2) {
            kprintf(" Table2 | %p |      %d\t   |      | %p |\n", (addr64_t)t2 & ~(0xfff), o2, entry & 0x0000fffffffff000);
        } else {
            kprintf(" Block2 | %p |      %d\t   |  2M  | %p | ", (addr64_t)t2 & ~(0xfff), o2, entry & 0x0000fffffffff000);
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

    addr64_t a2 = entry & 0x0000fffffffff000;

    uint64_t *t3 = PhysicalToVirtual(a2);
    uint64_t o3 = MmuUserL3Offset(addr);
    entry = t3[o3];

    if (entry & 1) {
        kprintf("  Page3 | %p |      %d\t   |  4K  | %p | ", (addr64_t)t2 & ~(0xfff), o3, entry & 0x0000fffffffff000);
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






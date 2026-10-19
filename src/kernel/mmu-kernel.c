//===================================================================================================================
//
//! @file   mmu-kernel.c       Implementation for the MMU functions for the kernel
//!
//! @copyright      Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//!
//! |    Date     | Tracker | Version | Pgmr | Description                                                      |
//! | ----------- | ------- | ------- | ---- | ---------------------------------------------------------------- |
//! | 2025-Sep-10 |  #615   |  0.0.0  | ADCL | Initial version                                                  |
//
//===================================================================================================================



#include "kernel.h"



//
// -- helper functions for the MMU table mapping (used by the debugger)
//    -----------------------------------------------------------------
static inline addr64_t MmuKernelL1Table(void) { return 0xfffffffffffff000; }
static inline addr64_t MmuKernelL2Table(addr64_t addr) { return 0xffffffffffe00000 + ((addr >> (21-3)) & 0x1ff000); }
static inline addr64_t MmuKernelL3Table(addr64_t addr) { return 0xffffffffc0000000 + ((addr >> (12-3)) & 0x3ffff000); }
static inline uint64_t MmuKernelL1Offset(addr64_t addr) { return (addr >> (30)) & 511; }
static inline uint64_t MmuKernelL2Offset(addr64_t addr) { return (addr >> (21)) & 511; }
static inline uint64_t MmuKernelL3Offset(addr64_t addr) { return (addr >> (12)) & 511; }



//-------------------------------------------------------------------------------------
//! Map a 4K page to the frame provided.
//! Create a mapping for a virtual address to a frame address using the flags provided.
//! This mapping is a 4K page and will develop tables to L3 mappings.
//! @param      addr        The virtual address to map in memory
//! @param      loc         The frame location (address) for the mapping
//! @param      flags       The flags which determine the behavior of the mapping
//-------------------------------------------------------------------------------------
void MmuMapPage(addr64_t addr, uint64_t loc, uint64_t flags)
{
    addr &= (~0xfff);
    loc &= (~0xfff);
    flags |= 0x03;

    uint64_t *t1 = (uint64_t *)MmuKernelL1Table();
    uint64_t o1 = MmuKernelL1Offset(addr);

    if ((t1[o1] & 0x1) == 0) {
        t1[o1] = PmmAlloc(ORD_4K).frameBlock | flags;
    }

    uint64_t *t2 = (uint64_t *)MmuKernelL2Table(addr);
    uint64_t o2 = MmuKernelL2Offset(addr);

    if ((t2[o2] & 0x1) == 0) {
        t2[o2] = PmmAlloc(ORD_4K).frameBlock | flags;
    }

    uint64_t *t3 = (uint64_t *)MmuKernelL3Table(addr);
    uint64_t o3 = MmuKernelL3Offset(addr);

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



//-------------------------------------------------------------------------------------
//! Map a 2M page to the frame provided.
//! Create a mapping for a virtual address to a frame address using the flags provided.
//! This mapping is a 2M page block and will develop tables to L2 mappings.
//! @param      addr        The virtual address to map in memory
//! @param      loc         The frame location (address) for the mapping
//! @param      flags       The flags which determine the behavior of the mapping
//-------------------------------------------------------------------------------------
void MmuMapPageBlock2M(addr64_t addr, uint64_t loc, uint64_t flags)
{
    addr &= (~0xfffff);
    loc &= (~0xfffff);
    flags |= 0x03;

    uint64_t *t1 = (uint64_t *)MmuKernelL1Table();
    uint64_t o1 = MmuKernelL1Offset(addr);

    if ((t1[o1] & 0x1) == 0) {
        t1[o1] = PmmAlloc(ORD_4K).frameBlock | flags;
    }

    uint64_t *t2 = (uint64_t *)MmuKernelL2Table(addr);
    uint64_t o2 = MmuKernelL2Offset(addr);

    if ((t2[o2] & 0x1) == 0) {
        t2[o2] = loc | (flags & ~0x02);
    }

    int core = cpu->coreId;

    for (addr64_t vAddr = addr; vAddr < addr + 0x200000; vAddr += 0x1000) {
        DSB_ISHST();
        TLBI_VAAE1(vAddr);
        DSB_ISH();
        ISB();

        if (core != 0) IpiSend(0, IPI_SHOOTDOWN, vAddr, 0, 0);
        if (core != 1) IpiSend(1, IPI_SHOOTDOWN, vAddr, 0, 0);
        if (core != 2) IpiSend(2, IPI_SHOOTDOWN, vAddr, 0, 0);
        if (core != 3) IpiSend(3, IPI_SHOOTDOWN, vAddr, 0, 0);
    }
}



//------------------------------------------------------------------------------------
//! Perform cleanup of the MMU from the boot loader.
//! Once the boot loader is complete, several bootstrap mappings are no longer needed.
//! This function cleans those up.
//! @todo   This function needs to be revisited once the MmuUnmap function is created.
//------------------------------------------------------------------------------------
void MmuBootCleanup(void)
{
    SetTcr_El1();


    // -- clear the Starting address
    WriteTTBR0_EL1(0);


    // -- The 64K block at address 0x00000 to 0x30000 can now be freed
    pfn_t pfn;

    pfn.frameBlock = 0x00000;
    PmmFree(pfn, 6);
}



//--------------------------------------------------------------------
//! Print the location of a kernel page
//! This debugging function will print the location of a page, without
//! generating a page fault.
//! @param  addr    The address for which to print the page mappings
//--------------------------------------------------------------------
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
    kprintf("Kernel Page Table Translation for Address: %p\n", addr);
    kprintf("\n");
    kprintf(" Level  | Table Address      | Table Index | Size | Page Frame Addr    | Entry Flags\n");
    kprintf("--------+--------------------+-------------+------+--------------------+--------------------------\n");


    entry = ((uint64_t *)MmuKernelL1Table())[MmuKernelL1Offset(addr)];

    if (entry & 1) {
        if (entry & 2) {
            kprintf(" Table1 | %p |      %d\t   |      | %p |\n", MmuKernelL1Table(), MmuKernelL1Offset(addr), entry & 0x0000fffffffff000);
        } else {
            kprintf(" Block1 | %p |      %d\t   |  1G  | %p | ", MmuKernelL1Table(), MmuKernelL1Offset(addr), entry & 0x0000fffffffff000);
            kprintf("%s", entry & (1ul << 54) ? "UXN " : "");
            kprintf("%s", entry & (1ul << 53) ? "PXN " : "");
            kprintf("%s", entry & (1ul << 11) ? "" : "G ");
            kprintf("%s", entry & (1ul << 10) ? "AF " : "");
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

    entry = ((uint64_t *)MmuKernelL2Table(addr))[MmuKernelL2Offset(addr)];

    if (entry & 1) {
        if (entry & 2) {
            kprintf(" Table2 | %p |      %d\t   |      | %p |\n", MmuKernelL2Table(addr), MmuKernelL2Offset(addr), entry & 0x0000fffffffff000);
        } else {
            kprintf(" Block2 | %p |      %d\t   |  2M  | %p | ", MmuKernelL2Table(addr), MmuKernelL2Offset(addr), entry & 0x0000fffffffff000);
            kprintf("%s", entry & (1ul << 54) ? "UXN " : "");
            kprintf("%s", entry & (1ul << 53) ? "PXN " : "");
            kprintf("%s", entry & (1ul << 11) ? "" : "G ");
            kprintf("%s", entry & (1ul << 10) ? "AF " : "");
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

    entry = ((uint64_t *)MmuKernelL3Table(addr))[MmuKernelL3Offset(addr)];

    if (entry & 1) {
        kprintf("  Page3 | %p |      %d\t   |  4K  | %p | ", MmuKernelL3Table(addr), MmuKernelL3Offset(addr), entry & 0x0000fffffffff000);
        kprintf("%s", entry & (1ul << 54) ? "UXN " : "");
        kprintf("%s", entry & (1ul << 53) ? "PXN " : "");
        kprintf("%s", entry & (1ul << 11) ? "" : "G ");
        kprintf("%s", entry & (1ul << 10) ? "AF " : "");
        kprintf("SH(%x) ", (entry >> 8) & 3);
        kprintf("Attr(%x) ", (entry >> 2) & 7);
        kprintf("\n");

        kprintf(" Offset | %p\n", addr & 0xfff);
    } else {
        kprintf("   3    | unmapped! \n");

        return;
    }
}



//-------------------------------------------------------------
//! Set the `tcr_el1` register for normal operating conditions.
//-------------------------------------------------------------
void SetTcr_El1(void)
{
    uint64_t tcr = ReadTCR_EL1();
    tcr &= ~0xffff;
    tcr |= 0b0011000000100000;
    WriteTCR_EL1(tcr);
}



//-------------------------------------------------------------------------------------
//! Unmap a page from virtual memory space
//! Based on the address space and the contents of the entry's nG flag, the virtual
//! memory page will be unmapped and optionally released back to the PMM.  How this
//! takes place will be dependent on the virtual memory space.
//! This function operates in kernel space, so the recursive mapping will be used.  The
//! function will walk the tables and remove mapping as required, starting at the
//! L3 table and then walking up the tree checking each table to see if it can be
//! released.
//! This function will be used sparingly as most kernel pages are not to be removed.
//-------------------------------------------------------------------------------------
pfn_t MmuUnmapKernelPage(addr64_t addr)
{
    pfn_t rv = { 0 };


    // check that the mapping exists at L1
    uint64_t *t1 = (uint64_t *)MmuKernelL1Table();
    uint64_t o1 = MmuKernelL1Offset(addr);
    uint64_t e1 = t1[o1];


    if (e1 & 1) {
        // something exists at L1
        if (e1 & 2) {
            // that something is a normal table

            // check that the mapping exists at L2
            uint64_t *t2 = (uint64_t *)MmuKernelL2Table(addr);
            uint64_t o2 = MmuKernelL2Offset(addr);
            uint64_t e2 = t2[o2];


            if (e2 & 1) {
                // something exists at L2
                if (e2 & 2) {
                    // that something is a normal table

                    // check that the mapping exists at L3
                    uint64_t *t3 = (uint64_t *)MmuKernelL3Table(addr);
                    uint64_t o3 = MmuKernelL3Offset(addr);
                    uint64_t e3 = t3[o3];


                    if (e3 & 1) {
                        // something exists at L3 -- and it is always a 4K page
                        rv.frameBlock = t3[o3];
                        t3[o3] = 0;

                        // shoot down the page
                        MemoryVisibilityBarrier();
                        DSB_ISHST();
                        TLBI_VAAE1(addr);
                        DSB_ISH();
                        ISB();
                    }

                    // check if the L3 table can be removed
                    bool emptyTable = true;
                    for (int i = 0; i < 512; i ++) {
                        if (t3[i] & 1) {
                            emptyTable = false;
                            break;
                        }
                    }


                    // if empty, free the table
                    if (emptyTable) {
                        uint64_t frame = e2 & 0xfffff000;
                        pfn_t pfn = { frame };
                        t2[o2] = 0;
                        PmmFree(pfn, ORD_4K);


                        // shoot down the whole TLB instead of 1G of 4K pages
                        MemoryVisibilityBarrier();
                        DSB_ISHST();
                        TLBI_VAAE1(MmuKernelL3Table(addr));
                        TLBI_VAAE1(addr);
                        DSB_ISH();
                        ISB();
                    }
                } else {
                    // someting is a 2M page block
                    uint64_t frame = e2 & 0xfffff000;
                    pfn_t pfn = { frame };
                    t2[o2] = 0;
                    PmmFree(pfn, ORD_2M);
                }

                t2[o2] = 0;

                // shoot down each page in the 2M address
                for (int i = 0; i < 0x200000; i += 4096) {
                    MemoryVisibilityBarrier();
                    DSB_ISHST();
                    TLBI_VAAE1(MmuKernelL2Table(addr));
                    TLBI_VAAE1((addr & 0xffffffffffe00000) + i);
                    DSB_ISH();
                    ISB();
                }
            }

            // check if the L2 table can be removed
            bool emptyTable = true;
            for (int i = 0; i < 512; i ++) {
                if (t2[i] & 1) {
                    emptyTable = false;
                    break;
                }
            }


            // if empty, free the table
            if (emptyTable) {
                uint64_t frame = e1 & 0xfffff000;
                pfn_t pfn = { frame };
                t1[o1] = 0;
                PmmFree(pfn, ORD_4K);


                // shoot down the whole TLB instead of 1G of 4K pages
                MemoryVisibilityBarrier();
                DSB_ISHST();
                TLBI_VMALLE1IS();
                DSB_ISH();
                ISB();
            }
        } else {
            // someting is a 1G page block, which will never have reclaimable PMM memory
        }
    }

    // the L1 kernel table will never be removed

    rv.frameBlock &= 0xfffff000;
    return rv;
}




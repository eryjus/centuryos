//===================================================================================================================
//
//  mmu.h -- This file contains the prototypes for the main kernel MMU interface
//
//        Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2025-Sep-10   #615     0.0.0   ADCL  Initial version
//  2025-Sep-30   #345     0.0.0   ADCL  Add a function to clean up loader low memory
//
//===================================================================================================================



//
// -- Map pages or page blocks
//    ------------------------
void MmuMapPage(addr64_t addr, uint64_t loc, uint64_t flags);
void MmuMapPageBlock2M(addr64_t addr, uint64_t loc, uint64_t flags);
void MmuBootCleanup(void);

void MmuMapUserPage(addr64_t ttbr0, addr64_t addr, uint64_t loc, uint64_t flags);
void MmuPrintUserMapping(addr64_t ttbr0, addr64_t addr);


//
// -- physical memory mapping inline functions (caller assumes validity of input addresses)
//    -------------------------------------------------------------------------------------
#define BASE_LINEAR_VIRT_ADDR 0xffffffe800000000
inline addr64_t VirtualToPhysical(void *a) { return ((addr64_t)a - BASE_LINEAR_VIRT_ADDR); }
inline void *PhysicalToVirtual(addr64_t a) { return ((void *)a + BASE_LINEAR_VIRT_ADDR); }



//
// -- helper functions for debugging
//    ------------------------------
void MmuPrintKernelMapping(addr64_t addr);


//
// -- Set the `tcr_el1` register for normal operation
//    -----------------------------------------------
void SetTcr_El1(void);



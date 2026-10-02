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
// -- helper functions for the MMU table mapping (used by the debugger)
//    -----------------------------------------------------------------
inline addr64_t MmuL1Table(void) { return 0xfffffffffffff000; }
inline addr64_t MmuL2Table(addr64_t addr) { return 0xffffffffffe00000 + ((addr >> (21-3)) & 0x1ff000); }
inline addr64_t MmuL3Table(addr64_t addr) { return 0xffffffffc0000000 + ((addr >> (12-3)) & 0x3ffff000); }
inline uint64_t MmuL1Offset(addr64_t addr) { return (addr >> (30)) & 511; }
inline uint64_t MmuL2Offset(addr64_t addr) { return (addr >> (21)) & 511; }
inline uint64_t MmuL3Offset(addr64_t addr) { return (addr >> (12)) & 511; }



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



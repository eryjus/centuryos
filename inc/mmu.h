//===================================================================================================================
//
//  mmu.h -- This file contains the prototypes for the main kernel MMU interface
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



void MmuMapPage(addr64_t addr, uint64_t loc, uint64_t flags);
void MmuMapPageBlock2M(addr64_t addr, uint64_t loc, uint64_t flags);


inline addr64_t MmuL1Table(void) { return 0xfffffffffffff000; }
inline addr64_t MmuL2Table(addr64_t addr) { return 0xffffffffffe00000 + ((addr >> (21-3)) & 0x1ff000); }
inline addr64_t MmuL3Table(addr64_t addr) { return 0xffffffffc0000000 + ((addr >> (12-3)) & 0x3ffff000); }
inline uint64_t MmuL1Offset(addr64_t addr) { return (addr >> (30)) & 511; }
inline uint64_t MmuL2Offset(addr64_t addr) { return (addr >> (21)) & 511; }
inline uint64_t MmuL3Offset(addr64_t addr) { return (addr >> (12)) & 511; }



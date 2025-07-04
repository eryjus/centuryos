//===================================================================================================================
//
//  mmio.c -- This file handles the functions for Memory Mapped Input/Output (MMIO)
//
//        Copyright (c)  2025      -- Adam Clark; See LICENSE.md
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2025-Jul-04   #586     0.0.0   ADCL  Initial version
//  2025-Jul-04   #593     0.0.0   ADCL  Clarify an address type
//
//===================================================================================================================


#include "kernel.h"


//
// -- Store the MMIO base address for use across multiple raspi versions
//    ------------------------------------------------------------------
static uint64_t MMIO_BASE;


//
// -- The MMIO area base address, depends on board type
//    -------------------------------------------------
void MmioInit(int raspi)
{
    switch (raspi) {
        case 3:  MMIO_BASE = (uint64_t)0x3F000000; break; // for raspi3
        case 4:  MMIO_BASE = (uint64_t)0xFE000000; break; // for raspi4
    }
}


//
// -- Memory-Mapped I/O output
//    ------------------------
void MmioWrite(addr64_t reg, uint32_t data)
{
	*(volatile uint32_t*)(MMIO_BASE + reg) = data;
}


//
// -- Memory-Mapped I/O input
//    -----------------------
uint32_t MmioRead(addr64_t reg)
{
	return *(volatile uint32_t*)(MMIO_BASE + reg);
}





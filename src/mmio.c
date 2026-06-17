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
uint64_t MMIO_BASE = (uint64_t)0xffffffe000000000;




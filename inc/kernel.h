//===================================================================================================================
//
//  kernel.h -- This header contains all of the kernel definitions
//
//        Copyright (c)  2025      -- Adam Clark; See LICENSE.md
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2025-Jul-04   #586     0.0.0   ADCL  Initial version
//
//===================================================================================================================


#include <stddef.h>
#include <stdint.h>



//
// -- Prototypes for MMIO
//    -------------------
void MmioInit(int raspi);
void MmioWrite(uint64_t reg, uint32_t data);
uint32_t MmioRead(uint64_t reg);




//===================================================================================================================
//
//  do-yield.c -- This file implements the actual mechanics of yielding the CPU
//
//        Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//
//  `DoYield()` is called from both the Yield service and the internal `Yield_El1()` function.  The call path is:
//
//  * Yield (El0) -> `svc` -> `DoYield()`
//  * SaveYieldEl1 -> `DoYield()`
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2026-Jul-28            0.0.0   ADCL  Initial version
//
//===================================================================================================================



#include "kernel.h"



//------------------------------------------------------------------------------------------------------------
//! For all entry points, yield the CPU to another process.
//! This function will execute the actual yield of the running process to another process.  This fucntion has
//! several entry points.  The entry point is that the state has been saved and is ready to release control to
//! another process.
//------------------------------------------------------------------------------------------------------------
void DoYield(void)
{
    extern void UartPutC_NoLock(unsigned char c);

    struct PerCpuData_t *core = &(cpu[GetCpuCore()]);
    core->needResched = true;
    UartPutC_NoLock('Y');
    Reschedule();
}


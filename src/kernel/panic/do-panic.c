//===================================================================================================================
//
//  do-panic.c -- This file implements the actual mechanics of panicking the OS
//
//        Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//
//  `DoPanic()` is called from both the Panic service and the internal `Panic_El1()` function.  The call path is:
//
//  * Panic (El0) -> `svc` -> `DoPanic()`
//  * SavePanicEl1 -> `DoPanic()`
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2026-Aug-01            0.0.0   ADCL  Initial version
//
//===================================================================================================================



#include "kernel.h"



//------------------------------------------------------------------------------------------------------------
//! For all entry points, panic halt the OS.
//! This function will dump the CPU state and force-halt the other CPUs
//! @note panicMsg must be populated prior to calling this function
//------------------------------------------------------------------------------------------------------------
void DoPanic(void)
{
    extern void Panic(void) __attribute__((noreturn));

    DisableInterrupts();

    Panic();
}


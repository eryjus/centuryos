//===================================================================================================================
//
//  panic-el1.c -- This is the supervisor fucntion at EL1 to panic the OS, called as an `svc`from EL0
//
//  Note that this will not persist into the final system calls
//
//        Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2026-Aug-01            0.0.0   ADCL  Initial version
//
//===================================================================================================================



#include "kernel.h"



//---------------------------------------------------------------------------------------------------------------
//! When triggered from EL0, panic stop the IOS.
//! This fucntion is triggered from EL0 from an`svc` call.  It forces the OS to stop scheduling and halts the
//! entire system
//---------------------------------------------------------------------------------------------------------------
void SvcPanic(void)
{
    extern void DoPanic(void);

    cpu[GetCpuCore()].panicMsg = (const char *)(CurrentProcess()->context.x0);
    DoPanic();
}


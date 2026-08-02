//===================================================================================================================
//
//  yield-el1.c -- This is the supervisor fucntion at EL1 to yield the CPU, called as an `svc`from EL0
//
//        Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2026-Jul-28            0.0.0   ADCL  Initial version
//
//===================================================================================================================



//---------------------------------------------------------------------------------------------------------------
//! When triggered from EL0, yield the CPU.
//! This fucntion is triggered from EL0 from an`svc` call.  It voluntarily gives up the CPU and lets another task
//! execute, even at a lower priority.
//---------------------------------------------------------------------------------------------------------------
void SvcYield(void)
{
    extern void DoYield(void);

    DoYield();
}


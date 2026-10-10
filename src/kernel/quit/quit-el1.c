//===================================================================================================================
//
//! @file       quit-el1.c      This is the supervisor fucntion at EL1 to quit the current process, from EL0
//!
//! @copyright        Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//!
//! |    Date     | Tracker | Version | Pgmr | Description                                                      |
//! | ----------- | ------- | ------- | ---- | ---------------------------------------------------------------- |
//! | 2026-Jul-28 |         |  0.0.0  | ADCL | Initial version                                                  |
//
//===================================================================================================================



//---------------------------------------------------------------------------------------------------------------
//! When triggered from EL0, quit the current process.
//! This fucntion is triggered from EL0 from an`svc` call.  It quits the current process and lets another task
//! execute.
//---------------------------------------------------------------------------------------------------------------
void SvcQuit(void)
{
    extern void DoQuit(void);

    DoQuit();
}



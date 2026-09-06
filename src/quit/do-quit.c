//===================================================================================================================
//
//! @file   do-quit.c      This file implements the actual mechanics of terminating the current process
//!
//! @copyright      Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//!
//! `DoQuit()` is called from both the Quit service and the internal `SaveQuit_El1()` function.  The call path is:
//!
//! * Quit (El0) -> `svc` -> `DoQuit()`
//!
//  |    Date     | Tracker | Version | Pgmr | Description                                                      |
//  | ----------- | ------- | ------- | ---- | ---------------------------------------------------------------- |
//  | 2026-Jul-28 |         |  0.0.0  | ADCL | Initial version                                                  |
//
//===================================================================================================================



#include "kernel.h"



//------------------------------------------------------------------------------------------------------------
//! For all entry points, quite the currently running process
//! This function will terminate the currently running process, not allowing it to get CPU ever again.
//------------------------------------------------------------------------------------------------------------
void DoQuit(void)
{
    EndProcess();
}
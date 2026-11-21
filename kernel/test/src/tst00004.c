//===================================================================================================================
//
//! @file       tst00004.c  This file will exercise the user Reaper process, checking for physical memory leaks
//!
//! @copyright              Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//!
//! @details                This test will exercise spawning and reaping processes, checking the PMM for memory
//!                         leaks.  It will mark the starting point for the PMM.  Once several iterations are
//!                         complete (taking care not to run out of memory), it will mark the ending point.
//!
//!                         Those 2 points should match.  If not, there is some problem to find and sort out.
//!
//!                         This test exercises user space only.
//!
//!  |    Date     | Tracker | Version | Pgmr | Description                                                     |
//!  | ----------- | ------- | ------- | ---- | --------------------------------------------------------------- |
//!  | 2026-Nov-16 |  #822   |  0.0.0  | ADCL | Initial version                                                 |
//
//===================================================================================================================



#include "kernel.h"


extern uint8_t _binary____user_space_bin_exit_bin_start[];


//
// -- This process will exervise reaper process
//    -----------------------------------------
void Init(void)
{
    ReadyProcess(CreateProcess("Reaper", ProcessReaper, PROCESS_TYPE_KERNEL, PROCESS_PTY_LOW, 0));
    DelayMs(500);

    kprintf("Starting position:\n");
    PmmPrintStat();

    for (int i = 0; i < 100; i ++) {
        kprintf("%d\n", i);
        ReadyProcess(LaunchUserProgram("Test", _binary____user_space_bin_exit_bin_start));
        DelayMs(500);
    }

    DelayMs(15000);     // pause for 15 seconds to let the reaper win the race
    kprintf("\n\nEnding position:\n");
    PmmPrintStat();

    kprintf("\n\nDone\n");
    Halt();
}



//===================================================================================================================
//
//! @file       tst00002.c  This file will exercise the PMM
//!
//! @copyright              Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//!
//! @details                This test will exercise the PMM.  It will mark the starting point for the PMM
//!                         and then will allocate and release lots and lots of frames.  Once that is done
//!                         (taking care not to run out of memory), it will mark the ending point.
//!
//!                         Those 2 points should match.  If not, there is some problem to find and sort out.
//!
//!  |    Date     | Tracker | Version | Pgmr | Description                                                     |
//!  | ----------- | ------- | ------- | ---- | --------------------------------------------------------------- |
//!  | 2026-Oct-26 |  #815   |  0.0.0  | ADCL | Initial version                                                 |
//
//===================================================================================================================



#include "kernel.h"



//--------------------------------------------------------------------------------------
// With this algorithm, 2489 is the most number of allocations I can do without running
// out of memory in the current state at the time I am writing this.  I am going to
// set this value to 2400, knowing that this will likely become a bad test if I have
// additional pmm allocations in the core kernel.
//--------------------------------------------------------------------------------------
#define MAX_FRAMES          2489



pfn_t array[MAX_FRAMES];


//
// -- This process will exervise the PMM
//    ----------------------------------
void Init(void)
{
    kprintf("Starting position:\n");
    PmmPrintStat();

    for (int i = 0; i < MAX_FRAMES; i ++) {
        array[i] = PmmAlloc(i % (ORD_2M + 1));

        for (int j = 0; j < i; j ++) {
            if (array[i].physAddr == array[j].physAddr) {
                kprintf("!!!!! Duplicate PMM Frame allocated !!!!!\n");
                Halt();
            }
        }

        if (array[i].ord != i % (ORD_2M + 1)) {
            kprintf("!!!!! Received the wrong order back !!!!!\n");
            kprintf("   Page Frame Number 0x%x\n", array[i].physAddr);
            kprintf("   Expected order %d\n", i % (ORD_2M + 1));
            kprintf("   Received order %d\n", array[i].ord);
            Halt();
        }
    }


//    kprintf("\n\nIntermediate position:\n");
//    PmmPrintStat();

    for (int i = 0; i < MAX_FRAMES; i ++) {
        PmmFree(array[i]);
    }

    kprintf("\n\nEnding position:\n");
    PmmPrintStat();

    kprintf("\n\nDone\n");
    Halt();
}



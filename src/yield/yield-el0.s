//===================================================================================================================
//
//  yield-el0.s -- This is the C runtime function to yield the cpu to another waiting process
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



    .section .text
    .global yield
    .type yield, %function
    .include "asm.inc"


yield:
    stp     x29, x30, [sp, #-16]!       // Push frame pointer and link register
    mov     x29, sp                     // Set frame pointer to current stack pointer

    svc     #SVC_YIELD                  // execute the OS service interrupt

    ldp     x29, x30, [sp], #16         // Restore frame pointer and return address
    ret                                 // Return to caller



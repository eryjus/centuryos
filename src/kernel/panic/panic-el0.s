//===================================================================================================================
//
//  panic-el0.s -- This is the C runtime function to halt the OS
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



    .section .text
    .global panic
    .type panic, %function
    .include "asm.inc"


panic:
    stp     x29, x30, [sp, #-16]!       // Push frame pointer and link register
    mov     x29, sp                     // Set frame pointer to current stack pointer

    svc     #SVC_PANIC                  // execute the OS service interrupt
    b       .                           // must never return



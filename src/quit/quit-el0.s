//===================================================================================================================
//
// quit-el0.s -- This is the C runtime function to quit running process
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
    .global quit
    .type quit, %function
    .include "asm.inc"


quit:
    stp     x29, x30, [sp, #-16]!       // Push frame pointer and link register
    mov     x29, sp                     // Set frame pointer to current stack pointer

    svc     #SVC_QUIT                   // execute the OS service interrupt

    ldp     x29, x30, [sp], #16         // Restore frame pointer and return address
    ret                                 // Return to caller



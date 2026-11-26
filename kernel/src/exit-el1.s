//===================================================================================================================
//
//  exitel1.s -- exit the current process running at EL1
//
//        Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2026-Nov-25   #831     0.0.0   ADCL  Initial version
//
//===================================================================================================================



    .section    .text
    .global     ExitEl1
    .type       ExitEl1, %function
    .include    "asm.inc"



//
// -- Save state and yield from EL1
//    -----------------------------
ExitEl1:
    msr     daifset, #0x2                   // mask IRQ interrupts

    mrs     x1, tpidr_el1                   // this is the address of the per-cpu structure for this core
    ldr     x3, [x1, #PERCPU_SVCSTACK]      // get the stack we will use for the FIQ

    isb                                     // create an instruction synchronizaion barrier
    mov     sp, x3                          // set the new stack
    isb                                     // create an instruction synchronizaion barrier

    b       EndProcess                      // We can go straight to ending the process


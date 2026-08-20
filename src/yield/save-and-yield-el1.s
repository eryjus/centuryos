//===================================================================================================================
//
//  save-and-yield-el1.s -- Save the current state as then yield the CPU, finally restore state on exit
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



    .section    .text
    .global     SaveYieldEl1
    .type       SaveYieldEl1, %function
    .include    "asm.inc"



//
// -- Save state and yield from EL1
//    -----------------------------
SaveYieldEl1:
//    stp     x29, x30, [sp,#-16]!
    msr     daifset, #2                     // mask IRQ interrupts

    stp     x0, x1, [sp,#-16]!
    stp     x2, x3, [sp,#-16]!

    mrs     x0, tpidr_el1                   // this is the address of the per-cpu structure for this core

    ldr     x0, [x0, #PERCPU_CURTHREAD]     // get the current thread pcb address
                                            //    this address is also the start of the aarch64 context structure

//    mrs     x1, daif                        // get the current daif flags
//    and     x1, x1, #2                      // filter out the IRQ flag
//    str     x1, [x0, #PCB_DAIF]             // save the flags

//    msr     daifset, #2                     // mask IRQ interrupts

    ldr     x1, [sp, #X0_LOC]               // get the saved x0 register
    str     x1, [x0, #AARCH64_X0]           // and store it in the structure properly

    ldr     x1, [sp, #X1_LOC]               // get the saved x1 register
    str     x1, [x0, #AARCH64_X1]           // and store it in the structure properly

    ldr     x1, [sp, #X2_LOC]               // get the saved x2 register
    str     x1, [x0, #AARCH64_X2]           // and store it in the structure properly

    ldr     x1, [sp, #X3_LOC]               // get the saved x3 register
    str     x1, [x0, #AARCH64_X3]           // and store it in the structure properly

    mov     x1, sp                          // get the current stack
    str     x1, [x0, #AARCH64_SPEL1]        // this will save the current stack pointer into the process pcb

    mrs     x1, sp_el0                      // get the sp for EL0
    str     x1, [x0, #AARCH64_SPEL0]        // save it into the structure

//    adr     x1, RestoreTask_El1             // get the exception link register
//    adr     x1, RestoreTask                 // get the exception link register
//    str     x1, [x0, #AARCH64_ELREL1]       // save it into the struture

    str     x30, [x0, #AARCH64_ELREL1]      // save it into the struture

    mrs     x1, spsr_el1                    // get the status register
    str     x1, [x0, #AARCH64_SPSREL1]      // save it into the struture

    mrs     x1, ttbr0_el1                   // get the mmu mapping
    str     x1, [x0, #AARCH64_TTBR0EL1]     // save it into the struture

    str     x4, [x0, #AARCH64_X4]           // store x4 in the structure properly
    str     x5, [x0, #AARCH64_X5]           // store x5 in the structure properly
    str     x6, [x0, #AARCH64_X6]           // store x6 in the structure properly
    str     x7, [x0, #AARCH64_X7]           // store x7 in the structure properly
    str     x8, [x0, #AARCH64_X8]           // store x8 in the structure properly
    str     x9, [x0, #AARCH64_X9]           // store x9 in the structure properly
    str     x10, [x0, #AARCH64_X10]         // store x10 in the structure properly
    str     x11, [x0, #AARCH64_X11]         // store x11 in the structure properly
    str     x12, [x0, #AARCH64_X12]         // store x12 in the structure properly
    str     x13, [x0, #AARCH64_X13]         // store x13 in the structure properly
    str     x14, [x0, #AARCH64_X14]         // store x14 in the structure properly
    str     x15, [x0, #AARCH64_X15]         // store x15 in the structure properly
    str     x16, [x0, #AARCH64_X16]         // store x16 in the structure properly
    str     x17, [x0, #AARCH64_X17]         // store x17 in the structure properly
    str     x18, [x0, #AARCH64_X18]         // store x18 in the structure properly
    str     x19, [x0, #AARCH64_X19]         // store x19 in the structure properly
    str     x20, [x0, #AARCH64_X20]         // store x20 in the structure properly
    str     x21, [x0, #AARCH64_X21]         // store x21 in the structure properly
    str     x22, [x0, #AARCH64_X22]         // store x22 in the structure properly
    str     x23, [x0, #AARCH64_X23]         // store x23 in the structure properly
    str     x24, [x0, #AARCH64_X24]         // store x24 in the structure properly
    str     x25, [x0, #AARCH64_X25]         // store x25 in the structure properly
    str     x26, [x0, #AARCH64_X26]         // store x26 in the structure properly
    str     x27, [x0, #AARCH64_X27]         // store x27 in the structure properly
    str     x28, [x0, #AARCH64_X28]         // store x28 in the structure properly
    str     x29, [x0, #AARCH64_X29]         // store x29 in the structure properly
    str     x30, [x0, #AARCH64_X30]         // store x30 in the structure properly


    bl      DoYield                         // Perform the yield
    b       RestoreTask                     // Go to the common exit point


RestoreTask_El1:
//    ldp     x29, x30, [sp], #16         // Restore frame pointer and return address
    ret


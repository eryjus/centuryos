//===================================================================================================================
//
//  exception.s -- This source contains the code for all exception targets
//
//        Copyright (c)  2025      -- Adam Clark; See LICENSE.md
//
//  The table must be aligned to 2K and each of the 16 entries muse be aligned to 128 bytes.  Therefore, each entry
//  can only support 32 instructions between the start of one exception handler to the start of the next.  So,
//  only so much can be done before the handler needs to jump to another part of the code.
//
//  Now, accorging to the AArch64 ABI, the first 8 registers are used to pass in parameters for the called function.
//  X0 will be string text of the reason for the fault and the second will be a pointer to the stack which will
//  contain all the saved registers.  Once I get into handlers, this data will be restored if we can continue on.
//  X2 will be used to have a custom handler for each exception type, eventually.
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2025-Jul-06  Initial   0.0.0   ADCL  Initial version
//
//===================================================================================================================



    .section    .text
    .globl      vectorTable


//
// -- This is the vector table
//    ------------------------
    .align      11                      // -- align to 2K




vectorTable:
//
// -- Synchronous EL1t Exception Handler Entry Point
//    ----------------------------------------------
    .align      7
vectorSyncEL1t:                     // -- Offset 0x000
    stp     x0, x1, [sp,#-16]!
    stp     x2, xzr, [sp,#-16]!
    adr     x0, ent0                // -- x0 will be used for the exception description
    ldr     x0, [x0]                // -- load the address of the string
    adr     x2, Panic               // -- x1 exception state structure, x2 exception target
    b       HandlerMore             // -- get out of this table as quick as possible
ent0:
    .quad   _ent0

//
// -- Synchronous IRQ EL1t Exception Handler Entry Point
//    --------------------------------------------------
    .align      7
vectorIrqEL1t:                      // -- Offset 0x080
    stp     x0, x1, [sp,#-16]!
    stp     x2, xzr, [sp,#-16]!
    adr     x0, ent1                // -- x0 will be used for the exception description
    ldr     x0, [x0]                // -- load the address of the string
    adr     x2, Panic               // -- x1 exception state structure, x2 exception target
    b       HandlerMore             // -- get out of this table as quick as possible
ent1:
    .quad   _ent1

//
// -- Synchronous FIQ EL1t Exception Handler Entry Point
//    --------------------------------------------------
    .align      7
vectorFiqEL1t:                      // -- Offset 0x100
    stp     x0, x1, [sp,#-16]!
    stp     x2, xzr, [sp,#-16]!
    adr     x0, ent2                // -- x0 will be used for the exception description
    ldr     x0, [x0]                // -- load the address of the string
    adr     x2, Panic               // -- x1 exception state structure, x2 exception target
    b       HandlerMore             // -- get out of this table as quick as possible
ent2:
    .quad   _ent2

//
// -- Synchronous SError EL1t Exception Handler Entry Point
//    -----------------------------------------------------
    .align      7
vectorSErrorEL1t:                   // -- Offset 0x180
    stp     x0, x1, [sp,#-16]!
    stp     x2, xzr, [sp,#-16]!
    adr     x0, ent3                // -- x0 will be used for the exception description
    ldr     x0, [x0]                // -- load the address of the string
    adr     x2, Panic               // -- x1 exception state structure, x2 exception target
    b       HandlerMore             // -- get out of this table as quick as possible
ent3:
    .quad   _ent3

//
// -- Synchronous EL1h Exception Handler Entry Point
//    ----------------------------------------------
    .align      7
vectorSyncEL1h:                     // -- Offset 0x200
    stp     x0, x1, [sp,#-16]!
    stp     x2, xzr, [sp,#-16]!
    adr     x0, ent4                // -- x0 will be used for the exception description
    ldr     x0, [x0]                // -- load the address of the string
    adr     x2, Panic               // -- x1 exception state structure, x2 exception target
    b       HandlerMore             // -- get out of this table as quick as possible
ent4:
    .quad   _ent4

//
// -- Synchronous IRQ EL1h Exception Handler Entry Point
//    --------------------------------------------------
    .align      7
vectorIrqEL1h:                      // -- Offset 0x280
    stp     x0, x1, [sp,#-16]!
    stp     x2, xzr, [sp,#-16]!
    adr     x0, ent5                // -- x0 will be used for the exception description
    ldr     x0, [x0]                // -- load the address of the string
    adr     x2, IrqHandler          // -- x1 exception state structure, x2 exception target
    b       HandlerMore             // -- get out of this table as quick as possible
ent5:
    .quad   _ent5

//
// -- Synchronous FIQ EL1h Exception Handler Entry Point
//    --------------------------------------------------
    .align      7
vectorFiqEL1h:                      // -- Offset 0x300
    stp     x0, x1, [sp,#-16]!
    stp     x2, xzr, [sp,#-16]!
    adr     x0, ent6                // -- x0 will be used for the exception description
    ldr     x0, [x0]                // -- load the address of the string
    adr     x2, FiqHandler          // -- x1 exception state structure, x2 exception target
    b       HandlerMore             // -- get out of this table as quick as possible
ent6:
    .quad   _ent6

//
// -- Synchronous SError EL1h Exception Handler Entry Point
//    -----------------------------------------------------
    .align      7
vectorSErrorEL1h:                   // -- Offset 0x380
    stp     x0, x1, [sp,#-16]!
    stp     x2, xzr, [sp,#-16]!
    adr     x0, ent7                // -- x0 will be used for the exception description
    ldr     x0, [x0]                // -- load the address of the string
    adr     x2, Panic               // -- x1 exception state structure, x2 exception target
    b       HandlerMore             // -- get out of this table as quick as possible
ent7:
    .quad   _ent7

//
// -- Synchronous EL0 Exception Handler Entry Point
//    ---------------------------------------------
    .align      7
vectorSyncEL0:                      // -- Offset 0x400
    stp     x0, x1, [sp,#-16]!
    stp     x2, xzr, [sp,#-16]!
    adr     x0, ent8                // -- x0 will be used for the exception description
    ldr     x0, [x0]                // -- load the address of the string
    adr     x2, Panic               // -- x1 exception state structure, x2 exception target
    b       HandlerMore             // -- get out of this table as quick as possible
ent8:
    .quad   _ent8

//
// -- Synchronous IRQ EL0 Exception Handler Entry Point
//    -------------------------------------------------
    .align      7
vectorIrqEL0:                       // -- Offset 0x480
    stp     x0, x1, [sp,#-16]!
    stp     x2, xzr, [sp,#-16]!
    adr     x0, ent9                // -- x0 will be used for the exception description
    ldr     x0, [x0]                // -- load the address of the string
    adr     x2, Panic               // -- x1 exception state structure, x2 exception target
    b       HandlerMore             // -- get out of this table as quick as possible
ent9:
    .quad   _ent9

//
// -- Synchronous FIQ EL0 Exception Handler Entry Point
//    -------------------------------------------------
    .align      7
vectorFiqEL0:                       // -- Offset 0x500
    stp     x0, x1, [sp,#-16]!
    stp     x2, xzr, [sp,#-16]!
    adr     x0, entA                // -- x0 will be used for the exception description
    ldr     x0, [x0]                // -- load the address of the string
    adr     x2, Panic               // -- x1 exception state structure, x2 exception target
    b       HandlerMore             // -- get out of this table as quick as possible
entA:
    .quad   _entA

//
// -- Synchronous SError EL0 Exception Handler Entry Point
//    ----------------------------------------------------
    .align      7
vectorSErrorEL0:                    // -- Offset 0x580
    stp     x0, x1, [sp,#-16]!
    stp     x2, xzr, [sp,#-16]!
    adr     x0, entB                // -- x0 will be used for the exception description
    ldr     x0, [x0]                // -- load the address of the string
    adr     x2, Panic               // -- x1 exception state structure, x2 exception target
    b       HandlerMore             // -- get out of this table as quick as possible
entB:
    .quad   _entB

//
// -- Synchronous EL0 Exception Handler Entry Point (AArch32)
//    -------------------------------------------------------
    .align      7
vectorSyncEL0_32:                   // -- Offset 0x600
    stp     x0, x1, [sp,#-16]!
    stp     x2, xzr, [sp,#-16]!
    adr     x0, entC                // -- x0 will be used for the exception description
    ldr     x0, [x0]                // -- load the address of the string
    adr     x2, Panic               // -- x1 exception state structure, x2 exception target
    b       HandlerMore             // -- get out of this table as quick as possible
entC:
    .quad   _entC

//
// -- Synchronous IRQ EL0 Exception Handler Entry Point (AArch32)
//    -----------------------------------------------------------
    .align      7
vectorIrqEL0_32:                    // -- Offset 0x680
    stp     x0, x1, [sp,#-16]!
    stp     x2, xzr, [sp,#-16]!
    adr     x0, entD                // -- x0 will be used for the exception description
    ldr     x0, [x0]                // -- load the address of the string
    adr     x2, Panic               // -- x1 exception state structure, x2 exception target
    b       HandlerMore             // -- get out of this table as quick as possible
entD:
    .quad   _entD

//
// -- Synchronous FIQ EL0 Exception Handler Entry Point (AArch32)
//    -----------------------------------------------------------
    .align      7
vectorFiqEL0_32:                    // -- Offset 0x700
    stp     x0, x1, [sp,#-16]!
    stp     x2, xzr, [sp,#-16]!
    adr     x0, entE                // -- x0 will be used for the exception description
    ldr     x0, [x0]                // -- load the address of the string
    adr     x2, Panic               // -- x1 exception state structure, x2 exception target
    b       HandlerMore             // -- get out of this table as quick as possible
entE:
    .quad   _entE

//
// -- Synchronous SError EL0 Exception Handler Entry Point (AArch32)
//    --------------------------------------------------------------
    .align      7
vectorSErrorEL0_32:                 // -- Offset 0x780
    stp     x0, x1, [sp,#-16]!
    stp     x2, xzr, [sp,#-16]!
    adr     x0, entF                // -- x0 will be used for the exception description
    ldr     x0, [x0]                // -- load the address of the string
    adr     x2, Panic               // -- x1 exception state structure, x2 exception target
    b       HandlerMore             // -- get out of this table as quick as possible
entF:
    .quad   _entF



//
// -- This point takes the common parts of the exception handler and restors when we will be able to
//    ----------------------------------------------------------------------------------------------
HandlerMore:
    stp     x3, x4, [sp,#-16]!
    stp     x5, x6, [sp,#-16]!
    stp     x7, x8, [sp,#-16]!
    stp     x9, x10, [sp,#-16]!
    stp     x11, x12, [sp,#-16]!
    stp     x13, x14, [sp,#-16]!
    stp     x15, x16, [sp,#-16]!
    stp     x17, x18, [sp,#-16]!
    stp     x19, x20, [sp,#-16]!
    stp     x21, x22, [sp,#-16]!
    stp     x23, x24, [sp,#-16]!
    stp     x25, x26, [sp,#-16]!
    stp     x27, x28, [sp,#-16]!
    stp     x29, x30, [sp,#-16]!

    // -- round out the parameters
    mov     x1, sp                      // -- x1 now contains the address of the structure with the reg contents
    blr     x2                          // -- jump to the handler

    // -- restore the state and return
    ldp     x29, x30, [sp], #16
    ldp     x27, x28, [sp], #16
    ldp     x25, x26, [sp], #16
    ldp     x23, x24, [sp], #16
    ldp     x21, x22, [sp], #16
    ldp     x19, x20, [sp], #16
    ldp     x17, x18, [sp], #16
    ldp     x15, x16, [sp], #16
    ldp     x13, x14, [sp], #16
    ldp     x11, x12, [sp], #16
    ldp     x9, x10, [sp], #16
    ldp     x7, x8, [sp], #16
    ldp     x5, x6, [sp], #16
    ldp     x3, x4, [sp], #16
    ldp     x2, xzr, [sp], #16
    ldp     x0, x1, [sp], #16

    eret



.section    .rodata
_ent0:
    .asciz     "Synchronous EL1t Exception"
_ent1:
    .asciz     "Synchronous IRQ EL1t Exception"
_ent2:
    .asciz     "Synchronous FIQ EL1t Exception"
_ent3:
    .asciz     "SError EL1t Exception"
_ent4:
    .asciz     "Synchronous EL1h Exception"
_ent5:
    .asciz     "Synchronous IRQ EL1h Exception"
_ent6:
    .asciz     "Synchronous FIQ EL1h Exception"
_ent7:
    .asciz     "SError EL1h Exception"
_ent8:
    .asciz     "Synchronous EL0 Exception"
_ent9:
    .asciz     "Synchronous IRQ EL0 Exception"
_entA:
    .asciz     "Synchronous FIQ EL0 Exception"
_entB:
    .asciz     "SError EL0 Exception"
_entC:
    .asciz     "Synchronous EL0 Exception (AArch32)"
_entD:
    .asciz     "Synchronous IRQ EL0 Exception (AArch32)"
_entE:
    .asciz     "Synchronous FIQ EL0 Exception (AArch32)"
_entF:
    .asciz     "SError EL0 Exception (AArch32)"




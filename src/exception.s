//===================================================================================================================
//
//  exception.s -- This source contains the code for all exception targets
//
//        Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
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
//    stp     x2, x3, [sp,#-16]!
    adr     x0, ent5                // -- x0 will be used for the exception description
    ldr     x0, [x0]                // -- load the address of the string
    adr     x2, IrqHandler          // -- x1 exception state structure, x2 exception target
    b       HandlerMore                // -- get out of this table as quick as possible
//    b       HandlerMorePcb             // -- get out of this table as quick as possible
ent5:
    .quad   _ent5

//
// -- Synchronous FIQ EL1h Exception Handler Entry Point
//    --------------------------------------------------
    .align      7
vectorFiqEL1h:                      // -- Offset 0x300
    stp     x0, x1, [sp,#-16]!
    stp     x2, xzr, [sp,#-16]!
//    stp     x2, x3, [sp,#-16]!
    adr     x0, ent6                // -- x0 will be used for the exception description
    ldr     x0, [x0]                // -- load the address of the string
    adr     x2, FiqHandler          // -- x1 exception state structure, x2 exception target
    b       HandlerMore             // -- get out of this table as quick as possible
//    b       HandlerMorePcb             // -- get out of this table as quick as possible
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


//
// -- This is currently for FIQ and IRQ interrupts, which might cause a
//    reschedule.  In these cases, the intent here is to limit the stack
//    use and store everything in the Process PCB struct.
//    x0 thru x3 are saved on the stack for now.
//    x0 -- the description of the fault (can be overwritten)
//    x1 -- the pointer to the registers on the stack (invalid for this target)
//    x2 -- the address of the handler function
//    x3 -- unused and can be overwritten
//    -------------------------------------------------------------------------
HandlerMorePcb:
    mrs     x0, tpidr_el1                   // the address of the per-cpu structure
    add     x0, x0, #8                      // offset to the current process
    ldr     x1, [x0]                        // the address of the current process PCB
    mov     x0, x1                          // save this address for later

    add     x1, x1, #32                     // move past x0 thru x3 for the moment

    stp     x4, x5, [x1,#16]                // store 2 registers
    stp     x6, x7, [x1,#16]                // store 2 registers
    stp     x8, x9, [x1,#16]                // store 2 registers
    stp     x10, x11, [x1,#16]              // store 2 registers
    stp     x12, x13, [x1,#16]              // store 2 registers
    stp     x14, x15, [x1,#16]              // store 2 registers
    stp     x16, x17, [x1,#16]              // store 2 registers
    stp     x18, x19, [x1,#16]              // store 2 registers
    stp     x20, x21, [x1,#16]              // store 2 registers
    stp     x22, x23, [x1,#16]              // store 2 registers
    stp     x24, x25, [x1,#16]              // store 2 registers
    stp     x26, x27, [x1,#16]              // store 2 registers
    stp     x28, x29, [x1,#16]              // store 2 registers
    str     x30, [x1], #8                   // store 1 register

    mrs     x3, sp_el0                      // get the EL0 sp
    str     x3, [x1], #8                    // store 1 register

    mrs     x3, sp_el1                      // get the EL1 sp
    str     x3, [x1], #8                    // store 1 register

    mrs     x3, elr_el1                     // get the ELR_EL1 reg
    str     x3, [x1], #8                    // store 1 register

    mrs     x3, spsr_el1                    // get the spsr_el1 reg
    str     x3, [x1], #8                    // store 1 register

    ldp     x7, x8, [sp], #16               // pop x2 & x3 from the stack
    ldp     x5, x6, [sp], #16               // pop x0 & x1 from the stack

    stp     x5, x6, [x0], #16               // store 2 registers
    stp     x7, x8, [x0], #16               // store 2 registers

    blr     x2                              // jump to the handler

    mrs     x0, tpidr_el1                   // the address of the per-cpu structure
    add     x0, x0, #8                      // offset to the current process
    ldr     x1, [x0]                        // the address of the current process PCB
    mov     x0, x1                          // save this address for later

    ldp     x28, x29, [x1], #16             // this will place x0 & x1 in x28 & x29
    stp     x28, x29, [sp,#-16]!            // and push them on the stack for later

    ldp     x2, x3, [x1], #16               // restore 2 registers
    ldp     x4, x5, [x1], #16               // restore 2 registers
    ldp     x6, x7, [x1], #16               // restore 2 registers
    ldp     x8, x9, [x1], #16               // restore 2 registers
    ldp     x10, x11, [x1], #16             // restore 2 registers
    ldp     x12, x13, [x1], #16             // restore 2 registers
    ldp     x14, x15, [x1], #16             // restore 2 registers
    ldp     x16, x17, [x1], #16             // restore 2 registers
    ldp     x18, x19, [x1], #16             // restore 2 registers
    ldp     x20, x21, [x1], #16             // restore 2 registers
    ldp     x22, x23, [x1], #16             // restore 2 registers
    ldp     x24, x25, [x1], #16             // restore 2 registers
    ldp     x26, x27, [x1], #16             // restore 2 registers
    ldp     x28, x29, [x1], #16             // restore 2 registers
    ldr     x30, [x1], #8                   // restore 1 register

    ldr     x0, [x1], #8                    // restore sp_el0
    msr     sp_el0, x0

    ldr     x0, [x1], #8                    // abandon sp_el1
    msr     sp_el1, x0
    isb

    ldr     x0, [x1], #8                    // restore elr_el1
    msr     elr_el1, x0

    ldr     x0, [x1], #8                    // restore spsr_el1
    msr     spsr_el1, x0

    ldp     x0, x1, [sp], #16               // this will place x0 & x1 in x28 & x29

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




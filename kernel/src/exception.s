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
    .globl      RestoreTask
    .extern     Reschedule
    .extern     SvcHandler
    .include    "asm.inc"


//
// -- This is the vector table
//    ------------------------
    .align      11                      // -- align to 2K




vectorTable:
//
// -- Synchronous EL1 Exception Handler Entry Point using the thread stack (not used)
//    -------------------------------------------------------------------------------
    .align      7
vectorSyncEL1t:                     // -- Offset 0x000
    stp     x0, x1, [sp,#-16]!
    stp     x2, x3, [sp,#-16]!
    adr     x0, ent0                // -- x0 will be used for the exception description
    ldr     x0, [x0]                // -- load the address of the string
    adr     x2, Panic               // -- x1 exception state structure, x2 exception target
    b       PanicHandler             // -- get out of this table as quick as possible
    .align      3
ent0:
    .quad   _ent0

//
// -- Synchronous IRQ EL1 Exception Handler Entry Point using the thread stack (not used)
//    -----------------------------------------------------------------------------------
    .align      7
vectorIrqEL1t:                      // -- Offset 0x080
    stp     x0, x1, [sp,#-16]!
    stp     x2, x3, [sp,#-16]!
    adr     x0, ent1                // -- x0 will be used for the exception description
    ldr     x0, [x0]                // -- load the address of the string
    adr     x2, Panic               // -- x1 exception state structure, x2 exception target
    b       PanicHandler             // -- get out of this table as quick as possible
    .align      3
ent1:
    .quad   _ent1

//
// -- Synchronous FIQ EL1 Exception Handler Entry Point using the thread stack (not used)
//    -----------------------------------------------------------------------------------
    .align      7
vectorFiqEL1t:                      // -- Offset 0x100
    stp     x0, x1, [sp,#-16]!
    stp     x2, x3, [sp,#-16]!
    adr     x0, ent2                // -- x0 will be used for the exception description
    ldr     x0, [x0]                // -- load the address of the string
    adr     x2, Halt                // -- x1 exception state structure, x2 exception target
    b       PanicHandler             // -- get out of this table as quick as possible
    .align      3
ent2:
    .quad   _ent2

//
// -- Synchronous SError EL1 Exception Handler Entry Point using the thread stack (not used)
//    --------------------------------------------------------------------------------------
    .align      7
vectorSErrorEL1t:                   // -- Offset 0x180
    stp     x0, x1, [sp,#-16]!
    stp     x2, x3, [sp,#-16]!
    adr     x0, ent3                // -- x0 will be used for the exception description
    ldr     x0, [x0]                // -- load the address of the string
    adr     x2, Panic               // -- x1 exception state structure, x2 exception target
    b       PanicHandler             // -- get out of this table as quick as possible
    .align      3
ent3:
    .quad   _ent3

//
// -- Synchronous EL1 Exception Handler Entry Point using the handler stack
//    ---------------------------------------------------------------------
    .align      7
vectorSyncEL1h:                     // -- Offset 0x200
    stp     x0, x1, [sp,#-16]!
    stp     x2, x3, [sp,#-16]!
    adr     x0, ent4                // -- x0 will be used for the exception description
    ldr     x0, [x0]                // -- load the address of the string
    adr     x2, Panic               // -- x1 exception state structure, x2 exception target
    b       PanicHandler             // -- get out of this table as quick as possible
    .align      3
ent4:
    .quad   _ent4

//
// -- Synchronous IRQ EL1 Exception Handler Entry Point using the handler stack
//    -------------------------------------------------------------------------
    .align      7
vectorIrqEL1h:                      // -- Offset 0x280
    msr     daifclr, #0x1           // re-enable FIQ for halting the kernel
    stp     x0, x1, [sp,#-16]!
    stp     x2, x3, [sp,#-16]!
    adr     x2, IrqHandler          // -- x1 exception state structure, x2 exception target
    b       HandlerMoreIrq          // -- get out of this table as quick as possible
    .align      3
ent5:
    .quad   _ent5

//
// -- Synchronous FIQ EL1 Exception Handler Entry Point using the handler stack
//    -------------------------------------------------------------------------
    .align      7
vectorFiqEL1h:                      // -- Offset 0x300
    msr     daifset, #0xf           // -- stop all other interrupts
    stp     x0, x1, [sp,#-16]!
    stp     x2, x3, [sp,#-16]!
    adr     x2, FiqHandler          // -- x1 exception state structure, x2 exception target
    b       HandlerMoreFiq          // -- get out of this table as quick as possible
    .align      3
ent6:
    .quad   _ent6

//
// -- Synchronous SError EL1 Exception Handler Entry Point using the handler stack
//    ----------------------------------------------------------------------------
    .align      7
vectorSErrorEL1h:                   // -- Offset 0x380
    stp     x0, x1, [sp,#-16]!
    stp     x2, x3, [sp,#-16]!
    adr     x0, ent7                // -- x0 will be used for the exception description
    ldr     x0, [x0]                // -- load the address of the string
    adr     x2, Panic               // -- x1 exception state structure, x2 exception target
    b       PanicHandler             // -- get out of this table as quick as possible
    .align      3
ent7:
    .quad   _ent7

//
// -- Synchronous EL0 Exception Handler Entry Point as a normal `svc` request from EL0
//    --------------------------------------------------------------------------------
    .align      7
vectorSyncEL0:                      // -- Offset 0x400
    stp     x0, x1, [sp,#-16]!
    stp     x2, x3, [sp,#-16]!
    adr     x2, SvcHandler          // -- x1 exception state structure, x2 exception target
    b       HandlerMoreSvc          // -- get out of this table as quick as possible
    .align      3
ent8:
    .quad   _ent8

//
// -- Synchronous IRQ EL0 Exception Handler Entry Point (not used)
//    ------------------------------------------------------------
    .align      7
vectorIrqEL0:                       // -- Offset 0x480
    msr     daifclr, #0x1           // re-enable FIQ for halting the kernel
    stp     x0, x1, [sp,#-16]!
    stp     x2, x3, [sp,#-16]!
    adr     x2, IrqHandler          // -- x1 exception state structure, x2 exception target
    b       HandlerMoreIrq          // -- get out of this table as quick as possible
    .align      3
ent9:
    .quad   _ent9

//
// -- Synchronous FIQ EL0 Exception Handler Entry Point (not used)
//    ------------------------------------------------------------
    .align      7
vectorFiqEL0:                       // -- Offset 0x500
    msr     daifset, #0xf           // -- stop all other interrupts
    stp     x0, x1, [sp,#-16]!
    stp     x2, x3, [sp,#-16]!
    adr     x2, FiqHandler          // -- x1 exception state structure, x2 exception target
    b       HandlerMoreFiq          // -- get out of this table as quick as possible
    .align      3
entA:
    .quad   _entA

//
// -- Synchronous SError EL0 Exception Handler Entry Point (not used)
//    ---------------------------------------------------------------
    .align      7
vectorSErrorEL0:                    // -- Offset 0x580
    stp     x0, x1, [sp,#-16]!
    stp     x2, x3, [sp,#-16]!
    adr     x0, entB                // -- x0 will be used for the exception description
    ldr     x0, [x0]                // -- load the address of the string
    adr     x2, Panic               // -- x1 exception state structure, x2 exception target
    b       PanicHandler             // -- get out of this table as quick as possible
    .align      3
entB:
    .quad   _entB

//
// -- Synchronous EL0 Exception Handler Entry Point (AArch32)
//    -------------------------------------------------------
    .align      7
vectorSyncEL0_32:                   // -- Offset 0x600
    stp     x0, x1, [sp,#-16]!
    stp     x2, x3, [sp,#-16]!
    adr     x0, entC                // -- x0 will be used for the exception description
    ldr     x0, [x0]                // -- load the address of the string
    adr     x2, Reschedule               // -- x1 exception state structure, x2 exception target
    b       PanicHandler             // -- get out of this table as quick as possible
    .align      3
entC:
    .quad   _entC

//
// -- Synchronous IRQ EL0 Exception Handler Entry Point (AArch32)
//    -----------------------------------------------------------
    .align      7
vectorIrqEL0_32:                    // -- Offset 0x680
    stp     x0, x1, [sp,#-16]!
    stp     x2, x3, [sp,#-16]!
    adr     x0, entD                // -- x0 will be used for the exception description
    ldr     x0, [x0]                // -- load the address of the string
    adr     x2, Panic               // -- x1 exception state structure, x2 exception target
    b       PanicHandler             // -- get out of this table as quick as possible
    .align      3
entD:
    .quad   _entD

//
// -- Synchronous FIQ EL0 Exception Handler Entry Point (AArch32)
//    -----------------------------------------------------------
    .align      7
vectorFiqEL0_32:                    // -- Offset 0x700
    stp     x0, x1, [sp,#-16]!
    stp     x2, x3, [sp,#-16]!
    adr     x0, entE                // -- x0 will be used for the exception description
    ldr     x0, [x0]                // -- load the address of the string
    adr     x2, Panic               // -- x1 exception state structure, x2 exception target
    b       PanicHandler             // -- get out of this table as quick as possible
    .align      3
entE:
    .quad   _entE

//
// -- Synchronous SError EL0 Exception Handler Entry Point (AArch32)
//    --------------------------------------------------------------
    .align      7
vectorSErrorEL0_32:                 // -- Offset 0x780
    stp     x0, x1, [sp,#-16]!
    stp     x2, x3, [sp,#-16]!
    adr     x0, entF                // -- x0 will be used for the exception description
    ldr     x0, [x0]                // -- load the address of the string
    adr     x2, Panic               // -- x1 exception state structure, x2 exception target
    b       PanicHandler             // -- get out of this table as quick as possible
    .align      3
entF:
    .quad   _entF



//
// -- This point takes the common parts of the exception handler and restors when we will be able to
//    ----------------------------------------------------------------------------------------------
PanicHandler:
    mov     x1,X0                           // save the error message

    mrs     x0, tpidr_el1                   // this is the address of the per-cpu structure for this core
    str     x1, [x0, #PERCPU_PANICMSG]      // save the panic msg to the structure
//    ldr     x3, [x0, #PERCPU_IRQSTACK]      // get the stack we will use for the IRQ
    adr     x3, panicStack                  // get the address of the special stack for panic
    ldr     x3, [x3]                        // and get the TOS value

    ldr     x0, [x0, #PERCPU_CURTHREAD]     // get the current thread pcb address
                                            //    this address is also the start of the aarch64 context structure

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

    isb                                     // create an instruction synchronizaion barrier
    mov     sp, x3                          // set the new stack
    isb                                     // create an instruction synchronizaion barrier

    mrs     x1, sp_el0                      // get the sp for EL0
    str     x1, [x0, #AARCH64_SPEL0]        // save it into the structure

    mrs     x1, elr_el1                     // get the exception link register
    str     x1, [x0, #AARCH64_ELREL1]       // save it into the struture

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

    ldr     x0, [x0, #AARCH64_X0]           // Go get the error message string
    br      x2                              // jump to the handler
    b       Halt



//
// -- This is currently for FIQ and IRQ interrupts, which might cause a
//    reschedule.  In these cases, the intent here is to limit the stack
//    use and store everything in the Process PCB struct.
//    x0 thru x3 are saved on the stack for now.
//    x0 -- the description of the fault (invalid for this target)
//    x1 -- the pointer to the registers on the stack (invalid for this target)
//    x2 -- the address of the handler function
//    x3 -- unused and can be overwritten
//    -------------------------------------------------------------------------
HandlerMoreSvc:
    mrs     x0, tpidr_el1                   // this is the address of the per-cpu structure for this core
    ldr     x3, [x0, #PERCPU_SVCSTACK]      // get the stack we will use for the FIQ

    b       HandlerMorePcb

HandlerMoreFiq:
    mrs     x0, tpidr_el1                   // this is the address of the per-cpu structure for this core
    ldr     x3, [x0, #PERCPU_FIQSTACK]      // get the stack we will use for the FIQ

    b       HandlerMorePcb

HandlerMoreIrq:
    mrs     x0, tpidr_el1                   // this is the address of the per-cpu structure for this core
    ldr     x3, [x0, #PERCPU_IRQSTACK]      // get the stack we will use for the IRQ

    // ... fall through


    //
    // -- until we can extract the registers stored on the current stack, we do not want to
    //    use this stack any more than we need to.  We have already used it for 4 registers
    //    ---------------------------------------------------------------------------------
HandlerMorePcb:
    ldr     x0, [x0, #PERCPU_CURTHREAD]     // get the current thread pcb address
                                            //    this address is also the start of the aarch64 context structure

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

    isb                                     // create an instruction synchronizaion barrier
    mov     sp, x3                          // set the new stack
    isb                                     // create an instruction synchronizaion barrier

    mrs     x1, sp_el0                      // get the sp for EL0
    str     x1, [x0, #AARCH64_SPEL0]        // save it into the structure

    mrs     x1, elr_el1                     // get the exception link register
    str     x1, [x0, #AARCH64_ELREL1]       // save it into the struture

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

    blr     x2                              // jump to the handler
    bl      Reschedule                      // always try to reschedule (x0 is assumed overwritten)

    // -- fall through


RestoreTask:
    //
    // -- All interrupts and other processes which will restore a task will end up here.  This is
    //    the standard procedure for returning to a new process.
    //    * x0-x3 were clobbered (actually guaranteed)
    //    * the curThread may have been overwritten as a task swap
    //    * sp will need to be updated
    //    ---------------------------------------------------------------------------------------

    mrs     x0, tpidr_el1                   // the address of the per-cpu structure
    ldr     x0, [x0, #PERCPU_CURTHREAD]     // get the current thread pcb address

    ldr     x30, [x0, #AARCH64_X30]         // load x30 from the structure properly
    ldr     x29, [x0, #AARCH64_X29]         // load x29 from the structure properly
    ldr     x28, [x0, #AARCH64_X28]         // load x28 from the structure properly
    ldr     x27, [x0, #AARCH64_X27]         // load x27 from the structure properly
    ldr     x26, [x0, #AARCH64_X26]         // load x26 from the structure properly
    ldr     x25, [x0, #AARCH64_X25]         // load x25 from the structure properly
    ldr     x24, [x0, #AARCH64_X24]         // load x24 from the structure properly
    ldr     x23, [x0, #AARCH64_X23]         // load x23 from the structure properly
    ldr     x22, [x0, #AARCH64_X22]         // load x22 from the structure properly
    ldr     x21, [x0, #AARCH64_X21]         // load x21 from the structure properly
    ldr     x20, [x0, #AARCH64_X20]         // load x20 from the structure properly
    ldr     x19, [x0, #AARCH64_X19]         // load x19 from the structure properly
    ldr     x18, [x0, #AARCH64_X18]         // load x18 from the structure properly
    ldr     x17, [x0, #AARCH64_X17]         // load x17 from the structure properly
    ldr     x16, [x0, #AARCH64_X16]         // load x16 from the structure properly
    ldr     x15, [x0, #AARCH64_X15]         // load x15 from the structure properly
    ldr     x14, [x0, #AARCH64_X14]         // load x14 from the structure properly
    ldr     x13, [x0, #AARCH64_X13]         // load x13 from the structure properly
    ldr     x12, [x0, #AARCH64_X12]         // load x12 from the structure properly
    ldr     x11, [x0, #AARCH64_X11]         // load x11 from the structure properly
    ldr     x10, [x0, #AARCH64_X10]         // load x10 from the structure properly
    ldr     x9, [x0, #AARCH64_X9]           // load x9 from the structure properly
    ldr     x8, [x0, #AARCH64_X8]           // load x8 from the structure properly
    ldr     x7, [x0, #AARCH64_X7]           // load x7 from the structure properly
    ldr     x6, [x0, #AARCH64_X6]           // load x6 from the structure properly
    ldr     x5, [x0, #AARCH64_X5]           // load x5 from the structure properly
    ldr     x4, [x0, #AARCH64_X4]           // load x4 from the structure properly

    ldr     x1, [x0, #AARCH64_TTBR0EL1]     // load ttbr0_el1 from the struture
    msr     ttbr0_el1, x1                   // restore the mmu mapping :: TODO: Disabling this line is hiding a different problem
    dsb     ish                         // Ensure table write is complete
    tlbi    vmalle1is                   // Invalidate the entire TLB
    dsb     ish                         // Ensure invalidation completes
    isb                                 // Synchronize execution context

    ldr     x1, [x0, #AARCH64_SPSREL1]      // load spsr_el1 from the struture
    msr     spsr_el1, x1                    // status register

    ldr     x1, [x0, #AARCH64_ELREL1]       // load elr_el1 from the struture
    msr     elr_el1, x1                     // restore the return point

    ldr     x1, [x0, #AARCH64_SPEL0]        // load sp_el0 from the struture
    msr     sp_el0, x1                      // restore the stack

    ldr     x1, [x0, #AARCH64_SPEL1]        // load sp_el1 from the struture
    isb                                     // create an instruction synchronizaion barrier
    mov     sp, x1                          // restore the current stack
    isb                                     // create an instruction synchronizaion barrier


    //
    // -- Now, we need to re-decorate the stack with the proper values from the initial push
    //    ----------------------------------------------------------------------------------
    ldr     x1, [x0, #AARCH64_X0]           // load x0 from the struture
    str     x1, [sp, #X0_LOC]               // and put it back on the stack

    ldr     x1, [x0, #AARCH64_X1]           // load x1 from the struture
    str     x1, [sp, #X1_LOC]               // and put it back on the stack

    ldr     x1, [x0, #AARCH64_X2]           // load x2 from the struture
    str     x1, [sp, #X2_LOC]               // and put it back on the stack

    ldr     x1, [x0, #AARCH64_X3]           // load x3 from the struture
    str     x1, [sp, #X3_LOC]               // and put it back on the stack

    ldp     x2, x3, [sp], #16               // restore x2 & x3
    ldp     x0, x1, [sp], #16               // restore x0 & x1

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
    .asciz     "Synchronous EL1 Exception without EL change"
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




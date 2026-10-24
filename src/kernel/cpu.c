//===================================================================================================================
//
//! @file   cpu.c           This file implements the CPU cores structures and related functions
//!
//! @copyright      Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//!
//! @details        This file contains the code to abstract the CPU.
//!
//!  |    Date     | Tracker | Version | Pgmr | Description                                                     |
//!  | ----------- | ------- | ------- | ---- | --------------------------------------------------------------- |
//!  | 2025-Aug-31 |   R10   |  0.0.0  | ADCL | Initial version                                                 |
//
//===================================================================================================================



#include "kernel.h"



//-----------------------------------------------------------------------------------
//! The CPU structure initialization data.
//! The @ref cpu structure is initialized here.  All of the elements are read only or
//! protected by per-core interrupt and not accessed from normal code.
//-----------------------------------------------------------------------------------
struct PerCpuData_t cpu[4] = {
    {
        .coreId = 0,
        .online = false,
        .curThread = NULL,
        .idleThread = NULL,
        .svcStack = NULL,
        .irqStack = 0,
        .fiqStack = 0,
        .preemptCount = 0,
        .needResched = false,
        .irqDepth = 0,
        .tempQ = { 0 },
        .insert = 0,
        .timerTicks = 0,
    },
    {
        .coreId = 1,
        .online = false,
        .curThread = NULL,
        .idleThread = NULL,
        .svcStack = NULL,
        .irqStack = 0,
        .fiqStack = 0,
        .preemptCount = 0,
        .needResched = false,
        .irqDepth = 0,
        .tempQ = { 0 },
        .insert = 0,
        .timerTicks = 0,
    },
    {
        .coreId = 2,
        .online = false,
        .curThread = NULL,
        .idleThread = NULL,
        .svcStack = NULL,
        .irqStack = 0,
        .fiqStack = 0,
        .preemptCount = 0,
        .needResched = false,
        .irqDepth = 0,
        .tempQ = { 0 },
        .insert = 0,
        .timerTicks = 0,
    },
    {
        .coreId = 3,
        .online = false,
        .curThread = NULL,
        .idleThread = NULL,
        .svcStack = NULL,
        .irqStack = 0,
        .fiqStack = 0,
        .preemptCount = 0,
        .needResched = false,
        .irqDepth = 0,
        .tempQ = { 0 },
        .insert = 0,
        .timerTicks = 0,
    },
};



//------------------------------------------------------------------------------------
//! Halt the cpu.
//! Disable interrupts and enter a low-power busy wait.  This functions never returns.
//------------------------------------------------------------------------------------
void Halt(void) {
    DisableInterrupts();
    while (true) {
        WFE();
    }
}



// --------------------------------------------------------------------
//! Perform the Early Per Core Initialization.
//! As the name implies, there is also a @ref LatePerCoreInit function.
//! @param      c       This i the core in question to be initializaed.
// --------------------------------------------------------------------
void EarlyPerCoreInit(int c)
{
    struct PerCpuData_t *core = &(cpu[c]);

    // -- allocate stacks for this core
    kprintf("Early core init for core %d\n", c);
    core->irqStack = (void *)AllocateKernelStack();
    core->fiqStack = (void *)AllocateKernelStack();
    core->svcStack = (void *)AllocateKernelStack();
    WriteTPIDR_EL1((addr64_t)core);
}



//---------------------------------------------------------------------------------
//! Late Per Core Initialization.
//! As the name implies, there is also an @ref EarlyPerCoreInit function.  This
//! initialization takes place after all the other initialization is complete.
//! It is the final tasks to be completed as it also enables interrupts, starting
//! the operating system running.
//---------------------------------------------------------------------------------
void LatePerCoreInit(int c)
{
    SetTcr_El1();

    //  clear the Starting address
    WriteTTBR0_EL1(0);

    //  only online when we can respond to IPI and Panic()s
    cpu[c].online = true;

    while (!cpu[0].online || !cpu[1].online || !cpu[2].online || !cpu[3].online) {
        MemoryVisibilityBarrier();
    }

    lockStackEnabled = true;
    MemoryVisibilityBarrier();

    EnableInterrupts();         //  delay enabling interrupts as long as possible
}



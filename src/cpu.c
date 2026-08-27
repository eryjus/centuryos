//===================================================================================================================
//
//  cpu.c -- This file implements the CPU cores structures and related functions
//
//        Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2025-Aug-31    R10     0.0.0   ADCL  Initial version
//
//===================================================================================================================



#include "kernel.h"



//
// -- The CPU structure initialization data
//    -------------------------------------
struct PerCpuData_t cpu[4] = {
    {
        .coreId = 0,
        .online = true,
        .curThread = NULL,
        .idleThread = NULL,
        .svcStack = NULL,
        .irqStack = 0,
        .fiqStack = 0,
        .preemptCount = 0,
        .needResched = false,
        .irqDepth = 0,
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
        .timerTicks = 0,
    },
};


//
// -- Halt the cpu
//    ------------
void Halt(void) { DisableInterrupts(); while (true) { WFE(); } }



//
// -- Per Core Initialization
//    -----------------------
void PerCoreInit(int c)
{
    struct PerCpuData_t *core = &(cpu[c]);

    // -- allocate stacks for this core
    core->irqStack = (void *)AllocateKernelStack();
    core->fiqStack = (void *)AllocateKernelStack();
    core->svcStack = (void *)AllocateKernelStack();
    WriteTPIDR_EL1((addr64_t)core);

}




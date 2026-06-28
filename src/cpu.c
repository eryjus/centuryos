//===================================================================================================================
//
//  cpu.c -- This file implements the CPU cores structures and related functions
//
//        Copyright (c)  2025      -- Adam Clark; See LICENSE.md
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
//        .kernelStack = (void *)(0x80000 - 0x10000),
//        .irqStack = 0,
        .preemptCount = 0,
        .needResched = false,
        .irqDepth = 0,
        .timerTicks = 0,
//        .tlsBase = NULL,
//        .features = 0,
//        .contextSwitches = 0,
//        .cacheFlushNeeded = false,
    },
    {
        .coreId = 1,
        .online = false,
        .curThread = NULL,
        .idleThread = NULL,
//        .kernelStack = (void *)(0x80000 - 0x20000),
//        .irqStack = 0,
        .preemptCount = 0,
        .needResched = false,
        .irqDepth = 0,
        .timerTicks = 0,
//        .tlsBase = NULL,
//        .features = 0,
//        .contextSwitches = 0,
//        .cacheFlushNeeded = false,
    },
    {
        .coreId = 2,
        .online = false,
        .curThread = NULL,
        .idleThread = NULL,
//        .kernelStack = (void *)(0x80000 - 0x30000),
//        .irqStack = 0,
        .preemptCount = 0,
        .needResched = false,
        .irqDepth = 0,
        .timerTicks = 0,
//        .tlsBase = NULL,
//        .features = 0,
//        .contextSwitches = 0,
//        .cacheFlushNeeded = false,
    },
    {
        .coreId = 3,
        .online = false,
        .curThread = NULL,
        .idleThread = NULL,
//        .kernelStack = (void *)(0x80000 - 0x40000),
//        .irqStack = 0,
        .preemptCount = 0,
        .needResched = false,
        .irqDepth = 0,
        .timerTicks = 0,
//        .tlsBase = NULL,
//        .features = 0,
//        .contextSwitches = 0,
//        .cacheFlushNeeded = false,
    },
};


//
// -- Halt the cpu
//    ------------
void Halt(void) { while (true) {} }




//===================================================================================================================
//
//  k-print.h -- This header contains all the structure and prototypes for kernel stacks
//
//        Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2026-Jul-01    680     0.0.0   ADCL  Initial version
//
//===================================================================================================================


#pragma once



//
// -- We will allocate 16 K for stacks but maintain the first page as a guard
//    -----------------------------------------------------------------------
#define STACK_SIZE (16 * 1024)



extern void *panicStack;



//
// -- Kernel stack management functions
//    ---------------------------------
void *AllocateKernelStack(void);
void FreeKernelStack(void* stackTop);
void DumpKernelStacks(void);


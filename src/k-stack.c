//===================================================================================================================
//
//  k-print.c -- This header contains all the structure and prototypes for kernel stacks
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


#include "kernel.h"



//
// -- This structure is used to manage the kernel stacks
//    --------------------------------------------------
typedef struct {
    uint64_t alloc[16];
} KernelStackManader_t;



//
// -- The kernel manager
//    ------------------
KernelStackManader_t kStackMgr = { 0 };







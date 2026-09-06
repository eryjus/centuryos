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
// -- 128 bytes / 8 bytes per qword = 16 qwords for the array length
//    --------------------------------------------------------------
#define STACK_ARRAY_SIZE 128
const addr64_t STACK_START = 0xffffff9000000000;


//
// -- This structure is used to manage the kernel stacks
//    --------------------------------------------------
typedef struct {
    uint64_t map[STACK_ARRAY_SIZE];
} KernelStackManader_t;



//
// -- The kernel manager (all stacks are available)
//    ---------------------------------------------
KernelStackManader_t kStackMgr = { 0llu };


//
// -- Returns virtual address of the *top* of the usable stack (mapped and ready for SP)
//    ----------------------------------------------------------------------------------
void *AllocateKernelStack(void)
{
    for (int i = 0; i < STACK_ARRAY_SIZE; i ++) {
        if (kStackMgr.map[i] == (~((uint64_t)0))) continue;

        for (int j = 0; j < (int)sizeof(uint64_t) * 8; j ++) {
            if (!(kStackMgr.map[i] & (1 << j))) {
                kStackMgr.map[i] |= (1 << j);

                addr64_t stack = (i * 64) + j;
                stack *= STACK_SIZE;
                stack += STACK_START;

                // -- now we have the base of the stack, skip the guard page and then map the other pages
                stack += PAGE_SIZE;

                MmuMapPage(stack, PmmAlloc(ORD_4K).frameBlock, ((1ul << 54) | (1 << 10) | (0b11 << 8) | (0b011 << 2) | 3));
                stack += PAGE_SIZE;

                MmuMapPage(stack, PmmAlloc(ORD_4K).frameBlock, ((1ul << 54) | (1 << 10) | (0b11 << 8) | (0b011 << 2) | 3));
                stack += PAGE_SIZE;

                MmuMapPage(stack, PmmAlloc(ORD_4K).frameBlock, ((1ul << 54) | (1 << 10) | (0b11 << 8) | (0b011 << 2) | 3));
                stack += PAGE_SIZE;

                return (void *)stack;
            }
        }
    }

    SavePanicEl1("Out of memory allocating a kernel stack");
}



//
// -- Free a kernel stack
//    -------------------
void FreeKernelStack(void* stackTop)
{
    SavePanicEl1("The `FreeKernelStack()` function is not fully implemented!\n");
    // TODO: Redmine #693
    addr64_t stack = (addr64_t)stackTop;


    //
    // -- perform some sanity checks
    //    --------------------------
    if (stack < STACK_START || stack > STACK_START + (STACK_ARRAY_SIZE * 64 * STACK_SIZE)) return;
    if (stack & (~(STACK_SIZE - 1))) stack = (stack & (~(STACK_SIZE - 1))) + STACK_SIZE;

    stack -= PAGE_SIZE;
    //MmuUnmapPage(stack);

    stack -= PAGE_SIZE;
    //MmuUnmapPage(stack);

    stack -= PAGE_SIZE;
    //MmuUnmapPage(stack);

    // -- this final adjustment puts the stack back to the bottom
    stack -= PAGE_SIZE;
    stack -= STACK_START;
    stack /= STACK_SIZE;

    int i = stack / 64;
    int j = stack % 64;

    kStackMgr.map[i] &= ~(1 << j);
}




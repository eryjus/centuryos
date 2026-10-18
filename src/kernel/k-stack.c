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



//-------------------------------------------------------------------
//! 1024 stacks / 64 bits per qword = 16 qwords for the array length.
//! With 16 qwords, we have the abillity to hold 16 * 8 * 8 = 1024
//! kernel stacks.  This is total overkill.
//-------------------------------------------------------------------
#define STACK_ARRAY_SIZE 16



//----------------------------------------
//! The start address of the kernel stacks
//----------------------------------------
const addr64_t STACK_START = 0xffffff9000000000;



//----------------------------------------------------
//! This structure is used to manage the kernel stacks
//----------------------------------------------------
typedef struct KernelStackManader_t {
    uint64_t map[STACK_ARRAY_SIZE];     //!< The bitmap of the kernel stacks
} KernelStackManader_t;



//------------------------------------------------
//! The kernel manager (all stacks are available).
//------------------------------------------------
KernelStackManader_t kStackMgr = { 0llu };



//----------------------------------------------------------------
//! This variable holds the specific stack for calls to @ref Panic
//----------------------------------------------------------------
void *panicStack;



//------------------------------
//! Output which stacks are used
//------------------------------
void DumpKernelStacks(void)
{
//    int used = 0;

//    kprintf("Dumping kernel stack usage:\n\n");
//    kprintf("  Kernel Stack Base\n");
//    kprintf("  ------------------\n");

//    for (int i = 0; i < STACK_ARRAY_SIZE; i ++) {
//        if (kStackMgr.map[i] == (~((uint64_t)0))) continue;
//
//        for (int j = 0; j < 64; j ++) {
//            if ((kStackMgr.map[i] & (1 << j))) {
//                kprintf("  %p\n", (((i * 64) + j) * STACK_SIZE) + STACK_START);
//                used ++;
//            }
//        }
//    }

//    kprintf("\n%d stacks used\n", used);
}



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

                MmuMapPage(stack, PmmAlloc(ORD_4K).frameBlock, PTE_KERNEL_DATA);
                stack += PAGE_SIZE;

                MmuMapPage(stack, PmmAlloc(ORD_4K).frameBlock, PTE_KERNEL_DATA);
                stack += PAGE_SIZE;

                MmuMapPage(stack, PmmAlloc(ORD_4K).frameBlock, PTE_KERNEL_DATA);
                stack += PAGE_SIZE;

                kprintf("Allocated a stack at TOS %p, base %p\n", stack, stack - 4096 * 4);

                return (void *)stack;
            }
        }
    }

    SavePanicEl1("Out of memory allocating a kernel stack");
}



//
// -- Free a kernel stack
//    -------------------
void FreeKernelStack(void *stackTop)
{
//    addr64_t stack = (addr64_t)stackTop;
//
    kprintf("Freeing Kernel stack at %p\n", stackTop);
    DumpKernelStacks();
//
//
//    //
//    // -- perform some sanity checks
//    //    --------------------------
//    if (stack < STACK_START || stack > STACK_START + (STACK_ARRAY_SIZE * 64 * STACK_SIZE)) return;
//    if (stack & (~(STACK_SIZE - 1))) stack = (stack & (~(STACK_SIZE - 1))) + STACK_SIZE;
//
//    stack -= PAGE_SIZE;
//    PmmFree(MmuUnmapKernelPage(stack), ORD_4K);
//
//    stack -= PAGE_SIZE;
//    PmmFree(MmuUnmapKernelPage(stack), ORD_4K);
//
//    stack -= PAGE_SIZE;
//    PmmFree(MmuUnmapKernelPage(stack), ORD_4K);
//
//    // -- this final adjustment puts the stack back to the bottom
//    stack -= PAGE_SIZE;
//    stack -= STACK_START;
//    stack /= STACK_SIZE;
//
//    int i = stack / 64;
//    int j = stack % 64;
//
//    kStackMgr.map[i] &= ~(1 << j);
//
//    DumpKernelStacks();
}




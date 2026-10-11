//===================================================================================================================
//
//  asm.c -- This file is a special case for converting C structs into asm .EQU which can be used as needed
//
//        Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2026-Jul-02    R10     0.0.0   ADCL  Initial version
//
//===================================================================================================================



#include "kernel.h"



//
// -- This dummy function will go nowhere
//    -----------------------------------
void dummy(void) {
    //
    // -- Here are some important offsets from PerCpuData_t
    //    -------------------------------------------------
    asm volatile(".equ PERCPU_CURTHREAD, %0" :: "i" (offsetof(struct PerCpuData_t, curThread)));
    asm volatile(".equ PERCPU_IDLETHREAD, %0" :: "i" (offsetof(struct PerCpuData_t, idleThread)));
    asm volatile(".equ PERCPU_IRQSTACK, %0" :: "i" (offsetof(struct PerCpuData_t, irqStack)));
    asm volatile(".equ PERCPU_FIQSTACK, %0" :: "i" (offsetof(struct PerCpuData_t, fiqStack)));
    asm volatile(".equ PERCPU_SVCSTACK, %0" :: "i" (offsetof(struct PerCpuData_t, svcStack)));
    asm volatile(".equ PERCPU_NEEDRESCHED, %0" :: "i" (offsetof(struct PerCpuData_t, needResched)));
    asm volatile(".equ PERCPU_PANICMSG, %0" :: "i" (offsetof(struct PerCpuData_t, panicMsg)));



    //
    // -- Here are some system call functions that we can provide
    //    -------------------------------------------------------
    asm volatile(".equ SVC_YIELD, %0" :: "i" (SVC_YIELD));
    asm volatile(".equ SVC_PANIC, %0" :: "i" (SVC_PANIC));
    asm volatile(".equ SVC_QUIT, %0" :: "i" (SVC_QUIT));



    //
    // -- some stack offsets related to saving state
    //    ------------------------------------------
    asm volatile(".equ X0_LOC, 16");
    asm volatile(".equ X1_LOC, 24");
    asm volatile(".equ X2_LOC, 0");
    asm volatile(".equ X3_LOC, 8");



    //
    // -- Here are some important offsets from ProcessControlBlock_t
    //    ----------------------------------------------------------
    asm volatile(".equ PCB_CONTEXT, %0" :: "i" (offsetof(struct ProcessControlBlock_t, context)));
    asm volatile(".equ PCB_KERNEL_STACK, %0" :: "i"(offsetof(struct ProcessControlBlock_t, kernelStackBase)));
    asm volatile(",equ PCB_DAIF, %0" :: "i"(offsetof(struct ProcessControlBlock_t, daif)));



    //
    // -- Here are all the important offsets from AArch64Context_t
    //    --------------------------------------------------------
    asm volatile(".equ AARCH64_X0, %0" :: "i" (offsetof(struct AArch64Context_t, x0)));
    asm volatile(".equ AARCH64_X1, %0" :: "i" (offsetof(struct AArch64Context_t, x1)));
    asm volatile(".equ AARCH64_X2, %0" :: "i" (offsetof(struct AArch64Context_t, x2)));
    asm volatile(".equ AARCH64_X3, %0" :: "i" (offsetof(struct AArch64Context_t, x3)));
    asm volatile(".equ AARCH64_X4, %0" :: "i" (offsetof(struct AArch64Context_t, x4)));
    asm volatile(".equ AARCH64_X5, %0" :: "i" (offsetof(struct AArch64Context_t, x5)));
    asm volatile(".equ AARCH64_X6, %0" :: "i" (offsetof(struct AArch64Context_t, x6)));
    asm volatile(".equ AARCH64_X7, %0" :: "i" (offsetof(struct AArch64Context_t, x7)));
    asm volatile(".equ AARCH64_X8, %0" :: "i" (offsetof(struct AArch64Context_t, x8)));
    asm volatile(".equ AARCH64_X9, %0" :: "i" (offsetof(struct AArch64Context_t, x9)));
    asm volatile(".equ AARCH64_X10, %0" :: "i" (offsetof(struct AArch64Context_t, x10)));
    asm volatile(".equ AARCH64_X11, %0" :: "i" (offsetof(struct AArch64Context_t, x11)));
    asm volatile(".equ AARCH64_X12, %0" :: "i" (offsetof(struct AArch64Context_t, x12)));
    asm volatile(".equ AARCH64_X13, %0" :: "i" (offsetof(struct AArch64Context_t, x13)));
    asm volatile(".equ AARCH64_X14, %0" :: "i" (offsetof(struct AArch64Context_t, x14)));
    asm volatile(".equ AARCH64_X15, %0" :: "i" (offsetof(struct AArch64Context_t, x15)));
    asm volatile(".equ AARCH64_X16, %0" :: "i" (offsetof(struct AArch64Context_t, x16)));
    asm volatile(".equ AARCH64_X17, %0" :: "i" (offsetof(struct AArch64Context_t, x17)));
    asm volatile(".equ AARCH64_X18, %0" :: "i" (offsetof(struct AArch64Context_t, x18)));
    asm volatile(".equ AARCH64_X19, %0" :: "i" (offsetof(struct AArch64Context_t, x19)));
    asm volatile(".equ AARCH64_X20, %0" :: "i" (offsetof(struct AArch64Context_t, x20)));
    asm volatile(".equ AARCH64_X21, %0" :: "i" (offsetof(struct AArch64Context_t, x21)));
    asm volatile(".equ AARCH64_X22, %0" :: "i" (offsetof(struct AArch64Context_t, x22)));
    asm volatile(".equ AARCH64_X23, %0" :: "i" (offsetof(struct AArch64Context_t, x23)));
    asm volatile(".equ AARCH64_X24, %0" :: "i" (offsetof(struct AArch64Context_t, x24)));
    asm volatile(".equ AARCH64_X25, %0" :: "i" (offsetof(struct AArch64Context_t, x25)));
    asm volatile(".equ AARCH64_X26, %0" :: "i" (offsetof(struct AArch64Context_t, x26)));
    asm volatile(".equ AARCH64_X27, %0" :: "i" (offsetof(struct AArch64Context_t, x27)));
    asm volatile(".equ AARCH64_X28, %0" :: "i" (offsetof(struct AArch64Context_t, x28)));
    asm volatile(".equ AARCH64_X29, %0" :: "i" (offsetof(struct AArch64Context_t, x29)));
    asm volatile(".equ AARCH64_X30, %0" :: "i" (offsetof(struct AArch64Context_t, x30)));
    asm volatile(".equ AARCH64_SPEL0, %0" :: "i" (offsetof(struct AArch64Context_t, sp_el0)));
    asm volatile(".equ AARCH64_SPEL1, %0" :: "i" (offsetof(struct AArch64Context_t, sp_el1)));
    asm volatile(".equ AARCH64_ELREL1, %0" :: "i" (offsetof(struct AArch64Context_t, elr_el1)));
    asm volatile(".equ AARCH64_SPSREL1, %0" :: "i" (offsetof(struct AArch64Context_t, spsr_el1)));
    asm volatile(".equ AARCH64_TTBR0EL1, %0" :: "i" (offsetof(struct AArch64Context_t, ttbr0_el1)));



    //
    // -- Some constants needed MMU Flags
    //    -------------------------------
    asm volatile(".equ MAIR_VALUE, %0" :: "i"(MAIR_VALUE));
    asm volatile(".equ PTE_KERNEL_CODE, %0" :: "i"(PTE_KERNEL_CODE));
    asm volatile(".equ PTE_KERNEL_RODATA, %0" :: "i"(PTE_KERNEL_RODATA));
    asm volatile(".equ PTE_KERNEL_DATA, %0" :: "i"(PTE_KERNEL_DATA));
    asm volatile(".equ PTE_KERNEL_DATA_1G, %0" :: "i"(PTE_KERNEL_DATA_1G));
    asm volatile(".equ PTE_KERNEL_DEVICE, %0" :: "i"(PTE_KERNEL_DEVICE));
    asm volatile(".equ PTE_USER_CODE, %0" :: "i"(PTE_USER_CODE));
    asm volatile(".equ PTE_USER_RODATA, %0" :: "i"(PTE_USER_RODATA));
    asm volatile(".equ PTE_USER_DATA, %0" :: "i"(PTE_USER_DATA));
}



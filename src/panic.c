//===================================================================================================================
//
//  panic.c -- Panic stop the kernel from an unrecoverable error
//
//        Copyright (c)  2025      -- Adam Clark; See LICENSE.md
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2025-Jul-04   #595     0.0.0   ADCL  Initial version
//
//===================================================================================================================


#include "kernel.h"



//
// -- This function will panic stop the kernel, halting all the cores
//    ---------------------------------------------------------------
void Panic(const char *err)
{
    kprintf(CLEAR_SCREEN ATTR_BG_WHITE ATTR_FG_RED ATTR_BOLD ATTR_ITALICS "\nCentury-OS Crash Report\n" ATTR_NORMAL);
    kprintf("%s\n\n", err);

    uint64_t esr;
    __asm__ volatile("mrs %0, ESR_EL1" : "=r"(esr));
    uint32_t ec = (esr >> 26) & 0x3F;
    uint32_t iss = esr & 0x1FFFFFF;
    kprintf("Exception Class: %x, ISS: %x\n", ec, iss);

    addr64_t far;
    __asm__ volatile("mrs %0, FAR_EL1" : "=r"(far));
    kprintf("Fault Address: %p\n", far);

    uint64_t elr;
    __asm__ volatile("mrs %0, ELR_EL1" : "=r"(elr));
    kprintf("Program Counter: %p\n", elr);

    uint64_t spsr, current_el;
    __asm__ volatile("mrs %0, SPSR_EL1" : "=r"(spsr));
    __asm__ volatile("mrs %0, CurrentEL" : "=r"(current_el));
    kprintf("SPSR: %x, Current EL: %d\n\n", spsr, (current_el >> 2) & 0x3);

    kprintf("General Purpose Registers\n");
    kprintf(" X0: %p\n", 0);
    kprintf(" X1: %p\n", 0);
    kprintf(" X2: %p\n", 0);
    kprintf(" X3: %p\n", 0);
    kprintf(" X4: %p\n", 0);
    kprintf(" X5: %p\n", 0);
    kprintf(" X6: %p\n", 0);
    kprintf(" X7: %p\n", 0);
    kprintf(" X8: %p\n", 0);
    kprintf(" X9: %p\n", 0);
    kprintf("X10: %p\n", 0);
    kprintf("X11: %p\n", 0);
    kprintf("X12: %p\n", 0);
    kprintf("X13: %p\n", 0);
    kprintf("X14: %p\n", 0);
    kprintf("X15: %p\n", 0);
    kprintf("X16: %p\n", 0);
    kprintf("X17: %p\n", 0);
    kprintf("X19: %p\n", 0);
    kprintf("X20: %p\n", 0);
    kprintf("X20: %p\n", 0);
    kprintf("X21: %p\n", 0);
    kprintf("X22: %p\n", 0);
    kprintf("X23: %p\n", 0);
    kprintf("X24: %p\n", 0);
    kprintf("X25: %p\n", 0);
    kprintf("X26: %p\n", 0);
    kprintf("X27: %p\n", 0);
    kprintf("X28: %p\n", 0);
    kprintf("X29: %p\n", 0);
    kprintf("X30: %p\n\n", 0);

    uint64_t sp;
    __asm__ volatile("mov %0, sp" : "=r"(sp));
    kprintf("Stack Pointer: %p\n", sp);

    // Basic stack trace
    uint64_t fp;
    __asm__ volatile("mov %0, x29" : "=r"(fp));
    kprintf("Stack Trace:\n");
    while (fp && fp < 0x80000) {
        uint64_t lr = *(uint64_t *)(fp + 8); // Return address
        kprintf("  %p\n", lr);
        fp = *(uint64_t *)fp; // Next frame
    }
    kprintf("\n");

    extern uint64_t __text_start, __text_end, __rodata_start, __rodata_end;
    extern uint64_t __data_start, __data_end, __bss_start, __bss_end;
    kprintf("Text  : %p-%p\n", &__text_start, &__text_end);
    kprintf("ROData: %p-%p\n", &__rodata_start, &__rodata_end);
    kprintf("Data  : %p-%p\n", &__data_start, &__data_end);
    kprintf("BSS   : %p-%p\n\n", &__bss_start, &__bss_end);

    kprintf("Interrupts: %s (DAIF: %x)\n", (spsr & 0x3C0) ? "Disabled" : "Enabled", spsr & 0x3C0);

    kprintf(ATTR_NORMAL);
    Halt();
}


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
// -- handle interpreting the SPSR_EL1 register for the panic dump
//    ------------------------------------------------------------
static void DumpSPSR_EL1(void)
{
    union {
        uint64_t dword;
        struct {
            int m3_0        : 4;    // -- mode
            int m4          : 1;    // -- execution state
            int t           : 1;    // -- T32 instruction state
            int f           : 1;    // -- FIQ mask
            int i           : 1;    // -- IRQ mask
            int a           : 1;    // -- SError interrupt mask
            int e           : 1;    // -- Endianness
            int it1         : 6;    // -- if-then bits 7:2
            int ge          : 4;    // -- Greater than or Equal flags
            int il          : 1;    // -- Illegal execution state
            int ss          : 1;    // -- Software Step
            int pan         : 1;    // -- Privileged Access Never
            int ssbs        : 1;    // -- Speculative Store Bypass
            int dit         : 1;    // -- Data Independent Timing
            int it2         : 2;    // -- if-then bits 1:0
            int q           : 1;    // -- Overflow/Saturation flag
            int v           : 1;    // -- Overflow condition flag
            int c           : 1;    // -- Carry condition flag
            int z           : 1;    // -- Zero condition flag
            int n           : 1;    // -- Negative condition flag
            int __unused    : 32;   // -- unused bits
        } __attribute__((packed));
    } spsr_el1;

    spsr_el1.dword = ReadSPSR_EL1();

    //
    // -- output the Mode and execution state values
    //    ------------------------------------------
    kprintf("SPSR: %p\n", spsr_el1);
    kprintf("   Mode (M) : %x (", spsr_el1.m3_0);

    switch (spsr_el1.m3_0) {
        case 0b0000: kprintf("User)");            break;
        case 0b0001: kprintf("FIQ)");             break;
        case 0b0010: kprintf("IRQ)");             break;
        case 0b0011: kprintf("Supervisor)");      break;
        case 0b0111: kprintf("Abort)");           break;
        case 0b1011: kprintf("Undefined)");       break;
        case 0b1111: kprintf("System)");          break;
        default:     kprintf("Illegal Return)");  break;
    }

    kprintf("     Execution State: AArch%s", spsr_el1.m4 ? "32" : "64");
    kprintf("      Instruction Set: %c32\n", spsr_el1.t ? 'T' : 'A');


    //
    // -- output some state information
    //    -----------------------------
    kprintf("   Interrupt Masks: %c %c %c",
            spsr_el1.f ? 'F' : 'f', spsr_el1.i ? 'I' : 'i', spsr_el1.a ? 'A' : 'a'
    );
    kprintf("    Condition Flags: %c %c %c %c %c",
            spsr_el1.n ? 'N' : 'n', spsr_el1.z ? 'Z' : 'z', spsr_el1.c ? 'C' : 'c',
            spsr_el1.v ? 'V' : 'v', spsr_el1.q ? 'Q' : 'q'
    );
    kprintf("    Endianness: %s-endian\n", spsr_el1.e ? "Big" : "Little");


    //
    // -- IT Block usage with T32
    //    -----------------------
    unsigned int it = (spsr_el1.it1 << 2) | (spsr_el1.it2);
    kprintf("   IT Block Condition and Instruction Counts: %x", it);
    kprintf("          GE value: %x\n", spsr_el1.ge);


    //
    // -- Other flags
    //    -----------
    kprintf("   Illegal Execution: %s", spsr_el1.il ? "IL" : "il");
    kprintf("     Software Step: %s", spsr_el1.ss ? "ON " : "off");
    kprintf("            Privileged Access Never: %s\n", spsr_el1.pan ? "ON " : "off");


    kprintf("   Speculative Store Bypass: %s ", spsr_el1.ssbs ? "ON " : "off");
    kprintf("      Data Independent Timing: %s\n", spsr_el1.dit ? "ON " : "off");
}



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
    DumpSPSR_EL1();
    spsr = ReadSPSR_EL1();
    __asm__ volatile("mrs %0, CurrentEL" : "=r"(current_el));
    kprintf("\nCurrent EL: %d\n\n", (current_el >> 2) & 0x3);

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


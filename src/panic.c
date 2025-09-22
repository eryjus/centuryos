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
    uint64_t spsr_el1;

    spsr_el1 = ReadSPSR_EL1();

    //
    // -- output the Mode and execution state values
    //    ------------------------------------------
    kprintf("SPSR: %p\n", spsr_el1);
    kprintf("   Mode (M)  . . . . . . . : %x (", spsr_el1 & 0x1f);

    switch (spsr_el1 & 0x1f) {
        case 0b00000:   kprintf("EL0t");        break;
        case 0b00100:   kprintf("EL1t");        break;
        case 0b00101:   kprintf("EL1h");        break;
        case 0b01000:   kprintf("EL2t");        break;
        case 0b01001:   kprintf("EL2h");        break;
        case 0b01100:   kprintf("EL3t");        break;
        case 0b01101:   kprintf("EL3h");        break;
        default:        kprintf("Unknown)");    break;
    }
    kprintf(")\n");

    kprintf("   Execution State . . . . : AArch%s\n", (spsr_el1 & (1 << 4)) ? "32" : "64");
    kprintf("   Endianness  . . . . . . : %s-endian\n", (spsr_el1 & (1 << 9)) ? "Big" : "Little");
    kprintf("   Interrupt Masks . . . . : %c %c %c\n",
            (spsr_el1 & (1 << 6)) ? 'F' : 'f', // F
            (spsr_el1 & (1 << 7)) ? 'I' : 'i', // I
            (spsr_el1 & (1 << 8)) ? 'A' : 'a'); // A
    kprintf("   Condition Flags . . . . : %c %c %c %c\n",
            (spsr_el1 & (1 << 31)) ? 'N' : 'n', // N
            (spsr_el1 & (1 << 30)) ? 'Z' : 'z', // Z
            (spsr_el1 & (1 << 29)) ? 'C' : 'c', // C
            (spsr_el1 & (1 << 28)) ? 'V' : 'v'); // V
    kprintf("   Illegal Execution . . . : %s\n", (spsr_el1 & (1 << 20)) ? "IL" : "il");
    kprintf("   Software Step . . . . . : %s\n", (spsr_el1 & (1 << 21)) ? "ON" : "off");
    kprintf("   Privileged Access Never : %s\n", (spsr_el1 & (1 << 22)) ? "ON" : "off");
    kprintf("   Speculative Store Bypass: %s\n", (spsr_el1 & (1 << 23)) ? "ON" : "off");
    kprintf("   Data Independent Timing : %s\n", (spsr_el1 & (1 << 24)) ? "ON" : "off");
}



//
// -- This function will panic stop the kernel, halting all the cores
//    ---------------------------------------------------------------
void Panic(const char *err, struct exception_t *reg)
{
    DisableFiq();

    if (GetCpuCore() != 0) MmioWrite32(ARM_CORE_MBOX_SET(0, 0), 0xffffffff);
    if (GetCpuCore() != 1) MmioWrite32(ARM_CORE_MBOX_SET(1, 1), 0xffffffff);
    if (GetCpuCore() != 2) MmioWrite32(ARM_CORE_MBOX_SET(2, 2), 0xffffffff);
    if (GetCpuCore() != 3) MmioWrite32(ARM_CORE_MBOX_SET(3, 3), 0xffffffff);

    while (MmioRead32(ARM_CORE_MBOX_RD_CLR(0, 0)) ||
            MmioRead32(ARM_CORE_MBOX_RD_CLR(1, 1)) ||
            MmioRead32(ARM_CORE_MBOX_RD_CLR(2, 2)) ||
            MmioRead32(ARM_CORE_MBOX_RD_CLR(3, 3))) { }

    kprintf(ATTR_BG_WHITE ATTR_FG_RED ATTR_BOLD ATTR_ITALICS "\nCentury-OS Crash Report\n" ATTR_NORMAL);
    kprintf("%s\n\n", err);
    kprintf("  Core %d\n\n", ReadMPIDR_EL1() & 0x03);

    uint64_t esr = ReadESR_EL1();
    kprintf("Raw ESR_EL1: %p\n", esr);
    uint32_t ec = (esr >> 26) & 0x3F;
    uint32_t iss = esr & 0x1FFFFFF;
    kprintf("Exception Class: %x, ISS: %x\n", ec, iss);

    addr64_t far = ReadFAR_EL1();
    kprintf("Fault Address: %p\n", far);

    uint64_t elr = ReadELR_EL1();
    kprintf("Program Counter: %p\n", elr);

    uint64_t current_el = ReadCurrentEL();
    DumpSPSR_EL1();
    kprintf("\nCurrent EL: %d\n\n", (current_el >> 2) & 0x3);

    kprintf("General Purpose Registers\n");
    kprintf(" X0: %p\n", reg->x0);
    kprintf(" X1: %p\n", reg->x1);
    kprintf(" X2: %p\n", reg->x2);
    kprintf(" X3: %p\n", reg->x3);
    kprintf(" X4: %p\n", reg->x4);
    kprintf(" X5: %p\n", reg->x5);
    kprintf(" X6: %p\n", reg->x6);
    kprintf(" X7: %p\n", reg->x7);
    kprintf(" X8: %p\n", reg->x8);
    kprintf(" X9: %p\n", reg->x9);
    kprintf("X10: %p\n", reg->x10);
    kprintf("X11: %p\n", reg->x11);
    kprintf("X12: %p\n", reg->x12);
    kprintf("X13: %p\n", reg->x13);
    kprintf("X14: %p\n", reg->x14);
    kprintf("X15: %p\n", reg->x15);
    kprintf("X16: %p\n", reg->x16);
    kprintf("X17: %p\n", reg->x17);
    kprintf("X18: %p\n", reg->x18);
    kprintf("X19: %p\n", reg->x19);
    kprintf("X20: %p\n", reg->x20);
    kprintf("X21: %p\n", reg->x21);
    kprintf("X22: %p\n", reg->x22);
    kprintf("X23: %p\n", reg->x23);
    kprintf("X24: %p\n", reg->x24);
    kprintf("X25: %p\n", reg->x25);
    kprintf("X26: %p\n", reg->x26);
    kprintf("X27: %p\n", reg->x27);
    kprintf("X28: %p\n", reg->x28);
    kprintf("X29: %p\n", reg->x29);
    kprintf("X30: %p\n\n", reg->x30);

    uint64_t sp = ReadSP();
    kprintf("Stack Pointer: %p\n", sp);

    // Basic stack trace
    uint64_t fp = ReadX29();
    kprintf("Stack Trace:\n");
    while (fp && fp < 0x80000) {
        uint64_t lr = *(uint64_t *)(fp + 8); // Return address
        kprintf("  %p\n", lr);
        fp = *(uint64_t *)fp; // Next frame
    }
    kprintf("\n");

    extern uint64_t __text_start_virt, __text_end_virt, __rodata_start_virt, __rodata_end_virt;
    extern uint64_t __data_start_virt, __data_end_virt, __bss_start_virt, __bss_end_virt;
    kprintf("Text  : %p-%p\n", &__text_start_virt, &__text_end_virt);
    kprintf("ROData: %p-%p\n", &__rodata_start_virt, &__rodata_end_virt);
    kprintf("Data  : %p-%p\n", &__data_start_virt, &__data_end_virt);
    kprintf("BSS   : %p-%p\n\n", &__bss_start_virt, &__bss_end_virt);

    kprintf(ATTR_NORMAL);
    Halt();
}


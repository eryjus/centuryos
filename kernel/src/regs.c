//===================================================================================================================
//
//! @file       regs.c      This source file contains more in-depth interactions with the registers, like dumping
//!
//! @copyright          Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//!
//! |    Date     | Tracker | Version | Pgmr | Description                                                      |
//! | ----------- | ------- | ------- | ---- | ---------------------------------------------------------------- |
//! | 2026-Oct-04 |  #776   |  0.0.0  | ADCL | Initial version                                                  |
//
//===================================================================================================================



#include "kernel.h"



//--------------------------------------------------------------------------------
//! Dump the contents of the `tcr_el1` register.
//! Dump and interpret the contents of the `tcr-el1` Translation Control Register.
//--------------------------------------------------------------------------------
void DumpTcr_El1(void)
{
    uint64_t tcr = ReadTCR_EL1();
    kprintf("TCR_EL1: %p\n", tcr);
    kprintf("  IPS   (34:32): 0x%x\n", (tcr >> 32) & 0b111);
    kprintf("  TG1   (31:30): 0x%x\n", (tcr >> 30) & 0b11);
    kprintf("  SH1   (29:28): 0x%x\n", (tcr >> 28) & 0b11);
    kprintf("  ORGN1 (27:26): 0x%x\n", (tcr >> 26) & 0b11);
    kprintf("  IRGN1 (25:24): 0x%x\n", (tcr >> 24) & 0b11);
    kprintf("  EPD1  (23)   : 0x%x\n", (tcr >> 23) & 0b1);
    kprintf("  A1    (22)   : 0x%x\n", (tcr >> 22) & 0b1);
    kprintf("  T1SZ  (21:16): 0x%x\n", (tcr >> 16) & 0b111111);
    kprintf("  TG0   (15:14): 0x%x\n", (tcr >> 14) & 0b11);
    kprintf("  SH0   (13:12): 0x%x\n", (tcr >> 12) & 0b11);
    kprintf("  ORGN0 (11:10): 0x%x\n", (tcr >> 10) & 0b11);
    kprintf("  IRGN0 (9:8)  : 0x%x\n", (tcr >> 8)  & 0b11);
    kprintf("  EPD0  (7)    : 0x%x\n", (tcr >> 7)  & 0b1);
    kprintf("  T0SZ  (5:0)  : 0x%x\n", (tcr >> 0)  & 0b111111);
}



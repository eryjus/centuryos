//===================================================================================================================
//
//  boot.s -- This is the entry point for the kernel initialization
//
//        Copyright (c)  2025      -- Adam Clark; See LICENSE.md
//
//  This source originally from https://wiki.osdev.org/Raspberry_Pi_Bare_Bones, governed by this disclaimer:
//       https://wiki.osdev.org/OSDev_Wiki:General_disclaimer
//
//  There is a difference between QEMU and real hardware.  QEMU will start all 4 processors at once.  Real hardware
//  will cage the APs until software asks for them to be started.  The first change is to stop the APs from
//  performing any setup.  This will be a simple spinlock.
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2025-Jul-02  Initial   0.0.0   ADCL  Initial version
//
//===================================================================================================================



//
// -- To keep this in the first portion of the binary
//    -----------------------------------------------
.section ".text.boot"

.globl _start
.org 0x80000


//
// -- Entry point for the kernel. Registers:
//    x0 -> 32 bit pointer to DTB in memory (primary core only) / 0 (secondary cores)
//    x1 -> 0
//    x2 -> 0
//    x3 -> 0
//    x4 -> 32 bit kernel entry point, _start location
//    ------------------------------------------------
_start:
    // -- determine if we are the primary CPU
    mrs x0, mpidr_el1       // Read core ID
    and x0, x0, #0x3        // Mask to get core ID (0–3 for RPi 3B)
    cbz x0, primary_core    // If core 0, jump to primary code


    // -- all other cores get trapped here
cage:
    wfe
    b   cage


primary_core:
    // -- set stack before our code
    ldr     x5, =_start
    mov     sp, x5

    // -- clear bss
    ldr     x5, =__bss_start
    ldr     w6, =__bss_size
1:  cbz     w6, 2f
    str     xzr, [x5], #8
    sub     w6, w6, #1
    cbnz    w6, 1b

    // -- jump to C code, should not return
2:  bl      kernel_main
    // -- for failsafe, halt this core


halt:
    wfe
    b halt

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
//  performing any setup.
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2025-Jul-02  Initial   0.0.0   ADCL  Initial version
//  2025-Jul-04   #584     0.0.0   ADCL  Rename the kernel entry point
//  2025-Jul-05   #595     0.0.0   ADCL  Rename Halt() and make it visible
//
//===================================================================================================================



//
// -- To keep this in the first portion of the binary
//    -----------------------------------------------
.globl      _start
.globl      Halt
.globl      Core1
.globl      Core2
.globl      Core3


.extern      vectorTable

.org 0x80000            // -- make sure this is before the .section directive to keep things clean
.section .text.boot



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
    mrs     x24, MPIDR_EL1          // Read core ID
    and     x24, x24, #0x3          // Mask to get core ID (0–3 for RPi 3B)


    // -- make sure this core is running at EL1 (other cores will need to do the same)
    mov     x1, xzr                 // clear x1
    msr     SCTLR_EL1, x1           // Disable MMU & Caches at EL1, our target

    mrs     x1, CurrentEL           // Read CurrentEL into x0
    ubfx    x1, x1, #2, #2          // Extract bits [3:2] to get EL (0, 1, 2, or 3)

    cmp     x1, #0                  // EL0 should not happen and it cannot be handled here
    beq     Halt
    cmp     x1, #2                  // Check for EL2
    beq     el2_entry               // EL2, jump there
    blo     el1_entry               // EL1, all good
                                    // fall through to EL3


el3_entry:
    // -- configure the destination code point
    mrs     x3, SCTLR_EL3
    bic     x3, x3, #(1 << 25)      // Clear EE (big-endian)
    msr     SCTLR_EL3, x3

    adr     x3, el2_entry           // we will drop from EL3 to EL2
    msr     ELR_EL3, x3             // set the return point

    // -- configure the state for EL2
    mov     x3, xzr                 // clear x3 (endianness)
    mov     x3, #0b1001             // set EL2 return state
    orr     x3, x3, #0b0111000000   // mask interrupts
    msr     SPSR_EL3, x3            // return state

    mov     x3, xzr
    orr     x3, x3, #(1 << 0)       // NS = 1
    orr     x3, x3, #(1 << 7)       // SMD = 1
    orr     x3, x3, #(1 << 10)      // RW = 1
    msr     SCR_EL3, x3             // Update the Secure Config Register (SCR)

    // -- set the stack for EL2
    ldr     x3, =_start             // set up the stack
    msr     SP_EL2, x3              // right before the startup code
    mov     sp, x3                  // current and destination stack

    // -- go to EL2
    eret


el2_entry:
    // -- Configure HCR_EL2 (Hypervisor Configuration Register)
    mov     x1, #(1 << 31)          // RW=1 (EL1 is AArch64)
    msr     HCR_EL2, x1

    mrs     x1, SCTLR_EL2
    bic     x1, x1, #(1 << 25)      // Clear EE
    bic     x1, x1, #(1 << 24)      // Clear E0E
    msr     SCTLR_EL2, x1

    // -- Set SPSR_EL2 for EL1 state
    mov     x1,xzr                  // clear endianness
    mov     x1, #(0b0101)           // EL1h (EL1 with SP_EL1), AArch64
    orr     x1, x1, #(1 << 6)       // Mask FIQ
    orr     x1, x1, #(1 << 7)       // Mask IRQ
    orr     x1, x1, #(1 << 8)       // Mask SError
    msr     SPSR_EL2, x1
    msr     SPSR_EL1, x1            // update EL1 as well

    mrs     x1, SCTLR_EL1
    bic     x1, x1, #(1 << 25)      // Clear EE
    bic     x1, x1, #(1 << 24)      // Clear E0E (EL0 endianness)
    msr     SCTLR_EL1, x1

    // -- Set ELR_EL2 to EL1 entry point
    adr     x1, el1_entry
    msr     ELR_EL2, x1

    // -- Return to EL1
    eret

el1_entry:
    // -- load the VBAR_EL1 register
    adr     x1, vectorTable
    msr     VBAR_EL1, x1


    cbz     x24, primary_core       // If core 0, jump to primary code


    // -- all other cores get trapped here
    mov     x25, #0xd8
    add     x25, x25, x24, lsl #3
cage:
    ldr     x5, [x25]
    cbz     x5, 1f
    br      x5
1:  wfe
    b       cage


primary_core:
    // -- set stack before anything else
    ldr     x5, =_start
    mov     sp, x5

    mrs     x5, SCTLR_EL1
    bic     x5, x5, #(1 << 9)       // Clear EE
    bic     x5, x5, #(1 << 25)      // Clear E0E
    msr     SCTLR_EL1, x5


    // -- clear bss
    ldr     x5, =__bss_start
    ldr     w6, =__bss_size
1:  cbz     w6, 2f
    str     xzr, [x5], #8
    sub     w6, w6, #1
    cbnz    w6, 1b


    // -- re-read the current EL for debugging in kernel_main
    mrs     x1, CurrentEL           // Read CurrentEL into x0
    ubfx    x1, x1, #2, #2          // Extract bits [3:2] to get EL (0, 1, 2, or 3)

    // -- jump to C code, should not return
2:  bl      kMain
    // -- for failsafe, halt this core


Halt:
    wfe
    b       Halt


Core1:
    mov     x5, #0x70000
    mov     sp, x5

    b       Core1Main
    b       Halt


Core2:
    mov     x5, #0x60000
    mov     sp, x5

    b       Core2Main
    b       Halt


Core3:
    mov     x5, #0x50000
    mov     sp, x5

    b       Core3Main
    b       Halt




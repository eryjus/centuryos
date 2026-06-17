//===================================================================================================================
//
//  memcpy.s -- A block memory copy function, provided by Grok
//
//        Copyright (c)  2025      -- Adam Clark; See LICENSE.md
//
//  memcpy for AArch64 bare metal
//  x0 = dest, x1 = src, x2 = n
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2025-Sep-24            0.0.0   ADCL  Initial version
//
//===================================================================================================================



    .section .text
    .global memcpy
    .type memcpy, %function

memcpy:
    // Check if n == 0, return if so
    cbz x2, .Ldone

    // Save destination address for return value
    mov x3, x0

.Lloop:
    // Load byte from source (x1), store to destination (x0)
    ldrb w4, [x1], #1    // Load byte from src, post-increment x1
    strb w4, [x0], #1    // Store byte to dest, post-increment x0
    subs x2, x2, #1      // Decrement byte count
    bne .Lloop           // Loop if more bytes remain

.Ldone:
    // Return original destination address (x3)
    mov x0, x3
    ret

    .size memcpy, .-memcpy
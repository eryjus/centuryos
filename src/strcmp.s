//===================================================================================================================
//
//  strcmp.s -- A String Compare function, provided by Grok
//
//        Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//
// Function: strcmp
// Compares two null-terminated strings
// Parameters:
//   x0: pointer to first string (s1)
//   x1: pointer to second string (s2)
// Returns:
//   x0: 0 if strings are equal,
//       negative if s1 < s2,
//       positive if s1 > s2
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2025-Jul-04            0.0.0   ADCL  Initial version
//
//===================================================================================================================



.section .text
.global strcmp


strcmp:
    // Save registers (per AArch64 calling convention)
    stp     x29, x30, [sp, #-16]! // Save frame pointer and link register

strcmp_loop:
    // Load bytes from s1 and s2
    ldrb    w2, [x0], #1          // Load byte from s1, post-increment x0
    ldrb    w3, [x1], #1          // Load byte from s2, post-increment x1

    // Check for null terminator
    cbz     w2, strcmp_end        // If s1 byte is null, end comparison
    cmp     w2, w3                // Compare bytes
    b.ne    strcmp_diff           // If bytes differ, compute difference

    // Bytes are equal, continue loop
    b       strcmp_loop

strcmp_end:
    // If s1 is null, check if s2 is also null
    cbz     w3, strcmp_equal      // If s2 byte is null, strings are equal
    mov     x0, #-1               // s1 ended first, s1 < s2
    b       strcmp_exit

strcmp_diff:
    // Compute difference: s1 byte - s2 byte
    sub     x0, x2, x3            // x0 = w2 - w3
    b       strcmp_exit

strcmp_equal:
    mov     x0, #0                // Strings are equal

strcmp_exit:
    // Restore registers and return
    ldp     x29, x30, [sp], #16   // Restore frame pointer and link register
    ret


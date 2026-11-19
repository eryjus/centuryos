//===================================================================================================================
//
//  exit.s -- Exit the running program without any cleanup
//
//        Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//
//  See `man 2 exit` -- this is intended to duplicate that functionality outlines for `_exit()`.
//
//  void _exit(int status) __attribute__((noreturn));
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2026-Jul-28            0.0.0   ADCL  Initial version
//
//===================================================================================================================



    .include    "asm.inc"

    .global     _exit
    .global     _Exit
    .type       _exit, %function
    .type       _Exit, %function
    .section    .text



_Exit:
_exit:
    stp     x29, x30, [sp, #-16]!       // Push frame pointer and link register
    mov     x29, sp                     // Set frame pointer to current stack pointer

    svc     #SVC_EXIT                   // execute the OS service interrupt, asking to exit the running process

    //-----------------------
    //  never returns to here
    //-----------------------


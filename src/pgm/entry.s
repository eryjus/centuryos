//===================================================================================================================
//
//  entry.s -- This is the common entry point for user-space programs
//
//        Copyright (c)       2026 -- Adam Clark; See LICENSE.md
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2026-Oct-08  Initial   0.0.0   ADCL  Initial version
//
//===================================================================================================================



//
// -- To keep this in the first portion of the binary
//    -----------------------------------------------
    .globl  _start
    .org    0x10000            // -- make sure this is before the .section directive to keep things clean
    .section    .entry


_start:
    b       main

    .align  3                   // align to 2^3 (8) bytes
textStart:
    .quad   _textStart

    .align      3
roStart:
    .quad   _roStart

    .align      3
dataStart:
    .quad   _dataStart

    .align      3
bssStart:
    .quad   _bssStart

    .align      3
bssEnd:
    .quad   _bssEnd



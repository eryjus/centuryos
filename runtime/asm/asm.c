//===================================================================================================================
//
//  asm.c -- This file is a special case for converting C structs into asm .EQU which can be used as needed
//
//        Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2026-Jul-02    R10     0.0.0   ADCL  Initial version
//
//===================================================================================================================



#include <sys/syscall.h>



//
// -- This dummy function will go nowhere
//    -----------------------------------
void dummy(void) {
    //
    // -- Here are some system call functions that we can provide
    //    -------------------------------------------------------
    asm volatile(".equ SVC_EXIT, %0" :: "i" (SVC_EXIT));
}



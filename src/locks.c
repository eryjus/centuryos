//===================================================================================================================
//
//  locks.c -- This file will contain all the locks in the system for easy retrieval
//
//        Copyright (c)  2025      -- Adam Clark; See LICENSE.md
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2025-Jul-07   #617     0.0.0   ADCL  Initial version
//
//===================================================================================================================


#include "kernel.h"


//
// -- This will be the complete collection of spinlocks
//    -------------------------------------------------
enum {
    SPIN_UART0,
    SPIN_LAST,              // <-- this must always be the last in the enum
};



//
// -- This table is made for iterating when required
//    ----------------------------------------------
static struct spinlock_t spinLocks[SPIN_LAST];



//
// -- the individual locks known to the system
//    ----------------------------------------
struct spinlock_t *spinlockUart0 = &spinLocks[SPIN_UART0];



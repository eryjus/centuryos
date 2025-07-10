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
static struct spinlock_t spinLocks[SPIN_LAST] __attribute__((aligned(1024))) = { 0 };



//
// -- the individual locks known to the system
//    ----------------------------------------
struct spinlock_t *spinlockUart0 = &spinLocks[SPIN_UART0];


#if 0
//
// -- Lock a Spinlock
//    ---------------
void SpinlockLock(struct spinlock_t *lock) {
    int exp, des;
    do {
        exp = 0;
        des = 1;
    } while (!__atomic_compare_exchange(&(lock->lock), &exp, &des, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST));
}


//
// -- Unlock a spinlock
//    -----------------
void SpinlockUnlock(struct spinlock_t *lock)
{
    lock->lock = 0;
}

#endif
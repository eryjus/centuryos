//===================================================================================================================
//
//  locks.c -- This file will contain all the locks in the system for easy retrieval
//
//        Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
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
static Spinlock_t spinLocks[SPIN_LAST] __attribute__((aligned(1024))) = { {0, -1, 0} };



//
// -- the individual locks known to the system
//    ----------------------------------------
Spinlock_t *spinlockUart0 = &spinLocks[SPIN_UART0];



//
// -- Lock a Spinlock
//    ---------------
void SpinlockLock(struct Spinlock_t *lock)
{
    int exp, des, res;
    uint64_t daif = ReadDaif();

    exp = 0;
    des = 1;
    DisableIrq();
    res = __atomic_compare_exchange(&(lock->lock), &exp, &des, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);

    while (!res) {
        if (daif & 2) EnableIrq();
        exp = 0;
        des = 1;
        DisableIrq();
        res = __atomic_compare_exchange(&(lock->lock), &exp, &des, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
    }

    lock->core = GetCpuCore();
    lock->daif = daif;
}


//
// -- Unlock a spinlock
//    -----------------
void SpinlockUnlock(struct Spinlock_t *lock)
{
    int daif = lock->daif;

    lock->core = 0;
    lock->lock = 0;
    lock->daif = 0;

    if (daif & 2) EnableIrq();
}


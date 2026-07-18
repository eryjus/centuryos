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

    exp = 0;
    des = 1;
    lock->daif = DisableInterrupts();
    res = __atomic_compare_exchange(&(lock->lock), &exp, &des, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);

    while (!res) {
        RestoreInterrupts(lock->daif);
        exp = 0;
        des = 1;
        lock->daif = DisableInterrupts();
        res = __atomic_compare_exchange(&(lock->lock), &exp, &des, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
    }

    __asm__ volatile ("dmb ish\ndsb ish\nisb");

    lock->core = GetCpuCore();
}


//
// -- Try a Spinlock
//    --------------
bool SpinlockTry(struct Spinlock_t *lock)
{
    int exp, des, res;

    __asm__ volatile ("dmb ish\ndsb ish\nisb");

    exp = 0;
    des = 1;
    lock->daif = DisableInterrupts();
    res = __atomic_compare_exchange(&(lock->lock), &exp, &des, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);

    if (!res) {
        RestoreInterrupts(lock->daif);
        return false;
    }

    __asm__ volatile ("dmb ish\ndsb ish\nisb");

    lock->core = GetCpuCore();
    return true;
}



//
// -- Unlock a spinlock
//    -----------------
void SpinlockUnlock(struct Spinlock_t *lock)
{
    uint64_t daif = lock->daif;

    lock->core = 0;
    lock->daif = 0;
    lock->lock = 0;

    __asm__ volatile ("dmb ish\ndsb ish\nisb");

    RestoreInterrupts(daif);
}



//
// -- Unlock a spinlock without changing interrupt status
//    ---------------------------------------------------
uint64_t SpinlockUnlockNoRestore(struct Spinlock_t *lock)
{
    uint64_t daif = lock->daif;

    lock->core = 0;
    lock->daif = 0;
    lock->lock = 0;

    __asm__ volatile ("dmb ish\ndsb ish\nisb");

    return daif;
}


// ===================================================================================================================
//
//!  @file          locks.c     This file will contain all the locks in the system
//!
//!  @copyright     Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//!
//!  @details       This file currently contains the implementation of spinlocks.
//!
//!     Date     | Tracker | Version | Pgmr | Description
//!  ----------- | ------- | ------- | ---- | -----------------------------------------------------------------------
//!  2025-Jul-07 |  #617   |  0.0.0  | ADCL | Initial version
//
// ===================================================================================================================


#include "kernel.h"


//---------------------------------------------------------------------------------------------------
//! This will be the complete collection of spinlocks.
//! @deprecated  This list will be removed in favor of individual locks in the appropriate structures
//---------------------------------------------------------------------------------------------------
enum {
    SPIN_UART0,
    SPIN_LAST,              //!< this must always be the last in the enum
};



//---------------------------------------------------------------------------------------------------
//! This table is made for iterating when required.
//! @deprecated  This list will be removed in favor of individual locks in the appropriate structures
//---------------------------------------------------------------------------------------------------
static Spinlock_t spinLocks[SPIN_LAST] __attribute__((aligned(1024))) = { {0, -1, 0} };



//----------------------------------------------------------------------------------------------------
//!  the individual locks known to the system.
//!  @deprecated  This list will be removed in favor of individual locks in the appropriate structures
//----------------------------------------------------------------------------------------------------
Spinlock_t *spinlockUart0 = &spinLocks[SPIN_UART0];



//-----------------------------------------------------------------------------------------------------------------
//! Lock a Spinlock.
//! This function does not return until the lock is obtailed.  When complete, `lock->core` is set to the core which
//! holds the lock and `lock->daif` holds the contents of the `DAIF` special register.  Interrupts are disabled.
//! @param lock  The lock structure on which to acquire the lock
//-----------------------------------------------------------------------------------------------------------------
void SpinlockLock(struct Spinlock_t *lock)
{
    int exp, des, res;

    exp = 0;
    des = 1;
    lock->daif = DisableInterrupts();
    MemoryBarrier();
    res = __atomic_compare_exchange(&(lock->lock), &exp, &des, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
    MemoryBarrier();

    while (!res) {
        RestoreInterrupts(lock->daif);
        exp = 0;
        des = 1;
        lock->daif = DisableInterrupts();
        MemoryBarrier();
        res = __atomic_compare_exchange(&(lock->lock), &exp, &des, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
        MemoryBarrier();
    }

    lock->core = GetCpuCore();
    MemoryBarrier();
}



//--------------------------------------------------------------------------------------------------------------------------
//! Try a Spinlock.
//! Attempts to lock a spinlock and if not successful on the first attempt return without locking.  If successful,
//! `lock->core` is set to the core which holds the lock and `lock->daif` holds the contents of the `DAIF` special register.
//! Interrupts are disabled.
//! @param lock  The lock structure on which to acquire the lock
//! @return      `true` if the lock was acquired, `false` otherwise.
//--------------------------------------------------------------------------------------------------------------------------
bool SpinlockTry(struct Spinlock_t *lock)
{
    int exp, des, res;

    exp = 0;
    des = 1;
    lock->daif = DisableInterrupts();
    MemoryBarrier();
    res = __atomic_compare_exchange(&(lock->lock), &exp, &des, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
    MemoryBarrier();

    if (!res) {
        RestoreInterrupts(lock->daif);
        return false;
    }

    lock->core = GetCpuCore();
    MemoryBarrier();

    return true;
}



//--------------------------------------------------------------------------------------------------------------------------
//! Unlock a spinlock.
//! Unlocks a spinlock and clears the tracking fields.  `lock->core` is set to `-1` to indicate that no core holds the lock.
//! `lock->diaf` is set to `0`.  Interrupts are restored to the state stored in `lock->diaf`.
//! @param lock  The lock on which to perform the unlock operation.
//--------------------------------------------------------------------------------------------------------------------------
void SpinlockUnlock(struct Spinlock_t *lock)
{
    MemoryBarrier();
    uint64_t daif = lock->daif;

    lock->core = -1;
    lock->daif = 0;
    lock->lock = 0;

    MemoryBarrier();

    RestoreInterrupts(daif);
}



//--------------------------------------------------------------------------------------------------------------------------
//! Unlock a spinlock without changing interrupt status.
//! Unlocks a spinlock and clears the tracking fields.  `lock->core` is set to `-1` to indicate that no core holds the lock.
//! `lock->diaf` is set to `0`.  Interrupts are *not* restored, but the state is returned tothe called for a later call to
//! @ref RestoreInterrupts().
//! @param lock  The lock on which to perform the unlock operation.
//! @return The previous state of the `DAIF` special register for a later call to @ref RestoreInterrupts().
//--------------------------------------------------------------------------------------------------------------------------
uint64_t SpinlockUnlockNoRestore(struct Spinlock_t *lock)
{
    MemoryBarrier();
    uint64_t daif = lock->daif;

    lock->core = -1;
    lock->daif = 0;
    lock->lock = 0;

    MemoryBarrier();

    return daif;
}


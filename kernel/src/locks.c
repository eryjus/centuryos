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



//-----------------------------------------------------------
//! Are tracking of lock stacks enabled?
//! Set to true when tracking of the lock stacks are enabled.
//-----------------------------------------------------------
bool lockStackEnabled;



//---------------------------------------------------------------------------------------------------
//! This table is made for iterating when required.
//! @deprecated  This list will be removed in favor of individual locks in the appropriate structures
//---------------------------------------------------------------------------------------------------
static Spinlock_t spinLocks[SPIN_LAST] __attribute__((aligned(1024))) = { { 0, -1, 0, 0, "" } };



//----------------------------------------------------------------------------------------------------
//!  the individual locks known to the system.
//!  @deprecated  This list will be removed in favor of individual locks in the appropriate structures
//----------------------------------------------------------------------------------------------------
Spinlock_t *spinlockUart0 = &spinLocks[SPIN_UART0];



//-------------------------------------------------------------------------------------------
//! Panic the kernel due to a spinlock issue
//! This function will properly panic the kernel because of a spinlock issue.  It will output
//! a list of the locks already held with a description of the reason for the panic.
//! @param      msg         The reason for the spinlock fault
//! @param      lock        The lock to acquire which causes the fault
//-------------------------------------------------------------------------------------------
static void SpinlockPanic(const char *msg, Spinlock_t *lock)
{
    SpinlockStack_t *stack = &CurrentProcess()->lockStack;

    logprintf(GetCpuCore(), msg);
    logprintf(GetCpuCore(), "Attempting to acquire lock %s with rank %d.  Held locks are:\n", lock->name, lock->rank);

    for (int i = stack->locksHeld - 1; i >= 0;i --) {
        logprintf(GetCpuCore(), "  lock %s is held with rank %d\n", stack->stack[i]->name, stack->stack[i]->rank);
    }
    SavePanicEl1(msg);
}



//------------------------------------------------------------------------
//! Perform the locking checks for obtaining a lock.
//! This function wlil perform all the checks related to acwuiring a lock.
//! This function will call @ref SavePanicEl1() if a check fails.
//! @param      lock        The lock about to be acquired
//------------------------------------------------------------------------
static void CheckLocks(Spinlock_t *lock)
{
    if (lockStackEnabled && lock->rank > 50) {
        // Check if the lock is already held by this process, panic if it is
        SpinlockStack_t *stack = &CurrentProcess()->lockStack;
        for (int i = 0; i < stack->locksHeld; i ++) {
            if (stack->stack[i] == lock) {
                SpinlockPanic("Lock is already held by this process", lock);
            }
        }

        // Check if too many locks are held
        if (stack->locksHeld >= MAX_LOCK) {
            SpinlockPanic("Too many locks are held for the current MAX_LOCK number", lock);
        }


        // Check if the new lock is ranked > prior lock
        if (stack->locksHeld > 0 && stack->stack[stack->locksHeld - 1]->rank > lock->rank) {
            SpinlockPanic("The rank of the new lock is less than that on the stack, acquiring out of sequence", lock);
        }
    }
}



//--------------------------------------------------------------------------------------------------------------------------
//! Try a Spinlock.
//! Attempts to lock a spinlock and if not successful on the first attempt return without locking.  If successful,
//! `lock->core` is set to the core which holds the lock and `lock->daif` holds the contents of the `DAIF` special register.
//! Interrupts are disabled.
//! @param lock  The lock structure on which to acquire the lock
//! @return      `true` if the lock was acquired, `false` otherwise.
//--------------------------------------------------------------------------------------------------------------------------
bool SpinlockTry(Spinlock_t *lock)
{
    int exp, des, res;

    CheckLocks(lock);

    MemoryVisibilityBarrier();

    exp = 0;
    des = 1;
    uint64_t daif;
    daif = DisableIRQ();
    res = __atomic_compare_exchange(&(lock->lock), &exp, &des, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);

    if (!res) {
        RestoreIRQ(daif);
        return false;
    }

    // since this function might be called before CurrentProcess() is initialized...
    if (lockStackEnabled && lock->rank > 50) {
         SpinlockStack_t *stack = &CurrentProcess()->lockStack;
         stack->stack[stack->locksHeld] = lock;
         stack->locksHeld ++;
    }

    lock->core = GetCpuCore();
    lock->daif = daif;
    MemoryVisibilityBarrier();

    return true;
}



//-----------------------------------------------------------------------------------------------------------------
//! Lock a Spinlock.
//! This function does not return until the lock is obtailed.  When complete, `lock->core` is set to the core which
//! holds the lock and `lock->daif` holds the contents of the `DAIF` special register.  Interrupts are disabled.
//! @param lock  The lock structure on which to acquire the lock
//-----------------------------------------------------------------------------------------------------------------
void SpinlockLock(Spinlock_t *lock)
{
    while (!SpinlockTry(lock)) {}
}



//--------------------------------------------------------------------------------------------------------------------------
//! Unlock a spinlock without changing interrupt status.
//! Unlocks a spinlock and clears the tracking fields.  `lock->core` is set to `-1` to indicate that no core holds the lock.
//! `lock->diaf` is set to `0`.  Interrupts are *not* restored, but the state is returned tothe called for a later call to
//! @ref RestoreIRQ().
//! @param lock  The lock on which to perform the unlock operation.
//! @return The previous state of the `DAIF` special register for a later call to @ref RestoreIRQ().
//--------------------------------------------------------------------------------------------------------------------------
uint64_t SpinlockUnlockNoRestore(Spinlock_t *lock)
{
    MemoryVisibilityBarrier();

    if (lockStackEnabled && lock->rank > 50) {
        SpinlockStack_t *stack = &CurrentProcess()->lockStack;
        if (stack->stack[stack->locksHeld - 1] != lock) {
            kprintf("Popping lock %s off the stack out of sequence:\n", lock->name);

            for (int i = stack->locksHeld - 1; i >= 0; i --) {
                kprintf("%2d: %s (%d)\n", i, stack->stack[i]->name, stack->stack[i]->rank);
            }

            SpinlockPanic("Popping locks off the stack out of sequence", lock);
        }

        if (stack->locksHeld <= 0) {
            SpinlockPanic("Unlocking when no locks are on the lock stack", lock);
        }
    }

    uint64_t daif = lock->daif;

    lock->core = -1;
    lock->daif = 0;
    lock->lock = 0;


    if (lockStackEnabled && lock->rank > 50) {
        SpinlockStack_t *stack = &CurrentProcess()->lockStack;
        if (stack->locksHeld > 0) {
            -- stack->locksHeld;
            stack->stack[stack->locksHeld] = NULL;
        }
    }


    MemoryVisibilityBarrier();
    return daif;
}



//--------------------------------------------------------------------------------------------------------------------------
//! Unlock a spinlock.
//! Unlocks a spinlock and clears the tracking fields.  `lock->core` is set to `-1` to indicate that no core holds the lock.
//! `lock->diaf` is set to `0`.  Interrupts are restored to the state stored in `lock->diaf`.
//! @param lock  The lock on which to perform the unlock operation.
//--------------------------------------------------------------------------------------------------------------------------
void SpinlockUnlock(Spinlock_t *lock)
{
    RestoreIRQ(SpinlockUnlockNoRestore(lock));
}





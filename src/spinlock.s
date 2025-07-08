//===================================================================================================================
//
//  spinlock.s -- This source contains the code for implementing spinlocks
//
//        Copyright (c)  2025      -- Adam Clark; See LICENSE.md
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2025-Jul-07  Initial   0.0.0   ADCL  Initial version
//
//===================================================================================================================



.globl      SpinlockLock
.globl      SpinlockUnlock



//
// -- Acquire a spinlock
//    x0: lock to acquire
//    clobbers: x1, x2
//    -------------------
SpinlockLock:
    mov     x1, #1                  // Value to set (locked)
1:  ldaxr   w2, [x0]                // Load exclusive (Acquire), w2 = current value
    cbnz    w2, 1b                  // Spin if already locked
    stxr    w2, w1, [x0]            // Store exclusive if still unlocked, w2 = 0 if success
    cbnz    w2, 1b                  // Retry if store failed
    dmb     ish                     // Full memory barrier (ensure all prior writes complete)
    ret


//
// -- Release a spinlock
//    x0: lock to release
//    -------------------
SpinlockUnlock:
    dmb     ish                     // Full memory barrier (ensure all writes in critical section complete)
    str     wzr, [x0]               // Unlock by setting to 0
    ret


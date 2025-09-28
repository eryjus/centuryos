//===================================================================================================================
//
//  spinlock.h -- This header contains the types and function prototypes for managing spinlocks
//
//        Copyright (c)  2025      -- Adam Clark; See LICENSE.md
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2025-Sep-28   #619     0.0.0   ADCL  Initial version
//
//===================================================================================================================



//
// -- This is a spinlock
//    ------------------
struct spinlock_t {
    uint32_t lock;
};



//
// -- spinlocks and spinlock functions
//    --------------------------------
extern struct spinlock_t *spinlockUart0;

void SpinlockLock(struct spinlock_t *l);
void SpinlockUnlock(struct spinlock_t *l);



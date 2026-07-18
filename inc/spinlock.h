//===================================================================================================================
//
//  spinlock.h -- This header contains the types and function prototypes for managing spinlocks
//
//        Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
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
typedef struct Spinlock_t {
    uint32_t lock;
    int core;
    uint64_t daif;
} Spinlock_t;



//
// -- spinlocks and spinlock functions
//    --------------------------------
extern Spinlock_t *spinlockUart0;

void SpinlockLock(Spinlock_t *l);
void SpinlockUnlock(Spinlock_t *l);
bool SpinlockTry(Spinlock_t *l);
uint64_t SpinlockUnlockNoRestore(struct Spinlock_t *lock);



//===================================================================================================================
//
//!  @file          spinlock.h  This header contains the types and function prototypes for managing spinlocks
//!
//!  @copyright     Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//!
//!  @details       This file contains the definitions required for spinlocks
//!
//!     Date     | Tracker | Version | Pgmr | Description
//!  ----------- | ------- | ------- | ---- | ----------------------------------------------------------------------
//!  2025-Sep-28 |  #619   |  0.0.0  | ADCL | Initial version
//
//===================================================================================================================



//------------------------------------------------------------------------------------------------------------
//! This is the structure of a spinlock
//! @todo    replace the core holding the lock with the @ref ProcessControlBlock_t holding the lock
//! @note    This is a critical data structure which can be read/updated by any core and even concurrently.
//!          Any write needs to be followed by a call to @ref MemoryVisibilityBarrier().  Any read needs to be
//!          preceeded by a call to @ref MemoryVisibilityBarrier().
//------------------------------------------------------------------------------------------------------------
typedef struct Spinlock_t {
    uint32_t lock;      //!< This is the lock itself @todo replace the type with `volatile bool`
    int core;           //!< The core on which the lock was acquired (not necessarily the current core)
    uint64_t daif;      //!< The contents of `DAIF` at the time the lock was actuired
    uint64_t rank;      //!< The rank of this lock compared to the others, must be greater than the prior held lock
    char *name;         //!< This is the name of the lock, used for debugging
} Spinlock_t;



//-------------------------------------------------------
//! This structure is a stack of locks held by a process.
//-------------------------------------------------------
typedef struct SpinlockStack_t {
    Spinlock_t *stack[MAX_LOCK];    //! This is a stack of lock pointers to the locks that are held by a process
    int locksHeld;                  //! This is the number of locks held by the process.  It operates as a TOS pointer.
} SpinlockStack_t;



//
// -- spinlocks and spinlock functions
//    --------------------------------
extern Spinlock_t *spinlockUart0;
extern bool lockStackEnabled;

void SpinlockLock(Spinlock_t *l);
void SpinlockUnlock(Spinlock_t *l);
bool SpinlockTry(Spinlock_t *l);
uint64_t SpinlockUnlockNoRestore(struct Spinlock_t *lock);



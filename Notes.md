# Notes

This note is going to be used while I am traveling.  It will be used to keep track of things so that I can update Redmine properly when I get back.

## #803

This change as caused instability.  A global lock count should be used to check the proper time to enable the lock stack.

I believe the solution here will be to add a "turn on lock tracking" into the Late CPU Init function.

---


### #806 Add a name to `Spinlock_t` for debugging

This feature will be used for dumping the lock when there is something wrong.  And there is currently something wrong.

---

With this, I get `1032Popping lock readyQueue off the stack out of sequence` whereby the lock is technically obtained by Process A (the interrupt thereof) and then released by Process B (while still in that same interrupt).  So, this will not work as expected.

Based on this table from OwnershipMap.md:

| Rank | Lock                       | Type          |
|:----:|:--------------------------:|:-------------:|
|  1   | `readyQueue.lock`          | `Spinlock_t`  |
|  2   | `delayedQueue.lock`        | `Spinlock_t`  |
|  3   | `blockedQueue.lock`        | `Spinlock_t`  |
|  90  | `procTable.lock`           | `Spinlock_t`  |
|  99  | `schedulerLock`            | `Spinlock_t`  |
| 100  | `pmm.lock`                 | `Spinlock_t`  |
| 150  | `heapLock`                 | `Spinlock_t`  |
| 999  | `spinlocks[SPIN_UART0]`    | `Spinlock_t`  |
| 9999 | `panicLock`                | `Spinlock_t`  |


I should be able to ignore locks under rank 50 since those are the only ones handled in the interrupts.  `schedulerLock` is not currently used.  This appears to have worked.  Going to run 15 X 2 min tests.

---

Tests ran clean; commiting and merging to #803.


## #804

Starting to code for dumping held locks in the Debugger.

---

Coded, but something is not working right.  The process table is empty when it should not be.

---

It looks like core 0 and 2 are faulting (or deadlocking) but not outputting anything again.  Unreliable panic()!  This probably means that `SpinlockLock()` is the culprit and the `Panic()` function is still trying to get the fault lock.

---

I had a comparison issue (the wrong direction).  I think this is working now and need to run some tests.

---

Done.

---


## #808

Working on this.  I have a shell of a `ProcessDestroy()` function built which will release all locked spinlocks for a terminated process.  It will also release the PCB, but does not yet perform all the required cleanup.  The point of this issue was to release the locks, which is done.

---


## #809

This caused problems; see #811.

---

### #811

This caused additional prpblems; see #812

---

#### #812

Cleanup all critical bugs.

---

##### #813

Starting with the fact that `Panic()` stopped working, this is likely due to something with the stack.

# Lock Ownership Map

This map is current as of changes made on 16-Sep.


## Lock Ranks

| Rank | Lock                       | Type          |  Held At  |
|:----:|:--------------------------:|:-------------:|:---------:|
|  1   | `readyQueue.lock`          | `Spinlock_t`  | Interrupt |
|  2   | `delayedQueue.lock`        | `Spinlock_t`  | Interrupt |
|  3   | `blockedQueue.lock`        | `Spinlock_t`  | Interrupt |
|  89  | `pidLock`                  | `Spinlock_t`  | Process   |
|  90  | `procTable.lock`           | `Spinlock_t`  | Process   |
|  99  | `schedulerLock`            | `Spinlock_t`  | Unused    |
| 100  | `heapLock`                 | `Spinlock_t`  | Process   |
| 150  | `pmm.lock`                 | `Spinlock_t`  | Process   |
| 999  | `spinlocks[SPIN_UART0]`    | `Spinlock_t`  | Process   |
| 9999 | `panicLock`                | `Spinlock_t`  | Interrupt |


## Call Stack & Locks

This section shows the call stack with the locks obtained along the way.  For the moment, this is focused on processes & the scheduler.  The other locks are mostly isolated.


```
IRQ
  IrqHandler
  Reschedule
    EnqueueProcess [(1) readyQueue.lock: acquire/release]
    [(2) delayedQueue.lock: acquire]
    [(2) delayedQueue.lock: release]
    QueueEmpty [(1) readyQueue.lock: acquire/release]
    EnqueueProcess [(1) readyQueue.lock: acquire/release]
    DequeueProcess [(1) readyQueue.lock: acquire/release]
```

```
SaveYieldEl1
  DoYield
  Reschedule
    EnqueueProcess [(1) readyQueue.lock: acquire/release]
    [(2) delayedQueue.lock: acquire]
    [(2) delayedQueue.lock: release]
    QueueEmpty [(1) readyQueue.lock: acquire/release]
    EnqueueProcess [(1) readyQueue.lock: acquire/release]
    DequeueProcess [(1) readyQueue.lock: acquire/release]
```

```
EndProcess
  DoBlockProcess
    SaveYieldEl1
      DoYield
        Reschedule
          EnqueueProcess [(1) readyQueue.lock: acquire/release]
          [(2) delayedQueue.lock: acquire]
          [(2) delayedQueue.lock: release]
          QueueEmpty [(1) readyQueue.lock: acquire/release]
          EnqueueProcess [(1) readyQueue.lock: acquire/release]
          DequeueProcess [(1) readyQueue.lock: acquire/release]
```

```
DelayProcess
  DoBlockProcess
    [(2) delayedQueue.lock: acquire]
      EnqueueProcess [(2) delayedQueue.lock: acquire/release] !! FIXME !!
    [(2) delayedQueue.lock: release]
    SaveYieldEl1
      DoYield
        Reschedule
          EnqueueProcess [(1) readyQueue.lock: acquire/release]
          [(2) delayedQueue.lock: acquire]
          [(2) delayedQueue.lock: release]
          QueueEmpty [(1) readyQueue.lock: acquire/release]
          EnqueueProcess [(1) readyQueue.lock: acquire/release]
          DequeueProcess [(1) readyQueue.lock: acquire/release]
```

```
BlockProcess
  DoBlockProcess
    [(3) blockedQueue.lock: acquire]
      EnqueueProcess [(3) blockedQueue.lock: acquire/release] !! FIXME !!
    [(3) blockedQueue.lock: release]
    SaveYieldEl1
      DoYield
        Reschedule
          EnqueueProcess [(1) readyQueue.lock: acquire/release]
          [(2) delayedQueue.lock: acquire]
          [(2) delayedQueue.lock: release]
          QueueEmpty [(1) readyQueue.lock: acquire/release]
          EnqueueProcess [(1) readyQueue.lock: acquire/release]
          DequeueProcess [(1) readyQueue.lock: acquire/release]
```

```
ProcessGetPcb
  [(90) processTable.lock: acquire/release]
```

```
ReadyProcess
  EnqueueProcess  [(1) readyQueue.lock: acquire/release]
```

```
CreateProcess
  HeapAlloc [(150) heapLock: acquire/release]
  [(90) processTable.lock: acquire]
  HeapFree [(150) heapLock: acquire/release]
  [(90) processTable.lock: release]
```

```
DumpDelayedQueue
  DumpQueue [(2) delayedQueue.lock: acquire/release]
```

```
DumpBlockedQueue
  DumpQueue [(3) blockedQueue.lock: acquire/release]
```

```
DumpReadyQueue
  DumpQueue [(1) readyQueue.lock: acquire/release]
```

```
DumpProcTable [(90) processTable.lock: acquire/release]
```


## Ownerhip Map

### Ready Queue

This is a `ProcQueue_t` structure.


| Data      | Read Lock Required | Write Lock Required | Notes                                  |
|:---------:|:------------------:|:-------------------:|:---------------------------------------|
| `ring`    | `readyQueue.lock`  | `readyQueue.lock`   | The entire `WaitQueueNode_t` structure |


### Delayed Queue

This is a `ProcQueue_t` structure.


| Data      | Read Lock Required  | Write Lock Required  | Notes                                  |
|:---------:|:-------------------:|:--------------------:|:---------------------------------------|
| `ring`    | `delayedQueue.lock` | `delayedQueue.lock`  | The entire `WaitQueueNode_t` structure |


### Blocked Queue

This is a `ProcQueue_t` structure.


| Data      | Read Lock Required  | Write Lock Required  | Notes                                  |
|:---------:|:-------------------:|:--------------------:|:---------------------------------------|
| `ring`    | `blockedQueue.lock` | `blockedQueue.lock`  | The entire `WaitQueueNode_t` structure |


### Process Table

This is a `ProcessTable_t` structure.

| Data      | Read Lock Required  | Write Lock Required  | Notes                                                  |
|:---------:|:-------------------:|:--------------------:|:-------------------------------------------------------|
| `array`   | `processTable.lock` | `processTable.lock`  | Covers both the array pointer and each address therein |


### Process Control Block

This is a `ProcessControlBlock_t` structure.

| Data              | When            | Read Lock Required  | Write Lock Required  | Notes                                                              |
|:-----------------:|:---------------:|:-------------------:|:--------------------:|:-------------------------------------------------------------------|
| `context`         | Always          | IRQ Current Process | IRQ Current Process  | The entire `AArch64Context_t` structure.  See note 1.              |
| `pid`             | Always          | None                | None                 | Written on init; read-only thereafter.                             |
| `state`           | On a queue      | queue.lock          | queue.lock           | Make sure the lock is held before changing this element.           |
| `state`           | current process | None                | None                 |                                                                    |
| `daif`            | Always          | Current Process     | Current Process      |                                                                    |
| `type`            | Always          | None                | Init                 |                                                                    |
| `priority`        | Always          | None                | Init                 |                                                                    |
| `core_affinity`   | Always          | Current Process     | Current Process      |                                                                    |
| `kernelStackBase` | Always          | None                | Init                 |                                                                    |
| `userStackBase`   | Always          | None                | Init                 |                                                                    |
| `timeSlice`       | Always          | IRQ Current Process | IRQ Current Process  |                                                                    |
| `runTime`         | Always          | IRQ Current Process | IRQ Current Process  |                                                                    |
| `waitResource`    | Unused          | None                | None                 | Only cleared on Init nad unused thereafter.                        |
| `waitNode`        | On a queue      | queue.lock          | queue.lock           | Make sure the lock is held before changing this element.           |
| `waitNode`        | current process | None                | None                 | Make sure the change is made before acquiring the lock.            |
| `waitNode`        | otherwise       | None                | None                 | No lock required unless putting on a queue; @see `ProcQueue_t`.    |
| `waitTimeout`     | On Delay        | Current Process     | Current Process      | Never read in this condition.                                      |
| `waitTimeout`     | On Timeout      | `delayQueue.lock`   | `delayQueue.lock`    |                                                                    |
| `name`            | Always          | None                | Init                 |                                                                    |


#### Notes:

1. "Current Process" specifically means that `cpu[x].curThread` (`ProcessControlBlock_t *`) points to the pcb in question.  This pointer acts as a lock for some of this structure's elements.  A `ProcessControlBlock_t` structure can only be the current process on at most 1 core/cpu.  The Current Process cannot exist on any queue.

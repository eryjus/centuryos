# Notes - #792

This note is going to be used while I am traveling.  It will be used to keep track of things so that I can update Redmine properly when I get back.

## #803

This change as caused instability.  A global lock count should be used to check the proper time to enable the lock stack.

I believe the solution here will be to add a "turn on lock tracking into the Late CPU Init function.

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

Cleaning up the output, I am stepping on the guard page.

```
Allocated a stack at TOS 0xffffff9000020000, base 0xffffff900001c000
Allocated a stack at TOS 0xffffff9000024000, base 0xffffff9000020000
Allocated a stack at TOS 0xffffff9000028000, base 0xffffff9000024000
Allocated a stack at TOS 0xffffff900002c000, base 0xffffff9000028000
Allocated a stack at TOS 0xffffff9000030000, base 0xffffff900002c000
Allocated a stack at TOS 0xffffff9000034000, base 0xffffff9000030000
Allocated a stack at TOS 0xffffff9000038000, base 0xffffff9000034000
Allocated a stack at TOS 0xffffff900003c000, base 0xffffff9000038000
Allocated a stack at TOS 0xffffff9000040000, base 0xffffff900003c000
Allocated a stack at TOS 0xffffff9000044000, base 0xffffff9000040000

Kernel Page Table Translation for Address: 0xffffff9000040fe0

 Level  | Table Address      | Table Index | Size | Page Frame Addr    | Entry Flags
--------+--------------------+-------------+------+--------------------+--------------------------
 Table1 | 0xfffffffffffff000 |      64     |      | 0x00000000000ba000 |
 Table2 | 0xffffffffffe40000 |      0      |      | 0x00000000000bb000 |
   3    | unmapped!

Allocated a stack at TOS 0xffffff9000048000, base 0xffffff9000044000
Allocated a stack at TOS 0xffffff900004c000, base 0xffffff9000048000
```

The guard page is at the bottom of the 16K block.  This looks like a stack oberflow.  Which is confirmed as the stack is slowly whittled down:

```
X29=ffffff9000043e30 X30=ffffff800008cbfc  SP=ffffff9000043e30
X29=ffffff9000043e30 X30=ffffff800008cc24  SP=ffffff9000043e30
X29=ffffff9000043e30 X30=ffffff800008cc24  SP=ffffff9000043e30
X29=ffffff9000043ef0 X30=ffffff8000085bd4  SP=ffffff9000043ef0
X29=ffffff9000043ef0 X30=ffffff8000085bd4  SP=ffffff9000043ec0
X29=ffffff9000043ef0 X30=ffffff8000085c08  SP=ffffff9000043ec0
X29=ffffff9000043e00 X30=ffffff800008cbfc  SP=ffffff9000043e00
X29=ffffff9000043e00 X30=ffffff800008cbfc  SP=ffffff9000043e00
X29=ffffff9000043e00 X30=ffffff800008cbfc  SP=ffffff9000043e00
X29=ffffff9000043e00 X30=ffffff800008cbfc  SP=ffffff9000043e00
X29=ffffff9000043e00 X30=ffffff800008cbfc  SP=ffffff9000043e00
X29=ffffff9000043e00 X30=ffffff800008cbfc  SP=ffffff9000043e00
X29=ffffff9000043e00 X30=ffffff800008cbfc  SP=ffffff9000043e00
X29=ffffff9000043e00 X30=ffffff800008cbfc  SP=ffffff9000043e00
```

It also looks like the stack is overwritten:

```
X29=bcbcbcbcbcbcbcbc X30=dededededededede  SP=ffffff9000044000      3   ffffff8000083280 - vectorIrqEL1h
X29=bcbcbcbcbcbcbcbc X30=dededededededede  SP=ffffff9000044000      3   ffffff8000083284 - vectorIrqEL1h
X29=bcbcbcbcbcbcbcbc X30=dededededededede  SP=ffffff9000043fe0      ?   ffffff8000083898 - HandlerMoreIrq (inferred)
X29=bcbcbcbcbcbcbcbc X30=dededededededede  SP=ffffff9000043fe0      3   ffffff8000083898 - HandlerMoreIrq
Taking exception 5 [IRQ] on CPU 2
X29=bcbcbcbcbcbcbcbc X30=dededededededede  SP=ffffff9000044000      3   ffffff8000085020 - AllocateKernelStack!!!
X29=bcbcbcbcbcbcbcbc X30=dededededededede  SP=ffffff9000044000      3   ffffff8000085020 - AllocateKernelStack!!!
X29=ffffff9000043ff0 X30=ffffff8000085048  SP=ffffff9000043ff0      3   ffffff800008b940 - Reschedule
X29=ffffff9000043fb0 X30=ffffff800008b974  SP=ffffff9000043fb0      3   ffffff8000084a20 - HeapAlloc?
X29=ffffff9000043f70 X30=ffffff8000084a4c  SP=ffffff9000043f70      3   ffffff8000085fd0 - SpinlockTry
X29=ffffff9000043f20 X30=ffffff8000085fe8  SP=ffffff9000043f20
X29=ffffff9000043f20 X30=ffffff8000085fe8  SP=ffffff9000043f20
X29=ffffff9000043f20 X30=ffffff8000085e58  SP=ffffff9000043f20
X29=ffffff9000043f20 X30=ffffff8000085e58  SP=ffffff9000043f20
X29=ffffff9000043f50 X30=ffffff8000085fe8  SP=ffffff9000043f50
X29=ffffff9000043f70 X30=ffffff8000084a4c  SP=ffffff9000043f70
X29=ffffff9000043f70 X30=ffffff8000084a7c  SP=ffffff9000043f70
X29=ffffff9000043f70 X30=ffffff8000084a7c  SP=ffffff9000043f70
X29=ffffff9000043f30 X30=ffffff8000084954  SP=ffffff9000043f30
```

So, there is more than 1 stack problem.

---

Aree there 2 stacks steppinfg on each other?  There does not appear to be but it does look like the kernel stack is pulling double duty when it should not.

Maybe `Panic()` needs its own stack?  It would be best for debugging.

---

So, I have a spinlock problem which is voluntarily panicking.

```
X29=ffffff9000047b50 X30=ffffff800008e06c  SP=ffffff9000047b50
X29=ffffff9000047b50 X30=ffffff800008e06c  SP=ffffff9000047b50
X29=ffffff9000047b50 X30=ffffff800008e06c  SP=ffffff9000047b50
X29=ffffff9000047b50 X30=ffffff800008e06c  SP=ffffff9000047b50
X29=ffffff9000047b50 X30=ffffff800008e06c  SP=ffffff9000047b50
X29=ffffff9000047b50 X30=ffffff800008e06c  SP=ffffff9000047b50
X29=ffffff9000047b50 X30=ffffff800008e06c  SP=ffffff9000047b50
X29=ffffff9000047b50 X30=ffffff800008e06c  SP=ffffff9000047b50
X29=ffffff9000047b50 X30=ffffff800008e06c  SP=ffffff9000047b50
X29=ffffff9000047b50 X30=ffffff800008e06c  SP=ffffff9000047b50
X29=ffffff9000047b50 X30=ffffff800008cf48  SP=ffffff9000047b50
X29=ffffff9000047b50 X30=ffffff800008cf48  SP=ffffff9000047b50
X29=ffffff9000047b50 X30=ffffff800008cf48  SP=ffffff9000047b50
X29=ffffff9000047b50 X30=ffffff800008cf48  SP=ffffff9000047b50
X29=ffffff9000047b50 X30=ffffff800008cf48  SP=ffffff9000047b50
X29=ffffff9000047b50 X30=ffffff800008cf48  SP=ffffff9000047b50
X29=ffffff9000047b50 X30=ffffff800008cf48  SP=ffffff9000047b50
X29=ffffff9000047b50 X30=ffffff800008cf48  SP=ffffff9000047b50
X29=ffffff9000047b50 X30=ffffff800008cc5c  SP=ffffff9000047b50
X29=ffffff9000047b50 X30=ffffff800008cc5c  SP=ffffff9000047b50
X29=ffffff9000047b50 X30=ffffff800008ccb0  SP=ffffff9000047b50
X29=ffffff9000047b50 X30=ffffff800008ccb0  SP=ffffff9000047b50
X29=ffffff9000047b50 X30=ffffff800008cc84  SP=ffffff9000047b50
X29=ffffff9000047b50 X30=ffffff800008cc84  SP=ffffff9000047b50
X29=ffffff9000047c40 X30=ffffff8000085c68  SP=ffffff9000047c10      0   kprintf
X29=ffffff9000047c40 X30=ffffff8000085c84  SP=ffffff9000047c10      0   Uart0Write
X29=ffffff9000047be0 X30=ffffff800008c6e8  SP=ffffff9000047be0      0   SpinlockTry
X29=ffffff9000047bc0 X30=ffffff8000086048  SP=ffffff9000047bc0      0   SpinlockTry
X29=ffffff9000047b90 X30=ffffff8000086048  SP=ffffff9000047b90      0   SpinlockTry
X29=ffffff9000047b90 X30=ffffff8000086048  SP=ffffff9000047b90      0   SpinlockTry
X29=ffffff9000047b90 X30=ffffff8000085fdc  SP=ffffff9000047b90      0   SavePanicEl1
X29=ffffff9000047b90 X30=ffffff8000085fdc  SP=ffffff9000047b70      0   DoPanic
X29=ffffff9000047b60 X30=ffffff8000082d00  SP=ffffff9000047b60      0   Panic
X29=ffffff90000479e0 X30=ffffff80000878ac  SP=ffffff90000479e0      0   SpinlockLock
X29=ffffff90000479c0 X30=ffffff8000086048  SP=ffffff90000479c0      0   SpinlockTry
```

Panic is calling kprintf whick is obtaining the UART lock, a lower lock rank!

---

##### #814

Now I have a new behavior with `Panic()`.  I am getting panic within panic within panic.  So, something is `Panic()` is causing panic.  I think I am going to work my way backwards.

The fault within `Panic()` has been resolved I think.  Now to go after the original fault.

---


```
Core 2 Log:
Attempting to acquire lock (null) with rank 100.  Held locks are:
  lock Heap is held with rank 150
```

Looks like I am calling `SpinlockLock()` out of sequence.  I changed Heap and PMM ranks.

I also need to clean up all errors in this same manner so I can find the details.

---

This is done.


#### #812 (Reprise)

This is working properly now.  Committing.


### #811

This is not working.  It is reporting only 2 stacks used.  There should be at least 16 used.

A quick fix sorted this out.

---


## #809

Back to this.  I need to build a dedicated test to confirm this is working properly.  However, that is really #810.  So, I commit this one.


## #810

So, this needs to be a kernel process since that is where the memory is being reclaimed.

However, before I get into writing this test, I need to run an extended test overnight.  8 hours of testing.  15 minutes per test.  32 tests total.

---

Tests were clean.  Now for a dedicated test for checking the kernel memory recovery.

---

I found some code which was not being run, and now the kernel is deadlocking again.

---

OK, this is getting crazy.  The only thing that I am certain about is that the heap is no longer being initialized properly, causing faults.

The mapping for address `0xffffffc000003000` appears to be replaced with a 2M mapping.

So, why would this be happening?  The obvious answer would be that the mamory is being remapped.  This does not appear to be the case.  So, the next thing might be the frame (physical memory) for the table is being overwritten.  Let's see if I can find a test for that.

Here is a clue:

```
#define HEAP_MAGIC              ((uint32_t)0xBAB6BADC)
```

This is making it into the mapping.

```
Kernel Page Table Translation for Address: 0xffffffc000000000

 Level  | Table Address      | Table Index | Size | Page Frame Addr    | Entry Flags
--------+--------------------+-------------+------+--------------------+--------------------------
 Table1 | 0xfffffffffffff000 |     256     |      | 0x0000000000000000 |
 Block2 | 0xfffffffffff00000 |       0     |  2M  | 0x00000000bab6b000 | UXN PXN SH(2) Attr(7)
 Offset | 0x0000000000000000
```

So, yes, it appears that a frame is being used twice.  This will be rough to debug.


### #815

Now to figure out the mapping issue.  Whatever is going on is corrupting the kernel heap.

---

I need to spend some time making the `pfn_t` structure consistent across the board.  In some places I am shifting the contents; in some cases I am not.  I need to clean that up in this issue.

This change should suffienently break everything:

```c
typedef struct pfn_t {
    uint32_t physAddr;          //!< This is the physical address of the frame block, no shifting!
    PmmOrder_t ord;             //!< The order of this frame block
} pfn_t;
```

#### #816

So, I do need the Frame Header structure.  It is used as temporary storage to keep track of the free frames.  I cannot use the Heap or PMM for recurisve dependencies.

---

This compiles for now, but still faults out.


#### #817

I discovered a problem with `PmmFree()`, which would be used for the first time as I am cleaning up the process structures.  It would have overwritten data.  This is likely the cause of the faults in #792, but I will get there.

As for init, this is working now and will need to be confirmed once `PmmFree()` is properly udpates.


#### #818


This is working with no changes.

#### #819

I believe I have `PmmAlloc()` working again.  The kernel is certainly not faulting anymore.  I am going to commit this until I can complete the changes and write a proper test.


#### #820

This appears to be working now as well.

Before I commit this one, I am going to complete the Doxygen comments.  And then run some tests.








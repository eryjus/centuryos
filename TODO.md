***Century-OS Bugs & TODOs***


These are Bugs and TODOs which are being captured in the absense of my Redmine Server.

---


# 1 Current

- [676] Make a `ReadyProcess()` function (included in #676)



# 2 Notes

I think I have #676 working properly.  I am certainly able to get the tasks swapped from the 4 idle tasks to the Debugger, and A, B, & C.  D does not get any CPU because it is started from an idle task -- which does not get any CPU with 4 tasks running.  Also, I know that at least 1 task swap is taking place from the idle task to the other task.  If I was able to get more tasks running, I would be able to test this further.

That said, I think I can submit an `init` task which could be allowed to start all the other processes that need to be started to get the kernel running.  This process should be able to self-terminate when startup is completed.



# 3 The `travel` branch

While I am traveling, I am going to create a `travel` branch.  This is intended to handle all the things I do not have access to on Redmine.  Existing Redmines may or may not exist for items on this branch.  I will not commit the `travel` branch to `623` until I return and am able to create the missing Redmine issues.

This log keeps track of this work.


## 3.1 `init` startup process

This branch will create an `init` process and use that to start all the other processes needed for the kernel.

This works, which allows all processes to start and all processes are getting CPU time.  I am going to expand the number of processes as a test case.

It feels like only 1 core is running code.  This means I am swapping properly, but only 1 core is running code.


### 3.1.1 create a utility to split a `qemu.log` file into separate cores

This utility splits a qemu.log file into its several cores.  There is room for improvement, but for now it will do.

This is committed.


### 3.1.2 `spinlocks` disable interrupts for the critical period, but do not save the prior state and do not restore that state

This change is complete but did not help the inability to perform a task swap on a single core.


### 3.1.3 getting a fault from the debugger

This is no longer an issue.  Now sure how it was corrected.


# 4 Major Milestone!

At this point, with the above all addressed, this is starting to feel like a proper kernel running on 4 cores.  All the task swapping is working and work is distrubuted across all 4 cores.  Here are the features to date (maybe some small additions to be made for some of them):

* Preemptive Round Robin scheduler
* Debugger which responds to several commands
* Basic IPI foundation with responses to Debugger requests
* MMU management with TLB shootdown across all cores
* PMM Management via buddy allocator
* Fault handling (Panic)
* Output to UART0
* Spinlocks for critical sections
* Kernel Stack allocator
* `kprintf()` function for formatting output
* FIQ for panic stopping cores
* ms-level sleep functions


So, here are several items which need to be addressed next:

## 4.1 Create a proper `idle()` task

This will keep the idle tasks off the `processTable`.  A dedicated proess will be started for each `Idle()`.  This adds the process to the process table, which I promptly remove.


## 4.2 Schedule tasks by priority

This will maintain a priority queue so that the highest available priority is given the next quantum.

In prior iterations of an OS, I have used a complicated structure for managing priorty.  This added time to readying a process *and* selecting the next process for execution.  However, if I maintain just a single ready queue and maintain priority in inserting processes into the Ready Queue, the process of selecting the next process remains near-trivial.

So, the `ReadyProcess()` function just needs to be updated to maintain priority from the head of the queue.  Anything new inserted needs to be added after anything at a higher or equal priority.  This moves all the workload to Readying a process and keeps the scheduler decision making workload the same (take the next thing on the queue if there is any).

The local function `EnqueueProcess()` does the heavy lifting here, so I think the changes can be made in that function.

So, now, do I allow reschedule of a higher-priority process out in favor of a lower priority one?  I'm torn on this.  On one hand, the higher priority process can starve the lower priority process of CPU, making the system feel sluggish.  But a higher priority process should get larger bits of CPU.  I already have the quantum set to be the same as priority (Low -> OS: 1 -> 5), giving higher priority processes more CPU.

I chose to let the higher priority processes keep the CPU if there are only lower priority processes on the ready queue.

I appear to have created an occasional deadlock on the Ready Queue Spinlock.  I think I have that sorted with a `SpinlockTry()` function which returns immediately if the lock is not available -- delaying the swap for 1 quantum.


## 4.3 Allow the core initialization to be task-swapped away

This will allow the initialization to quietly end.

This was easy with a global scheduler enable once initialization is complete.


## 4.4 Add the ability to hold a running process

This will be able to place a process on hold, depriving it from cpu quantum.

Doxygen will be added to the build at this point.  This will allow me to clean up documentation as I go.

***As I get into this task, I have a data fault, `PrintA` was not running, and the Panic did not stop the other cores.  The behavior is inconsistent.***

I believe to get this to work, I am going to need to get to calling `Reschedule()` with all the register values in the process PCB.  This may be a simple asm=-based function to store everything in the process pcb. Or maybe an internal svc call....

I think I have this working, but I am having problem maintaining the correct process status.  However, I also find that CPU0 is crashing with a prefetch abort, so I am losing a core.

I was able to get this working but I have a problem brewing with data write visibility.  I am going to work in changing these over to atomic data elements in `stdatomic.h` if I have that available.  I have conirmed this is available and will branch from here to make the necessary changes.


### 4.4.1 Swap critical global variables for `stdatomic` variables

This will revisit some of by data types.  Most of these will be made `volatile` since atomics are not available without newlib.

I was able to get this fixed by rewriting `Reschedule()`.  This is working properly now.


## 4.5 Add the ability to voluntarily yield

This will be critical for proper multi-tasking.

~~To yield, I will create a purpose-build assembly function to store the registers in the process PCB, set `needReschedule`, and then call `Reschedule()`.  After this is complete, I should be able to replace all `svc` calls which will allow me to work a better syscall solution.~~

No, to do this, I am going to keep the internal `svc` call.

I have gotten the code written.  But it has turned fragile again.  I am not sure the previous steps have left the code in an solid state.

I am currently getting an instruction fault.  I also need to get the stack to unwind again.

Looks like I am going to need a dedicated Supervisor stack for each core.  This is something I think I removed.  SVC and exceptions all hit the same vector table entry.


### 4.5.1 Make a dedicated supervisor stack and select that for exceptions

For this, I am going to go back to the working `processs` commit.  I will commit the WIP for `yield` but will need to merge that in later when I get the supervisor stack working properly.  The new branch from `process` will be `sup`.

Again, there is still a problem with reliabliity on execution.  There appears to be a race condition still.


### 4.5.2 Create a per-core Init procedure and call that from `kMain()`

This will take care of the stacks and other initialization which is needed beyond the static init.


## 4.6 Change sleep to voluntarily yield and place the process on a Time Wait Queue

This will allow the process to not busy wait for the time requested.


## 4.7 Adjust the clock for a better response time

Adjust the clock for better experience.  After reviewing it, it may be possible that no adjustments are required.


## 4.8 Confirm that all debug functions work for all cores

This is just bitch work.  All functions need to be tested manually.  Consider `timeout 5s make run < cmd.txt`.


## 4.9 Add the ability to self-terminate a process

This will allow me to clean up the `Init()` function, removing it from the Process List and reclaiming the resources.


## 4.10 Add the ability to terminate a specific process

This will be by PCB.


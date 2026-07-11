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


## 3.2 allow the startup processes to be Task-Swapped away to nothing


## 3.3 Add a hold process function


## 3.4 Add a self-termination function


## 3.5 Adjust the clock for a better response time

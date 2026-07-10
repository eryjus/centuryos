***Century-OS Bugs & TODOs***


These are Bugs and TODOs which are being captured in the absense of my Redmine Server.

---


## Current

- [676] Make a `ReadyProcess()` function (included in #676)



## Notes

I think I have #676 working properly.  I am certainly able to get the tasks swapped from the 4 idle tasks to the Debugger, and A, B, & C.  D does not get any CPU because it is started from an idle task -- which does not get any CPU with 4 tasks running.  Also, I know that at least 1 task swap is taking place from the idle task to the other task.  If I was able to get more tasks running, I would be able to test this further.

That said, I think I can submit an `init` task which could be allowed to start all the other processes that need to be started to get the kernel running.  This process should be able to self-terminate when startup is completed.



## The `travel` branch

While I am traveling, I am going to create a `travel` branch.  This is intended to handle all the things I do not have access to on Redmine.  Existing Redmines may or may not exist for items on this branch.  I will not commit the `travel` branch to `develop` until I return and am able to create the missing Redmine issues.

This log keeps track of this work.


### `init` startup process

This branch will create an `init` process and use that to start all the other processes needed for the kernel.



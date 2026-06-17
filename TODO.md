***Century-OS Bugs & TODOs***


These are Bugs and TODOs which are being captured in the absense of my Redmine Server.

---


### Current
[ ] Update the UART to have an output buffer and dedicate a core to sending data from the buffer to the UART



### Put off for later
* Integrate Google tests



### Complete
[X] Revert back to a working kernel
[X] VBAR_EL1 is in the lower memory, not the upper memory.
[X] Debugger is blocking core 1
[X] ping is not working (core 1)
[X] Rewrite IPI interrupt code and handling
[X] If a lock is held by the current CPU and the context is an interrupt, no need to obtain another lock (handled by disabling interrupts for now)
[X] Get a timer count check implemented for timeouts
[X] Update the Debug IPI to pass and return data through the structure (rather than by responding to interrupts directly)
[X] CRITICAL: Change the AP startup not to use `EarlyPmmAlloc()`.



---




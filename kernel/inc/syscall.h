//===================================================================================================================
//
//!  @file  syscall.h   This header contains all of the definitions for system calls
//!
//!  @copyright     Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//!
//!  @details       This is my iteration of system call numbers.  My intent is to sequence the syscalls in the
//!                 order they are implemented.
//!
//!     Date     | Tracker | Version | Pgmr | Description
//!  ----------- | ------- | ------- | ---- | ----------------------------------------------------------------------
//!  2026-Jul-20 | (yield) |  0.0.0  | ADCL | Initial version
//
//===================================================================================================================




//----------------------------
//! Constants for system calls
//----------------------------
typedef enum {
    SVC_YIELD = 100,      //!< Voluntarily Yield the CPU
    SVC_PANIC = 101,      //!< Panic the kernel
    SVC_QUIT = 102,       //!< Quit the running process
} Syscalls_t;


#include <sys/syscall.h>



//======================================
//  Functions for internal service calls
//======================================


//----------------------------------------------------------------------------------------
//! Voluntarily yield the CPU.
//! Save the current task's state (context) and voluntarily yield the CPU to another task,
//! even if that other task runs at a lower priority.
//----------------------------------------------------------------------------------------
void SaveYieldEl1(void);


//--------------------------------------------------------------------------------------------
//! Panic halt the system.
//! Save the current state for debugging and halt all cores from changing.  This function
//! sends an FIQ to all other cores, which will tell the cores to stop processing.  FIQ is
//! dedicated to the function of permanently halting the core.  This function does not return.
//--------------------------------------------------------------------------------------------
void SavePanicEl1(const char *msg) __attribute__((noreturn));









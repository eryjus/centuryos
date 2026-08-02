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
    SVC_YIELD = 0,      //!< Voluntarily Yield the CPU
    SVC_PANIC = 1,      //!< Panic the kernel
} Syscalls_t;



//-------------------------------------
// Functions for internal service calls
//-------------------------------------
void SaveYieldEl1(void);
void SavePanicEl1(const char *msg) __attribute__((noreturn));






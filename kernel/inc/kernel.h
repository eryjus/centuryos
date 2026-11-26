//===================================================================================================================
//
//  kernel.h -- This header contains all of the kernel definitions
//
//        Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//
//  Here are some commands which might be of interest:
//  -- make; for i in {1..5}; do timeout 1m make run > `date +%Y%m%d%H%M%S`.log; done
//  -- grep "Century-OS Crash Report" *.log
//  -- for file in *.log; do util/check.sh $file; done
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2025-Jul-04   #586     0.0.0   ADCL  Initial version
//  2025-Jul-04   #587     0.0.0   ADCL  Add in uart0 header information
//  2025-Jul-04   #593     0.0.0   ADCL  Clarify an address type
//  2025-Jul-04   #594     0.0.0   ADCL  Add stdarg.h for kprintf()
//
//===================================================================================================================


#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>
#include <stdbool.h>


#define DEBUG_HEAP 0
#define RELEASE 0

#define MAX_TEMP_QUEUE      8



//--------------------------------------------------------------------------
//! Define the maximum number of locks that can be held by a single process.
//! The number of locks sets the stack size.  This number (16) is probably
//! ridiculously large.
//--------------------------------------------------------------------------
#define MAX_LOCK            16




//
// -- Some compiler hints
//    -------------------
#define likely(x)       __builtin_expect((x),1)
#define unlikely(x)     __builtin_expect((x),0)



//
// -- Some Atomic Functions to wrap Built-In functions
//    ------------------------------------------------
inline void AtomicStoreBool(volatile bool *var, bool value) { __atomic_store_n(var, value, __ATOMIC_RELEASE); }
inline bool AtomicLoadBool(volatile bool *var) { return __atomic_load_n(var, __ATOMIC_ACQUIRE); }
inline void AtomicFenceAcquire(void) { __atomic_thread_fence(__ATOMIC_ACQUIRE); }
inline void AtomicFenceRelease(void) { __atomic_thread_fence(__ATOMIC_RELEASE); }



//
// -- assertions to help with trapping errors
//    ---------------------------------------
bool AssertFailure(const char *expr, const char *msg, const char *file, int line);


#ifdef assert
#   undef assert
#endif

#if RELEASE == 1
#   define assert(e) true
#   define assert_msg(e,m) true
#else
#   define assert(e) (likely((e)) ? true : AssertFailure(#e, NULL, __FILE__, __LINE__))
#   define assert_msg(e,m) (likely((e)) ? true : AssertFailure(#e, (m), __FILE__, __LINE__))
#endif



//
// -- Interrupt Frequency
//    -------------------
#define INT_FRQ         1000
#define INT_DIVISOR     (62500000 / INT_FRQ)



//
// -- Some configuration constants
//    ----------------------------
#define MMU_HEAP_START      0xffffffc000000000
#define MMU_HEAP_END        0xffffffc000040000
#define PMM_BUDDY_TABLE     0xffffffff00000000
#define LOG_CORE_0          0xffffffff01000000
#define LOG_CORE_1          0xffffffff01200000
#define LOG_CORE_2          0xffffffff01400000
#define LOG_CORE_3          0xffffffff01600000

#define BYTE_ALIGNMENT      4
#define PAGE_SIZE           4096


//
// -- Define some constants for User-Space programs
//    ---------------------------------------------
#define USER_INITIAL_SP             0x80000000
#define USER_MINIMUM_STACK          0x70800000
#define USER_MAX_STACK_FRAMES       1



//
// -- Halt the cpu
//    ------------
void Halt(void) __attribute__((noreturn));



//
// -- Common functions normally available in the C-library
//    ----------------------------------------------------
int strcmp(const char *s1, const char *s2);
void *memcpy(void *dest_str, const void * src_str, size_t n);
char *strcpy(char *restrict dest, const char *restrict src);


int vsnprintf(char *buffer, size_t bufsz, const char *format, va_list vlist);
int snprintf(char *buf, size_t n, const char *fmt, ...);
int logprintf(int core, const char *fmt, ...);


void PrintLog(int l);




#include "types.h"
#include "driver.h"
#include "cpu.h"
#include "regs.h"
#include "pic.h"
#include "pmm.h"
#include "mmu.h"
#include "spinlock.h"
#include "mmio.h"
#include "uart.h"
#include "ansi.h"
#include "error.h"
#include "heap.h"
#include "process.h"
#include "k-stack.h"
#include "syscall.h"

#include "debugger.h"



//===================================================================================================================
//
//  kernel.h -- This header contains all of the kernel definitions
//
//        Copyright (c)  2025      -- Adam Clark; See LICENSE.md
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
#include "debugger.h"
#include "error.h"



//
// -- Interrupt Frequency
//    -------------------
#define INT_FRQ         1000
#define INT_DIVISOR     (62500000 / INT_FRQ)



//
// -- Halt the cpu
//    ------------
void Halt(void) __attribute__((noreturn));



//
// -- Common functions normally available in the C-library
//    ----------------------------------------------------
int strcmp(const char *s1, const char *s2);
void *memcpy(void *dest_str, const void * src_str, size_t n);

int vsnprintf(char *buffer, size_t bufsz, const char *format, va_list vlist);
int snprintf(char *buf, size_t n, const char *fmt, ...);



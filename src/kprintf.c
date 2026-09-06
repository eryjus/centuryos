//===================================================================================================================
//  kprintf.cc -- Write a formatted string to the serial port COM1 (like printf)
//
//        Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//
//  Write a formatted string to the serial port.  This function works similar to `printf()` from the C runtime
//  library.  I used to have a version publicly available, but I think it better to have a purpose-built version.
//
// ------------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2025-Jul-04  Initial   0.0.0   ADCL  Initial version -- leveraged from an old project
//  2025-Sep-30   #632     0.0.0   ADCL  Gut this function in favor of `vsnprintf()`
//
//===================================================================================================================


#include "kernel.h"



//
// -- This is a printf()-like function to print to the serial port
//    ------------------------------------------------------------
int kprintf(const char *fmt, ...)
{
    va_list va;
    va_list args;

    va_start(va, fmt);
    va_copy(args, va);
    int size = vsnprintf(NULL, 0, fmt, va) + 1;

    char buffer[size];

    int rv = vsnprintf(buffer, size, fmt, args);

    va_end(va);
    va_end(args);

    uart0Driver.Write(&uart0Driver, (const uint8_t *)buffer, rv);

    return rv;
}



//
// -- This is a sprintf()-like function
//    ---------------------------------
int sprintf(char *buf, const char *fmt, ...)
{
    va_list va;
    va_list args;

    va_start(va, fmt);
    va_copy(args, va);
    int size = vsnprintf(NULL, 0, fmt, va) + 1;

    char buffer[size];

    int rv = vsnprintf(buffer, size, fmt, args);

    va_end(va);
    va_end(args);

    memcpy(buf, buffer, size);

    return rv;
}



//---------------------------------------------------------------------------------------------------
//! Print a formatted string to the log buffer.
//! This function is a `printf`-like function which will print to an internally mapped memory buffer.
//---------------------------------------------------------------------------------------------------


char *log[4] = {
    (char *)LOG_CORE_0,
    (char *)LOG_CORE_1,
    (char *)LOG_CORE_2,
    (char *)LOG_CORE_3,
};



int logprintf(int core, const char *fmt, ...)
{
    uint64_t daif = DisableIRQ();
    va_list args;

    va_start(args, fmt);
    int rv = vsnprintf(log[core], 4096, fmt, args);
    va_end(args);

    log[core] += rv;

    RestoreIRQ(daif);

    return rv;
}


void PrintLog(int l)
{
    extern void UartPutS(const char *);

    kprintf("Printing Log for %d\n", l);
    UartPutS((const char *)((LOG_CORE_0) + (l * 0x200000)));
}
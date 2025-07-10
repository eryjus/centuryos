//===================================================================================================================
//  kprintf.cc -- Write a formatted string to the serial port COM1 (like printf)
//
//        Copyright (c)  2025      -- Adam Clark; See LICENSE.md
//
//  Write a formatted string to the serial port.  This function works similar to `printf()` from the C runtime
//  library.  I used to have a version publicly available, but I think it better to have a purpose-built version.
//
// ------------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2025-Jul-04  Initial   0.0.0   ADCL  Initial version -- leveraged from an old project
//
//===================================================================================================================


#include "kernel.h"


//
// -- Several flags
//    -------------
enum {
    ZEROPAD = 1<<0,            /* pad with zero */
    SIGN    = 1<<1,            /* unsigned/signed long */
    PLUS    = 1<<2,            /* show plus */
    SPACE   = 1<<3,            /* space if plus */
    LEFT    = 1<<4,            /* left justified */
    SPECIAL = 1<<5,            /* 0x */
    LARGE   = 1<<6,            /* use 'ABCDEF' instead of 'abcdef' */
};


//
// -- Used for Hex numbers
//    --------------------
static const char *digits = "0123456789abcdefghijklmnopqrstuvwxyz";
static const char *upper_digits = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";



//
// -- This is a printf()-like function to print to the serial port
//    ------------------------------------------------------------
int kprintf(const char *fmt, ...)
{
    SpinlockLock(spinlockUart0);

    int printed = 0;
    const char *dig = digits;

    va_list args;
    va_start(args, fmt);

    for ( ; *fmt; fmt ++) {
        // -- for any character not a '%', just print the character
        if (*fmt != '%') {
            UartPutC_NoLock(*fmt);
            printed ++;
            continue;
        }

        // -- we know the character is a '%' char at this point
        fmt ++;
        if (!*fmt) goto exit;
        int fmtDefn = 1;
        int flags = 0;

        // -- we need to check for the format modifiers, starting with zero-fill
        if (*fmt == '0') {
            flags |= ZEROPAD;
            fmtDefn ++;
            fmt ++;
        }

        if (*fmt == 'l') {
            fmtDefn ++;
            fmt ++;
        }

        // -- now, get to the bottom of a formatted value
        switch (*fmt) {
        default:
            fmt -= fmtDefn;
            // fall through

        case '%':
            UartPutC_NoLock('%');
            printed ++;
            continue;

        case 'c': {
            int c = va_arg(args, int);
            UartPutC_NoLock(c & 0xff);
            continue;
        }

        case 's': {
            char *s = va_arg(args, char *);
            if (!s) s = (char *)"<NULL>";
            while (*s) {
                UartPutC_NoLock(*s ++);
                printed ++;
            }
            continue;
        }

        case 'P':
            flags |= LARGE;
            dig = upper_digits;
            // fall through

        case 'p':
            {
                addr64_t val = va_arg(args, addr64_t);
                UartPutC_NoLock('0');
                UartPutC_NoLock('x');
                printed += 2;

                for (int j = sizeof(addr64_t) * 8 - 4; j >= 0; j -= 4) {
                    UartPutC_NoLock(dig[(val >> j) & 0x0f]);
                    printed ++;
                }

                break;
            }

        case 'X':
            flags |= LARGE;
            dig = upper_digits;
            // fall through

        case 'x':
            {
                addr64_t val = va_arg(args, addr64_t);
                UartPutC_NoLock('0');
                UartPutC_NoLock('x');
                printed += 2;

                bool allZero = true;

                for (int j = sizeof(addr64_t) * 8 - 4; j >= 0; j -= 4) {
                    int ch = (val >> j) & 0x0f;
                    if (ch != 0) allZero = false;
                    if (!allZero || flags & ZEROPAD) {
                        UartPutC_NoLock(dig[ch]);
                        printed ++;
                    }
                }

                if (allZero && !(flags & ZEROPAD)) {
                    UartPutC_NoLock('0');
                    printed ++;
                }

                break;
            }

        case 'b':
            {
                addr64_t val = va_arg(args, addr64_t);
                UartPutC_NoLock('0');
                UartPutC_NoLock('b');
                printed += 2;

                for (int j = (sizeof(addr64_t) * 8) - 1; j >= 0; j --) {
                    UartPutC_NoLock('0' + ((val >> j) & 1));
                    printed ++;

                    if (j && ((j % 4) == 0)) {
                        UartPutC_NoLock(' ');
                        printed ++;
                    }
                }

                break;
            }

        case 'd':
            {
                int val = va_arg(args, int);
                char buf[30];
                int i = 0;

                if (val < 0) {
                    UartPutC_NoLock('-');
                    printed ++;
                    val = -val;
                }

                if (val == 0) {
                    UartPutC_NoLock('0');
                    printed ++;
                } else {
                    while (val) {
                        buf[i ++] = (val % 10) + '0';
                        val /= 10;
                    }

                    while (--i >= 0) {
                        UartPutC_NoLock(buf[i]);
                        printed ++;
                    }
                }

                break;
            }

        case 'u':
            {
                unsigned int val;

                val = va_arg(args, unsigned int);
                char buf[30];
                int i = 0;

                if (val == 0) {
                    UartPutC_NoLock('0');
                    printed ++;
                } else {
                    while (val) {
                        buf[i ++] = (val % 10) + '0';
                        val /= 10;
                    }

                    while (--i >= 0) {
                        UartPutC_NoLock(buf[i]);
                        printed ++;
                    }
                }

                break;
            }
        }
    }

exit:
    va_end(args);

    SpinlockUnlock(spinlockUart0);

    return printed;
}

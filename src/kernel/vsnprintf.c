//===================================================================================================================
//
//! @file   vsnprintf.c         This file implements the `vsnprintf()` function compliant with standard C
//!
//! @copyright          Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//!
//! |    Date     | Tracker | Version | Pgmr | Description                                                      |
//! | ----------- | ------- | ------- | ---- | ---------------------------------------------------------------- |
//! | 2025-Sep-22 |  #638   |  0.0.0  | ADCL | Initial version                                                  |
//
//===================================================================================================================



#include "kernel.h"



//--------------------------------------------------------
//! Helper function to append the character to the buffer.
//! This function will write the output to the buffer.
//! @param  buf     The buffer position to which to write the char.
//! @param  c       The character which is to be written.
//--------------------------------------------------------
static void AddChar(char *buf, char c)
{
    *buf = c;
}


//------------------------------------------------------------------------------------------------
//! Helper function to do nothing.
//! This is a companion function to @ref AddChar which does nothing.
//! It is used when the funciton is called simply to calculate the number of characters to output.
//------------------------------------------------------------------------------------------------
static void Skip(char *, char)
{
}



//---------------------------------------------------------------------------------------------
//! Output a character.
//! This macro is used to output a character using the helper functions.  When the buffer
//! fills, the helper function is changed to do nothing.
//! @param      b       buffer
//! @param      l       the index to which to write the char
//! @param      c       the char to write
//! @note       This macro has some side effects.   I twill increment `l`.  It will also update
//!             `OutChar` when the buffer fills.
//---------------------------------------------------------------------------------------------

#define OUTPUT(b,l,c) do {                          \
        OutChar(&b[l ++], (char)c);                 \
                                                    \
        if (bufsz > 0 && l == bufsz - 1) {          \
            OutChar(&b[l], 0);                      \
            OutChar = Skip;                         \
        }                                           \
    } while (0)                                     \




//--------------------------------------------------------------------------------------------
//! Construct the formatted string and output it to the buffer
//! This function is the internal worker function for all the C-style `printf`-like functions.
//! It is intended to be compliand with C.
//--------------------------------------------------------------------------------------------
int vsnprintf(char *buffer, size_t bufsz, const char *format, va_list vlist)
{
    size_t rv = 0;
    void (*OutChar)(char *, char);


    // -- if the buffer size is 0, the function can be used to determine the number of chars required
    if (bufsz == 0) {
        OutChar = Skip;
    } else {
        OutChar = AddChar;
    }

    // -- loop through the format string
    while (*format) {
        if (*format != '%') {
            OUTPUT(buffer, rv, *format);
            format ++;

            continue;
        }

        // -- we hae a '%' char, skip it
        format ++;

        int precision = 0;
        int width = 0;
        char ch = *format;
        bool leftJust = false;
        char signChar = 0;
        bool precisionSpecified = false;
        bool parsingMods = true;
        int length = 0;


        while(parsingMods) {
            switch (ch) {
            // -- output left justified
            case '-':
                leftJust = true;
                format ++;
                ch = *format;
                continue;

            // -- output sign
            case '+':
                signChar = '+';
                format ++;
                ch = *format;
                continue;

            // -- fill with '0'
            case '0':
                format ++;
                ch = *format;
                continue;


            case '1':
            case '2':
            case '3':
            case '4':
            case '5':
            case '6':
            case '7':
            case '8':
            case '9':
            case '.':
            case '*':
                // -- extract out a precision value
                if (ch == '*') {
                    width = va_arg(vlist, int);
                    format ++;
                    ch = *format;

                    if (width < 0) {
                        leftJust = true;
                        width = -width;
                    }
                } else {
                    while (ch >= '0' && ch <= '9') {
                        width = width * 10 + (ch - '0');
                        format ++;
                        ch = *format;
                    }
                }

                // -- determine if there is a precision
                if (ch == '.') {
                    format ++;
                    ch = *format;

                    if (ch == '*') {
                        precision = va_arg(vlist, int);
                        format ++;
                        ch = *format;
                        precisionSpecified = true;

                        if (precision < 0) {
                            precision = 0;
                            precisionSpecified = false;
                        }
                    } else {
                        while (ch >= '0' && ch <= '9') {
                            precision = precision * 10 + (ch - '0');
                            format ++;
                            ch = *format;
                        }

                        precisionSpecified = true;
                    }
                }

                continue;

            case 'h':
                length = 2;

                format ++;
                if (*format == 'h') {
                    length = 1;
                    format ++;
                }

                ch = *format;
                parsingMods = false;

                continue;

            case 'l':
                length = 4;

                format ++;
                if (*format == 'l') {
                    length = 8;
                    format ++;
                }

                ch = *format;
                parsingMods = false;

                continue;

            case 'J':
                length = 8;
                format ++;
                ch = *format;
                parsingMods = false;

                continue;

            case 'z':
                length = sizeof(size_t);
                format ++;
                ch = *format;
                parsingMods = false;

                continue;

            case 't':
                length = 8;
                format ++;
                ch = *format;
                parsingMods = false;

                continue;

            case 'L':
                // -- unsupported floats
                parsingMods = false;

                continue;

            default:
                parsingMods = false;
                continue;
            }
        }

        int len = 0;
        char number[32] = {0};
        int pos = 0;
        bool isNeg = false;
        bool upper = false;
        int printWidth;
        int spaces;
        int zeros;

        switch (ch) {
        // -- handle "%%"
        case '%':
            OUTPUT(buffer, rv, '%');
            break;

        // -- handle "%c"
        case 'c':
            unsigned int c = va_arg(vlist, unsigned int);
            OUTPUT(buffer, rv, (char)c);

            break;

        case 's':
            char *s = va_arg(vlist, char *);

            // -- not strictly compiant
            if (!s) s = "(null)";

            if (width > 0) {
                for (int i = 0; s[i]; i ++) {
                    len ++;
                }

                len = width - len;
            }

            if (!leftJust) for (int i = 0; i < len; i ++) OUTPUT(buffer, rv, ' ');
            for (int i = 0; s[i]; i ++) if (!precisionSpecified || i < precision) OUTPUT(buffer, rv, s[i]);
            if (leftJust) for (int i = 0; i < len; i ++) OUTPUT(buffer, rv, ' ');

            break;

        case 'd':
        case 'i':
            int64_t decimal;
            if (!precisionSpecified && precision == 0) precision = 1;

            if (length == 1) {
                decimal = va_arg(vlist, int) & 0xff;
                if (decimal & (1<<7)) {
                    isNeg = true;
                    decimal = -(int8_t)decimal;
                }
            } else if (length == 2) {
                decimal = va_arg(vlist, int) & 0xffff;
                if (decimal & (1<<15)) {
                    isNeg = true;
                    decimal = -(int16_t)decimal;
                }
            } else if (length == 8) {
                decimal = va_arg(vlist, int64_t) & 0xffffffffffffffff;
                if (decimal & (1ul<<63)) {
                    isNeg = true;
                    decimal = -(int64_t)decimal;
                }
            } else {
                decimal = va_arg(vlist, int32_t) & 0xffffffff;
                if (decimal & (1<<31)) {
                    isNeg = true;
                    decimal = -(int32_t)decimal;
                }
            }

            if (precision == 0 && decimal == 0) break;

            if (isNeg) {
                signChar = '-';
            }


            if (decimal == 0) {
                number[pos ++] = '0';
            } else {
                while (decimal) {
                    number[pos ++] = (decimal % 10) + '0';
                    decimal /= 10;
                }
            }

            // -- printWidth will be the max of width, precision, and pos (the number of digits)
            printWidth = (width > precision) ? width : precision;
            printWidth = (printWidth > pos) ? printWidth : pos;

            if (pos == printWidth && signChar) printWidth ++;

            spaces = printWidth - (precision > pos ? precision : pos) - (signChar ? 1 : 0);
            zeros = (precision > pos ? precision : pos) - pos;

            if (leftJust) {
                if (signChar) OUTPUT(buffer, rv, signChar);
                for (int i = 0; i < zeros; i ++) OUTPUT(buffer, rv, '0');
                for (int i = pos - 1; i >= 0; i --) OUTPUT(buffer, rv, number[i]);
                for (int i = 0; i < spaces; i ++) OUTPUT(buffer, rv, ' ');
            } else {
                for (int i = 0; i < spaces; i ++) OUTPUT(buffer, rv, ' ');
                if (signChar) OUTPUT(buffer, rv, signChar);
                for (int i = 0; i < zeros; i ++) OUTPUT(buffer, rv, '0');
                for (int i = pos - 1; i >= 0; i --) OUTPUT(buffer, rv, number[i]);
            }

            break;

        case 'o':
            int64_t octal;
            if (!precisionSpecified && precision == 0) precision = 1;

            if (length == 1) {
                octal = va_arg(vlist, int) & 0xff;
            } else if (length == 2) {
                octal = va_arg(vlist, int) & 0xffff;
            } else if (length == 8) {
                octal = va_arg(vlist, int64_t) & 0xffffffffffffffff;
            } else {
                octal = va_arg(vlist, int32_t) & 0xffffffff;
            }

            if (precision == 0 && octal == 0) break;

            if (isNeg) {
                signChar = '-';
                leftJust = false;
            }


            while (octal) {
                number[pos ++] = (octal % 8) + '0';
                octal /= 8;
            }

            // -- printWidth will be the max of width, precision, and pos (the number of digits)
            printWidth = (width > precision) ? width : precision;
            printWidth = (printWidth > pos) ? printWidth : pos;

            if (pos == printWidth && signChar) printWidth ++;

            spaces = printWidth - (precision > pos ? precision : pos) - (signChar ? 1 : 0);
            zeros = (precision > pos ? precision : pos) - pos;

            if (leftJust) {
                if (signChar) OUTPUT(buffer, rv, signChar);
                for (int i = 0; i < zeros; i ++) OUTPUT(buffer, rv, '0');
                for (int i = pos - 1; i >= 0; i --) OUTPUT(buffer, rv, number[i]);
                for (int i = 0; i < spaces; i ++) OUTPUT(buffer, rv, ' ');
            } else {
                for (int i = 0; i < spaces; i ++) OUTPUT(buffer, rv, ' ');
                if (signChar) OUTPUT(buffer, rv, signChar);
                for (int i = 0; i < zeros; i ++) OUTPUT(buffer, rv, '0');
                for (int i = pos - 1; i >= 0; i --) OUTPUT(buffer, rv, number[i]);
            }

            break;

        case 'u':
            uint64_t uDecimal;
            if (!precisionSpecified && precision == 0) precision = 1;

            if (length == 1) {
                uDecimal = va_arg(vlist, unsigned int) & 0xff;
            } else if (length == 2) {
                uDecimal = va_arg(vlist, unsigned int) & 0xffff;
            } else if (length == 8) {
                uDecimal = va_arg(vlist, uint64_t) & 0xffffffffffffffff;
            } else {
                uDecimal = va_arg(vlist, uint32_t) & 0xffffffff;
            }

            if (precision == 0 && uDecimal == 0) break;


            if (uDecimal == 0) {
                number[pos ++] = '0';
            } else {
                while (uDecimal) {
                    number[pos ++] = (uDecimal % 10) + '0';
                    uDecimal /= 10;
                }
            }

            // -- printWidth will be the max of width, precision, and pos (the number of digits)
            printWidth = (width > precision) ? width : precision;
            printWidth = (printWidth > pos) ? printWidth : pos;

            if (pos == printWidth && signChar) printWidth ++;

            spaces = printWidth - (precision > pos ? precision : pos) - (signChar ? 1 : 0);
            zeros = (precision > pos ? precision : pos) - pos;

            if (leftJust) {
                if (signChar) OUTPUT(buffer, rv, signChar);
                for (int i = 0; i < zeros; i ++) OUTPUT(buffer, rv, '0');
                for (int i = pos - 1; i >= 0; i --) OUTPUT(buffer, rv, number[i]);
                for (int i = 0; i < spaces; i ++) OUTPUT(buffer, rv, ' ');
            } else {
                for (int i = 0; i < spaces; i ++) OUTPUT(buffer, rv, ' ');
                if (signChar) OUTPUT(buffer, rv, signChar);
                for (int i = 0; i < zeros; i ++) OUTPUT(buffer, rv, '0');
                for (int i = pos - 1; i >= 0; i --) OUTPUT(buffer, rv, number[i]);
            }

            break;

        case 'p':
            width = 16;
            precision = 16;
            precisionSpecified = true;
            leftJust = false;
            upper = false;
            length = 8;
            OUTPUT(buffer, rv, '0');
            OUTPUT(buffer, rv, 'x');
            // fall through
        case 'X':
            if (*format == 'X') upper = true;
            // fall through
        case 'x':
            uint64_t xDecimal;
            if (!precisionSpecified && precision == 0) precision = 1;

            if (length == 1) {
                xDecimal = va_arg(vlist, unsigned int) & 0xff;
            } else if (length == 2) {
                xDecimal = va_arg(vlist, unsigned int) & 0xffff;
            } else if (length == 8) {
                xDecimal = va_arg(vlist, uint64_t) & 0xffffffffffffffff;
            } else {
                xDecimal = va_arg(vlist, uint32_t) & 0xffffffff;
            }

            if (precision == 0 && xDecimal == 0) break;


            if (xDecimal == 0) {
                number[pos ++] = '0';
            } else {
                while (xDecimal) {
                    char d = (xDecimal % 16) + '0';

                    if (d > '9') d = d - '9' + (upper ? 'A' : 'a') - 1;

                    number[pos ++] = d;
                    xDecimal /= 16;
                }
            }

            // -- printWidth will be the max of width, precision, and pos (the number of digits)
            printWidth = (width > precision) ? width : precision;
            printWidth = (printWidth > pos) ? printWidth : pos;

            if (pos == printWidth && signChar) printWidth ++;

            spaces = printWidth - (precision > pos ? precision : pos) - (signChar ? 1 : 0);
            zeros = (precision > pos ? precision : pos) - pos;

            if (leftJust) {
                if (signChar) OUTPUT(buffer, rv, signChar);
                for (int i = 0; i < zeros; i ++) OUTPUT(buffer, rv, '0');
                for (int i = pos - 1; i >= 0; i --) OUTPUT(buffer, rv, number[i]);
                for (int i = 0; i < spaces; i ++) OUTPUT(buffer, rv, ' ');
            } else {
                for (int i = 0; i < spaces; i ++) OUTPUT(buffer, rv, ' ');
                if (signChar) OUTPUT(buffer, rv, signChar);
                for (int i = 0; i < zeros; i ++) OUTPUT(buffer, rv, '0');
                for (int i = pos - 1; i >= 0; i --) OUTPUT(buffer, rv, number[i]);
            }

            break;
        }

        format ++;
        ch = *format;
    }


    OutChar(&buffer[rv], 0);

    return (int)rv;
}



//
// -- clean up the helper macro
//    -------------------------
#undef OUTPUT



//-----------------------------------------------------------------------------------
//! C `snprintf` implentation
//! This function is intended to be compliant with the C-style `snprintf()` function.
//-----------------------------------------------------------------------------------
int snprintf(char *buf, size_t n, const char *fmt, ...)
{
    va_list ap;
    int rv;

    va_start(ap, fmt);
    rv = vsnprintf(buf, n, fmt, ap);
    va_end(ap);

    return rv;
}


//===================================================================================================================
//
//  uart.h -- This header contains the definitions and prototypes for interacting with the UART
//
//        Copyright (c)  2025      -- Adam Clark; See LICENSE.md
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2025-Sep-28   #619     0.0.0   ADCL  Initial version
//
//===================================================================================================================




//
// -- This is the proper mini uart driver
//    -----------------------------------
extern CharDriver_t uart0Driver;



//
// -- kprintf() for use with outputting formatted strings to the UART
//    ---------------------------------------------------------------
int kprintf(const char *fmt, ...);
int sprintf(char *buf, const char *fmt, ...);


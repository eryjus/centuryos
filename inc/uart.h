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
// -- Prototypes for the UART0
//    ------------------------
void UartInit(int raspi);
void UartPutC(unsigned char c);
void UartPutC_NoLock(unsigned char c);
unsigned char UartGetC(void);
void UartPutS(const char* str);


//
// -- kprintf() for use with outputting formatted strings to the UART
//    ---------------------------------------------------------------
int kprintf(const char *fmt, ...);



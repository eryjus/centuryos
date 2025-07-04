//===================================================================================================================
//
//  kmain.c -- This file contains the main kernel entry point
//
//        Copyright (c)  2025      -- Adam Clark; See LICENSE.md
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2025-Jul-04   #586     0.0.0   ADCL  Initial version
//  2025-Jul-04   #587     0.0.0   ADCL  Add in uart0 header information
//  2025-Jul-04   #584     0.0.0   ADCL  Rename and clean up
//
//===================================================================================================================


#include "kernel.h"



//
// -- This is the main kernel entry point
//    -----------------------------------
void kMain(uint64_t /* dtb_ptr32 */, uint64_t x1, uint64_t /* x2 */, uint64_t /* x3 */)
{
	// -- initialize UART for Raspi3
	UartInit(3);
	UartPutS("Hello, kernel World!\r\n");

	if (x1 == 0) UartPutS("0\r\n");
	if (x1 == 1) UartPutS("1\r\n");
	if (x1 == 2) UartPutS("2\r\n");
	if (x1 == 3) UartPutS("3\r\n");

	while (1)
		UartPutC(UartGetC());
}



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
//  2025-Jul-04   #594     0.0.0   ADCL  Make use of the new kprintf() function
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
    UartPutS(CLEAR_SCREEN CURSOR_UP("6") ATTR_BOLD ATTR_REVERSE ATTR_ITALICS ATTR_FG_RED "Hello, kernel World!\r\n" ATTR_NORMAL);

    kprintf(ATTR_LIGHT "The current EL is " ATTR_NORMAL "%d\r\n", (int)x1);
    kprintf(ATTR_STRIKE "Test Text\n" ATTR_NORMAL);


    // -- check endianness
    volatile unsigned long val = 0x12345678;
    kprintf("val: %x (%x)\n", val, *(uint8_t *)&val);

    if ((*(uint8_t *)&val) == 0x78) kprintf("Little\n");
    else kprintf("Big\n");

	__asm__ volatile("svc #0"); // EC 0x15
//	__asm__ volatile(".word 0xFFFFFFFF"); // Invalid instruction

    kprintf("After the exception\n");


    while (1)
        UartPutC(UartGetC());
}



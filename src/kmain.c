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



volatile uint32_t started[4] = { 0 };
volatile addr64_t *startLoc = (volatile addr64_t *)0xd8;

extern void Core1(void);
extern void Core2(void);
extern void Core3(void);

//
// -- This is the main kernel entry point
//    -----------------------------------
void kMain(uint64_t /* dtb_ptr32 */, uint64_t x1, uint64_t /* x2 */, uint64_t /* x3 */)
{
	// -- initialize UART for Raspi3
    UartInit(3);
    kprintf("Hello, kernel World!\n");
    kprintf(CLEAR_SCREEN CURSOR_UP("6") ATTR_BOLD ATTR_REVERSE ATTR_ITALICS ATTR_FG_RED "Hello, kernel World!\n" ATTR_NORMAL);

    kprintf(ATTR_LIGHT "The current EL is " ATTR_NORMAL "%d\n", (int)x1);
    kprintf(ATTR_STRIKE "Test Text\n" ATTR_NORMAL);

    kprintf("Printing binary: %b\n", 0x12345);


//	__asm__ volatile("svc #0"); // EC 0x15
//	__asm__ volatile(".word 0xFFFFFFFF"); // Invalid instruction

    kprintf("After the exception\n");
    started[0] = 1;


    kprintf("Attempting to start core 1\n");
    startLoc[1] = (addr64_t)Core1;
    __asm__ volatile("sev" ::: "memory");
    __asm__ volatile("sev" ::: "memory");

    while (!started[1]) {}


    kprintf("Attempting to start core 2\n");
    startLoc[2] = (addr64_t)Core2;
    __asm__ volatile("sev" ::: "memory");
    __asm__ volatile("sev" ::: "memory");

    while (!started[2]) {}

    kprintf("Attempting to start core 3\n");
    startLoc[3] = (addr64_t)Core3;
    __asm__ volatile("sev" ::: "memory");
    __asm__ volatile("sev" ::: "memory");

    while (!started[3]) {}



    kprintf("All cores started\n");

    while (1)
        UartPutC(UartGetC());
}




void Core1Main(void)
{
    kprintf("Core 1 started\n");
//    __asm__ volatile("svc #0"); // EC 0x15
    started[1] = 1;

    while (1) {}
}



void Core2Main(void)
{
    kprintf("Core 2 started\n");
//    __asm__ volatile("svc #0"); // EC 0x15
    started[2] = 1;

    while (1) {}
}



void Core3Main(void)
{
    kprintf("Core 3 started\n");
//    __asm__ volatile("svc #0"); // EC 0x15
    started[3] = 1;

    while (1) {}
}


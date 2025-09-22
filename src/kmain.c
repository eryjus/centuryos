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



volatile addr64_t *startLoc = (volatile addr64_t *)0xffffff80000001d8;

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

    kprintf("Checking the data at NULL: %x\n", *(addr64_t *)PhysicalToVirtual((void *)0x80000));

    kprintf("After the exception\n");
    cpu[0].online = true;

    //---------------------------------------------------------------------------------------------------------------
    // Complete the 1-time initialization for the system.
    //---------------------------------------------------------------------------------------------------------------

    WriteTPIDR_EL1((addr64_t)&cpu[0]);
    ArmPicGlobalInit();
    ArmPicPerCoreInit(0);
    TimerInit();
    PmmInit();
    IpiInit();
    EnableIrq();
    EnableFiq();


    //---------------------------------------------------------------------------------------------------------------
    // Start all the other cores
    //---------------------------------------------------------------------------------------------------------------
    kprintf("Attempting to start core 1\n");
    startLoc[1] = (addr64_t)Core1;
    __asm__ volatile("sev" ::: "memory");

    while (!cpu[1].online) {}


    kprintf("Attempting to start core 2\n");
    startLoc[2] = (addr64_t)Core2;
    __asm__ volatile("sev" ::: "memory");

    while (!cpu[2].online) {}

    kprintf("Attempting to start core 3\n");
    startLoc[3] = (addr64_t)Core3;
    __asm__ volatile("sev" ::: "memory");

    while (!cpu[3].online) {}


    kprintf("All cores started\n");

    IpiSend(2, 0x12345678, 0, 0);

    while (1) {
        UartPutC(UartGetC());
    }
}



//
// -- Initialize Core 1
//    -----------------
void Core1Main(void)
{
    kprintf("Core 1 started\n");
    WriteTPIDR_EL1((addr64_t)&cpu[1]);

    cpu[1].online = true;
    ArmPicPerCoreInit(1);
    TimerInit();
    IpiInit();
    EnableIrq();
    EnableFiq();

    while (1) {}
}



//
// -- Initialize Core 2
//    -----------------
void Core2Main(void)
{
    kprintf("Core 2 started\n");
    WriteTPIDR_EL1((addr64_t)&cpu[2]);

    cpu[2].online = true;
    ArmPicPerCoreInit(2);
    TimerInit();
    IpiInit();
    EnableIrq();
    EnableFiq();

    kprintf("%p", MmioRead32(0xdeadbeef));

    while (1) {}
}



//
// -- Initialize Core 3
//    -----------------
void Core3Main(void)
{
    kprintf("Core 3 started\n");
    WriteTPIDR_EL1((addr64_t)&cpu[3]);

    cpu[3].online = true;
    ArmPicPerCoreInit(3);
    TimerInit();
    IpiInit();
    EnableIrq();
    EnableFiq();

    while (1) {}
}




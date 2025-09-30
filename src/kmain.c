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
void kMain(uint64_t /* dtb_ptr32 */, uint64_t /* x1 */, uint64_t /* x2 */, uint64_t /* x3 */)
{
    MmuMapPageBlock2M(0xffffffe000000000, 0x3f000000, ((1ul << 54) | (1 << 10) | (0b11 << 8) | (0b011 << 2) | 3));
    MmuMapPageBlock2M(0xffffffe000200000, 0x3f200000, ((1ul << 54) | (1 << 10) | (0b11 << 8) | (0b011 << 2) | 3));
    MmuMapPageBlock2M(0xffffffe000400000, 0x3f400000, ((1ul << 54) | (1 << 10) | (0b11 << 8) | (0b011 << 2) | 3));
    MmuMapPageBlock2M(0xffffffe000600000, 0x3f600000, ((1ul << 54) | (1 << 10) | (0b11 << 8) | (0b011 << 2) | 3));
    MmuMapPageBlock2M(0xffffffe000800000, 0x3f800000, ((1ul << 54) | (1 << 10) | (0b11 << 8) | (0b011 << 2) | 3));
    MmuMapPageBlock2M(0xffffffe000a00000, 0x3fa00000, ((1ul << 54) | (1 << 10) | (0b11 << 8) | (0b011 << 2) | 3));
    MmuMapPageBlock2M(0xffffffe000c00000, 0x3fc00000, ((1ul << 54) | (1 << 10) | (0b11 << 8) | (0b011 << 2) | 3));
    MmuMapPageBlock2M(0xffffffe000e00000, 0x3fe00000, ((1ul << 54) | (1 << 10) | (0b11 << 8) | (0b011 << 2) | 3));

	// -- initialize UART for Raspi3
    uart0Driver.Init(&uart0Driver, NULL);

    kprintf(CLEAR_SCREEN CURSOR_UP("6") ATTR_BOLD ATTR_REVERSE ATTR_ITALICS ATTR_FG_RED
                "Welcome to Century-OS!\n" ATTR_NORMAL);

    cpu[0].online = true;

    //---------------------------------------------------------------------------------------------------------------
    // Complete the 1-time initialization for the system.
    //---------------------------------------------------------------------------------------------------------------


    char buffer[1024];
    int cnt;

    // -- decimals group 1
    cnt = snprintf(buffer, 1024, "%d", 12345678);
    kprintf("%%d Output: |%s|, %d chars; expect: <12345678>, 8 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%d", -12345678);
    kprintf("%%d Output: |%s|, %d chars; expect: <-12345678>, 9 chars\n", buffer, cnt);

    // -- decimals group 2
    cnt = snprintf(buffer, 1024, "%11d", 12345678);
    kprintf("%%11d Output: |%s|, %d chars; expect: <   12345678>, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%11d", -12345678);
    kprintf("%%11d Output: |%s|, %d chars; expect: <  -12345678>, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%-11d", 12345678);
    kprintf("%%-11d Output: |%s|, %d chars; expect: <12345678   >, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%-11d", -12345678);
    kprintf("%%-11d Output: |%s|, %d chars; expect: <-12345678  >, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%.11d", 12345678);
    kprintf("%%.11d Output: |%s|, %d chars; expect: <00012345678>, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%.11d", -12345678);
    kprintf("%%.11d Output: |%s|, %d chars; expect: <-00012345678>, 12 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%-.11d", 12345678);
    kprintf("%%-.11d Output: |%s|, %d chars; expect: <00012345678>, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%-.11d", -12345678);
    kprintf("%%-.11d Output: |%s|, %d chars; expect: <-00012345678>, 12 chars\n", buffer, cnt);

    // -- decimals group 3
    cnt = snprintf(buffer, 1024, "%11.9d", 12345678);
    kprintf("%%11.9d Output: |%s|, %d chars; expect: <  012345678>, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%11.9d", -12345678);
    kprintf("%%11.9d Output: |%s|, %d chars; expect: < -012345678>, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%-11.9d", 12345678);
    kprintf("%%-11.9d Output: |%s|, %d chars; expect: <012345678  >, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%-11.9d", -12345678);
    kprintf("%%-11.9d Output: |%s|, %d chars; expect: <-012345678 >, 11 chars\n", buffer, cnt);

    // decimals group 4
    cnt = snprintf(buffer, 1024, "%9.11d", 12345678);
    kprintf("%%9.11d Output: |%s|, %d chars; expect: <00012345678>, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%9.11d", -12345678);
    kprintf("%%9.11d Output: |%s|, %d chars; expect: <-00012345678>, 12 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%-9.11d", 12345678);
    kprintf("%%-9.11d Output: |%s|, %d chars; expect: <00012345678>, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%-9.11d", -12345678);
    kprintf("%%-9.11d Output: |%s|, %d chars; expect: <-00012345678>, 12 chars\n", buffer, cnt);



    // -- octals group 1
    cnt = snprintf(buffer, 1024, "%o", 12345678);
    kprintf("%%o Output: |%s|, %d chars; expect: <57060516>, 8 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%o", -12345678);
    kprintf("%%o Output: |%s|, %d chars; expect: <37720717262>, 11 chars\n", buffer, cnt);

    // -- octals group 2
    cnt = snprintf(buffer, 1024, "%11o", 12345678);
    kprintf("%%11o Output: |%s|, %d chars; expect: <   57060516>, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%11o", -12345678);
    kprintf("%%11o Output: |%s|, %d chars; expect: <37720717262>, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%-11o", 12345678);
    kprintf("%%-11o Output: |%s|, %d chars; expect: <57060516   >, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%-11o", -12345678);
    kprintf("%%-11o Output: |%s|, %d chars; expect: <37720717262>, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%.11o", 12345678);
    kprintf("%%.11o Output: |%s|, %d chars; expect: <00057060516>, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%.11o", -12345678);
    kprintf("%%.11o Output: |%s|, %d chars; expect: <37720717262>, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%-.11o", 12345678);
    kprintf("%%-.11o Output: |%s|, %d chars; expect: <00057060516>, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%-.11o", -12345678);
    kprintf("%%-.11o Output: |%s|, %d chars; expect: <37720717262>, 11 chars\n", buffer, cnt);

    // -- octals group 3
    cnt = snprintf(buffer, 1024, "%11.9o", 12345678);
    kprintf("%%11.9o Output: |%s|, %d chars; expect: <  057060516>, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%11.9o", -12345678);
    kprintf("%%11.9o Output: |%s|, %d chars; expect: <37720717262>, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%-11.9o", 12345678);
    kprintf("%%-11.9o Output: |%s|, %d chars; expect: <057060516  >, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%-11.9o", -12345678);
    kprintf("%%-11.9o Output: |%s|, %d chars; expect: <37720717262>, 11 chars\n", buffer, cnt);

    // octals group 4
    cnt = snprintf(buffer, 1024, "%9.11o", 12345678);
    kprintf("%%9.11o Output: |%s|, %d chars; expect: <00057060516>, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%9.11o", -12345678);
    kprintf("%%9.11o Output: |%s|, %d chars; expect: <37720717262>, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%-9.11o", 12345678);
    kprintf("%%-9.11o Output: |%s|, %d chars; expect: <00057060516>, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%-9.11o", -12345678);
    kprintf("%%-9.11o Output: |%s|, %d chars; expect: <37720717262>, 11 chars\n", buffer, cnt);



    // -- unsigned group 1
    cnt = snprintf(buffer, 1024, "%u", 12345678);
    kprintf("%%u Output: |%s|, %d chars; expect: <12345678>, 8 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%u", -12345678);
    kprintf("%%u Output: |%s|, %d chars; expect: <4282621618>, 10 chars\n", buffer, cnt);

    // -- unsigned group 2
    cnt = snprintf(buffer, 1024, "%11u", 12345678);
    kprintf("%%11u Output: |%s|, %d chars; expect: <   12345678>, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%11u", -12345678);
    kprintf("%%11u Output: |%s|, %d chars; expect: < 4282621618>, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%-11u", 12345678);
    kprintf("%%-11u Output: |%s|, %d chars; expect: <12345678   >, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%-11u", -12345678);
    kprintf("%%-11u Output: |%s|, %d chars; expect: <4282621618 >, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%.11u", 12345678);
    kprintf("%%.11u Output: |%s|, %d chars; expect: <00012345678>, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%.11u", -12345678);
    kprintf("%%.11u Output: |%s|, %d chars; expect: <04282621618>, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%-.11u", 12345678);
    kprintf("%%-.11u Output: |%s|, %d chars; expect: <00012345678>, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%-.11u", -12345678);
    kprintf("%%-.11u Output: |%s|, %d chars; expect: <04282621618>, 11 chars\n", buffer, cnt);

    // -- unsigned group 3
    cnt = snprintf(buffer, 1024, "%11.9u", 12345678);
    kprintf("%%11.9u Output: |%s|, %d chars; expect: <  012345678>, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%11.9u", -12345678);
    kprintf("%%11.9u Output: |%s|, %d chars; expect: < 4282621618>, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%-11.9u", 12345678);
    kprintf("%%-11.9u Output: |%s|, %d chars; expect: <012345678  >, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%-11.9u", -12345678);
    kprintf("%%-11.9u Output: |%s|, %d chars; expect: <4282621618 >, 11 chars\n", buffer, cnt);

    // -- unsigned group 4
    cnt = snprintf(buffer, 1024, "%9.11u", 12345678);
    kprintf("%%9.11u Output: |%s|, %d chars; expect: <00012345678>, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%9.11u", -12345678);
    kprintf("%%9.11u Output: |%s|, %d chars; expect: <04282621618>, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%-9.11u", 12345678);
    kprintf("%%-9.11u Output: |%s|, %d chars; expect: <00012345678>, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%-9.11u", -12345678);
    kprintf("%%-9.11u Output: |%s|, %d chars; expect: <04282621618>, 11 chars\n", buffer, cnt);



    // -- hex group 1
    cnt = snprintf(buffer, 1024, "%x", 12345678);
    kprintf("%%x Output: |%s|, %d chars; expect: <bc614e>, 6 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%x", -12345678);
    kprintf("%%x Output: |%s|, %d chars; expect: <ff439eb2>, 8 chars\n", buffer, cnt);

    // -- hex group 2
    cnt = snprintf(buffer, 1024, "%11x", 12345678);
    kprintf("%%11x Output: |%s|, %d chars; expect: <     bc614e>, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%11x", -12345678);
    kprintf("%%11x Output: |%s|, %d chars; expect: <   ff439eb2>, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%-11x", 12345678);
    kprintf("%%-11x Output: |%s|, %d chars; expect: <bc614e     >, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%-11x", -12345678);
    kprintf("%%-11x Output: |%s|, %d chars; expect: <ff439eb2   >, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%.11x", 12345678);
    kprintf("%%.11x Output: |%s|, %d chars; expect: <00000bc614e>, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%.11x", -12345678);
    kprintf("%%.11x Output: |%s|, %d chars; expect: <000ff439eb2>, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%-.11x", 12345678);
    kprintf("%%-.11x Output: |%s|, %d chars; expect: <00000bc614e>, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%-.11x", -12345678);
    kprintf("%%-.11x Output: |%s|, %d chars; expect: <000ff439eb2>, 11 chars\n", buffer, cnt);

    // -- hex group 3
    cnt = snprintf(buffer, 1024, "%11.9x", 12345678);
    kprintf("%%11.9x Output: |%s|, %d chars; expect: <  000bc614e>, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%11.9x", -12345678);
    kprintf("%%11.9x Output: |%s|, %d chars; expect: <  0ff439eb2>, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%-11.9x", 12345678);
    kprintf("%%-11.9x Output: |%s|, %d chars; expect: <000bc614e  >, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%-11.9x", -12345678);
    kprintf("%%-11.9x Output: |%s|, %d chars; expect: <0ff439eb2  >, 11 chars\n", buffer, cnt);

    // -- hex group 4
    cnt = snprintf(buffer, 1024, "%9.11x", 12345678);
    kprintf("%%9.11x Output: |%s|, %d chars; expect: <00000bc614e>, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%9.11x", -12345678);
    kprintf("%%9.11x Output: |%s|, %d chars; expect: <000ff439eb2>, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%-9.11x", 12345678);
    kprintf("%%-9.11x Output: |%s|, %d chars; expect: <00000bc614e>, 11 chars\n", buffer, cnt);

    cnt = snprintf(buffer, 1024, "%-9.11x", -12345678);
    kprintf("%%-9.11x Output: |%s|, %d chars; expect: <000ff439eb2>, 11 chars\n", buffer, cnt);



    cnt = snprintf(buffer, 1024, "%p", 0xdeadbeef);
    kprintf("%%p Output: |%s|, %d chars; expect: <0x00000000deadbeef>, 18 chars\n", buffer, cnt);






while (true) {}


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
    startLoc[1] = (addr64_t)Core1;
    __asm__ volatile("sev" ::: "memory");

    while (!cpu[1].online) {}


    startLoc[2] = (addr64_t)Core2;
    __asm__ volatile("sev" ::: "memory");

    while (!cpu[2].online) {}

    startLoc[3] = (addr64_t)Core3;
    __asm__ volatile("sev" ::: "memory");

    while (!cpu[3].online) {}

    while (1) {
//        UartPutC(UartGetC());
    }
}



//
// -- Initialize Core 1
//    -----------------
void Core1Main(void)
{
    WriteTPIDR_EL1((addr64_t)&cpu[1]);

    ArmPicPerCoreInit(1);
    TimerInit();
    IpiInit();
    EnableIrq();
    EnableFiq();

    // only online when we can respond to IPI and Panic()s
    cpu[1].online = true;

    while (1) {}
}



//
// -- Initialize Core 2
//    -----------------
void Core2Main(void)
{
    WriteTPIDR_EL1((addr64_t)&cpu[2]);

    ArmPicPerCoreInit(2);
    TimerInit();
    IpiInit();
    EnableIrq();
    EnableFiq();

    // only online when we can respond to IPI and Panic()s
    cpu[2].online = true;

    while (1) {}
}



//
// -- Initialize Core 3
//    -----------------
void Core3Main(void)
{
    WriteTPIDR_EL1((addr64_t)&cpu[3]);

    ArmPicPerCoreInit(3);
    TimerInit();
    IpiInit();
    EnableIrq();
    EnableFiq();

    // only online when we can respond to IPI and Panic()s
    cpu[3].online = true;

    Debugger();
}




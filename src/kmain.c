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



    WriteTPIDR_EL1((addr64_t)&cpu[0]);
    ArmPicGlobalInit();
    ArmPicPerCoreInit(0);
    TimerInit();
    PmmInit();
    IpiInit();

    MmuMapPage(DEBUGGER_MEM_0, PmmAlloc(0).pfn, ((1ul << 54) | (1 << 10) | (0b11 << 8) | (0b000 << 2) | 3));
    MmuMapPage(DEBUGGER_MEM_1, PmmAlloc(0).pfn, ((1ul << 54) | (1 << 10) | (0b11 << 8) | (0b000 << 2) | 3));
    MmuMapPage(DEBUGGER_MEM_2, PmmAlloc(0).pfn, ((1ul << 54) | (1 << 10) | (0b11 << 8) | (0b000 << 2) | 3));
    MmuMapPage(DEBUGGER_MEM_3, PmmAlloc(0).pfn, ((1ul << 54) | (1 << 10) | (0b11 << 8) | (0b000 << 2) | 3));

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

    // -- complete the late initialization
    MmuBootCleanup();

    while (true) {
//        DSB_ISHST();
//        TLBI_ALLE1();
//        DSB_ISH();
//        ISB();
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

    // -- disable TTBR0
    uint64_t tcr = ReadTCR_EL1();
    tcr &= ~0xffff;
    tcr |= 0b0011000010100101;
    WriteTCR_EL1(tcr);

    // -- clear the Starting address
    WriteTTBR0_EL1(0);


    // only online when we can respond to IPI and Panic()s
    cpu[1].online = true;

    while (true) {
//        DSB_ISHST();
//        TLBI_ALLE1();
//        DSB_ISH();
//        ISB();
    }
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

    // -- disable TTBR0
    uint64_t tcr = ReadTCR_EL1();
    tcr &= ~0xffff;
    tcr |= 0b0011000010100101;
    WriteTCR_EL1(tcr);

    // -- clear the Starting address
    WriteTTBR0_EL1(0);


    // only online when we can respond to IPI and Panic()s
    cpu[2].online = true;

    while (true) {
//        DSB_ISHST();
//        TLBI_ALLE1();
//        DSB_ISH();
//        ISB();
    }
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

    // -- disable TTBR0
    uint64_t tcr = ReadTCR_EL1();
    tcr &= ~0xffff;
    tcr |= 0b0011000010100101;
    WriteTCR_EL1(tcr);

    // -- clear the Starting address
    WriteTTBR0_EL1(0);


    // only online when we can respond to IPI and Panic()s
    cpu[3].online = true;

    Debugger();
    while (true) {
//        DSB_ISHST();
//        TLBI_ALLE1();
//        DSB_ISH();
//        ISB();
    }
}




//===================================================================================================================
//
//  kmain.c -- This file contains the main kernel entry point
//
//        Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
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
// -- This is the mapped location to tell the other cores to start
//    ------------------------------------------------------------
volatile addr64_t *startLoc = (volatile addr64_t *)0xffffff80000001d8;



//
// -- some forward declarations
//    -------------------------
extern void Core1(void);
extern void Core2(void);
extern void Core3(void);
extern void Init(void);
extern void PrintA(void);
extern void PrintB(void);
extern void PrintC(void);
extern void PrintD(void);
extern void PrintE(void);
extern void PrintF(void);
extern void PrintG(void);
extern void PrintH(void);
extern void PrintI(void);
extern void PrintJ(void);
extern void PrintK(void);
extern void PrintL(void);
extern void PrintM(void);
extern void PrintN(void);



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

    MmuMapPage((addr64_t)IPI_MEM_TO_0, PmmAlloc(ORD_4K).frameBlock, ((1ul << 54) | (1 << 10) | (0b11 << 8) | (0b000 << 2) | 3));
    MmuMapPage((addr64_t)IPI_MEM_TO_1, PmmAlloc(ORD_4K).frameBlock, ((1ul << 54) | (1 << 10) | (0b11 << 8) | (0b000 << 2) | 3));
    MmuMapPage((addr64_t)IPI_MEM_TO_2, PmmAlloc(ORD_4K).frameBlock, ((1ul << 54) | (1 << 10) | (0b11 << 8) | (0b000 << 2) | 3));
    MmuMapPage((addr64_t)IPI_MEM_TO_3, PmmAlloc(ORD_4K).frameBlock, ((1ul << 54) | (1 << 10) | (0b11 << 8) | (0b000 << 2) | 3));

	// -- initialize UART for Raspi3
    uart0Driver.Init(&uart0Driver, NULL);

    kprintf(CLEAR_SCREEN CURSOR_UP("6") ATTR_BOLD ATTR_REVERSE ATTR_ITALICS ATTR_FG_RED
                "Welcome to Century-OS!\n" ATTR_NORMAL);

    cpu[0].online = true;

    //---------------------------------------------------------------------------------------------------------------
    // Complete the 1-time initialization for the system.
    //---------------------------------------------------------------------------------------------------------------


    extern bool debug;
    debug = true;

    PerCoreInit(0);
    ArmPicGlobalInit();
    ArmPicPerCoreInit(0);
    PmmInit();
    HeapInit();
    ProcessInit();
    TimerInit();
    IpiInit();


    kprintf("Setting up logs\n");
    //-----------------------------------------------------------------------------------------------
    //  These allocations can only be done after PMM Init, because we need properly aligned 2M blocks
    //-----------------------------------------------------------------------------------------------
    MmuMapPageBlock2M(LOG_CORE_0, PmmAlloc(ORD_2M).frameBlock, ((1ul << 54) | (1 << 10) | (0b11 << 8) | (0b011 << 2) | 3));
    MmuMapPageBlock2M(LOG_CORE_1, PmmAlloc(ORD_2M).frameBlock, ((1ul << 54) | (1 << 10) | (0b11 << 8) | (0b011 << 2) | 3));
    MmuMapPageBlock2M(LOG_CORE_2, PmmAlloc(ORD_2M).frameBlock, ((1ul << 54) | (1 << 10) | (0b11 << 8) | (0b011 << 2) | 3));
    MmuMapPageBlock2M(LOG_CORE_3, PmmAlloc(ORD_2M).frameBlock, ((1ul << 54) | (1 << 10) | (0b11 << 8) | (0b011 << 2) | 3));

    kprintf("Logging the startup\n");

    logprintf(GetCpuCore(), "core %d started; daif = 0x%x\n", GetCpuCore(), ReadDaif());


    //---------------------------------------------------------------------------------------------------------------
    // Start all the other cores
    //---------------------------------------------------------------------------------------------------------------
    kprintf("Starting Core 1\n");
    startLoc[1] = (addr64_t)Core1;
    SEV();

    while (!cpu[1].online) { MemoryVisibilityBarrier(); }


    startLoc[2] = (addr64_t)Core2;
    SEV();

    while (!cpu[2].online) { MemoryVisibilityBarrier(); }

    startLoc[3] = (addr64_t)Core3;
    SEV();

    while (!cpu[3].online) { MemoryVisibilityBarrier(); }

    // -- complete the late initialization
    MmuBootCleanup();
    logprintf(GetCpuCore(), "After MmuBootCleanup()\n");


    //
    // -- IPI cannot be enabled until all 4 cores are online
    //    --------------------------------------------------
    kprintf("Enabling OS\n");
    ipiEnabled = true;
    scheduleEnable = true;
    MemoryVisibilityBarrier();          // make sure the write is visible before proceeding
    MmuPrintKernelMapping(LOG_CORE_0);

    ReadyProcess(CreateProcess("Init", Init, PROCESS_TYPE_KERNEL, PROCESS_PTY_OS));

    EnableInterrupts();         // -- delay enabling interrupts as long as possible

    while (true) { WFE(); }
}



//
// -- Initialize Core 1
//    -----------------
void Core1Main(void)
{
    PerCoreInit(1);
    ArmPicPerCoreInit(1);
    TimerInit();
    IpiInit();

    // -- disable TTBR0
    uint64_t tcr = ReadTCR_EL1();
    tcr &= ~0xffff;
    tcr |= 0b0011000010100101;
    WriteTCR_EL1(tcr);

    // -- clear the Starting address
    WriteTTBR0_EL1(0);


    // only online when we can respond to IPI and Panic()s
    cpu[1].online = true;
    EnableInterrupts();         // -- delay enabling interrupts as long as possible

    while (true) { WFE(); }
}



//
// -- Initialize Core 2
//    -----------------
void Core2Main(void)
{
    PerCoreInit(2);
    ArmPicPerCoreInit(2);
    IpiInit();
    TimerInit();

    // -- disable TTBR0
    uint64_t tcr = ReadTCR_EL1();
    tcr &= ~0xffff;
    tcr |= 0b0011000010100101;
    WriteTCR_EL1(tcr);

    // -- clear the Starting address
    WriteTTBR0_EL1(0);


    // only online when we can respond to IPI and Panic()s
    cpu[2].online = true;
    EnableInterrupts();         // -- delay enabling interrupts as long as possible

    while (true) { WFE(); }
}



//
// -- Initialize Core 3
//    -----------------
void Core3Main(void)
{
    PerCoreInit(3);
    ArmPicPerCoreInit(3);
    IpiInit();
    TimerInit();

    // -- disable TTBR0
    uint64_t tcr = ReadTCR_EL1();
    tcr &= ~0xffff;
    tcr |= 0b0011000010100101;
    WriteTCR_EL1(tcr);

    // -- clear the Starting address
    WriteTTBR0_EL1(0);


    // only online when we can respond to IPI and Panic()s
    cpu[3].online = true;
    EnableInterrupts();         // -- delay enabling interrupts as long as possible

    while (true) { WFE(); }
}



//
// -- This process will start all the other processes
//    -----------------------------------------------
void Init(void)
{
    ReadyProcess(CreateProcess("PrintN", PrintN, PROCESS_TYPE_KERNEL, PROCESS_PTY_HIGH));
    ReadyProcess(CreateProcess("PrintM", PrintM, PROCESS_TYPE_KERNEL, PROCESS_PTY_HIGH));
    ReadyProcess(CreateProcess("PrintL", PrintL, PROCESS_TYPE_KERNEL, PROCESS_PTY_HIGH));
    ReadyProcess(CreateProcess("PrintK", PrintK, PROCESS_TYPE_KERNEL, PROCESS_PTY_HIGH));
    ReadyProcess(CreateProcess("PrintJ", PrintJ, PROCESS_TYPE_KERNEL, PROCESS_PTY_HIGH));
    ReadyProcess(CreateProcess("PrintI", PrintI, PROCESS_TYPE_KERNEL, PROCESS_PTY_HIGH));
    ReadyProcess(CreateProcess("PrintH", PrintH, PROCESS_TYPE_KERNEL, PROCESS_PTY_HIGH));
    ReadyProcess(CreateProcess("PrintG", PrintG, PROCESS_TYPE_KERNEL, PROCESS_PTY_HIGH));
    ReadyProcess(CreateProcess("PrintF", PrintF, PROCESS_TYPE_KERNEL, PROCESS_PTY_HIGH));
    ReadyProcess(CreateProcess("PrintE", PrintE, PROCESS_TYPE_KERNEL, PROCESS_PTY_HIGH));
    ReadyProcess(CreateProcess("PrintD", PrintD, PROCESS_TYPE_KERNEL, PROCESS_PTY_HIGH));
    ReadyProcess(CreateProcess("PrintC", PrintC, PROCESS_TYPE_KERNEL, PROCESS_PTY_HIGH));
    ReadyProcess(CreateProcess("PrintB", PrintB, PROCESS_TYPE_KERNEL, PROCESS_PTY_HIGH));
    ReadyProcess(CreateProcess("PrintA", PrintA, PROCESS_TYPE_KERNEL, PROCESS_PTY_HIGH));
    ReadyProcess(CreateProcess("Debugger", Debugger, PROCESS_TYPE_KERNEL, PROCESS_PTY_HIGH));

    DumpProcTable();
    BlockProcess(PROCESS_STATE_HELD);
    SavePanicEl1("Init() passed the BLOCK procedure");

    while (true) {}
}



void PrintA(void) {
    while (true) {
        kprintf("A");
        BlockProcess(PROCESS_STATE_HELD);
        SavePanicEl1("PrintA() passed the BLOCK procedure");
        DelayMs(100);
    }
}


void PrintB(void) {
    while (true) {
        kprintf("B");
        SaveYieldEl1();
        DelayMs(100);
    }
}


void PrintC(void) {
    while (true) {
        kprintf("C");
        DelayMs(100);
    }
}



void PrintD(void) {
    while (true) {
        kprintf("D");
        DelayMs(100);
    }
}



void PrintE(void) {
    while (true) {
        kprintf("E");
        DelayMs(100);
    }
}



void PrintF(void) {
    while (true) {
        kprintf("F");
        DelayMs(100);
    }
}



void PrintG(void) {
    while (true) {
        kprintf("G");
        DelayMs(100);
    }
}



void PrintH(void) {
    while (true) {
        kprintf("H");
        DelayMs(100);
    }
}




void PrintI(void) {
    while (true) {
        kprintf("I");
        DelayMs(100);
    }
}



void PrintJ(void) {
    while (true) {
        kprintf("J");
        DelayMs(100);
    }
}



void PrintK(void) {
    while (true) {
        kprintf("K");
        DelayMs(100);
    }
}



void PrintL(void) {
    while (true) {
        kprintf("L");
        DelayMs(100);
    }
}



void PrintM(void) {
    while (true) {
        kprintf("M");
        DelayMs(100);
    }
}



void PrintN(void) {
    static int count = 0;
    while (true) {
        ReadDaif();
        logprintf(GetCpuCore(), "PrintN(%d) Increment - DAIF: %p\n", count, ReadDaif());
        logprintf(GetCpuCore(), "PrintN(%d) After log - DAIF: %p\n", count, ReadDaif());
        if (++ count > 50) SavePanicEl1("That's enough");

        logprintf(GetCpuCore(), "PrintN(%d) Print - DAIF: %p\n", count, ReadDaif());
        kprintf("N");
        logprintf(GetCpuCore(), "PrintN(%d) Delay - DAIF: %p\n", count, ReadDaif());
        DelayMs(100);
        logprintf(GetCpuCore(), "PrintN(%d) Loop - DAIF: %p\n", count, ReadDaif());
    }
}




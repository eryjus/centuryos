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

    MmuMapPage((addr64_t)IPI_MEM_TO_0, PmmAlloc(ORD_4K).pfn, ((1ul << 54) | (1 << 10) | (0b11 << 8) | (0b000 << 2) | 3));
    MmuMapPage((addr64_t)IPI_MEM_TO_1, PmmAlloc(ORD_4K).pfn, ((1ul << 54) | (1 << 10) | (0b11 << 8) | (0b000 << 2) | 3));
    MmuMapPage((addr64_t)IPI_MEM_TO_2, PmmAlloc(ORD_4K).pfn, ((1ul << 54) | (1 << 10) | (0b11 << 8) | (0b000 << 2) | 3));
    MmuMapPage((addr64_t)IPI_MEM_TO_3, PmmAlloc(ORD_4K).pfn, ((1ul << 54) | (1 << 10) | (0b11 << 8) | (0b000 << 2) | 3));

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

    // -- allocate stacks for this core
    cpu[0].irqStack = AllocateKernelStack();
    cpu[0].fiqStack = AllocateKernelStack();
    WriteTPIDR_EL1((addr64_t)(&cpu[0]));

    ArmPicGlobalInit();
    ArmPicPerCoreInit(0);
    PmmInit();
    HeapInit();
    ProcessInit();
    TimerInit();
    IpiInit();
    EnableInterrupts();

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


    //
    // -- IPI cannot be enabled until all 4 cores are online
    //    --------------------------------------------------
    ipiEnabled = true;
    scheduleEnable = true;
    MemoryBarrier();
    ReadyProcess(CreateProcess("Init", Init, PROCESS_TYPE_KERNEL, PROCESS_PTY_OS));

    while (true) {}
}



//
// -- Initialize Core 1
//    -----------------
void Core1Main(void)
{
    // -- allocate stacks for this core
    cpu[1].irqStack = AllocateKernelStack();
    cpu[1].fiqStack = AllocateKernelStack();
    WriteTPIDR_EL1((addr64_t)(&cpu[1]));

    ArmPicPerCoreInit(1);
    TimerInit();
    IpiInit();
    EnableInterrupts();

    // -- disable TTBR0
    uint64_t tcr = ReadTCR_EL1();
    tcr &= ~0xffff;
    tcr |= 0b0011000010100101;
    WriteTCR_EL1(tcr);

    // -- clear the Starting address
    WriteTTBR0_EL1(0);


    // only online when we can respond to IPI and Panic()s
    cpu[1].online = true;
    while (true) {}
}



//
// -- Initialize Core 2
//    -----------------
void Core2Main(void)
{
    // -- allocate stacks for this core
    cpu[2].irqStack = AllocateKernelStack();
    cpu[2].fiqStack = AllocateKernelStack();
    WriteTPIDR_EL1((addr64_t)(&cpu[2]));

    ArmPicPerCoreInit(2);
    IpiInit();
    TimerInit();
    EnableInterrupts();

    // -- disable TTBR0
    uint64_t tcr = ReadTCR_EL1();
    tcr &= ~0xffff;
    tcr |= 0b0011000010100101;
    WriteTCR_EL1(tcr);

    // -- clear the Starting address
    WriteTTBR0_EL1(0);


    // only online when we can respond to IPI and Panic()s
    cpu[2].online = true;
    while (true) {}
}



//
// -- Initialize Core 3
//    -----------------
void Core3Main(void)
{
    // -- allocate stacks for this core
    cpu[3].irqStack = AllocateKernelStack();
    cpu[3].fiqStack = AllocateKernelStack();
    WriteTPIDR_EL1((addr64_t)(&cpu[3]));

    ArmPicPerCoreInit(3);
    IpiInit();
    TimerInit();
    EnableInterrupts();

    // -- disable TTBR0
    uint64_t tcr = ReadTCR_EL1();
    tcr &= ~0xffff;
    tcr |= 0b0011000010100101;
    WriteTCR_EL1(tcr);

    // -- clear the Starting address
    WriteTTBR0_EL1(0);


    // only online when we can respond to IPI and Panic()s
    cpu[3].online = true;

    while (true) {}
}



//
// -- This process will start all the other processes
//    -----------------------------------------------
void Init(void)
{
    ReadyProcess(CreateProcess("Debugger", Debugger, PROCESS_TYPE_KERNEL, PROCESS_PTY_OS));
    ReadyProcess(CreateProcess("PrintA", PrintA, PROCESS_TYPE_KERNEL, PROCESS_PTY_HIGH));
    ReadyProcess(CreateProcess("PrintB", PrintB, PROCESS_TYPE_KERNEL, PROCESS_PTY_HIGH));
    ReadyProcess(CreateProcess("PrintC", PrintC, PROCESS_TYPE_KERNEL, PROCESS_PTY_HIGH));
    ReadyProcess(CreateProcess("PrintD", PrintD, PROCESS_TYPE_KERNEL, PROCESS_PTY_HIGH));
    ReadyProcess(CreateProcess("PrintE", PrintE, PROCESS_TYPE_KERNEL, PROCESS_PTY_HIGH));
    ReadyProcess(CreateProcess("PrintF", PrintF, PROCESS_TYPE_KERNEL, PROCESS_PTY_MED));
    ReadyProcess(CreateProcess("PrintG", PrintG, PROCESS_TYPE_KERNEL, PROCESS_PTY_MED));
    ReadyProcess(CreateProcess("PrintH", PrintH, PROCESS_TYPE_KERNEL, PROCESS_PTY_MED));
    ReadyProcess(CreateProcess("PrintI", PrintI, PROCESS_TYPE_KERNEL, PROCESS_PTY_MED));
    ReadyProcess(CreateProcess("PrintJ", PrintJ, PROCESS_TYPE_KERNEL, PROCESS_PTY_LOW));
    ReadyProcess(CreateProcess("PrintK", PrintK, PROCESS_TYPE_KERNEL, PROCESS_PTY_LOW));
    ReadyProcess(CreateProcess("PrintL", PrintL, PROCESS_TYPE_KERNEL, PROCESS_PTY_LOW));
    ReadyProcess(CreateProcess("PrintM", PrintM, PROCESS_TYPE_KERNEL, PROCESS_PTY_LOW));
    ReadyProcess(CreateProcess("PrintN", PrintN, PROCESS_TYPE_KERNEL, PROCESS_PTY_LOW));

    DelayMs(10);

    DumpProcTable();

    BlockProcess(PROCESS_STATE_HELD);

    while (true) {}
}



void PrintA(void) {
    while (true) {
        kprintf("A");
        BlockProcess(PROCESS_STATE_HELD);
        DelayMs(100);
    }
}


void PrintB(void) {
    while (true) {
        kprintf("B");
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
    while (true) {
        kprintf("N");
        DelayMs(100);
    }
}




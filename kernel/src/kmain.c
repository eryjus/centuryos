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
extern void Init(void) __attribute__((weak));



//
// -- This is the main kernel entry point
//    -----------------------------------
void kMain(uint64_t /* dtb_ptr32 */, uint64_t /* x1 */, uint64_t /* x2 */, uint64_t /* x3 */)
{
    MmuMapPageBlock2M(0xffffffe000000000, 0x3f000000, PTE_KERNEL_DEVICE_2M);
    MmuMapPageBlock2M(0xffffffe000200000, 0x3f200000, PTE_KERNEL_DEVICE_2M);
    MmuMapPageBlock2M(0xffffffe000400000, 0x3f400000, PTE_KERNEL_DEVICE_2M);
    MmuMapPageBlock2M(0xffffffe000600000, 0x3f600000, PTE_KERNEL_DEVICE_2M);
    MmuMapPageBlock2M(0xffffffe000800000, 0x3f800000, PTE_KERNEL_DEVICE_2M);
    MmuMapPageBlock2M(0xffffffe000a00000, 0x3fa00000, PTE_KERNEL_DEVICE_2M);
    MmuMapPageBlock2M(0xffffffe000c00000, 0x3fc00000, PTE_KERNEL_DEVICE_2M);
    MmuMapPageBlock2M(0xffffffe000e00000, 0x3fe00000, PTE_KERNEL_DEVICE_2M);

    MmuMapPage((addr64_t)IPI_MEM_TO_0, PmmAlloc(ORD_4K).physAddr, PTE_KERNEL_DATA);
    MmuMapPage((addr64_t)IPI_MEM_TO_1, PmmAlloc(ORD_4K).physAddr, PTE_KERNEL_DATA);
    MmuMapPage((addr64_t)IPI_MEM_TO_2, PmmAlloc(ORD_4K).physAddr, PTE_KERNEL_DATA);
    MmuMapPage((addr64_t)IPI_MEM_TO_3, PmmAlloc(ORD_4K).physAddr, PTE_KERNEL_DATA);

	// -- initialize UART for Raspi3
    uart0Driver.Init(&uart0Driver, NULL);

    EarlyPerCoreInit(0);
    kprintf(CLEAR_SCREEN CURSOR_UP("6") ATTR_BOLD ATTR_REVERSE ATTR_ITALICS ATTR_FG_RED
                "Welcome to Century-OS!\n" ATTR_NORMAL);


    // code 0 does not call LatePerCoreInit()
    cpu[0].online = true;

    panicStack = AllocateKernelStack();


    //---------------------------------------------------------------------------------------------------------------
    // Complete the 1-time initialization for the system.
    //---------------------------------------------------------------------------------------------------------------


    ArmPicGlobalInit();
    ArmPicPerCoreInit(0);
    PmmInit();
    HeapInit();
    ProcessInit();
    TimerInit();
    IpiInit();


    //-----------------------------------------------------------------------------------------------
    //  These allocations can only be done after PMM Init, because we need properly aligned 2M blocks
    //-----------------------------------------------------------------------------------------------
    MmuMapPageBlock2M(LOG_CORE_0, PmmAlloc(ORD_2M).physAddr, PTE_KERNEL_DATA_2M);
    MmuMapPageBlock2M(LOG_CORE_1, PmmAlloc(ORD_2M).physAddr, PTE_KERNEL_DATA_2M);
    MmuMapPageBlock2M(LOG_CORE_2, PmmAlloc(ORD_2M).physAddr, PTE_KERNEL_DATA_2M);
    MmuMapPageBlock2M(LOG_CORE_3, PmmAlloc(ORD_2M).physAddr, PTE_KERNEL_DATA_2M);



    //---------------------------------------------------------------------------------------------------------------
    // Start all the other cores
    //---------------------------------------------------------------------------------------------------------------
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


    //
    // -- IPI cannot be enabled until all 4 cores are online
    //    --------------------------------------------------
    kprintf("Enabling OS@\n");
    ipiEnabled = true;
    scheduleEnable = true;
    MemoryVisibilityBarrier();          // make sure the write is visible before proceeding

    ReadyProcess(CreateProcess("Init", Init, PROCESS_TYPE_KERNEL, PROCESS_PTY_OS, 0));
    LatePerCoreInit(0);                 // -- delay enabling interrupts as long as possible

    //  At this point, this becomes the idle process for CPU 0
    while (true) { WFE(); }
}



//
// -- Initialize Core 1
//    -----------------
void Core1Main(void)
{
    EarlyPerCoreInit(1);
    ArmPicPerCoreInit(1);
    TimerInit();
    IpiInit();
    LatePerCoreInit(1);

    while (true) { WFE(); }
}



//
// -- Initialize Core 2
//    -----------------
void Core2Main(void)
{
    EarlyPerCoreInit(2);
    ArmPicPerCoreInit(2);
    IpiInit();
    TimerInit();
    LatePerCoreInit(2);

    while (true) { WFE(); }
}



//
// -- Initialize Core 3
//    -----------------
void Core3Main(void)
{
    EarlyPerCoreInit(3);
    ArmPicPerCoreInit(3);
    IpiInit();
    TimerInit();
    LatePerCoreInit(3);

    while (true) { WFE(); }
}




//===================================================================================================================
//
//! @file       init.c      This file contains the initialization function and its dependencies
//!
//! @copyright              Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//!
//! @details        This initialization function will be used to start the kernel.  It can also be overridden
//!                 to insert a dedicated test case.
//!
//!  |    Date     | Tracker | Version | Pgmr | Description                                                     |
//!  | ----------- | ------- | ------- | ---- | --------------------------------------------------------------- |
//!  | 2025-Jul-04 |  #586   |  0.0.0  | ADCL | Initial version                                                 |
//!  | 2025-Jul-04 |  #587   |  0.0.0  | ADCL | Add in uart0 header information                                 |
//!  | 2025-Jul-04 |  #584   |  0.0.0  | ADCL | Rename and clean up                                             |
//!  | 2025-Jul-04 |  #594   |  0.0.0  | ADCL | Make use of the new kprintf() function                          |
//
//===================================================================================================================


#include "kernel.h"
#include "stdlib.h"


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
extern void TestProcessTable(void);
extern void UserProcess(void);
extern void TestMemory(void);



//
// -- This process will start all the other processes
//    -----------------------------------------------
void Init(void)
{
//    ReadyProcess(CreateProcess("PrintN", PrintN, PROCESS_TYPE_KERNEL, PROCESS_PTY_HIGH, 0));
//    ReadyProcess(CreateProcess("PrintM", PrintM, PROCESS_TYPE_KERNEL, PROCESS_PTY_HIGH, 0));
//    ReadyProcess(CreateProcess("PrintL", PrintL, PROCESS_TYPE_KERNEL, PROCESS_PTY_HIGH, 0));
//    ReadyProcess(CreateProcess("PrintK", PrintK, PROCESS_TYPE_KERNEL, PROCESS_PTY_HIGH, 0));
//    ReadyProcess(CreateProcess("PrintJ", PrintJ, PROCESS_TYPE_KERNEL, PROCESS_PTY_HIGH, 0));
//    ReadyProcess(CreateProcess("PrintI", PrintI, PROCESS_TYPE_KERNEL, PROCESS_PTY_HIGH, 0));
//    ReadyProcess(CreateProcess("PrintH", PrintH, PROCESS_TYPE_KERNEL, PROCESS_PTY_HIGH, 0));
//    ReadyProcess(CreateProcess("PrintG", PrintG, PROCESS_TYPE_KERNEL, PROCESS_PTY_HIGH, 0));
//    ReadyProcess(CreateProcess("PrintF", PrintF, PROCESS_TYPE_KERNEL, PROCESS_PTY_HIGH, 0));
//    ReadyProcess(CreateProcess("PrintE", PrintE, PROCESS_TYPE_KERNEL, PROCESS_PTY_HIGH, 0));
//    ReadyProcess(CreateProcess("PrintD", PrintD, PROCESS_TYPE_KERNEL, PROCESS_PTY_HIGH, 0));
//    ReadyProcess(CreateProcess("PrintC", PrintC, PROCESS_TYPE_KERNEL, PROCESS_PTY_HIGH, 0));
//    ReadyProcess(CreateProcess("PrintB", PrintB, PROCESS_TYPE_KERNEL, PROCESS_PTY_HIGH, 0));
//    ReadyProcess(CreateProcess("PrintA", PrintA, PROCESS_TYPE_KERNEL, PROCESS_PTY_HIGH, 0));
    ReadyProcess(CreateProcess("Debugger", Debugger, PROCESS_TYPE_KERNEL, PROCESS_PTY_OS, 0));
//    ReadyProcess(CreateProcess("TestMemory", TestMemory, PROCESS_TYPE_KERNEL, PROCESS_PTY_OS, 0));
//    ReadyProcess(CreateProcess("DumpProcTable", TestProcessTable, PROCESS_TYPE_KERNEL, PROCESS_PTY_HIGH, 0));
//    ReadyProcess(CreateProcess("Reaper", ProcessReaper, PROCESS_TYPE_KERNEL, PROCESS_PTY_HIGH, 0));

    // Be rude and get the UART lock before we end

//    SpinlockLock(spinlockUart0);
    EndProcess(EXIT_SUCCESS);
    while (true) {}
}



void TestMemory(void)
{
    PmmPrintStat();

    for (int i = 0; i < 100; i ++) {
        ReadyProcess(CreateProcess("PrintN", PrintN, PROCESS_TYPE_KERNEL, PROCESS_PTY_HIGH, 0));
    }

    DelayMs(100000);
    PmmPrintStat();
    EndProcess(EXIT_SUCCESS);
}



void TestProcessTable(void) {
    DumpProcTable();
    while (true) {
        DelayMs (1000 * 3);
        DumpProcTable();
    }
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
    DelayMs(250);
    ProcessKillPid(11);

    while (true) {
        ProcessGetPcb(1);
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
        EndProcess(EXIT_SUCCESS);
    }
}




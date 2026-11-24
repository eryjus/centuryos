//===================================================================================================================
//
//! @file       tst00001.c  This file is the basic task change test
//!
//! @copyright              Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//!
//! @details                This test is intended to exercise the scheduler.  It launches 14 processes from A-N
//!                         and allows them to output a character representing their process, from A to N.
//!                         Between each process outputting each character, a 100ms delay is issued (DLYW)
//!                         which will keep from filling disk space with a runaway process.
//!
//!  |    Date     | Tracker | Version | Pgmr | Description                                                     |
//!  | ----------- | ------- | ------- | ---- | --------------------------------------------------------------- |
//!  | 2026-Oct-25 |  #807   |  0.0.0  | ADCL | Initial version                                                 |
//
//===================================================================================================================



#include "kernel.h"
#include "stdlib.h"


void PrintA(void) {
    while (true) {
        kprintf("A");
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



//
// -- This process will start all the other processes
//    -----------------------------------------------
void Init(void)
{
    ReadyProcess(CreateProcess("PrintA", PrintA, PROCESS_TYPE_KERNEL, PROCESS_PTY_MED, 0));
    ReadyProcess(CreateProcess("PrintB", PrintB, PROCESS_TYPE_KERNEL, PROCESS_PTY_MED, 0));
    ReadyProcess(CreateProcess("PrintC", PrintC, PROCESS_TYPE_KERNEL, PROCESS_PTY_MED, 0));
    ReadyProcess(CreateProcess("PrintD", PrintD, PROCESS_TYPE_KERNEL, PROCESS_PTY_MED, 0));
    ReadyProcess(CreateProcess("PrintE", PrintE, PROCESS_TYPE_KERNEL, PROCESS_PTY_MED, 0));
    ReadyProcess(CreateProcess("PrintF", PrintF, PROCESS_TYPE_KERNEL, PROCESS_PTY_MED, 0));
    ReadyProcess(CreateProcess("PrintG", PrintG, PROCESS_TYPE_KERNEL, PROCESS_PTY_MED, 0));
    ReadyProcess(CreateProcess("PrintH", PrintH, PROCESS_TYPE_KERNEL, PROCESS_PTY_MED, 0));
    ReadyProcess(CreateProcess("PrintI", PrintI, PROCESS_TYPE_KERNEL, PROCESS_PTY_MED, 0));
    ReadyProcess(CreateProcess("PrintJ", PrintJ, PROCESS_TYPE_KERNEL, PROCESS_PTY_MED, 0));
    ReadyProcess(CreateProcess("PrintK", PrintK, PROCESS_TYPE_KERNEL, PROCESS_PTY_MED, 0));
    ReadyProcess(CreateProcess("PrintL", PrintL, PROCESS_TYPE_KERNEL, PROCESS_PTY_MED, 0));
    ReadyProcess(CreateProcess("PrintM", PrintM, PROCESS_TYPE_KERNEL, PROCESS_PTY_MED, 0));
    ReadyProcess(CreateProcess("PrintN", PrintN, PROCESS_TYPE_KERNEL, PROCESS_PTY_MED, 0));

    EndProcess(EXIT_SUCCESS);
    while (true) {}
}



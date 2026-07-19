//===================================================================================================================
//
//  irq-handler.c -- All IRQ not including the FIQ comes into this entry point
//
//        Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2025-Aug-07   (R10)    0.0.0   ADCL  Initial version
//
//===================================================================================================================


#include "kernel.h"




//
// -- This function will determine which IRQ has happened and dispatch to its handler
//    -------------------------------------------------------------------------------
void IrqHandler(void)
{
    int core = GetCpuCore();

    uint32_t source = MmioRead32(ARM_CORE_IRQ_SOURCE(core));

    // handle a timer tick (broader than it needs to be)
    if (source & (0xf)) {
        cpu[core].timerTicks ++;
        cpu[core].irqDepth ++;
        cpu[core].curThread->runTime ++;
        cpu[core].curThread->timeSlice --;

        if (unlikely(cpu[core].curThread->timeSlice <= 0)) {
//            ReadyProcess(cpu[core].curThread);
            cpu[core].needResched = true;
        }

        WriteCntpTval_EL0(1000000);
        WriteCntpCtl_EL0(1);
    }

    if (source & (1 << 4)) {
        IpiHandle(core, 0);
    }

    if (source & (1 << 5)) {
        IpiHandle(core, 1);
    }

    if (source & (1 << 6)) {
        IpiHandle(core, 2);
    }

    if (source & (1 << 7)) {
        IpiHandle(core, 3);
    }

    cpu[core].irqDepth --;
}



//
// -- This function will handle a Fast Interrupt Request (FIQ), which will come only from Panic()
//    -------------------------------------------------------------------------------------------
void FiqHandler(void)
{
    IpiAck(GetCpuCore());
    Halt();
}

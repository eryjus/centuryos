//===================================================================================================================
//
//! @file   irq-handler.c   All IRQ including the FIQ come into these entry points
//!
//! @copyright          Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//!
//! |    Date     | Tracker | Version | Pgmr | Description                                                      |
//! | ----------- | ------- | ------- | ---- | ---------------------------------------------------------------- |
//! | 2025-Aug-07 |  (R10)  |  0.0.0  | ADCL | Initial version                                                  |
//
//===================================================================================================================


#include "kernel.h"



//------------------------------------------------------------------------------------------------------
//! Determine which IRQ has happened and dispatch to its handler
//! This function is the entry point for all IRQ to be handled.  It needs to poll for which IRQ was sent
//! and dispatch the correct handler for each.  Inter-Process Interrupts (IPI) also land here.
//------------------------------------------------------------------------------------------------------
void IrqHandler(void)
{
    extern void UartPutC_NoLock(unsigned char);

    int core = GetCpuCore();

    uint32_t source = MmioRead32(ARM_CORE_IRQ_SOURCE(core));
    cpu[core].irqDepth ++;


    // handle a timer tick (broader than it needs to be)
    if ((source & 0xf) && cpu[core].curThread) {
        if (cpu[core].curThread) {
            if (!cpu[core].idle && !cpu[core].noResched) {
                cpu[core].timerTicks ++;
                cpu[core].curThread->runTime ++;
                cpu[core].curThread->timeSlice --;

                if (unlikely(cpu[core].curThread->timeSlice <= 0)) {
                    cpu[core].needResched = true;
                }
            }
        }

        WriteCntpTval_EL0(1000000);
        WriteCntpCtl_EL0(1);
        ISB();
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



//----------------------------------------------------------------------------------------
//! Handle a Fast Interrupt Request (FIQ), which will come only from @ref Panic
//! Only @ref Panic will issue a Fast Interrupt Request(FIQ).  It is used to halt the core
//! so it does not execute any more code.
//----------------------------------------------------------------------------------------
void FiqHandler(void)
{
    IpiAck(GetCpuCore());
    Halt();
}



//----------------------------------------------------------------------------------
//! Handle an `svc` call
//! All service calls from EL0 will be routed to this function.  It will dispatch to
//! the proper handler for each service call.
//----------------------------------------------------------------------------------
void SvcHandler(void)
{
    unsigned ec = (ReadESR_EL1() >> 26) & 0x3f;
    unsigned service = ReadESR_EL1() & 0xffff;

    if (ec != 0x15) {
        extern void Panic(void) __attribute__((noreturn));
        Panic();
    }

    switch (service) {
    case SVC_EXIT:
        EndProcess(CurrentProcess()->context.x0);
        break;


    case SVC_YIELD:
        SvcYield();
        break;

    case SVC_PANIC:
        cpu[GetCpuCore()].panicMsg = (const char *)(CurrentProcess()->context.x0);
        SvcPanic();
        break;

    default: {
            char msg[128];
            sprintf(msg, "Unknown or Unsupported Service call: 0x%x", service);
            SavePanicEl1(msg);
        }
    }
}




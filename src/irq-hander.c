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
    extern void UartPutC_NoLock(unsigned char);
    logprintf(GetCpuCore(), "IRQ Entry - SPSR: %p\n", cpu[GetCpuCore()].curThread->context.spsr_el1);
    logprintf(GetCpuCore(), "          - DAIF: %p\n", ReadDaif());

    int core = GetCpuCore();

    uint32_t source = MmioRead32(ARM_CORE_IRQ_SOURCE(core));
    logprintf(GetCpuCore(), "IRQ Source: 0x%x\n", source);
//    cpu[core].irqDepth ++;

    // handle a timer tick (broader than it needs to be)
    if ((source & 0xf) && cpu[core].curThread) {
        if (cpu[core].curThread) {
            cpu[core].timerTicks ++;
            cpu[core].curThread->runTime ++;
            cpu[core].curThread->timeSlice --;

            if (unlikely(cpu[core].curThread->timeSlice <= 0)) {
                UartPutC_NoLock(core + '0');
                cpu[core].needResched = true;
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

//    cpu[core].irqDepth --;
    logprintf(GetCpuCore(), "IRQ Exit - SPSR: %p\n", cpu[GetCpuCore()].curThread->context.spsr_el1);
    logprintf(GetCpuCore(), "         - DAIF: %p\n", ReadDaif());
    logprintf(GetCpuCore(), "IRQ Source: 0x%x\n", MmioRead32(ARM_CORE_IRQ_SOURCE(core)));
}



//
// -- This function will handle a Fast Interrupt Request (FIQ), which will come only from Panic()
//    -------------------------------------------------------------------------------------------
void FiqHandler(void)
{
    IpiAck(GetCpuCore());
    Halt();
}



//
// -- Handle an `svc` call or an error
//    --------------------------------
void SvcHandler(void)
{
    extern void UartPutC_NoLock(unsigned char c);

    unsigned service = ReadESR_EL1() & 0xffff;

    UartPutC_NoLock('S');

    switch (service) {
    case SVC_YIELD:
        SvcYield();
        break;

    case SVC_PANIC:
        cpu[GetCpuCore()].panicMsg = (const char *)(CurrentProcess()->context.x0);
        SvcPanic();
        break;

    default: {
            char msg[128];
            sprintf(msg, "Unknown or Unsupported Service call: %x", service);
            SavePanicEl1(msg);
        }
    }
}




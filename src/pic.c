//===================================================================================================================
//
//  pic.c -- This file handles the functions for BCM283x Programmer Interrupt Controller (PIC)
//
//        Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2025-Aug-16    R10     0.0.0   ADCL  Initial version
//
//===================================================================================================================


#include "kernel.h"



//
// -- Flag whether global IPI is enabled (never disabled again)
//    ---------------------------------------------------------
volatile bool ipiEnabled = false;



//
// -- IPI Communication Table
//    -----------------------
IpiComm_t *ipiToCore[4] = {
    IPI_MEM_TO_0,
    IPI_MEM_TO_1,
    IPI_MEM_TO_2,
    IPI_MEM_TO_3,
};



//
// -- Initialize the ARM PIC and disable all IRQs
//    -------------------------------------------
void ArmPicGlobalInit(void)
{
    MmioWrite32(IRQ_FIQ_CONTROL, 0);            // Disable FIQ
    MmioWrite32(ARM_LOCAL_TIMER_CTL_STS, 0);    // disable local timer

    MmioWrite32(IRQ_DISABLE1, 0xffffffff);      // disable all interrupts
    MmioWrite32(IRQ_DISABLE2, 0xffffffff);
    MmioWrite32(IRQ_DISABLE_BASIC, 0xffffffff);

    MmioWrite32(ARM_CORE0_MBOX_RD_CLR(0), 0xffffffff);
    MmioWrite32(ARM_CORE0_MBOX_RD_CLR(1), 0xffffffff);
    MmioWrite32(ARM_CORE0_MBOX_RD_CLR(2), 0xffffffff);
    MmioWrite32(ARM_CORE0_MBOX_RD_CLR(3), 0xffffffff);
    MmioWrite32(ARM_CORE1_MBOX_RD_CLR(0), 0xffffffff);
    MmioWrite32(ARM_CORE1_MBOX_RD_CLR(1), 0xffffffff);
    MmioWrite32(ARM_CORE1_MBOX_RD_CLR(2), 0xffffffff);
    MmioWrite32(ARM_CORE1_MBOX_RD_CLR(3), 0xffffffff);
    MmioWrite32(ARM_CORE2_MBOX_RD_CLR(0), 0xffffffff);
    MmioWrite32(ARM_CORE2_MBOX_RD_CLR(1), 0xffffffff);
    MmioWrite32(ARM_CORE2_MBOX_RD_CLR(2), 0xffffffff);
    MmioWrite32(ARM_CORE2_MBOX_RD_CLR(3), 0xffffffff);
    MmioWrite32(ARM_CORE3_MBOX_RD_CLR(0), 0xffffffff);
    MmioWrite32(ARM_CORE3_MBOX_RD_CLR(1), 0xffffffff);
    MmioWrite32(ARM_CORE3_MBOX_RD_CLR(2), 0xffffffff);
    MmioWrite32(ARM_CORE3_MBOX_RD_CLR(3), 0xffffffff);

    DataSynchronizationBarrier();               // make sure all the writes are visible
}



//
// -- Initialize the per-core ARM PIC values
//    --------------------------------------
void ArmPicPerCoreInit(int core)
{
    uint32_t intCtrl = (0xf & ~(1 << core)) | ((0xf & (1 << core)) << 4);

    MmioWrite32(ARM_CORE_TIMER_INT_CTL(core), 0x00000002);      // Select as IRQ for core
    MmioWrite32(ARM_CORE_MBOX_INT_CTL(core), intCtrl);          // select IRQ handling for IPI
    MmioWrite32(ARM_CORE_IRQ_SOURCE(core), 0x00000002);         // select IRQ Source for the timer
    MmioWrite32(ARM_CORE_FIQ_SOURCE(core), 1 << (core + 4));    // FIQ for self-mailbox goes to FIQ

    DataSynchronizationBarrier();               // make sure all the writes are visible
}



//
// -- Initialize the Timer
//    --------------------
void TimerInit(void)
{
    WriteCntpCtl_EL0(0);
    WriteCntpCval_EL0(-1);
    WriteCntpTval_EL0(INT_DIVISOR);
    WriteCntpCtl_EL0(1);

    if (GetCpuCore() == 0) kprintf("Interrupt clock frequency %ld\n", ReadCntFreq_EL0() / INT_DIVISOR);

    DataSynchronizationBarrier();               // make sure all the writes are visible
}



//
// -- Delay for some milliseconds
//    ---------------------------
void DelayMs(int ms)
{
    uint64_t target = (ms * INT_DIVISOR) + ReadCntpCt_EL0();

    cpu[GetCpuCore()].curThread->waitTimeout = target;

    do {
        DelayProcess(PROCESS_STATE_DELAY);
    } while (ReadCntpCt_EL0() < target);
}



//
// -- Acknowledge an IPI by clearing the mailbox
//    ------------------------------------------
void IpiAck(int sender)
{
    MmioWrite32(ARM_CORE_MBOX_RD_CLR(GetCpuCore(), sender), 0xffffffff);
    DataSynchronizationBarrier();               // make sure all the writes are visible
}



//
// -- Initialize IPI
//    --------------
void IpiInit(void)
{
    IpiAck(GetCpuCore());
}



//
// -- Send an IPI to another core
//    ---------------------------
IpiComm_t *IpiSend(int targetCore, uint32_t msg, uint64_t cmd, uint64_t sub, IpiComm_t *payload)
{
    MemoryVisibilityBarrier();
    if (!ipiEnabled || !cpu[targetCore].online) return (IpiComm_t *)(-1);

    IpiComm_t *tgt = ipiToCore[targetCore];
    tgt->command = cmd;
    tgt->subCmd = sub;
    if (payload) memcpy(tgt->buffer, payload->buffer, sizeof(tgt->buffer));
    MemoryVisibilityBarrier();

    MmioWrite32(ARM_CORE_MBOX_SET(targetCore, GetCpuCore()), msg);
    DataSynchronizationBarrier();               // make sure all the writes are visible

    return tgt;
}



//
// -- Wait for the core to Ack the IPI
//    --------------------------------
int IpiWaitForAck(int targetCore, int timeout)
{
    MemoryVisibilityBarrier();
    if (!ipiEnabled) return -1;

    uint64_t target = (timeout * INT_DIVISOR) + ReadCntpCt_EL0();

    while (ReadCntpCt_EL0() < target) {
        if (MmioRead32(ARM_CORE_MBOX_RD_CLR(targetCore, GetCpuCore())) == 0) {
            return 0;
        }
    }

    return -1;
}



//
// -- Handle IPI for Debugger
//    -----------------------
void DebuggerIpi(void)
{
    IpiComm_t *tgt = ipiToCore[GetCpuCore()];

    switch(tgt->command) {
    case DBG_PING:  return;
    case DBG_CPU_STATE: {
        MemoryVisibilityBarrier();
        memcpy(tgt->buffer, &cpu[GetCpuCore()], sizeof(struct PerCpuData_t));
        return;
    }
    case DBG_REG: {
        CpuReg_t *reg = (CpuReg_t *)tgt->buffer;
        reg->tpidr_el1 = ReadTPIDR_EL1();
        reg->spsr_el1 = ReadSPSR_EL1();
        return;
    }
    default:        break;
    }
}



//
// -- Handler for any IPIs
//    --------------------
void IpiHandle(int core, int sender)
{
    //
    // -- NOTE!!: Be very cautious of the use of anything that requires a lock
    //    I'm particularly speaking of kprintf()
    //    --------------------------------------------------------------------
    cpu[GetCpuCore()].context = CPU_INTERRUPT;

    uint32_t msg = MmioRead32(ARM_CORE_MBOX_RD_CLR(core, sender));

    switch (msg) {
    case IPI_DEBUG:
        DebuggerIpi();
        break;


    case IPI_PAUSE:
        while (MmioRead32(ARM_CORE_MBOX_RD_CLR(core, sender)) != 0) {}

        // -- no need to ack this one
        cpu[GetCpuCore()].context = CPU_NORMAL;
        return;


    case IPI_SHOOTDOWN: {
            addr64_t addr = ipiToCore[GetCpuCore()]->command;

            DSB_ISHST();
            TLBI_VAAE1(addr);
            DSB_ISH();
            ISB();

            break;
        }


    case IPI_SCHEDULE:
        cpu[GetCpuCore()].needResched = true;
        MemoryVisibilityBarrier();
        break;


    default:
        kprintf("%d:IPI! (%x)\n", core, MmioRead32(ARM_CORE_MBOX_RD_CLR(core, sender)));
        break;
    }

    IpiAck(sender);
    cpu[GetCpuCore()].context = CPU_NORMAL;
}



//----------------------------------------------------------------------------
//! Pause the cores from executing code.
//! This will cause the cores to stop executing processes, locking them to the
//! @ref PerCpuData_t::idleThread task or the Debugger.  This will continue
//! until the @ref ResumeCores function is executed.
//----------------------------------------------------------------------------
void BreakCores(void)
{
    int core = GetCpuCore();
    kprintf("Halting the other cores; mine is %d\n", core);

    cpu[core].noResched = true;

    if (core != 0) {
        cpu[0].idle = true;
        IpiSend(0, IPI_SCHEDULE, 0, 0, NULL);
    }

    if (core != 1) {
        cpu[1].idle = true;
        IpiSend(1, IPI_SCHEDULE, 0, 0, NULL);
    }

    if (core != 2) {
        cpu[2].idle = true;
        IpiSend(2, IPI_SCHEDULE, 0, 0, NULL);
    }

    if (core != 3) {
        cpu[3].idle = true;
        IpiSend(3, IPI_SCHEDULE, 0, 0, NULL);
    }


    IpiWaitForAck(0, 100);
    IpiWaitForAck(1, 100);
    IpiWaitForAck(2, 100);
    IpiWaitForAck(3, 100);


    MemoryVisibilityBarrier();
}



//----------------------------------------------------------------------------
//! Resume the cores executing code.
//! This will cause the cores to resume executing processes.
//! @see    BreakCores
//----------------------------------------------------------------------------
void ResumeCores(void)
{
    cpu[0].noResched = cpu[0].idle = false;
    cpu[1].noResched = cpu[1].idle = false;
    cpu[2].noResched = cpu[2].idle = false;
    cpu[3].noResched = cpu[3].idle = false;

    MemoryVisibilityBarrier();
}




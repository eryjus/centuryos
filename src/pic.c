//===================================================================================================================
//
//  pic.c -- This file handles the functions for BCM283x Programmer Interrupt Controller (PIC)
//
//        Copyright (c)  2025      -- Adam Clark; See LICENSE.md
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


    kprintf("PIC initialized\n");
}



//
// -- Initialize the per-core ARM PIC values
//    --------------------------------------
void ArmPicPerCoreInit(int core)
{
    MmioWrite32(ARM_CORE_TIMER_INT_CTL(core), 0x00000002);      // Select as IRQ for core
    MmioWrite32(ARM_CORE_MBOX_INT_CTL(core), 0x0000000f);       // select IRQ handling for IPI
    MmioWrite32(ARM_CORE_IRQ_SOURCE(core), 0x00000002);               // select IRQ Source for the timer

    kprintf("Core %d PIC initialized\n", core);
}



//
// -- Initialize the Timer
//    --------------------
void TimerInit(void)
{
    WriteCntpCtl_EL0(0);
    WriteCntpCval_EL0(-1);
    WriteCntpTval_EL0(1000000);
    WriteCntpCtl_EL0(1);

    kprintf("Timer Initialized\n");
}
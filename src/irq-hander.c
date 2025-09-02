//===================================================================================================================
//
//  irq-handler.c -- All IRQ not including the FIQ comes into this entry point
//
//        Copyright (c)  2025      -- Adam Clark; See LICENSE.md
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
void IrqHandler(const char */*err*/, struct exception_t */*reg*/)
{
    int core = (ReadMPIDR_EL1() & 0x03);
    cpu[core].timerTicks ++;
    cpu[core].irqDepth ++;

    kprintf("%d", core);

    WriteCntpTval_EL0(1000000);
    WriteCntpCtl_EL0(1);

    cpu[core].irqDepth --;
}



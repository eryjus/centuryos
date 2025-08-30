//===================================================================================================================
//
//  pic.h -- This file prototypes the functions for BCM283x Programmer Interrupt Controller (PIC)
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



void ArmPicGlobalInit(void);
void ArmPicPerCoreInit(int core);
void TimerInit(void);

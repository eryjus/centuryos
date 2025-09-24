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
//  2026-Sep-21    637     0.0.0   ADCL  Add IPI support
//
//===================================================================================================================



typedef enum {
    IPI_PING = 1,
    IPI_PAUSE = 2,
} IpiMessage_t;



//
// -- Initialize the ARM PIC
//    ----------------------
void ArmPicGlobalInit(void);
void ArmPicPerCoreInit(int core);


//
// -- Initialize the Timer to get per-core interrupts
//    -----------------------------------------------
void TimerInit(void);


//
// -- Handle Inter-Processor Interrupts (IPI)
//    ---------------------------------------
void IpiInit(void);
int IpiSend(int targetCore, uint32_t cmd, void *payload, size_t size);
void IpiHandle(int core, int sender);
void IpiAck(int senderCore);
void IpiWaitForAck(int targetCode);


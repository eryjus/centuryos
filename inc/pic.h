//===================================================================================================================
//
//  pic.h -- This file prototypes the functions for BCM283x Programmer Interrupt Controller (PIC)
//
//        Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2025-Aug-16    R10     0.0.0   ADCL  Initial version
//  2026-Sep-21    637     0.0.0   ADCL  Add IPI support
//
//===================================================================================================================



//
// -- These will be the message types that can be sent from other kernels
//    -------------------------------------------------------------------
typedef enum {
    IPI_DEBUG = 1,
    IPI_PAUSE = 2,
    IPI_SHOOTDOWN = 3,
    IPI_SCHEDULE = 4,
} IpiSignal_t;



//
// -- This structure (4096 bytes) will be used for basic IPI communication
//    --------------------------------------------------------------------
typedef struct {
    uint64_t command;
    uint64_t subCmd;

    union {
        struct {    // -- used to align the structure
            uint8_t buffer[4096 - 2 * sizeof(uint64_t)];
        };
        struct {    // -- Used for Debug data exchange

        };
        struct {    // -- used for Pause data exchange

        };
        struct {    // -- used for TLB Shootdown data exchange

        };
    };
} IpiComm_t;




//
//-- These memory locations are for extra IPI communication data
//   -----------------------------------------------------------
#define IPI_MEM_TO_0        (IpiComm_t *)0xffffffff00800000
#define IPI_MEM_TO_1        (IpiComm_t *)0xffffffff00802000
#define IPI_MEM_TO_2        (IpiComm_t *)0xffffffff00804000
#define IPI_MEM_TO_3        (IpiComm_t *)0xffffffff00806000
extern IpiComm_t *ipiToCore[4];



//
// -- For IPI enabled for all cores -- enabled when startup is complete and then never disabled
//    -----------------------------------------------------------------------------------------
extern volatile bool ipiEnabled;



//
// -- Initialize the ARM PIC
//    ----------------------
void ArmPicGlobalInit(void);
void ArmPicPerCoreInit(int core);



//
// -- Initialize the Timer to get per-core interrupts
//    -----------------------------------------------
void TimerInit(void);
void DelayMs(int ms);



//
// -- Handle Inter-Processor Interrupts (IPI)
//    ---------------------------------------
void IpiInit(void);
IpiComm_t *IpiSend(int targetCore, uint32_t msg, uint64_t cmd, uint64_t sub, IpiComm_t *payload);
void IpiHandle(int core, int sender);
void IpiAck(int senderCore);
int IpiWaitForAck(int targetCore, int timeout);



//
// -- handle FIQ/IRQs
//    ---------------
void IrqHandler(void);
void FiqHandler(void);
void SvcHandler(void);


//
// -- specific handlers for different service requests
//    ------------------------------------------------
void SvcYield(void);
void SvcPanic(void);



//
// -- For synchronization across cores
//    --------------------------------
void BreakCores(void);
void ResumeCores(void);



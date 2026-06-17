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



//
// -- Exception structure for the handlers
//    ------------------------------------
typedef struct Exception_t {
    uint64_t x29;
    uint64_t x30;
    uint64_t x27;
    uint64_t x28;
    uint64_t x25;
    uint64_t x26;
    uint64_t x23;
    uint64_t x24;
    uint64_t x21;
    uint64_t x22;
    uint64_t x19;
    uint64_t x20;
    uint64_t x17;
    uint64_t x18;
    uint64_t x15;
    uint64_t x16;
    uint64_t x13;
    uint64_t x14;
    uint64_t x11;
    uint64_t x12;
    uint64_t x9;
    uint64_t x10;
    uint64_t x7;
    uint64_t x8;
    uint64_t x5;
    uint64_t x6;
    uint64_t x3;
    uint64_t x4;
    uint64_t x2;
    uint64_t xzr;
    uint64_t x0;
    uint64_t x1;
} Exception_t;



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
extern bool ipiEnabled;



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
void IrqHandler(const char *err, Exception_t *reg);
void FiqHandler(const char *err, Exception_t *reg);



//
// -- panic the kernel and halt all processing
//    ----------------------------------------
void Panic(const char *err, Exception_t *reg) __attribute__((noreturn));



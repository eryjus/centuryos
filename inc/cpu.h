//===================================================================================================================
//
//! @file       cpu.h       This file prototypes the functions for CPU cores
//!
//! @copyright          Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//!
//! |    Date     | Tracker | Version | Pgmr | Description                                                      |
//! | ----------- | ------- | ------- | ---- | ---------------------------------------------------------------- |
//! | 2025-Aug-30 |   R10   |  0.0.0  | ADCL | Initial version                                                  |
//
//===================================================================================================================



//--------------------------
//  Some forward definitions
//--------------------------
struct ProcessControlBlock_t;
struct ListHead_t;
struct CpuContext_t;
struct IrqStats_t;



//----------------------------------------------------------------
//! The context of the CPU (from an OS perspective).
//! This is informaional only at this point.  It controls nothing.
//----------------------------------------------------------------
typedef enum {
    CPU_NORMAL = 0,         //!< The normal running context
    CPU_INTERRUPT = 1,      //!< The CPU is in an interrupt
} CPU_CONTEXT;



//------------------------------------------------------------------------------------------
//! Per-CPU data structure, aligned to cache line size (64 bytes for Cortex-A53).
//! This structure is the abstraction of the CPU to the operating system.  It also contains
//! several key flags which are used for debugging and controlling the CPU.
//! @note  This structure is mostly unprotected.  Areas which are protected are only updated
//         in the interrupt context.
//------------------------------------------------------------------------------------------
typedef struct PerCpuData_t {
    // -- Basic functions which handle fundamental execution of programs
    uint32_t coreId;                                //!< Core ID from MPIDR_EL1
    volatile bool online;                           //!< Is this core initialized and active?
    struct ProcessControlBlock_t *curThread;        //!< Currently executing thread
    struct ProcessControlBlock_t *idleThread;       //!< Idle thread for this core
    void *irqStack;                                 //!< Base of per-core interrupt stack
    void *fiqStack;                                 //!< Base of per-core fast interrupt stack
    void *svcStack;                                 //!< Base of per-core supervisor stack

    // -- Interrupt, Scheduler, and Timer State
    int32_t preemptCount;                           //!< Preemption disable counter
    bool needResched;                               //!< Flag to trigger scheduler
    bool idle;                                      //!< Pause this core (force the idle task to run)
    bool noResched;                                 //!< Prevent this core from rescheduling
    int32_t irqDepth;                               //!< Interrupt nesting depth
    struct ProcessControlBlock_t *tempQ[MAX_TEMP_QUEUE];//!< A lock-less queue for holding processes
    int insert;                                     //!< This is the index of the next insert
//    uint64_t irqPending;                            // Bitmask for pending PPIs (e.g., timer)
//    struct IrqStats_t irqStats;                     // Interrupt statistics
    uint64_t timerTicks;                            //!< Local timer tick count
    uint32_t context;                               //!< current CPU context from an OS perspective
    const char *panicMsg;                           //!< the message to be issued via `Panic()`

    // -- Hybrid Kernel Features
//    void *tlsBase;                  // Thread-local storage base (TPIDR_EL0)
//    struct ListHead_t msgQueue;     // Per-core message queue for IPC

    // -- Performance and Power
//    uint64_t features;              // CPU features from ID_AA64* registers
//    uint32_t contextSwitches;       // Count of context switches
//    bool cacheFlushNeeded;          // Flag for cache maintenance
//    uint8_t _3[3];                  // Pad to align to cache line
} __attribute__((aligned(64))) PerCpuData_t;     // Align to 64-byte cache line




//----------------------------------------------------------------------
//  This is a globally declared structure, 1 array element per cpu core.
//----------------------------------------------------------------------
extern struct PerCpuData_t cpu[4];



//---------------------------------
//  Per core dynamic initialization
//---------------------------------
void EarlyPerCoreInit(int c);
void LatePerCoreInit(int c);



//------------------------------------------------
//  Debugging function to capture the CPU structue
//------------------------------------------------
void DumpCpuStruct(void);




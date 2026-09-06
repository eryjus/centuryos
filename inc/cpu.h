//===================================================================================================================
//
//  cpu.h -- This file prototypes the functions for CPU cores
//
//        Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2025-Aug-30    R10     0.0.0   ADCL  Initial version
//
//===================================================================================================================


struct ProcessControlBlock_t;
struct ListHead_t;
struct CpuContext_t;
struct IrqStats_t;



//
// -- The context of the CPU (from an OS perspective)
//    -----------------------------------------------
typedef enum {
    CPU_NORMAL = 0,
    CPU_INTERRUPT = 1,
} CPU_CONTEXT;



//
// -- Per-CPU data structure, aligned to cache line size (64 bytes for Cortex-A53)
//    ----------------------------------------------------------------------------
struct PerCpuData_t {
    // -- Basic functions which handle fundamental execution of programs
    uint32_t coreId;                // Core ID from MPIDR_EL1
    volatile bool online;           // Is this core initialized and active?
    struct ProcessControlBlock_t *curThread;     // Currently executing thread
    struct ProcessControlBlock_t *idleThread;    // Idle thread for this core
    void *irqStack;                 // Base of per-core interrupt stack
    void *fiqStack;                 // Base of per-core fast interrupt stack
    void *svcStack;                 // Base of per-core supervisor stack

    // -- Interrupt and Timer State
    int32_t preemptCount;           // Preemption disable counter
    bool needResched;               // Flag to trigger scheduler
    int32_t irqDepth;               // Interrupt nesting depth
//    uint64_t irqPending;            // Bitmask for pending PPIs (e.g., timer)
//    struct IrqStats_t irqStats;     // Interrupt statistics
    uint64_t timerTicks;            // Local timer tick count
    uint32_t context;               // current CPU context from an OS perspective
    const char *panicMsg;           // the message to be issued via `Panic()`

    // -- Hybrid Kernel Features
//    void *tlsBase;                  // Thread-local storage base (TPIDR_EL0)
//    struct ListHead_t msgQueue;     // Per-core message queue for IPC

    // -- Performance and Power
//    uint64_t features;              // CPU features from ID_AA64* registers
//    uint32_t contextSwitches;       // Count of context switches
//    bool cacheFlushNeeded;          // Flag for cache maintenance
//    uint8_t _3[3];                  // Pad to align to cache line
} __attribute__((aligned(64)));     // Align to 64-byte cache line



extern struct PerCpuData_t cpu[4];


//
// -- Per core dynamic initialization
//    -------------------------------
void EarlyPerCoreInit(int c);
void LatePerCoreInit(int c);


//
// -- Debugging function to capture the CPU structue
//    ----------------------------------------------
void DumpCpuStruct(void);




//===================================================================================================================
//
//  process.h -- This header contains all of the process definitions
//
//        Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//
//  Many of the concept here are presented by Grok.
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2025-Aug-05   (R7)     0.0.0   ADCL  Initial version
//
//===================================================================================================================



//
// -- Maximum number of processes (adjust as needed)
//    ----------------------------------------------
#define MAX_PROCESSES   64
#define PCB_TABLE       0xffffffc000600000



//
// -- This is the list of states that a process might be in
//    -----------------------------------------------------
typedef enum {
    PROCESS_STATE_TERMINATED,           // properly terminated and ready for use
    PROCESS_STATE_READY,                // ready for execution by the scheduler
    PROCESS_STATE_RUNNING,              // running on a core
    PROCESS_STATE_BLOCKED,              // blocked by something (LCKW, MTXW, MSGW, etc.)
    PROCESS_STATE_STARTING,             // creating a new process
    PROCESS_STATE_ZOMBIE,               // a dead process that needs to be cleaned up
    PROCESS_STATE_HELD,                 // A held process waiting for release
} ProcessState_t;


//
// -- This is the list of priviledges under which a process can run
//    -------------------------------------------------------------
typedef enum {
    PROCESS_TYPE_USER,                  // a user process (EL0)
    PROCESS_TYPE_KERNEL,                // a kernel process (EL1)
} ProcessType_t;



//
// -- This is the priorities for processes
//    ------------------------------------
typedef enum {
    PROCESS_PTY_OS = 5,
    PROCESS_PTY_HIGH = 3,
    PROCESS_PTY_MED = 2,
    PROCESS_PTY_LOW = 1,
} ProcessPty_t;




//
// -- This structure holds the AArch64 state information
//    --------------------------------------------------
typedef struct AArch64Context_t {       // 808 bytes long
    addr64_t x0;                        // x0 to x30
    addr64_t x1;                        // x0 to x30
    addr64_t x2;                        // x0 to x30
    addr64_t x3;                        // x0 to x30
    addr64_t x4;                        // x0 to x30
    addr64_t x5;                        // x0 to x30
    addr64_t x6;                        // x0 to x30
    addr64_t x7;                        // x0 to x30
    addr64_t x8;                        // x0 to x30
    addr64_t x9;                        // x0 to x30
    addr64_t x10;                       // x0 to x30
    addr64_t x11;                       // x0 to x30
    addr64_t x12;                       // x0 to x30
    addr64_t x13;                       // x0 to x30
    addr64_t x14;                       // x0 to x30
    addr64_t x15;                       // x0 to x30
    addr64_t x16;                       // x0 to x30
    addr64_t x17;                       // x0 to x30
    addr64_t x18;                       // x0 to x30
    addr64_t x19;                       // x0 to x30
    addr64_t x20;                       // x0 to x30
    addr64_t x21;                       // x0 to x30
    addr64_t x22;                       // x0 to x30
    addr64_t x23;                       // x0 to x30
    addr64_t x24;                       // x0 to x30
    addr64_t x25;                       // x0 to x30
    addr64_t x26;                       // x0 to x30
    addr64_t x27;                       // x0 to x30
    addr64_t x28;                       // x0 to x30
    addr64_t x29;                       // x0 to x30
    addr64_t x30;                       // x0 to x30
    addr64_t sp_el0;                    // user stack pointer
    addr64_t sp_el1;                    // kernel stack pointer
    addr64_t elr_el1;                   // exception link register for returns
    addr64_t spsr_el1;                  // saved program status register
    uint128_t v[32];                    // NEON/SIMD registers
    addr64_t fpcr;                      // floating point control register
    addr64_t fpsr;                      // floating point status register
    addr64_t ttbr0_el1;                 // user space memory map
} AArch64Context_t;



//
// -- Wait queue link for blocked processes
//    -------------------------------------
struct ProcessControlBlock_t;
typedef struct WaitQueueNode_t {        // 24 bytes long
    struct ProcessControlBlock_t *pcb;  // Pointer to the PCB
    struct WaitQueueNode_t *next;       // Next node in the wait queue
    struct WaitQueueNode_t *prev;       // Previous node (for doubly-linked list)
} WaitQueueNode_t;



//
// -- This is a process control block
//    -------------------------------
typedef struct ProcessControlBlock_t {  // 968 bytes long
    AArch64Context_t context;           // CPU state for preemption
    uint32_t pid;                       // Process ID
    ProcessState_t state;               // Current state
    ProcessType_t type;                 // User or kernel process
    ProcessPty_t priority;              // Scheduling priority
    uint32_t core_affinity;             // Core ID or affinity bitmask
    uint64_t kernelStackBase;           // Base address of kernel stack (0 for kernel processes)
    uint64_t userStackBase;             // Base address of user stack
    volatile int timeSlice;             // Remaining time slice (in ticks)
    uint64_t runTime;                   // Total Quantum running
    void *waitResource;                 // Pointer to resource (e.g., mutex, queue) or 0 if not blocked
    WaitQueueNode_t waitNode;           // Node for linking into wait queues
    uint64_t waitTimeout;               // Timeout for blocking (0 for no timeout)
    char name[32];                      // process name
    uint64_t reserved1;                 // Reserved for future use
    uint64_t reserved2;                 // Reserved for future use
    uint8_t reserved_padding[48];       // Padding to maintain 1024-byte size
} ProcessControlBlock_t;



_Static_assert(sizeof(ProcessControlBlock_t) == 1024, "Process Control Block size");



//
// -- Global Scheduler Enable
//    -----------------------
extern bool scheduleEnable;



//
// -- Initialize the process structures
//    ---------------------------------
void ProcessInit(void);



//
// -- For the debugger, dump the Proc table
//    -------------------------------------
void DumpProcTable(void);
void DumpReadyQueue(void);



//
// -- Schedule a new task to get control
//    ----------------------------------
void Reschedule(void);



//
// -- Create a new process
//    --------------------
ProcessControlBlock_t *CreateProcess(const char *name, void (*entry)(void), ProcessType_t type, ProcessPty_t pty);



//
// -- Ready a process
//    ---------------
ProcessControlBlock_t *ReadyProcess(ProcessControlBlock_t *pcb);



//
// -- Block a process
//    ---------------
void BlockProcess(ProcessState_t state);



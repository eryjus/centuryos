//===================================================================================================================
//
//  process.h -- This header contains all of the process definitions
//
//        Copyright (c)  2025      -- Adam Clark; See LICENSE.md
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
    PROCESS_STATE_ZOMBIE,               // a dead process that needs to be cleaned up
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
    PROCESS_PTY_OS = 10,
    PROCESS_PTY_HIGH = 5,
    PROCESS_PTY_MED = 3,
    PROCESS_PTY_LOW = 1,
} ProcessPty_t;




//
// -- This structure holds the AArch64 state information
//    --------------------------------------------------
typedef struct AArch64Context_t {       // 808 bytes long
    uint64_t x[31];                     // x0 to x31
    uint64_t sp_el0;                    // user stack pointer
    uint64_t sp_el1;                    // kernel stack pointer
    uint64_t elr_el1;                   // exception link register for returns
    uint64_t spsr_el1;                  // saved program status register
    uint128_t v[32];                    // NEON/SIMD registers
    uint64_t fpcr;                      // floating point control register
    uint64_t fpsr;                      // floating point status register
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
    uint32_t pid;                       // Process ID
    ProcessState_t state;               // Current state
    ProcessType_t type;                 // User or kernel process
    ProcessPty_t priority;              // Scheduling priority
    uint32_t core_affinity;             // Core ID or affinity bitmask
    AArch64Context_t context;           // CPU state for preemption
    uint64_t kernel_stack_base;         // Base address of kernel stack
    uint64_t user_stack_base;           // Base address of user stack (0 for kernel processes)
    uint64_t time_slice;                // Remaining time slice (in ticks)
    uint64_t last_run_time;             // Last scheduled time
    void *wait_resource;                // Pointer to resource (e.g., mutex, queue) or 0 if not blocked
    WaitQueueNode_t wait_node;          // Node for linking into wait queues
    uint64_t wait_timeout;              // Timeout for blocking (0 for no timeout)
    char name[32];                      // process name
    uint64_t reserved1;                 // Reserved for future use
    uint64_t reserved2;                 // Reserved for future use
    uint8_t reserved_padding[48];       // Padding to maintain 1024-byte size
} ProcessControlBlock_t __attribute__((aligned(64)));



_Static_assert(sizeof(ProcessControlBlock_t) == 1024, "Process Control Block size");


void ProcessInit(void);
void DumpProcTable(void);



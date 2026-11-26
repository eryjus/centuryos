//===================================================================================================================
//
//!  @file  process.h   This header contains all of the process definitions
//!
//!  @copyright     Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//!
//!  @details       Many of the concept here are presented by Grok.  The resemblence to what Grok suggested wanes
//!                 as things are updated and made to work properly.
//!
//!  |    Date     | Tracker | Version | Pgmr | Description                                                     |
//!  | ----------- | ------- | ------- | ---- | --------------------------------------------------------------- |
//!  | 2025-Aug-05 |  (R7)   |  0.0.0  | ADCL | Initial version                                                 |
//
//===================================================================================================================



#ifdef DOXYGEN_GEN
//---------------------------------------------------------------------------------------------------
//! @fn     void RestoreTask(void)         Restore a task's context giving CPU control to a new task.
//! @note   @ref RestoreTask is a jump target, not a proper function.  @see `exception.s`.
//---------------------------------------------------------------------------------------------------
extern void RestoreTask(void);
#endif



//-----------------------------------------------------
//  a forward declaration is needed for this structure.
//-----------------------------------------------------
struct ProcessControlBlock_t;
struct ProcQueue_t;



//--------------------------------------------------------------------------------------------------------------
//! The maximum number of processes.
//! Current the number is quite low.  However with the size of the @ref ProcessControlBlock_t structure
//! being 1024 bytes, the array (2 4K pages) can hold pointers to 1024 processes.  However, we are limiting this
//! down to 64 for now.
//--------------------------------------------------------------------------------------------------------------
#define MAX_PROCESSES   64



//------------------------------------------------------------------------------------------------------------
//! The location of the proc table in virtual memory.
//! This is the location in virtual memory for the PCB table.  This address gets mapped in @ref ProcessInit().
//------------------------------------------------------------------------------------------------------------
#define PCB_TABLE       0xffffffc000600000



//--------------------------------------------------------
//! This is the list of states that a process might be in.
//--------------------------------------------------------
typedef enum {
    PROCESS_STATE_TERMINATED,           //!< properly terminated and ready for use
    PROCESS_STATE_TERMINATING,          //!< This process is being terminated
    PROCESS_STATE_READY,                //!< ready for execution by the scheduler
    PROCESS_STATE_RUNNING,              //!< running on a core
    PROCESS_STATE_BLOCKED,              //!< blocked by something (LCKW, MTXW, MSGW, etc.)
    PROCESS_STATE_STARTING,             //!< creating a new process
    PROCESS_STATE_ZOMBIE,               //!< a dead process that needs to be cleaned up
    PROCESS_STATE_HELD,                 //!< A held process waiting for release
    PROCESS_STATE_DELAY,                //!< A process delaying for some period of time
    PROCESS_STATE_CLEANED,              //!< All components are cleaned up, leaving only the pcb
    PROCESS_STATE_WAITING,              //!< This process is waiting for a child to complete
} ProcessState_t;


//----------------------------------------------------------------
//! This is the list of priviledges under which a process can run.
//! More on this at a later time.
//----------------------------------------------------------------
typedef enum {
    PROCESS_TYPE_USER,                  //!< a user process (EL0)
    PROCESS_TYPE_KERNEL,                //!< a kernel process (EL1)
} ProcessType_t;



//----------------------------------------------------------------------------------
//! This is the priorities for processes.
//! Process priorities pull double dUty.  They set the priority but also provide the
//! quantum allocation to the scheduler.  The higher the priority the longer the CPU
//! quantum provided.
//----------------------------------------------------------------------------------
typedef enum {
    PROCESS_PTY_OS = 5,             //!< reserved for OS processes and drivers
    PROCESS_PTY_HIGH = 3,           //!< reserved for high priority processes like UI
    PROCESS_PTY_MED = 2,            //!< reserved for normal processes in the background
    PROCESS_PTY_LOW = 1,            //!< reserved for idle processes
} ProcessPty_t;




//-----------------------------------------------------
//! This structure holds the AArch64 state information.
//! This is the compelte context saved during a task swap.  The sequence here is critical, and must be restored via @ref RestoreTask.
//! @note    "IntDisable"        "Only accessible when interrupts are disabled."
//-----------------------------------------------------
typedef struct AArch64Context_t {
    addr64_t x0;                        //!< x0 register saved value
    addr64_t x1;                        //!< x1 register saved value
    addr64_t x2;                        //!< x2 register saved value
    addr64_t x3;                        //!< x3 register saved value
    addr64_t x4;                        //!< x4 register saved value
    addr64_t x5;                        //!< x5 register saved value
    addr64_t x6;                        //!< x6 register saved value
    addr64_t x7;                        //!< x7 register saved value
    addr64_t x8;                        //!< x8 register saved value
    addr64_t x9;                        //!< x9 register saved value
    addr64_t x10;                       //!< x10 register saved value
    addr64_t x11;                       //!< x11 register saved value
    addr64_t x12;                       //!< x12 register saved value
    addr64_t x13;                       //!< x13 register saved value
    addr64_t x14;                       //!< x14 register saved value
    addr64_t x15;                       //!< x15 register saved value
    addr64_t x16;                       //!< x16 register saved value
    addr64_t x17;                       //!< x17 register saved value
    addr64_t x18;                       //!< x18 register saved value
    addr64_t x19;                       //!< x19 register saved value
    addr64_t x20;                       //!< x20 register saved value
    addr64_t x21;                       //!< x21 register saved value
    addr64_t x22;                       //!< x22 register saved value
    addr64_t x23;                       //!< x23 register saved value
    addr64_t x24;                       //!< x24 register saved value
    addr64_t x25;                       //!< x25 register saved value
    addr64_t x26;                       //!< x26 register saved value
    addr64_t x27;                       //!< x27 register saved value
    addr64_t x28;                       //!< x28 register saved value
    addr64_t x29;                       //!< x29 register saved value
    addr64_t x30;                       //!< x30 register saved value
    addr64_t sp_el0;                    //!< user stack pointer
    addr64_t sp_el1;                    //!< kernel stack pointer
    addr64_t elr_el1;                   //!< exception link register for returns
    addr64_t spsr_el1;                  //!< saved program status register
    uint128_t v[32];                    //!< NEON/SIMD registers
    addr64_t fpcr;                      //!< floating point control register
    addr64_t fpsr;                      //!< floating point status register
    addr64_t ttbr0_el1;                 //!< user space memory map
} AArch64Context_t;



//--------------------------------------------------------------------------------------------------------------
//! Wait queue link for process queues.
//!
//! This doubly linked list is used as a ring to hold a list of proesses.  The actual start of the list
//! is one of these structures where @ref WaitQueueNode_t::pcb points to `NULL`.  @ref WaitQueueNode_t::prev and
//! @ref WaitQueueNode_t::next always point to something valid, which in the case of an empty list, the list
//! structure itself.
//!
//! This is a critical data structure which can be updated at any time by any core.  Any read of the
//! @ref WaitQueueNode_t::prev or @ref WaitQueueNode_t::next member needs to be prefaces with a call to
//! @ref MemoryVisibilityBarrier() and any update to @ref WaitQueueNode_t::prev or @ref WaitQueueNode_t::next
//! needs to be followed by a call to @ref MemoryVisibilityBarrier().
//! @see [Lock Ownership Map](ref/OwnershipMap.md)
//--------------------------------------------------------------------------------------------------------------
typedef struct WaitQueueNode_t {
    struct ProcessControlBlock_t *pcb;          //!< Pointer to the PCB.
                                                //! @concurrency        @ref WaitQueueNode_t::pcb is set at
                                                //!                     initialization and then is read-only
                                                //!                     thereafter.
    volatile struct WaitQueueNode_t *next;      //!< Next node in the wait queue.
                                                //! @concurrency        When @ref WaitQueueNode_t::next and
                                                //!                     @ref WaitQueueNode_t::prev point to the same
                                                //!                     @ref WaitQueueNode_t, access to
                                                //!                     @ref WaitQueueNode_t::next is unrestricted.
                                                //!                     This position is justified by the fact that
                                                //!                     in this state the task is one of these states:
                                                //!                     * Running on the CPU
                                                //!                     * TERMINATERD or ZOMBIE
                                                //!
                                                //! @note               be sure to call @ref MemoryVisibilityBarrier()
    volatile struct WaitQueueNode_t *prev;      //!< Previous node (for doubly-linked list).
                                                //! @concurrency        When @ref WaitQueueNode_t::next and
                                                //!                     @ref WaitQueueNode_t::prev point to the same
                                                //!                     @ref WaitQueueNode_t, access to
                                                //!                     @ref WaitQueueNode_t::prev is unrestricted.
                                                //!                     This position is justified by the fact that
                                                //!                     in this state the task is one of these states:
                                                //!                     * Running on the CPU
                                                //!                     * TERMINATERD or ZOMBIE
                                                //!
                                                //! @note               be sure to call @ref MemoryVisibilityBarrier()
    struct ProcQueue_t *queue;                  //!< The Queue on which this not sits currently.
                                                //! This is the queue on which this node sits at the moment.  When
                                                //! `NULL`, this node does not sit on a queue.  This may happen when:
                                                //! * The process is currently RUNNING, TERMINATED, or ZOMBIE
                                                //! * The structure is part of an instance of ProcQueue_t
                                                //! @concurrency        When @ref WaitQueueNode_t::next and
                                                //!                     @ref WaitQueueNode_t::prev point to the same
                                                //!                     @ref WaitQueueNode_t, access to
                                                //!                     @ref WaitQueueNode_t::prev is unrestricted.
                                                //!                     This position is justified by the fact that
                                                //!                     in this state the task is one of these states:
                                                //!                     * Running on the CPU
                                                //!                     * TERMINATERD or ZOMBIE
} WaitQueueNode_t;



//---------------------------------------------------------------------------
//! This is a process control block.
//! Each process in the system is abstracted as a instance of this structure.
//! @see [Lock Ownership Map](ref/OwnershipMap.md)
//---------------------------------------------------------------------------
typedef struct ProcessControlBlock_t {
    AArch64Context_t context;           //!< CPU state for preemption.
                                        //! @concurrency @ref ProcessControlBlock_t::context is only accessed from an
                                        //! interrupt context when the @ref ProcessControlBlock_t is the current
                                        //! task for the cpu.
    uint32_t pid;                       //!< Process ID.
                                        //! @concurrency @ref ProcessControlBlock_t::pid is set in @ref CreateProcess
                                        //! and is read-only thereafter.  Races are inconsequential.
    uint32_t parentPid;                 //!< Parent Process ID.
                                        //!  @concurrency Written at creation.  May be updated when the current process
                                        //!  or when terminated.
    int exitStatus;                     //!< Exit status reported at the end of the process.
                                        //!  @concurrency Updated on termination.
    volatile ProcessState_t state;      //!< Current state.
                                        //! @concurrency @ref ProcessControlBlock_t::state is questionable.  It
                                        //! is not explicitly managed in all cases and may be updated without
                                        //! a lock.  This may be wrong.  That said, when there are controls currently,
                                        //! the updates are generally done in the interrupt context where the
                                        //! @ref ProcessControlBlock_t is on a queue and managed by that queue,
                                        //! or the @ref ProcessControlBlock_t is the current process.
    uint64_t daif;                      //!< Saved Interrupt state.
                                        //! @concurrency @ref ProcessControlBlock_t::daif is only updated and read in
                                        //! an interrupt context when the @ref ProcessControlBlock_t is the current
                                        //! process.
    ProcessType_t type;                 //!< User or kernel process.
                                        //! @concurrency @ref ProcessControlBlock_t::type is set in @ref CreateProcess
                                        //! and is read-only thereafter.  Races are inconsequential.
    ProcessPty_t priority;              //!< Scheduling priority.
                                        //! @concurrency @ref ProcessControlBlock_t::priority is set in
                                        //! @ref CreateProcess and is read-only thereafter.  Races are inconsequential.
    uint32_t core_affinity;             //!< Last execution Core ID.
                                        //! @concurrency @ref ProcessControlBlock_t::core_affinity is updated only in
                                        //! the interrupt context and is read-only otherwise.  Races are inconsequential.
    uint64_t kernelStackBase;           //!< Base address of kernel stack (0 for kernel processes).
                                        //! @concurrency @ref ProcessControlBlock_t::kernelStackBase is set in
                                        //! @ref CreateProcess and is read-only thereafter.
                                        //! @todo Clean up the use of @ref ProcessControlBlock_t::kernelStackBase in
                                        //! preparation for User Mode.
    uint64_t userStackBase;             //!< Base address of user stack.
                                        //! @concurrency @ref ProcessControlBlock_t::userStackBase is set in
                                        //! @ref CreateProcess and is read-only thereafter.
                                        //! @todo Clean up the use of @ref ProcessControlBlock_t::userStackBase in
                                        //! preparation for User Mode.
    volatile int timeSlice;             //!< Remaining time slice (in ticks).
                                        //! @concurrency @ref ProcessControlBlock_t::timeSlice is updated only in
                                        //! the interrupt context and is read-only otherwise.  Races are inconsequential.
    uint64_t runTime;                   //!< Total Quantum running.
                                        //! @concurrency @ref ProcessControlBlock_t::runTime is updated only in
                                        //! the interrupt context and is read-only otherwise.  Races are inconsequential.
    void *waitResource;                 //!< Pointer to resource (e.g., mutex, queue) or 0 if not blocked.
                                        //! @concurrency Unused at the moment.  Races are inconsequential.
    WaitQueueNode_t waitNode;           //!< Node for linking into wait queues.
                                        //! @concurrency The @ref WaitQueueNode_t structure in its entirety are governed
                                        //! by the rules documented for that structure.
    uint64_t waitTimeout;               //!< Timeout for b-locking (0 for no timeout).
                                        //! @concurrency The @ref ProcessControlBlock_t::waitTimeout is set when the
                                        //! @ref ProcessControlBlock_t is the current process.  Once the
                                        //! @ref ProcessControlBlock_t is placed on the @ref delayedQueue, the field
                                        //! is governed by the @ref ProcQueue_t lock.
    SpinlockStack_t lockStack;          //!< This is the list of locks held by the process.  It willbe used on termination.
    Spinlock_t lock;                    //!< Lock for this structure when required.
                                        //!  This lock is only required on termination, when both the `Reaper` process
                                        //!  and the `wait` system call may want access to this structure at the same
                                        //!  time.
    char name[32];                      //!< process name.
                                        //! @concurrency @ref ProcessControlBlock_t::priority is set in
                                        //! @ref CreateProcess and is read-only thereafter.  Races are inconsequential.
} ProcessControlBlock_t;




//---------------------------------------------------------------------------------------------------------------
//! This structure will be a queue of processes.
//! This queue is used in several places, such as a list of process ready to get CPU time and a list of processes
//! which are blocked.
//! @see [Lock Ownership Map](ref/OwnershipMap.md)
//---------------------------------------------------------------------------------------------------------------
typedef struct ProcQueue_t {
    Spinlock_t lock;                    //!< Lock for the queue
                                        //! This lock will be held for all changed to this queue.
                                        //! @concurrency        @ref ProcQueue_t::lock will be held
                                        //!                     for all access to the nodes on this queue.
    WaitQueueNode_t ring;               //!< This is the start of a doubly-linked list.
                                        //! @concurrency        The @ref WaitQueueNode_t structure in its entirety
                                        //!                     are governed by the rules documented for that
                                        //!                     structure.
} ProcQueue_t;




//------------------
//  Global Vairables
//------------------
extern volatile bool scheduleEnable;
extern ProcQueue_t readyQueue;
extern ProcQueue_t blockedQueue;
extern ProcQueue_t delayedQueue;




ProcessControlBlock_t *CurrentProcess(void);



//-------------------------------------------------------------------------------------------------------------
//! Function definition used for creating several comparisons for maintaining order in a queue.
//! This function definition will be used to provide several compare functions to @ref EnqueueProcess.
//! This will allow 1 function to be able to maintain several different sequences in different queues.
//! @see        @ref blockedQueue which needs no order, so every compare can pass
//! @see        @ref readyQueue which needs to be sorted in priority order with new iserts happening at the end
//!             of the same priority
//! @see        @ref delayedQueue which needs to be sorted in timeout order with new iserts happening at the end
//!             of the same timeout
//-------------------------------------------------------------------------------------------------------------
typedef bool (*ProcessCompare)(ProcessControlBlock_t *lhs, ProcessControlBlock_t *rhs);



//--------------------------------------
//  API Functions for handling processes
//--------------------------------------
void ProcessInit(void);
void DumpProcTable(void);
void DumpReadyQueue(void);
void DumpBlockedQueue(void);
void DumpDelayedQueue(void);
bool Reschedule(void);
ProcessControlBlock_t *CreateProcess(const char *name, void (*entry)(void), ProcessType_t type, ProcessPty_t pty, addr64_t ttbr0);
ProcessControlBlock_t *ReadyProcess(ProcessControlBlock_t *pcb);
volatile ProcessControlBlock_t *ProcessGetPcb(uint32_t pid);
void DoBlockProcess(ProcessState_t state, ProcQueue_t *q, ProcessCompare cmp);
void ProcessKillPid(uint32_t pid);
void ProcessReaper(void);


ProcessControlBlock_t *LaunchUserProgram(const char *name, void *image);


//----------------------
//  Comparison functions
//----------------------
bool CmpPty(ProcessControlBlock_t *lhs, ProcessControlBlock_t *rhs);
bool CmpTimeout(ProcessControlBlock_t *lhs, ProcessControlBlock_t *rhs);
bool CmpNone(ProcessControlBlock_t *, ProcessControlBlock_t *);



//--------------------------------------------------------------------------------------------------------
//! Block a process from running.
//! This function will move a @ref ProcessControlBlock_t entry from running to the @ref blockedQueue.  The
//! process must be the currently running process.
//! @param  state   The new state of the process after this call
//! @see [Lock Ownership Map](ref/OwnershipMap.md)
//! @note           Kernel Process
//--------------------------------------------------------------------------------------------------------
inline void BlockProcess(ProcessState_t state) { DoBlockProcess(state, &blockedQueue, CmpNone); }



//--------------------------------------------------------------------------------------------------------
//! Delay a process from running until timeout
//! This function will move a @ref ProcessControlBlock_t entry from running to the @ref delayedQueue.  The
//! process must be the currently running process.
//! @param  state   The new state of the process after this call
//! @see [Lock Ownership Map](ref/OwnershipMap.md)
//! @note           Kernel Process
//--------------------------------------------------------------------------------------------------------
inline void DelayProcess(ProcessState_t state) { DoBlockProcess(state, &delayedQueue, CmpTimeout); }



//--------------------------------------------------------------------------------------------------------
//  Quit the current process running.
//--------------------------------------------------------------------------------------------------------
void EndProcess(int status);



//----------------------------------------------------------------------------------------------------
//! Exit the current process running at EL1.
//! When the current process wants to exit and is running at EL1, this function will complete the exit
//! by changing to the SVC stack -- which will never be used by a process at EL1.
//----------------------------------------------------------------------------------------------------
void ExitEl1(int status);



//===================================================================================================================
//
//!  @file  process.c       The implementation of processes and the scheduler in the kernel
//!
//!  @copyright     Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//!
//!  @details
//!
//!     Date     | Tracker | Version | Pgmr | Description
//!  ----------- | ------- | ------- | ---- | ----------------------------------------------------------------------
//!  2025-Aug-05 |  (R7)   |  0.0.0  | ADCL | Initial version
//
//===================================================================================================================



#include "kernel.h"
#include "stdlib.h"



//--------------------------------------------
//! The lock for manipulting the @ref nextPid.
//--------------------------------------------
Spinlock_t pidLock = { 0, -1, 0, 89, "nextPid" };



//----------------------------------------------------------------------------
//! The next process ID that will be used.
//! This is the next process ID that will be used for creating a process.  All
//! idle processes are PID 0 (there are 4 of them).  After that, each process
//! get a PID starting from 1.
//! @concurrency Protected by @ref pidLock
//----------------------------------------------------------------------------
static uint32_t nextPid = 0;




//-------------------------------------------------------------------------------------------------------------
//! Retrieve the pointer to the current processes @ref ProcessControlBlock_t struture.
//! While controlling race conditions, retrieve the pointer to the current @ref ProcessControlBlock_t struture.
//! @return     pointer to the current @ref ProcessControlBlock_t
//-------------------------------------------------------------------------------------------------------------
ProcessControlBlock_t *CurrentProcess(void)
{
    // disable interrupts to eliminate the race condition
    uint64_t daif = DisableIRQ();
    ProcessControlBlock_t *rv = cpu[GetCpuCore()].curThread;
    RestoreIRQ(daif);
    return rv;
}



//------------------------------------------------------------------------------------------------
//! Compare the priorities of 2 PCBs
//! Compares the priorities of 2 Process Control Blocks (PCBs) and returns if the priority of the
//! lhs is greater than or equal to that of the rhs.
//! @param      lhs         the left hand side of the comparison
//! @param      rhs         the right hand side of the comparison
//! @returns    whether `lhs->priority >= rhs->priority`
//------------------------------------------------------------------------------------------------
bool CmpPty(ProcessControlBlock_t *lhs, ProcessControlBlock_t *rhs)
{
    return lhs->priority >= rhs->priority;
}



//------------------------------------------------------------------------------------------------
//! Compare the timeouts of 2 PCBs
//! Compares the timeouts of 2 Process Control Blocks (PCBs) and returns if the timeouts of the
//! lhs is greater than or equal to that of the rhs.
//! @param      lhs         the left hand side of the comparison
//! @param      rhs         the right hand side of the comparison
//! @returns    whether `lhs->waitTimeout >= rhs->waitTimeoutpriority`
//------------------------------------------------------------------------------------------------
bool CmpTimeout(ProcessControlBlock_t *lhs, ProcessControlBlock_t *rhs)
{
    return lhs->waitTimeout >= rhs->waitTimeout;
}



//------------------------------------------------------------------------------------------------
//! Compare nothing of 2 PCBs; return true
//! Compares nothing of 2 Process Control Blocks (PCBs) and returns 'true'.
//! @returns    `true`
//------------------------------------------------------------------------------------------------
bool CmpNone(ProcessControlBlock_t *, ProcessControlBlock_t *)
{
    return true;
}



//-----------------------------------------------------------------------------------------------------------
//! Global process table structure.
//! This table structure holds all the process in the system.
//-----------------------------------------------------------------------------------------------------------
typedef struct ProcessTable_t {
    Spinlock_t lock;                            //!< The lock to control access to @ref ProcessTable_t.
                                                //! @concurrency All access to @ref ProcessTable_t
                                                //! are guarded by this spinlock.
    volatile ProcessControlBlock_t **array;     //!< The array of processes.
                                                //! @concurrency Access to @ref ProcessTable_t::array is
                                                //! controlled by the @ref ProcessTable_t::lock spinlock.
} ProcessTable_t;



//-----------------------------------------------------------------------------------------------------------
//! Global process table.
//! This table holds all the process in the system.  The hard limit for the number of processes is 1024.
//! Currently, the OS is limited to 64.
//! @note The @ref processTable variable is an array, but is mapped into virtual memory directly.  Therefore,
//!       this pointer is really an array of pointers (each element will be allocated from the kernel heap).
//! @see    ProcessInit()
//! @see [Lock Ownership Map](ref/OwnershipMap.md)
//-----------------------------------------------------------------------------------------------------------
ProcessTable_t processTable = { { 0, -1, 0, 90, "processTable" }, (volatile ProcessControlBlock_t **)PCB_TABLE };



//-----------------------------------------------------------------------------------------------------------------
//! Global scheduler enable.
//! When @ref scheduleEnable is `true` the schedule is allowed to change tasks, otherwise the scheduler is disabled
//-----------------------------------------------------------------------------------------------------------------
volatile bool scheduleEnable = false;



//---------------------------------------------------------------------------
//! Status descriptions.
//! Thse descriptions are used to output the status to the debugger interface
//---------------------------------------------------------------------------
const char *stsDesc[] = {
    "TERM",     // Terminated (including self-terminated)
    "TERM",     // Terminating (final switch away from this process)
    "RDY ",     // Ready to CPU time
    "RUN ",     // Currently running on the CPU
    "BLK ",     // Blocked and waiting for an event
    "STR ",     // This process is being started
    "ZMB ",     // Died for some reason (likely a fault of some kind) and waiting to be cleaned up
    "HLD ",     // Explicitly held to keep from getting CPU time
    "DLYW",     // A process delayed from execution for some period of time
    "CLN",      // The process resources have been cleaned up
    "WAIT",     // Waiting for a chile to complete, as in the `wait` syscall
};



//----------------------------------------------------------------------------------------------------------------
//! The list of processes ready to get CPU time.
//! This is the list of proceses ready to get CPU time.  During initialilzation, this queue will be set up so that
//! @ref ProcQueue_t.ring is `NULL` and in @ref ProcQueue_t.ring the @ref WaitQueueNode_t.prev and
//! @ref WaitQueueNode_t.next members point to @ref ProcQueue_t.ring.
//! @see ProcessInit().
//! @see [Lock Ownership Map](ref/OwnershipMap.md)
//----------------------------------------------------------------------------------------------------------------
ProcQueue_t readyQueue;



//---------------------------------------------------------------------------------------------------------------------------
//! The list of processes blocked from geting CPU time.
//! This is the list of proceses blocked from getting CPU time.  During initialilzation, this queue will be set up so that
//! @ref ProcQueue_t.ring is `NULL` and in @ref ProcQueue_t.ring the @ref WaitQueueNode_t.prev and
//! @ref WaitQueueNode_t.next members point to @ref ProcQueue_t.ring.
//! @see ProcessInit().
//! @see [Lock Ownership Map](ref/OwnershipMap.md)
//---------------------------------------------------------------------------------------------------------------------------
ProcQueue_t blockedQueue;



//---------------------------------------------------------------------------------------------------------------------------
//! The list of processes delayed waiting for a timer timeout.
//! This is the list of proceses blocked from getting CPU time, waiting for a timeer timeout.  During initialilzation, this
//! queue will be set up so that @ref ProcQueue_t.ring is `NULL` and in @ref ProcQueue_t.ring the @ref WaitQueueNode_t.prev
//! and @ref WaitQueueNode_t.next members point to @ref ProcQueue_t.ring.
//! @see ProcessInit().
//! @see [Lock Ownership Map](ref/OwnershipMap.md)
//---------------------------------------------------------------------------------------------------------------------------
ProcQueue_t delayedQueue;



//-------------------------------------------------------------------------------------------------
//! Check if a process queue is empty.
//! @param   q      The queue to check if empty
//! @return         Whether the queue is empty (`true`) or not (`false`)
//! @see [Lock Ownership Map](ref/OwnershipMap.md)
//! @note        Kernel process
//-------------------------------------------------------------------------------------------------
static bool QueueEmpty_NoLock(ProcQueue_t *q)
{
    bool rv;
    rv = (q->ring.next == &(q->ring));
    return rv;
}



//---------------------------------------------------------------------------------------------------------
//! Do the actual work to dequeue a process from a its process queue.
//! This function will dequeue a process from its queue, checking to make sure it is not already de-queued.
//! This function is dedicated when the controlling lock is already held by the calling process.
//! @param  pcb     The @ref ProcessControlBlock_t of the process to dequeue.
//---------------------------------------------------------------------------------------------------------
static void DequeueProcess_NoLock(ProcessControlBlock_t *pcb)
{
    // -- sanity check: make sure the pcb is not already dequeued
    if (unlikely(!pcb->waitNode.queue)) return;
    if (pcb->waitNode.next == &pcb->waitNode) return;

    pcb->waitNode.next->prev = pcb->waitNode.prev;
    pcb->waitNode.prev->next = pcb->waitNode.next;
    pcb->waitNode.next = pcb->waitNode.prev = &pcb->waitNode;
    pcb->waitNode.queue = NULL;
}



//---------------------------------------------------------------------------------------------------------
//! Dequeue a process from a its process queue.
//! This function will dequeue a process from its queue, checking to make sure it is not already de-queued.
//! @param  pcb     The @ref ProcessControlBlock_t of the process to dequeue.
//! @see [Lock Ownership Map](ref/OwnershipMap.md)
//! @note        Kernel process
//---------------------------------------------------------------------------------------------------------
static void DequeueProcess(ProcessControlBlock_t *pcb)
{
    if (!pcb->waitNode.queue) return;

    Spinlock_t *lock = &(pcb->waitNode.queue->lock);

    SpinlockLock(lock);
    DequeueProcess_NoLock(pcb);
    if (lock) SpinlockUnlock(lock);
}



//------------------------------------------------------------------------------------------------------
//! Do the actual work to Enqueue a process to a process queue.
//! This function will enqueue a process to a queue, checking to make sure it is already de-queued.
//! @param  q       The @ref ProcQueue_t for the queue on which to place the pcb.
//! @param  pcb     The @ref ProcessControlBlock_t of the process to dequeue.
//! @param  cmp     The @ref ProcessCompare function to use.
//! @see [Lock Ownership Map](ref/OwnershipMap.md)
//! @note        Kernel process
//------------------------------------------------------------------------------------------------------
static void EnqueueProcess_NoLock(ProcQueue_t *q, ProcessControlBlock_t *pcb, ProcessCompare cmp)
{
    volatile WaitQueueNode_t *wrk = q->ring.prev;

    while (wrk != &q->ring) {
        if (cmp(pcb, wrk->pcb)) break;
        wrk = wrk->prev;
    }

    pcb->waitNode.queue = q;
    pcb->waitNode.prev = wrk;
    pcb->waitNode.next = wrk->next;
    wrk->next->prev = &pcb->waitNode;
    wrk->next = &pcb->waitNode;
}



//------------------------------------------------------------------------------------------------------
//! Enqueue a process to a process queue.
//! This function will enqueue a process to a queue, checking to make sure it is already de-queued.
//! @param  q       The @ref ProcQueue_t for the queue on which to place the pcb.
//! @param  pcb     The @ref ProcessControlBlock_t of the process to dequeue.
//! @param  cmp     The @ref ProcessCompare function to use.
//! @see [Lock Ownership Map](ref/OwnershipMap.md)
//! @note        Kernel process
//------------------------------------------------------------------------------------------------------
static void EnqueueProcess(ProcQueue_t *q, ProcessControlBlock_t *pcb, ProcessCompare cmp)
{
    if (pcb->waitNode.next != &pcb->waitNode) DequeueProcess(pcb);      // possible DEADLOCK!!
    if (!q) return;

    SpinlockLock(&q->lock);
    EnqueueProcess_NoLock(q, pcb, cmp);
    SpinlockUnlock(&q->lock);
}



//--------------------------------------------------------------------------------------
//! Initialize the process structures and prepare to task swap.
//! This initialization procedure initializes all the required process structures,
//! allocates frames for the process pointer table, creates the 4 user Idle() processes,
//! initializes the @ref readyQueue and the @ref blockedQueue.
//! @note    Initialization
//--------------------------------------------------------------------------------------
void ProcessInit(void)
{
    extern uint8_t _binary____user_space_bin_idle_bin_start[];


    //-----------------------------------------------------------------------------
    //  This 1 4K page will hold pointers to 512 processes (current OS limit is 64)
    //  A second page will increase that to 1024 processes.
    //-----------------------------------------------------------------------------
    MmuMapPage(PCB_TABLE, PmmAlloc(ORD_4K).physAddr, PTE_KERNEL_DATA);


    //---------------------------------------------------------------------------------
    //  Clear the process table -- no spinlock is needed because the OS is not running.
    //---------------------------------------------------------------------------------
    for (int i = 0; i < MAX_PROCESSES; i ++) processTable.array[i] = NULL;


    //-------------------------------------------------------------------------------
    //  make 4 idle processes -- no spinlock is needed because the OS is not running.
    //-------------------------------------------------------------------------------
    for (int i = 0; i < 4; i ++) {
        nextPid = 0;

        if (processTable.array[0]) kprintf("ERROR: Idle Process PCB entry is initialized; overwriting\n");

        ProcessControlBlock_t *pcb = LaunchUserProgram("idlex", _binary____user_space_bin_idle_bin_start);
        processTable.array[0] = NULL;
        pcb->name[4] = i + '0';
        pcb->core_affinity = i;

        cpu[i].curThread = cpu[i].idleThread = pcb;

        pcb->state = PROCESS_STATE_RUNNING;
    }

    nextPid = 1;


    //---------------------------------------------------------------------------------------
    //  Clear the process table again -- no spinlock is needed because the OS is not running.
    //---------------------------------------------------------------------------------------
    for (int i = 0; i < 4; i ++) processTable.array[i] = NULL;


    readyQueue.ring.pcb = NULL;
    readyQueue.ring.queue = NULL;
    readyQueue.lock.core = -1;
    readyQueue.lock.daif = 0;
    readyQueue.lock.lock = 0;
    readyQueue.lock.name = "readyQueue";
    readyQueue.ring.next = readyQueue.ring.prev = &readyQueue.ring;

    blockedQueue.ring.pcb = NULL;
    blockedQueue.ring.queue = NULL;
    blockedQueue.lock.core = -1;
    blockedQueue.lock.daif = 0;
    blockedQueue.lock.lock = 0;
    blockedQueue.lock.name = "blockedQueue";
    blockedQueue.ring.next = blockedQueue.ring.prev = &blockedQueue.ring;

    delayedQueue.ring.pcb = NULL;
    delayedQueue.ring.queue = NULL;
    delayedQueue.lock.core = -1;
    delayedQueue.lock.daif = 0;
    delayedQueue.lock.lock = 0;
    delayedQueue.lock.name = "delayedQueue";
    delayedQueue.ring.next = delayedQueue.ring.prev = &delayedQueue.ring;

    MemoryVisibilityBarrier();
}



//------------------------------------------------------------------------------------
//! Dump the Process Table.
//! This function dumps the contents of the @ref processTable in the following format:
//! @code
//! PCB Table is located at: 0xffffffc000600000
//!
//! PID     Name                              Pty  Qtm  cpu  stat  quantum
//! -----   --------------------------------  ---  ---  ---  ----  -------
//!     4   Init                               5    4    2   RUN         1
//!     5   Debugger                           5    4    3   RUN         1
//!     6   PrintA                             3    3    1   HLD         0
//! @endcode
//! @see [Lock Ownership Map](ref/OwnershipMap.md)
//! @note        Debugger
//------------------------------------------------------------------------------------
void DumpProcTable(void)
{
    kprintf("#\n");
    kprintf("PCB Table is located at: %p\n", processTable);
    kprintf("The current clock is at %llu\n", ReadCntpCt_EL0());
    kprintf("\n");
    kprintf("PID     Name                              Pty  EL   Qtm  cpu  stat  Tot Qtm  Q  timeout\n");
    kprintf("-----   --------------------------------  ---  --   ---  ---  ----  -------  -  --------------\n");

    SpinlockLock(&processTable.lock);

    for (int i = 0; i < 4; i ++) {
        volatile ProcessControlBlock_t *pcb = cpu[i].idleThread;

        if (pcb->state == PROCESS_STATE_RUNNING) {
            kprintf("%5d\t%-32.32s   %1d    %1d    %1d    %1d   %s  %7d  %c\n",
                    pcb->pid, pcb->name, pcb->priority, pcb->type, pcb->timeSlice, pcb->core_affinity, stsDesc[pcb->state], pcb->runTime,
                    ((pcb->waitNode.next == &(pcb->waitNode)) && (pcb->waitNode.next == &(pcb->waitNode)) ? 'N' : 'Y'));
        } else {
            kprintf("%5d\t%-32.32s   %1d    %1d    %1d        %s  %7d  %c\n",
                    pcb->pid, pcb->name, pcb->priority, pcb->type, pcb->timeSlice, stsDesc[pcb->state], pcb->runTime,
                    ((pcb->waitNode.next != &(pcb->waitNode)) && (pcb->waitNode.next != &(pcb->waitNode)) ? 'Y' : 'N'));
        }
    }

    for (int i = 0; i < MAX_PROCESSES; i ++) {
        volatile ProcessControlBlock_t *pcb = processTable.array[i];

        if (pcb) {
            if (pcb->state == PROCESS_STATE_RUNNING) {
                kprintf("%5d\t%-32.32s   %1d    %1d    %1d    %1d   %s  %7d  %c  %llu\n",
                        pcb->pid, pcb->name, pcb->priority, pcb->type, pcb->timeSlice, pcb->core_affinity,
                        stsDesc[pcb->state], pcb->runTime,
                        ((pcb->waitNode.next == &(pcb->waitNode)) && (pcb->waitNode.next == &(pcb->waitNode)) ? 'N' : 'Y'),
                        pcb->waitTimeout);
            } else {
                kprintf("%5d\t%-32.32s   %1d    %1d    %1d        %s  %7d  %c  %llu\n",
                        pcb->pid, pcb->name, pcb->priority, pcb->type, pcb->timeSlice, stsDesc[pcb->state], pcb->runTime,
                        ((pcb->waitNode.next != &(pcb->waitNode)) && (pcb->waitNode.next != &(pcb->waitNode)) ? 'Y' : 'N'),
                        pcb->waitTimeout);
            }
        }
    }

    kprintf("@");

    SpinlockUnlock(&processTable.lock);
}


//------------------------------------------------------------------------------------------------------
//! Dump the a queue of processes
//! This debug function will dump the list of processes in the a @ref ProcQueue_t in the following format:
//! @code
//! PID     Name                              Pty
//! -----   -------------------------------   ---
//!     7   PrintB                             3
//!     8   PrintC                             3
//!     9   PrintD                             3
//! @endcode
//! @see [Lock Ownership Map](ref/OwnershipMap.md)
//! @note           Debugger
//------------------------------------------------------------------------------------------------------
static void DumpQueue(ProcQueue_t *q)
{
    kprintf("\n");
    kprintf("PID     Name                              Pty    Delay Timeout\n");
    kprintf("-----   -------------------------------   ---  -------------------\n");

    SpinlockLock(&q->lock);

    for (volatile WaitQueueNode_t *wrk = q->ring.next; wrk != &q->ring; wrk = wrk->next) {
        if (wrk->pcb->waitTimeout) {
            kprintf("%5d\t%-32.32s   %d   %19llu\n", wrk->pcb->pid, wrk->pcb->name, wrk->pcb->priority, wrk->pcb->waitTimeout);
        } else {
            kprintf("%5d\t%-32.32s   %d\n", wrk->pcb->pid, wrk->pcb->name, wrk->pcb->priority);
        }
    }

    SpinlockUnlock(&q->lock);
}



//------------------------------------------------------------------------------------------------------
//! Dump the ready queue.
//! This debug function will dump the list of processes in the @ref readyQueue.
//! @note        Debugger
//------------------------------------------------------------------------------------------------------
void DumpReadyQueue(void)
{
    kprintf("The processes Ready to execute are:\n");
    DumpQueue(&readyQueue);
}



//------------------------------------------------------------------------------------------------------
//! Dump the blocked queue.
//! This debug function will dump the list of processes in the @ref blockedQueue.
//! @note        Debugger
//------------------------------------------------------------------------------------------------------
void DumpBlockedQueue(void)
{
    kprintf("The processes Blocked from executing:\n");
    DumpQueue(&blockedQueue);
}



//------------------------------------------------------------------------------------------------------
//! Dump the delayed queue.
//! This debug function will dump the list of processes in the @ref delayedQueue.
//! @note        Debugger
//------------------------------------------------------------------------------------------------------
void DumpDelayedQueue(void)
{
    kprintf("The processes delayed from executing, waiting for a timeout:\n");
    DumpQueue(&delayedQueue);
}



//---------------------------------------------------------------------------------------------
//! Identify a new task to be given control.
//! This function will determine the next process to get some time on the CPU.  It does this by
//! updating @ref curThread to the proper process to get the CPU.
//! @returns    Whether @ref Reschedule was able to obtain the lock and complete selecting
//!             the new process.
//! @retval     true    when the reschedule was successful or a reschedule was not required
//! @retval     false   when the reschedule was not successful and needs a retry
//! @concurrency        `Reschedule()` will:
//!                     * Call EnqueueProcess() for readyQueue (1)
//!                     * Try `delayedQueue.lock` (2)
//!                     * Release `delayedQueue.lock` (2)
//!                     * Call EnqueueProcess() for readyQueue (1)
//!                     * Call DequeueProcess() for readyQueue (1)
//!                     At no time are multiple locks held
//---------------------------------------------------------------------------------------------
bool Reschedule(void)
{
    extern void UartPutC_NoLock(unsigned char);

    MemoryVisibilityBarrier();                  // make sure all updates are visible before reading
    if (unlikely(!scheduleEnable)) return false;

    struct PerCpuData_t *core = &(cpu[GetCpuCore()]);
    ProcessControlBlock_t *pcb = core->curThread;

    assert_msg((core->curThread != NULL), "Current Process is NULL");

    if (unlikely(core->needResched)) {
        if (unlikely(core->noResched)) goto exit;

        switch(pcb->state) {
        case PROCESS_STATE_READY:
        case PROCESS_STATE_RUNNING:

            pcb->state = PROCESS_STATE_READY;
            if (pcb != core->idleThread) EnqueueProcess(&readyQueue, pcb, CmpPty);
            break;

        case PROCESS_STATE_TERMINATING:
            pcb->state = PROCESS_STATE_TERMINATED;
            // fall through

        case PROCESS_STATE_BLOCKED:
        case PROCESS_STATE_HELD:
        case PROCESS_STATE_TERMINATED:
        case PROCESS_STATE_ZOMBIE:
        case PROCESS_STATE_DELAY:
        case PROCESS_STATE_WAITING:
            break;

        case PROCESS_STATE_CLEANED:
            SavePanicEl1("Running process is noted as already CLEANED\n");

        case PROCESS_STATE_STARTING:
            SavePanicEl1("Running process is noted as STARTING\n");

        default:
            SavePanicEl1("Reschedule not aware of state\n");
        }

        if (core->idle) {
            core->curThread = core->idleThread;
            goto exit;
        }

        //  Ready anything which has a timeout that has expired
        if (!SpinlockTry(&delayedQueue.lock)) goto next;

        volatile WaitQueueNode_t *dly = delayedQueue.ring.next;
        uint64_t cnt = ReadCntpCt_EL0();

        while (dly != &(delayedQueue.ring) && core->insert < MAX_TEMP_QUEUE) {
            volatile WaitQueueNode_t *wrk = dly->next;          // needed to get the next node, even when moving

            assert_msg(dly->pcb != NULL, "NULL PCB pointer");
            assert_msg(dly->pcb->state == PROCESS_STATE_DELAY, "Delayed process does not have correct state");
            assert_msg(dly->pcb->state == PROCESS_STATE_DELAY, stsDesc[dly->pcb->state]);

            if (dly->pcb != NULL && dly->pcb->state == PROCESS_STATE_DELAY) {
                if (dly->pcb->waitTimeout > cnt) break;
                if (dly->pcb->waitTimeout != 0 && dly->pcb->waitTimeout <= cnt) {
                    dly->pcb->waitTimeout = 0;
                    DequeueProcess_NoLock(dly->pcb);                // dequeue the process
                    core->tempQ[core->insert ++] = dly->pcb;        // place this on a temp queue
                }
            }

            dly = wrk;
        }

        SpinlockUnlock(&delayedQueue.lock);


        for (int x = 0; x < core->insert; x ++) {
            core->tempQ[x]->state = PROCESS_STATE_READY;
            EnqueueProcess(&readyQueue, core->tempQ[x], CmpPty);
            core->tempQ[x] = 0;                     // reset the pcb address for this index
        }

        core->insert = 0;                           // reset the index

next:
        //  Select the next process needing to run based on priority
        SpinlockLock(&readyQueue.lock);
        if (likely(!QueueEmpty_NoLock(&readyQueue))) {
            core->curThread = readyQueue.ring.next->pcb;
            DequeueProcess_NoLock(core->curThread);
        } else {
            core->curThread = core->idleThread;
        }
        SpinlockUnlock(&readyQueue.lock);

exit:
        core->curThread->state = PROCESS_STATE_RUNNING;
        core->curThread->core_affinity = core->coreId;

        assert_msg((core->curThread != NULL), "New Process is NULL");

        core->needResched = false;
        while (core->curThread->timeSlice <= 0) core->curThread->timeSlice += core->curThread->priority;

        return true;
    }

    return true;        // though technically no rescheudle occurred, it was not needed either.
}



//----------------------------------------------------------------------------------------------
//! Create a new Process in the @ref PROCESS_STATE_STARTING status.
//! Creates a nre process, adding it to the @ref processTable in the @ref PROCESS_STATE_STARTING
//! status.  All of the register values in @ref ProcessControlBlock_t will be set to 0.
//! @see [Lock Ownership Map](ref/OwnershipMap.md)
//! @note        Kernel Process
//----------------------------------------------------------------------------------------------
ProcessControlBlock_t *CreateProcess(const char *name, void (*entry)(void), ProcessType_t type, ProcessPty_t pty, addr64_t ttbr0)
{
    ProcessControlBlock_t *rv = HeapAlloc(sizeof(ProcessControlBlock_t), false);

    if (!rv) SavePanicEl1("Out of memory creating a process");

    strcpy(rv->name, name);     // if overflows by a little, it can be covered up below

    rv->context.x0  = 0x0000000000000000;
    rv->context.x1  = 0x1111111111111111;
    rv->context.x2  = 0x2222222222222222;
    rv->context.x3  = 0x3333333333333333;
    rv->context.x4  = 0x4444444444444444;
    rv->context.x5  = 0x5555555555555555;
    rv->context.x6  = 0x6666666666666666;
    rv->context.x7  = 0x7777777777777777;
    rv->context.x8  = 0x8888888888888888;
    rv->context.x9  = 0x9999999999999999;
    rv->context.x10 = 0xaaaaaaaaaaaaaaaa;
    rv->context.x11 = 0xbbbbbbbbbbbbbbbb;
    rv->context.x12 = 0xcccccccccccccccc;
    rv->context.x13 = 0xdddddddddddddddd;
    rv->context.x14 = 0xeeeeeeeeeeeeeeee;
    rv->context.x15 = 0xffffffffffffffff;
    rv->context.x16 = 0x0101010101010101;
    rv->context.x17 = 0x2323232323232323;
    rv->context.x18 = 0x4545454545454545;
    rv->context.x19 = 0x6767676767676767;
    rv->context.x20 = 0x8989898989898989;
    rv->context.x21 = 0xabababababababab;
    rv->context.x22 = 0xcdcdcdcdcdcdcdcd;
    rv->context.x23 = 0xefefefefefefefef;
    rv->context.x24 = 0x1212121212121212;
    rv->context.x25 = 0x3434343434343434;
    rv->context.x26 = 0x5656565656565656;
    rv->context.x27 = 0x7878787878787878;
    rv->context.x28 = 0x9a9a9a9a9a9a9a9a;
    rv->context.x29 = 0xbcbcbcbcbcbcbcbc;
    rv->context.x30 = 0xdededededededede;

    rv->kernelStackBase = (addr64_t)(AllocateKernelStack());
    rv->context.sp_el1 = rv->kernelStackBase - 32;    // leave room for the 4 registers
    rv->context.elr_el1 = (addr64_t)entry;

    SpinlockLock(&pidLock);
    rv->pid = nextPid ++;
    SpinlockUnlock(&pidLock);

    ProcessControlBlock_t *parent = CurrentProcess();
    rv->parentPid = parent != NULL ?  parent->pid : 0;

    rv->state = PROCESS_STATE_STARTING;
    rv->exitStatus = 0;
    rv->type = type;
    rv->priority = pty;
    rv->timeSlice = pty;
    rv->core_affinity = 0;
    rv->runTime = 0;
    rv->waitResource = NULL;
    rv->waitNode.next = rv->waitNode.prev = &(rv->waitNode);
    rv->waitNode.queue = NULL;
    rv->waitNode.pcb = rv;
    rv->waitTimeout= 0;

    rv->lock.lock = 0;
    rv->lock.core = -1;
    rv->lock.daif = 0;
    rv->lock.rank = 88;
    rv->lock.name = rv->name;

    rv->lockStack.locksHeld = 0;
    for (int i = 0; i < MAX_LOCK; i ++) rv->lockStack.stack[i] = NULL;

    if (type == PROCESS_TYPE_USER) {
        rv->context.ttbr0_el1 = ttbr0 | 1;
        rv->userStackBase = USER_INITIAL_SP - (USER_MAX_STACK_FRAMES * 4096);
        rv->context.sp_el0 = USER_INITIAL_SP;
        rv->context.spsr_el1 = 0x0;

        for (int i = 0; i < USER_MAX_STACK_FRAMES; i ++) {
            MmuMapUserPage(ttbr0, USER_INITIAL_SP - ((i + 1) * 4096), PmmAlloc(ORD_4K).physAddr, PTE_USER_DATA);
        }
    } else {
        rv->context.ttbr0_el1 = 0;
        rv->userStackBase = rv->context.sp_el0 = 0;
        rv->context.spsr_el1 = 0x5;
    }


    // -- add this process to the to the global table
    SpinlockLock(&processTable.lock);

    for (int i = 0; i < MAX_PROCESSES; i ++) {
        if (processTable.array[i] == NULL) {
            processTable.array[i] = rv;
            goto exit;
        }
    }

    HeapFree(rv);
    rv = NULL;

exit:
    SpinlockUnlock(&processTable.lock);
//    DumpProcTable();

    return rv;
}



//------------------------------------------------------------------------------------------------
//! Ready a process to run.
//! This function will move a @ref ProcessControlBlock_t entry from whatever queue it might be in
//! to the @ref readyQueue.
//! @param  pcb     The process to move to the @ref readyQueue
//! @return         The value passed in the pcb parameter
//! @see [Lock Ownership Map](ref/OwnershipMap.md)
//! @note        Kernel Process
//------------------------------------------------------------------------------------------------
ProcessControlBlock_t *ReadyProcess(ProcessControlBlock_t *pcb)
{
    if (unlikely(!pcb)) return NULL;

    pcb->state = PROCESS_STATE_READY;
    EnqueueProcess(&readyQueue, pcb, CmpPty);

    return pcb;
}



//--------------------------------------------------------------------------------------------------------
//! Delay a process
//! This function will move a @ref ProcessControlBlock_t entry from running to the proper queue.
//! @param  state   The new state of the process after this call
//! @param  q       The queue on which to place the process; if NULL, do not queue the process
//! @param  cmp     The compare function used to determine queue order
//! @see [Lock Ownership Map](ref/OwnershipMap.md)
//! @note           Kernel Process
//--------------------------------------------------------------------------------------------------------
void DoBlockProcess(ProcessState_t state, ProcQueue_t *q, ProcessCompare cmp)
{
    if ((state == PROCESS_STATE_READY) || (state == PROCESS_STATE_RUNNING) || (state == PROCESS_STATE_STARTING)) {
        return;
    }

    ProcessControlBlock_t *pcb = CurrentProcess();

    //  here are some sanity checks while I am debugging
    if (pcb == cpu[GetCpuCore()].idleThread) SavePanicEl1("DoBlockProcess(); trying to block the idle thread");
    if (pcb->waitNode.next != &pcb->waitNode) {
        kprintf("\nDoBlockProcess(): running process %32s is on a queue\n\n", pcb->name);

        bool onQ = pcb->waitNode.next != &(pcb->waitNode);
        uint32_t pid = pcb->pid;

        kprintf("Dumping Process %-8d on core %d\n", pid, GetCpuCore());
        kprintf("------------------------\n");
        kprintf("PID . . . . . . . : %d\n", pcb->pid);
        kprintf("Name  . . . . . . : %-32s\n", pcb->name);
        kprintf("State . . . . . . : %s\n", stsDesc[pcb->state]);
        kprintf("Wait Timeout  . . : %llu\n", pcb->waitTimeout);
        kprintf("On Queue? . . . . : %s\n", onQ ? "yes" : "no");

        if (onQ) {
            if (pcb->waitNode.queue == &readyQueue) {
                kprintf("   Ready Queue\n");
                goto more;
            } else if (pcb->waitNode.queue == &blockedQueue) {
                kprintf("   Blocked Queue\n");
                goto more;
            } else if (pcb->waitNode.queue == &delayedQueue) {
                kprintf("   Delayed Queue\n");
                goto more;
            }

            kprintf("   Unknown\n");
        }

more:
        kprintf("PCB correct?  . . : %s\n", pcb->waitNode.pcb == pcb ? "yes" : "no");

        SavePanicEl1("DoBlockProcess(): running process is on a queue");
    }

    if (pcb->state != PROCESS_STATE_RUNNING) {
        char buf[1024];
        sprintf(buf, "DoBlockProcess(): process is not in the running state: %s", stsDesc[pcb->state]);
        SavePanicEl1(buf);
    }

    pcb->state = state;
    MemoryVisibilityBarrier();

    if (q) {
        SpinlockLock(&q->lock);
        EnqueueProcess_NoLock(q, pcb, cmp);
        CurrentProcess()->daif = SpinlockUnlockNoRestore(&q->lock);
    }

    SaveYieldEl1();                 // if we are ending a process, this will be the last thing done here

    if (q) RestoreIRQ(CurrentProcess()->daif);
}



//--------------------------------------------------------------------------------------------------------
//! Get the @ref ProcessControlBlock_t structure for a pid
//! This function will search for and obtain the @ref ProcessControlBlock_t structure for the pid
//! provided in the parameter.  If none is found `NULL` is returned.
//! @param  pid     The PID for which to find its @ref ProcessControlBlock_t.
//! @returns        The associated @ref ProcessControlBlock_t for the pid.
//! @retval     NULL    when the pid is not found.
//! @see [Lock Ownership Map](ref/OwnershipMap.md)
//--------------------------------------------------------------------------------------------------------
volatile ProcessControlBlock_t *ProcessGetPcb(uint32_t pid)
{
    volatile ProcessControlBlock_t *rv = NULL;

    if (pid == 0) return cpu[GetCpuCore()].idleThread;

    SpinlockLock(&processTable.lock);

    // -- add this process to the to the global table
    for (int i = 0; i < MAX_PROCESSES; i ++) {
        if (processTable.array[i] == NULL) continue;
        if (processTable.array[i]->pid == pid) {
            rv = processTable.array[i];
            break;
        }
    }

    SpinlockUnlock(&processTable.lock);

    return rv;
}



//-------------------------------------------------------------------------
//! Move any child processes from the terminating process to its parent.
//! This function will re-home any ending processes to its parent, or idle.
//-------------------------------------------------------------------------
void ProcessChildRehome(volatile ProcessControlBlock_t *pcb)
{
    SpinlockLock(&processTable.lock);

    for (int i = 0; i < MAX_PROCESSES; i ++) {
        if (processTable.array[i] != NULL) {
            ProcessControlBlock_t *child = (ProcessControlBlock_t *)processTable.array[i];

            SpinlockUnlock(&processTable.lock);
            SpinlockLock(&child->lock);

            if (child->parentPid == pcb->pid) {
                child->parentPid = pcb->parentPid;
            }

            SpinlockUnlock(&child->lock);
            SpinlockLock(&processTable.lock);
        }
    }

    SpinlockUnlock(&processTable.lock);
}



//-------------------------------------------------------------------------------------------
//! Kill a process by its PID.
//! Given a PID, kill the process.  If the PID it not valid, do nothing.  If the PID is self,
//! simply end.
//! @param      pid     The PID of the process to kill.
//-------------------------------------------------------------------------------------------
void ProcessKillPid(uint32_t pid)
{
    if (pid == 0) return;        // protect the idle processes
    ProcessControlBlock_t *pcb = (ProcessControlBlock_t *)ProcessGetPcb(pid);
    if (!pcb) return;

    ProcessChildRehome(pcb);

    if (pcb == CurrentProcess()) {
        DisableIRQ();
        cpu[GetCpuCore()].needResched = true;
        pcb->state = PROCESS_STATE_TERMINATING;
        SaveYieldEl1();         // will never return from here
    }


    //! @todo this is a bug (#835) and will need to be fixed.
    BreakCores();
    DequeueProcess(pcb);
    pcb->state = PROCESS_STATE_TERMINATING;
    ResumeCores();
}



//---------------------------------------------------------------------------------------------
//! Deallocate and destroy an ended process.
//! This function will deallocate all resources for a terminated process.  This will start with
//! releasing all held locks.  All of the TTBR0 is deallocated as well.
//! @param      _pcb     The process which is terminated
//---------------------------------------------------------------------------------------------
void ProcessDestroy(volatile ProcessControlBlock_t *_pcb)
{
    ProcessControlBlock_t *pcb = (ProcessControlBlock_t *)_pcb;

    kprintf("Reaping %s\n", pcb->name);

    SpinlockLock(&pcb->lock);

    // -- first, relase all locks held by this process
    for (int i = 0; i < pcb->lockStack.locksHeld; i ++) {
        pcb->lockStack.stack[i]->daif = 0;
        pcb->lockStack.stack[i]->core = -1;
        pcb->lockStack.stack[i]->lock = 0;

        MemoryVisibilityBarrier();
    }


    ProcessControlBlock_t *parent = (ProcessControlBlock_t *)ProcessGetPcb(pcb->parentPid);


    // perform user-space cleanup
    if (pcb->type == PROCESS_TYPE_USER && pcb->context.ttbr0_el1 != 0) {
        MmuUnmapUserMemorySpace(pcb->context.ttbr0_el1);
    }


    FreeKernelStack((void *)pcb->kernelStackBase);


    pcb->state = PROCESS_STATE_CLEANED;


    SpinlockUnlock(&pcb->lock);

    if (parent->state == PROCESS_STATE_WAITING) ReadyProcess(parent);
}



//-----------------------------------------------------------------------------------------------
//! Walk the @ref processTable to reclaim any resources from Terminated/Zombied Processes.
//! This function's purpose is to clean up after terminated processes (since a terminated process
//! cannot do this for itself by definition).  It will spend most of its time sleeping, but
//! will wake up periodically to check for things to do.  This is a kernel process which will
//! run at a LOW priority.
//! Since this process runs a a low priority, it may be starved for some time.  If it does
//! work in a single iteration, it will start over again and check for more (since the system
//! is likely busy).  However, if nothing happens in a single iteration it will sleep for 10
//! seconds before waking again.
//! @todo       Later, a message from one process to this one  will be leveraged to wake
//!             this process up.
//-----------------------------------------------------------------------------------------------
void ProcessReaper(void)
{
    while (true) {
        bool didSomething = false;


        SpinlockLock(&processTable.lock);

        for (int i = 0; i < MAX_PROCESSES; i ++) {
            if (processTable.array[i] != NULL) {
                volatile ProcessControlBlock_t *pcb = processTable.array[i];

                if (pcb->state == PROCESS_STATE_TERMINATED || pcb->state == PROCESS_STATE_ZOMBIE) {
                    didSomething = true;

                    // release the lock on the table while we destroy this process
                    SpinlockUnlock(&processTable.lock);
                    ProcessDestroy(pcb);
                    SpinlockLock(&processTable.lock);
                }
            }
        }

        SpinlockUnlock(&processTable.lock);


        if (!didSomething) {
            DelayMs(1000);
        }
    }
}



//--------------------------------------------------------------------------------------------------------
//! Quit the current process running.
//! This function will move a @ref ProcessControlBlock_t entry from running and leave it removed from any
//! queue.  The process must be the currently running process.
//! @see [Lock Ownership Map](ref/OwnershipMap.md)
//! @note           Kernel Process
//--------------------------------------------------------------------------------------------------------
void EndProcess(int status)
{
    ProcessControlBlock_t *pcb = CurrentProcess();

    ProcessChildRehome(pcb);

    pcb->exitStatus = status & 0xff;
    pcb->state = PROCESS_STATE_TERMINATING;
    SaveYieldEl1();         // does not return
}



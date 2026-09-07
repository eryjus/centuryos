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


//-----------------------------------------------------------------------------------------------------------
//! Global process table.
//! This table holds all the process in the system.  The hard limit for the number of processes is 1024.
//! Currently, the OS is limited to 64.
//! @note The @ref processTable variable is an array, but is mapped into virtual memory directly.  Therefore,
//!       this pointer is really an array of pointers (each element will be allocated from the kernel heap).
//! @see    ProcessInit()
//! @note   Guarded by @ref schedulerLock   @ref schedulerLock must be held to access
//-----------------------------------------------------------------------------------------------------------
volatile ProcessControlBlock_t * *processTable = (volatile ProcessControlBlock_t * *)PCB_TABLE;



//-----------------------------------------------------------------------------------------------------------
//! Global Scheduler Lock.
//! This lock is used to loch the scheduler structures so that things can be manipulated by 1 core at a time.
//! It will eventually be replaced with more granular locks at a later time.
//-----------------------------------------------------------------------------------------------------------
Spinlock_t schedulerLock = { 0, -1, 0 };



//-----------------------------------------------------------------------------------------------------------------
//! Global scheduler enable.
//! When @ref scheduleEnable is `true` the schedule is allowed to change tasks, otherwise the scheduler is disabled
//-----------------------------------------------------------------------------------------------------------------
volatile bool scheduleEnable = false;



//---------------------------------------------------------------------------
//! Status descriptions.
//! Thse descriptions are used to output the status to the debugger interface
//---------------------------------------------------------------------------
static const char *stsDesc[] = {
    "TERM",     // Terminated (including self-terminated)
    "RDY ",     // Ready to CPU time
    "RUN ",     // Currently running on the CPU
    "WAIT",     // Blocked and waiting for an event
    "STR ",     // This process is being started
    "ZMB ",     // Died for some reason (likely a fault of some kind) and waiting to be cleaned up
    "HLD ",     // Explicitly held to keep from getting CPU time
    "DLYW",     // A process delayed from execution for some period of time
};



//---------------------------------------------------------------------------------------------------------------
//! This structure will be a queue of processes.
//! This queue is used in several places, such as a list of process ready to get CPU time and a list of processes
//! which are blocked.
//! @note       Guarded by @ref schedulerLock
//---------------------------------------------------------------------------------------------------------------
typedef struct ProcQueue_t {
    WaitQueueNode_t ring;
} ProcQueue_t;



//----------------------------------------------------------------------------------------------------------------
//! The list of processes ready to get CPU time.
//! This is the list of proceses ready to get CPU time.  During initialilzation, this queue will be set up so that
//! @ref ProcQueue_t.ring is `NULL` and in @ref ProcQueue_t.ring the @ref WaitQueueNode_t.prev and
//! @ref WaitQueueNode_t.next members point to @ref ProcQueue_t.ring.
//! @see ProcessInit().
//! @note       Guarded by @ref schedulerLock
//----------------------------------------------------------------------------------------------------------------
ProcQueue_t readyQueue;



//---------------------------------------------------------------------------------------------------------------------------
//! The list of processes blocked from geting CPU time.
//! This is the list of proceses blocked from getting CPU time.  During initialilzation, this queue will be set up so that
//! @ref ProcQueue_t.ring is `NULL` and in @ref ProcQueue_t.ring the @ref WaitQueueNode_t.prev and
//! @ref WaitQueueNode_t.next members point to @ref ProcQueue_t.ring.
//! @see ProcessInit().
//! @note       Guarded by @ref schedulerLock
//---------------------------------------------------------------------------------------------------------------------------
ProcQueue_t blockedQueue;



//-------------------------------------------------------------------------------------------------------------------
//! This is the idle process.
//! The @ref Idle() processes exists to give the CPU something to do when there is nothing else looking for CPU time.
//! Its intent is to give the CPU a break using the `wfe` nmemonic, which I believe is intended to give the CPU a
//! chance to enter a low power state.
//! @note    Kernel process
//-------------------------------------------------------------------------------------------------------------------
static void Idle(void)
{
    while (true) {
        __asm__ volatile("wfe" ::: "memory" );
    }
}




//-------------------------------------------------------------------------------------------------
//! Check if a process queue is empty.
//! @note This struture is protected by @ref schedulerLock; lock must be held to call this function
//! @param   q      The queue to check if empty
//! @return         Whether the queue is empty (`true`) or not (`false`)
//! @note       Caller must hold @ref schedulerLock
//! @note        Kernel process
//-------------------------------------------------------------------------------------------------
static bool QueueEmpty(ProcQueue_t *q)
{
    return (q->ring.next == &(q->ring));
}



//---------------------------------------------------------------------------------------------------------
//! Dequeue a process from a its process queue.
//! This function will dequeue a process from its queue, checking to make sure it is not already de-queued.
//! @note This struture is protected by @ref schedulerLock; lock must be held to call this function
//! @param  pcb     The @ref ProcessControlBlock_t of the process to dequeue.
//! @note       Caller must hold @ref schedulerLock
//! @note        Kernel process
//---------------------------------------------------------------------------------------------------------
static void DequeueProcess(ProcessControlBlock_t *pcb)
{
    // -- sanity check: make sure the pcb is not already dequeued
    if (pcb->waitNode.next == &pcb->waitNode) return;

    pcb->waitNode.next->prev = pcb->waitNode.prev;
    pcb->waitNode.prev->next = pcb->waitNode.next;
    pcb->waitNode.next = pcb->waitNode.prev = &pcb->waitNode;
}



//------------------------------------------------------------------------------------------------------
//! Enqueue a process to a process queue.
//! This function will enqueue a process to a queue, checking to make sure it is already de-queued.
//! @note This struture is protected by @ref schedulerLock; lock must be held to call this function
//! @param  q       The @ref ProcQueue_t for the queue on which to place the pcb.
//! @param  pcb     The @ref ProcessControlBlock_t of the process to dequeue.
//! @note       Caller must hold @ref schedulerLock
//! @note        Kernel process
//------------------------------------------------------------------------------------------------------
static void EnqueueProcess(ProcQueue_t *q, ProcessControlBlock_t *pcb)
{
    assert_msg(schedulerLock.lock != 0, "EnqueueProcess() called without the proper lock held");

    if (pcb->waitNode.next != &pcb->waitNode) DequeueProcess(pcb);

    // -- work backwards on the queue to see if there is one of the same or higher priority
    //    insert this process after that one
    volatile WaitQueueNode_t *wrk = q->ring.prev;
    assert(wrk != NULL);

    while (wrk != &q->ring) {
        if (pcb->priority <= wrk->pcb->priority) break;
        wrk = wrk->prev;
    }

    pcb->waitNode.prev = wrk;
    pcb->waitNode.next = wrk->next;
    wrk->next->prev = &pcb->waitNode;
    wrk->next = &pcb->waitNode;
}



//--------------------------------------------------------------------------------------
//! Initialize the process structures and prepare to task swap.
//! This initialization procedure initializes all the required process structures,
//! allocates frames for the process pointer table, creates the 4 @ref Idle() processes,
//! initializes the @ref readyQueue and the @ref blockedQueue.
//! @note    Initialization
//--------------------------------------------------------------------------------------
void ProcessInit(void)
{
    //------------------------------------------
    //  Set up the spinlock to its initial state
    //------------------------------------------
    schedulerLock.core = -1;
    schedulerLock.daif = 0;
    schedulerLock.lock = 0;



    //-----------------------------------------------------------------------------
    //  This 1 4K page will hold pointers to 512 processes (current OS limit is 64)
    //  A second page will increase that to 1024 processes.
    //-----------------------------------------------------------------------------
    MmuMapPage(PCB_TABLE, PmmAlloc(ORD_4K).frameBlock,
            ((1ull << 54) | (1ull << 10) | (0b11ull << 8) | (0b000ull << 2) | 1ull));


    //-------------------------
    //  Clear the process table
    //-------------------------
    for (int i = 0; i < MAX_PROCESSES; i ++) processTable[i] = NULL;


    //-----------------------
    //  make 4 idle processes
    //-----------------------
    for (int i = 0; i < 4; i ++) {
        if (processTable[i]) kprintf("ERROR: Idle Process PCB entry is initialized; overwriting\n");

        ProcessControlBlock_t *pcb = CreateProcess("idlex", Idle, PROCESS_TYPE_KERNEL, PROCESS_PTY_LOW);
        processTable[0] = NULL;                 // take this process out of the process table
        pcb->name[4] = i + '0';
        pcb->core_affinity = i;

        cpu[i].curThread = cpu[i].idleThread = pcb;

        pcb->state = PROCESS_STATE_RUNNING;
    }


    //-------------------------------
    //  Clear the process table again
    //-------------------------------
    for (int i = 0; i < 4; i ++) processTable[i] = NULL;



    readyQueue.ring.pcb = NULL;
    readyQueue.ring.next = readyQueue.ring.prev = &readyQueue.ring;
    blockedQueue.ring.pcb = NULL;
    blockedQueue.ring.next = blockedQueue.ring.prev = &blockedQueue.ring;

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
//! @note       Obtains @ref schedulerLock
//! @note        Debugger
//------------------------------------------------------------------------------------
void DumpProcTable(void)
{
    kprintf("\n");
    kprintf("PCB Table is located at: %p\n", processTable);
    kprintf("The current clock is at %ld\n", ReadCntpCt_EL0());
    kprintf("\n");
    kprintf("PID     Name                              Pty  Qtm  cpu  stat  quantum  Q  timeout\n");
    kprintf("-----   --------------------------------  ---  ---  ---  ----  -------  -  --------------\n");

    SpinlockLock(&schedulerLock);

    for (int i = 0; i < MAX_PROCESSES; i ++) {
        volatile ProcessControlBlock_t *pcb = processTable[i];

        if (pcb) {
            if (pcb->state == PROCESS_STATE_RUNNING) {
                kprintf("%5d\t%-32.32s   %1d    %1d    %1d   %s  %7d  %c  %14ld\n",
                        pcb->pid, pcb->name, pcb->priority, pcb->timeSlice, pcb->core_affinity,
                        stsDesc[pcb->state], pcb->runTime,
                        ((pcb->waitNode.next == &(pcb->waitNode)) && (pcb->waitNode.next == &(pcb->waitNode)) ? 'N' : 'Y'),
                        pcb->waitTimeout);
            } else {
                kprintf("%5d\t%-32.32s   %1d    %1d        %s  %7d  %c  %14ld\n",
                        pcb->pid, pcb->name, pcb->priority, pcb->timeSlice, stsDesc[pcb->state], pcb->runTime,
                        ((pcb->waitNode.next != &(pcb->waitNode)) && (pcb->waitNode.next != &(pcb->waitNode)) ? 'Y' : 'N'),
                        pcb->waitTimeout);
            }
        }
    }

    for (int i = 0; i < 4; i ++) {
        volatile ProcessControlBlock_t *pcb = cpu[i].idleThread;

        if (pcb->state == PROCESS_STATE_RUNNING) {
            kprintf("%5d\t%-32.32s   %1d    %1d    %1d   %s  %7d  %c\n",
                    pcb->pid, pcb->name, pcb->priority, pcb->timeSlice, pcb->core_affinity, stsDesc[pcb->state], pcb->runTime,
                    ((pcb->waitNode.next == &(pcb->waitNode)) && (pcb->waitNode.next == &(pcb->waitNode)) ? 'N' : 'Y'));
        } else {
            kprintf("%5d\t%-32.32s   %1d    %1d        %s  %7d  %c\n",
                    pcb->pid, pcb->name, pcb->priority, pcb->timeSlice, stsDesc[pcb->state], pcb->runTime,
                    ((pcb->waitNode.next != &(pcb->waitNode)) && (pcb->waitNode.next != &(pcb->waitNode)) ? 'Y' : 'N'));
        }
    }

    SpinlockUnlock(&schedulerLock);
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
//! @note           Obtains @ref schedulerLock
//! @note           Debugger
//------------------------------------------------------------------------------------------------------
static void DumpQueue(ProcQueue_t *q)
{
    kprintf("\n");
    kprintf("PID     Name                              Pty\n");
    kprintf("-----   -------------------------------   ---\n");

    SpinlockLock(&schedulerLock);

    for (volatile WaitQueueNode_t *wrk = q->ring.next; wrk != &q->ring; wrk = wrk->next) {
        kprintf("%5d\t%-32.32s   %d\n", wrk->pcb->pid, wrk->pcb->name, wrk->pcb->priority);
    }

    SpinlockUnlock(&schedulerLock);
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



//---------------------------------------------------------------------------------------------
//! Identify a new task to be given control.
//! This function will determine the next process to get some time on the CPU.  It does this by
//! updating @ref curThread to the proper process to get the CPU.
//! @note       Obtains @ref schedulerLock
//! @note        Interrupt, Kernel Process
//---------------------------------------------------------------------------------------------
void Reschedule(void)
{
    MemoryVisibilityBarrier();                  // make sure all updates are visible before reading
    if (unlikely(!scheduleEnable)) return;

    struct PerCpuData_t *core = &(cpu[GetCpuCore()]);
    ProcessControlBlock_t *pcb = core->curThread;

    assert_msg((core->curThread != NULL), "Current Process is NULL");

    if (unlikely(core->needResched)) {
        if (!SpinlockTry(&schedulerLock)) return;

        switch(pcb->state) {
        case PROCESS_STATE_READY:
        case PROCESS_STATE_RUNNING:
            pcb->state = PROCESS_STATE_READY;
            if (pcb != core->idleThread) EnqueueProcess(&readyQueue, pcb);
            break;

        case PROCESS_STATE_BLOCKED:
        case PROCESS_STATE_HELD:
        case PROCESS_STATE_TERMINATED:
        case PROCESS_STATE_ZOMBIE:
        case PROCESS_STATE_DELAY:
            break;

        case PROCESS_STATE_STARTING:
            SavePanicEl1("Running process is noted as STARTING\n");

        default:
            SavePanicEl1("Reschedule not aware of state\n");
        }

        //  Ready anything which has a timeout that has expired
        volatile WaitQueueNode_t *dly = blockedQueue.ring.next;
        uint64_t cnt = ReadCntpCt_EL0();

        while (dly != &(blockedQueue.ring)) {
            volatile WaitQueueNode_t *wrk = dly->next;            // needed to get the next node, even when moving

            if (dly->pcb != NULL && dly->pcb->state == PROCESS_STATE_DELAY) {
                if (dly->pcb->waitTimeout != 0 && dly->pcb->waitTimeout <= cnt) {
                    dly->pcb->waitTimeout = 0;
                    dly->pcb->state = PROCESS_STATE_READY;
                    EnqueueProcess(&readyQueue, dly->pcb);
                }
            }

            dly = wrk;
        }

        //  Select the next process needing to run based on priority
        if (likely(!QueueEmpty(&readyQueue))) {
            core->curThread = readyQueue.ring.next->pcb;
            DequeueProcess(core->curThread);
        } else {
            core->curThread = core->idleThread;
        }

        core->curThread->state = PROCESS_STATE_RUNNING;
        core->curThread->core_affinity = core->coreId;

        assert_msg((core->curThread != NULL), "New Process is NULL");

        core->needResched = false;
        while (core->curThread->timeSlice <= 0) core->curThread->timeSlice += core->curThread->priority;

        SpinlockUnlock(&schedulerLock);
    }
}



//----------------------------------------------------------------------------------------------
//! Create a new Process in the @ref PROCESS_STATE_STARTING status.
//! Creates a nre process, adding it to the @ref processTable in the @ref PROCESS_STATE_STARTING
//! status.  All of the register values in @ref ProcessControlBlock_t will be set to 0.
//! @note       Obtains @ref schedulerLock
//! @note        Kernel Process
//----------------------------------------------------------------------------------------------
ProcessControlBlock_t *CreateProcess(const char *name, void (*entry)(void), ProcessType_t type, ProcessPty_t pty)
{
    static uint32_t nextPid = 0;

    ProcessControlBlock_t *rv = HeapAlloc(sizeof(ProcessControlBlock_t), false);
//    kprintf("The address of the new PCB for %s is %p (size %x)\n", name, rv, sizeof(ProcessControlBlock_t));
//    kprintf("   The entry point is %p\n", entry);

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

    rv->userStackBase = rv->context.sp_el0 = (type == PROCESS_TYPE_USER ? (addr64_t)AllocateKernelStack() : 0);
    rv->kernelStackBase = rv->context.sp_el1 = ((addr64_t)(AllocateKernelStack())) - 32;    // leave room for the 4 registers
    rv->context.elr_el1 = (addr64_t)entry;
    rv->context.spsr_el1 = (type == PROCESS_TYPE_KERNEL ? 0x5 : 0x0);
    rv->context.ttbr0_el1 = 0;
    rv->pid = nextPid ++;
    rv->state = PROCESS_STATE_STARTING;
    rv->type = type;
    rv->priority = pty;
    rv->timeSlice = pty;
    rv->core_affinity = 0;
    rv->runTime = 0;
    rv->waitResource = NULL;
    rv->waitNode.next = rv->waitNode.prev = &(rv->waitNode);
    rv->waitNode.pcb = rv;
    rv->waitTimeout= 0;

    // -- add this process to the to the global table
    SpinlockLock(&schedulerLock);
    for (int i = 0; i < MAX_PROCESSES; i ++) {
        if (processTable[i] == NULL) {
            processTable[i] = rv;
            goto exit;
        }
    }

    HeapFree(rv);
    rv = NULL;

exit:
    SpinlockUnlock(&schedulerLock);
    return rv;
}



//------------------------------------------------------------------------------------------------
//! Ready a process to run.
//! This function will move a @ref ProcessControlBlock_t entry from whatever queue it might be in
//! to the @ref readyQueue.
//! @param  pcb     The process to move to the @ref readyQueue
//! @return         The value passed in the pcb parameter
//! @note       Obtains @ref schedulerLock
//! @note        Kernel Process
//------------------------------------------------------------------------------------------------
ProcessControlBlock_t *ReadyProcess(ProcessControlBlock_t *pcb)
{
    if (unlikely(!pcb)) return NULL;

    SpinlockLock(&schedulerLock);

    pcb->state = PROCESS_STATE_READY;
    EnqueueProcess(&readyQueue, pcb);

    SpinlockUnlock(&schedulerLock);

    return pcb;
}



//--------------------------------------------------------------------------------------------------------
//! Block a process from running.
//! This function will move a @ref ProcessControlBlock_t entry from running to the @ref blockedQueue.  The
//! process must be the currently running process.
//! @param  state   The new state of the process after this call
//! @note           Obtains @ref schedulerLock
//! @note           Kernel Process
//--------------------------------------------------------------------------------------------------------
void BlockProcess(ProcessState_t state)
{
    extern void UartPutC_NoLock(unsigned char c);

    if ((state == PROCESS_STATE_READY) || (state == PROCESS_STATE_RUNNING) || (state == PROCESS_STATE_STARTING)) {
        return;
    }

    SpinlockLock(&schedulerLock);
    ProcessControlBlock_t *pcb = CurrentProcess();

    //  here are some sanity checks while I am debugging
//    if (pcb == cpu[GetCpuCore()].idleThread) SavePanicEl1("BlockProcess(); trying to block the idle thread");
//    if (pcb->waitNode.next != &pcb->waitNode) {
//        SavePanicEl1("BlockProcess(): running process is on a queue");
//    }
//
//    if (pcb->state != PROCESS_STATE_RUNNING) {
//        char buf[1024];
//        sprintf(buf, "BlockProcess(): process is not in the running state: %s", stsDesc[pcb->state]);
//        SavePanicEl1(buf);
//    }

    pcb->state = state;
    EnqueueProcess(&blockedQueue, pcb);
    CurrentProcess()->daif = SpinlockUnlockNoRestore(&schedulerLock);
    SaveYieldEl1();
    RestoreIRQ(CurrentProcess()->daif);
}




//--------------------------------------------------------------------------------------------------------
//! Quit the current process running.
//! This function will move a @ref ProcessControlBlock_t entry from running and leave it removed from any
//! queue.  The process must be the currently running process.
//! @note           Obtains @ref schedulerLock
//! @note           Kernel Process
//--------------------------------------------------------------------------------------------------------
void EndProcess(void)
{
    SpinlockLock(&schedulerLock);
    ProcessControlBlock_t *pcb = CurrentProcess();

    //  here are some sanity checks while I am debugging
    if (pcb == cpu[GetCpuCore()].idleThread) SavePanicEl1("EndProcess(); trying to block the idle thread");
    if (pcb->state != PROCESS_STATE_RUNNING) {
        char buf[1024];
        sprintf(buf, "EndProcess(): process is not in the running state: %s", stsDesc[pcb->state]);
        SavePanicEl1(buf);
    }
    if (pcb->waitNode.next != &pcb->waitNode) SavePanicEl1("EndProcess(): running process is on a queue");

    pcb->state = PROCESS_STATE_TERMINATED;
    DequeueProcess(pcb);            // take this process off any queue
    CurrentProcess()->daif = SpinlockUnlockNoRestore(&schedulerLock);
    SaveYieldEl1();
}




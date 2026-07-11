//===================================================================================================================
//
//  process.c -- The implementation of processes in the kernel
//
//        Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//
//
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2025-Aug-05   (R7)     0.0.0   ADCL  Initial version
//
//===================================================================================================================



#include "kernel.h"


//
// -- Global process table
//    --------------------
ProcessControlBlock_t **processTable = (ProcessControlBlock_t **)PCB_TABLE;



//
//  -- Status descriptions
//     -------------------
static const char *StsDesc[] = {
    "TERM",
    "RDY ",
    "RUN ",
    "WAIT",
    "STR ",
    "ZOM ",
};



//
// -- This structure will be for any process ready to run
//    ---------------------------------------------------
typedef struct ReadyQueue_t {
    Spinlock_t lock;
    WaitQueueNode_t ring;
} ReadyQueue_t;
ReadyQueue_t readyQueue;



//
// -- Check if the ready queue is empty
//    NOTE: caller is required to hold the lock
//    -----------------------------------------
static bool ReadyQueueEmpty(void)
{
    return (readyQueue.ring.next == &readyQueue.ring);
}



//
// -- Dequeue a process
//    NOTE: caller is required to hold the lock
//    -----------------------------------------
static void DequeueProcess(ProcessControlBlock_t *pcb)
{
    assert(pcb != NULL);
    assert(pcb->waitNode.next != NULL);
    assert(pcb->waitNode.prev != NULL);
    assert(pcb->waitNode.next != &pcb->waitNode);
    assert(pcb->waitNode.prev != &pcb->waitNode);

    pcb->waitNode.next->prev = pcb->waitNode.prev;
    pcb->waitNode.prev->next = pcb->waitNode.next;

    pcb->waitNode.next = pcb->waitNode.prev = &pcb->waitNode;
}



//
// -- Enqueue a process
//    NOTE: caller is required to hold the lock
//    -----------------------------------------
static void EnqueueProcess(ProcessControlBlock_t *pcb)
{
    assert(pcb != NULL);
    assert(pcb->waitNode.next != NULL);
    assert(pcb->waitNode.prev != NULL);
    assert(pcb->waitNode.next == &pcb->waitNode);
    assert(pcb->waitNode.prev == &pcb->waitNode);

    pcb->waitNode.next = &readyQueue.ring;
    pcb->waitNode.prev = readyQueue.ring.prev;
    readyQueue.ring.prev->next = &pcb->waitNode;
    readyQueue.ring.prev = &pcb->waitNode;
}



//
// -- Initialize the process tables
//    -----------------------------
void ProcessInit(void)
{
    kprintf("Process Control Block size %d\n", sizeof(ProcessControlBlock_t));

    //
    // -- These 2 4K page will hold 1024 processes (current OS limit is 64)
    //    -----------------------------------------------------------------
    MmuMapPage(PCB_TABLE, PmmAlloc(ORD_4K).pfn,
            ((1ull << 54) | (1ull << 10) | (0b11ull << 8) | (0b000ull << 2) | 1ull));


    //
    // -- Clear the process table
    //    -----------------------
    for (int i = 0; i < MAX_PROCESSES; i ++) processTable[i] = NULL;


    //
    // -- make 4 idle processes
    //    ---------------------
    for (int i = 0; i < 4; i ++) {
        if (processTable[i]) kprintf("ERROR: Idle Process PCB entry is initialized; overwriting\n");

        ProcessControlBlock_t *pcb = processTable[i] = HeapAlloc(sizeof(ProcessControlBlock_t), true);

        kprintf("Process PCB for idle%d is at %p\n", i, pcb);

        pcb->pid = i;
        pcb->state = PROCESS_STATE_RUNNING;
        pcb->type = PROCESS_TYPE_KERNEL;
        pcb->priority = PROCESS_PTY_LOW;
        pcb->core_affinity = i;
        pcb->kernelStackBase = ReadSP();
        pcb->userStackBase = 0;
        pcb->timeSlice = PROCESS_PTY_LOW;
        pcb->runTime = 0;
        pcb->waitResource = NULL;
        pcb->waitNode.pcb = pcb;
        pcb->waitNode.next = pcb->waitNode.prev = NULL;
        pcb->waitTimeout = 0;
        strcpy(pcb->name, "idlex");
        pcb->name[4] = i + '0';

        cpu[i].curThread = pcb;
        cpu[i].idleThread = pcb;
    }

    readyQueue.lock.lock = 0;
    readyQueue.ring.pcb = NULL;
    readyQueue.ring.next = readyQueue.ring.prev = &readyQueue.ring;
}



//
// -- Dump the Process Table
//    ----------------------
void DumpProcTable(void)
{
    kprintf("PCB Table is located at: %p\n", processTable);
    kprintf("\n");
    kprintf("PID     Name                                    Qtm  cpu  stat  quantum\n");
    kprintf("-----   -------------------------------------   ---  ---  ----  -------\n");

    SpinlockLock(&readyQueue.lock);

    for (int i = 0; i < MAX_PROCESSES; i ++) {
        ProcessControlBlock_t *pcb = processTable[i];

        if (pcb) {
            kprintf("%5d\t%-32.32s\t%3d   %d   %s  %7d\n", pcb->pid, pcb->name, pcb->timeSlice, pcb->core_affinity, StsDesc[pcb->state], pcb->runTime);
        }
    }

    SpinlockUnlock(&readyQueue.lock);
}



//
// -- Dump the ready queue
//    --------------------
void DumpReadyQueue(void)
{
    kprintf("The processes Ready to execute are:\n");
    kprintf("\n");
    kprintf("PID     Name\n");
    kprintf("-----   -------------------------------------\n");

    SpinlockLock(&readyQueue.lock);

    for (WaitQueueNode_t *wrk = readyQueue.ring.next; wrk != &readyQueue.ring; wrk = wrk->next) {
        kprintf("%5d\t%-32.32s\n", wrk->pcb->pid, wrk->pcb->name);
    }

    SpinlockUnlock(&readyQueue.lock);
}


//
// -- Identify a new task to be given control
//    ---------------------------------------
void Reschedule(void)
{
    struct PerCpuData_t *core = &(cpu[GetCpuCore()]);

    if (unlikely(core->needResched)) {
        SpinlockLock(&readyQueue.lock);

        core->curThread->timeSlice = 0;

        core->curThread->state = PROCESS_STATE_READY;

        if (likely(core->curThread != core->idleThread)) {
            EnqueueProcess(core->curThread);
        }

        if (unlikely(ReadyQueueEmpty())) {
            core->curThread = core->idleThread;
            goto exit;
        }

        core->curThread = readyQueue.ring.next->pcb;
        core->curThread->core_affinity = GetCpuCore();
        DequeueProcess(core->curThread);

exit:
        core->needResched = false;
        core->curThread->timeSlice += core->curThread->priority;
        core->curThread->state = PROCESS_STATE_RUNNING;
        SpinlockUnlock(&readyQueue.lock);
    }
}



//
// -- Create a new Process on hold; the process MUST be readied to run
//    ----------------------------------------------------------------
ProcessControlBlock_t *CreateProcess(const char *name, void (*entry)(void), ProcessType_t type, ProcessPty_t pty)
{
    static uint32_t nextPid = 5;

    ProcessControlBlock_t *rv = HeapAlloc(sizeof(ProcessControlBlock_t), false);

    if (!rv) Panic("Out of memory creating a process");

    rv->context.x0  = rv->context.x1  = rv->context.x2  = rv->context.x3  = 0;
    rv->context.x4  = rv->context.x5  = rv->context.x6  = rv->context.x7  = 0;
    rv->context.x8  = rv->context.x9  = rv->context.x10 = rv->context.x11 = 0;
    rv->context.x12 = rv->context.x13 = rv->context.x14 = rv->context.x15 = 0;
    rv->context.x16 = rv->context.x17 = rv->context.x18 = rv->context.x19 = 0;
    rv->context.x20 = rv->context.x21 = rv->context.x22 = rv->context.x23 = 0;
    rv->context.x24 = rv->context.x25 = rv->context.x26 = rv->context.x27 = 0;
    rv->context.x28 = rv->context.x29 = rv->context.x30 = 0;

    rv->userStackBase = rv->context.sp_el0 = (type == PROCESS_TYPE_USER ? (addr64_t)AllocateKernelStack() : 0);
    rv->kernelStackBase = rv->context.sp_el1 = ((addr64_t)(AllocateKernelStack())) - 32;    // leave room for the 4 registers
    rv->context.elr_el1 = (addr64_t)entry;
    rv->context.spsr_el1 = (type == PROCESS_TYPE_KERNEL ? 0x5 : 0x0);
    rv->context.ttbr0_el1 = 0;
    rv->pid = nextPid ++;
    rv->state = PROCESS_STATE_STARTING;
    rv->type = type;
    rv->priority = pty;
    rv->timeSlice = 0;
    rv->core_affinity = 0;
    rv->runTime = 0;
    rv->waitResource = NULL;
    rv->waitNode.next = rv->waitNode.prev = &rv->waitNode;
    rv->waitNode.pcb = rv;
    rv->waitTimeout= 0;
    strcpy(rv->name, name);

    // -- add this process to the to the global table
    SpinlockLock(&readyQueue.lock);
    for (int i = 0; i < MAX_PROCESSES; i ++) {
        if (processTable[i] == NULL) {
            processTable[i] = rv;
            goto exit;
        }
    }

exit:
    SpinlockUnlock(&readyQueue.lock);
    return rv;
}




//
// -- Ready a process to run
//    ----------------------
ProcessControlBlock_t *ReadyProcess(ProcessControlBlock_t *pcb)
{
    SpinlockLock(&readyQueue.lock);

    pcb->state = PROCESS_STATE_READY;

    if (pcb->waitNode.next != &pcb->waitNode) {
        DequeueProcess(pcb);
    }

    EnqueueProcess(pcb);

    SpinlockUnlock(&readyQueue.lock);

    return pcb;
}





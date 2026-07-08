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
        pcb->lastRunTime = 0;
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
    kprintf("PID     Name                                    Qtm\n");
    kprintf("-----   -------------------------------------   ---\n");

    for (int i = 0; i < MAX_PROCESSES; i ++) {
        if (processTable[i]) {
            kprintf("%5d\t%-32.32s\t%3d\n", i, processTable[i]->name, processTable[i]->timeSlice);
        }
    }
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

        if (likely(core->curThread != core->idleThread)) {
            EnqueueProcess(core->curThread);
        }

        if (unlikely(ReadyQueueEmpty())) {
            core->curThread = core->idleThread;
            goto exit;
        }

        core->curThread = readyQueue.ring.next->pcb;
        DequeueProcess(core->curThread);

exit:
        core->needResched = false;
        core->curThread->timeSlice += core->curThread->priority;
        SpinlockUnlock(&readyQueue.lock);
    }
}



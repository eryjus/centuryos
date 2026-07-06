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
        pcb->kernel_stack_base = ReadSP();
        pcb->user_stack_base = 0;
        pcb->time_slice = PROCESS_PTY_LOW;
        pcb->last_run_time = 0;
        pcb->wait_resource = NULL;
        pcb->wait_node.pcb = pcb;
        pcb->wait_node.next = pcb->wait_node.prev = NULL;
        pcb->wait_timeout = 0;
        strcpy(pcb->name, "idlex");
        pcb->name[4] = i + '0';

        cpu[i].curThread = pcb;
        cpu[i].idleThread = pcb;
    }
}



//
// -- Dump the Process Table
//    ----------------------
void DumpProcTable(void)
{
    kprintf("PCB Table is located at: %p\n", processTable);
    kprintf("\n");
    kprintf("PID     Name\n");
    kprintf("-----   --------------------------------\n");

    for (int i = 0; i < MAX_PROCESSES; i ++) {
        if (processTable[i]) {
            kprintf("%5d\t%-32.32s\n", i, processTable[i]->name);
        }
    }
}


void Reschedule(void)
{

}



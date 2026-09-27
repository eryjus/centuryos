//===================================================================================================================
//
//! @file   debugger.c      The debugger implementation
//!
//! @copyright          Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//!
//! |    Date     | Tracker | Version | Pgmr | Description                                                      |
//! | ----------- | ------- | ------- | ---- | ---------------------------------------------------------------- |
//! | 2025-Sep-22 |  #638   |  0.0.0  | ADCL | Initial version                                                  |
//
//===================================================================================================================



#include "kernel.h"



//--------------------------------------------------------------------------
//! Define the maximum number of characters which can be in an input string.
//--------------------------------------------------------------------------
#define MAX_DEBUG_INPUT 256



//-------------------------------------------------------------------------------------------
//! The input string buffer.
//! This variable will hold the input string buffer.  Characters will be consumed out of this
//! buffer as commands and options are matched.  It is implemented as a ring buffer.
//-------------------------------------------------------------------------------------------
static char debugInput[MAX_DEBUG_INPUT] = {0};



//----------------------------------------------------------
//! The current read position of the @ref debugInput buffer.
//----------------------------------------------------------
static int readPos = 0;



//-----------------------------------------------------------
//! The current write position of the @ref debugInput buffer.
//-----------------------------------------------------------
static int writePos = 0;



//----------------------------------------------------------------------
//! This is the current token extracted from the @ref debugInput buffer.
//----------------------------------------------------------------------
static char debugToken[20] = {0};



//--------------------------------------------------------------------------------------
//! The current command context.
//! When not at the root of the command tree, this is the context displayed to the user.
//--------------------------------------------------------------------------------------
static char *context = NULL;



//------------------------------------------------------------------------------------
//! The current core being debugged.
//! For some commands in the command tree, the core on which the query will be issues.
//! Not all commands require a core to be specified.  The default is core 0.
//------------------------------------------------------------------------------------
static int core = 0;



//-------------------------------------------------
//! Does the current token match the offered value?
//-------------------------------------------------
#define MATCH(s) (strcmp(debugToken, (s)) == 0)



//
// -- Print a prompt given the context provided
//    -----------------------------------------
static void DebugPrompt(void)
{
    if (context == NULL || context[0] == 0) kprintf(CURSOR_BACK("999") CLEAR_LINE "(%d) > ", core);
    else kprintf(CURSOR_BACK("999") CLEAR_LINE "(%d:%s) > ", core, context);
}



//-----------------------------------------------------------------------------
//! Get a number from the input.
//! Parse and obtain a number from the input, converting it to an integer.  The
//! number may be in decimal, octal, or hexidecmal, following the C conventions
//! for numbering literals.
//! @returns    The number parsed from the input string
//-----------------------------------------------------------------------------
static uint64_t DebugGetNumber(void)
{
    uint64_t rv = 0;
    int base = 10;
    char *ch = debugToken;

    if (*ch == '0' && *(ch + 1) == 'x') {
        base = 16;
        ch += 2;
    } else if (*ch == '0') {
        base = 8;
        ch ++;
    }

    while (*ch) {
        if ((*ch >= '0' && *ch <= '9') || (*ch >= 'a' && *ch <= 'f')) {
            int dig;

            if (*ch >= '0' && *ch <= '9') dig = *ch - '0';
            else dig = *ch - 'a' + 10;

            if (dig >= base) {
                kprintf("Invalid Input: %s\n", debugToken);
                break;
            }

            rv = (rv * base) + dig;
        } else {
            kprintf("Invalid Input: %s\n", debugToken);
            break;
        }

        ch ++;
    }

    return rv;
}



//---------------------------------------------------------------------------------
//! Get input from the user, until white space.
//! Read a string of characters from the UART into the @ref debugInput buffer.
//! This function provides all the necessary interfacing for clean user experience,
//! using ANSI escapt sequences to manage the screen over the UART.  Data is read
//! until the enter key is pressed or until the buffer is within 10 characters of
//! its max.
//---------------------------------------------------------------------------------
static void DebugReadInputLine(void)
{
    while (true) {
        uint8_t ch;
        uart0Driver.Read(&uart0Driver, &ch, 1);

        // -- if an enter is pressed, return so it can be parsed
        if (ch == '\n' || ch == '\r') {
            kprintf("\n");
            return;
        }

        // backspace needs to clear data
        if (ch == 0x7f || ch == 0x07) {
            if (writePos != readPos) {
                kprintf(CURSOR_BACK_1 " " CURSOR_BACK_1);
                if ((-- writePos) < 0) writePos += MAX_DEBUG_INPUT;
                debugInput[writePos] = 0;
            }

            continue;
        }

        // -- other special characters are ignored
        if (ch < ' ' || ch >= 0x80) {
            continue;
        }

        // -- add the character to the input buffer
        debugInput[writePos ++] = ch;
        if (writePos >= MAX_DEBUG_INPUT) writePos -= MAX_DEBUG_INPUT;

        debugInput[writePos] = 0;
        uart0Driver.Write(&uart0Driver, &ch, 1);

        // -- and check if we are approaching the end of the buffer

        int len = writePos - readPos;

        if (len < 0) len += MAX_DEBUG_INPUT;
        if (len > MAX_DEBUG_INPUT - 10) return;
    }
}



//---------------------------------------------------------------------------------
//! Read input until we reach white space.  drop all leading white space
//! Consumes characters from the @ref debugInput buffer into the @ref debugToken
//! buffer.  This function will consume all white space before and after the token.
//---------------------------------------------------------------------------------
static void DebugGetToken(void)
{
    // - reset for the next iteration
    for (int i = 0; i < 20; i ++) debugToken[i] = 0;

    int curPos = 0;

    while (readPos == writePos) {
        DebugPrompt();
        DebugReadInputLine();
    }

    // -- skip all white space
    while (debugInput[readPos] == ' ') {
        debugInput[readPos ++] = 0;

        if (readPos == writePos) {
            return;
        }
    }

    // -- populate the token
    while (debugInput[readPos] != ' ') {
        debugToken[curPos ++] = debugInput[readPos ++];

        if (readPos == writePos) {
            return;
        }
    }

    // -- skip all trailing white space
    while (debugInput[readPos] == ' ') {
        debugInput[readPos ++] = 0;

        if (readPos == writePos) {
            return;
        }
    }

}



// ----------------------------------------------------
//! Output help on the commands available.
//! Prints the main help text to the user via the UART.
// ----------------------------------------------------
static void DebugHelp(void)
{
    kprintf("Debugger Commands:\n");
    kprintf("x               -- exit back 1 level of prompt\n");
    kprintf("help            -- print this help\n");
    kprintf("ping            -- ping a CPU to make sure it is responding\n");
    kprintf("page            -- output the page tables for a given address\n");
    kprintf("core            -- set the core number for peeking\n");
    kprintf("dump            -- dump 4k of memory (physical or virtual)\n");
    kprintf("pmm             -- query the PMM\n");
    kprintf("heap            -- query the heap\n");
    kprintf("mmu             -- query mmu registers\n");
    kprintf("proc            -- query known processes and their states\n");
    kprintf("cpu             -- query the status of the cpu structure\n");
    kprintf("reg             -- query the contents of several registers\n");
    kprintf("brk             -- halt the other cores to only idle processes\n");
    kprintf("run             -- resume halted cores\n");
}



//------------------------------------------------------------------------------
//! Set the core number for peeking.
//! For commands that use the core number to query specific per-core informaion,
//! obtain and set the desired core number.
//------------------------------------------------------------------------------
static void DebugSetCore(void)
{
    context = "core";

    while (true) {
        DebugGetToken();

        if (MATCH("x")) return;

        if (MATCH("help")) {
            kprintf("Enter the core number (0-3) for peek operations\n");
            continue;
        }

        if (MATCH("0") || MATCH("1") || MATCH("2") || MATCH("3")) {
            core = debugToken[0] - '0';

            return;
        } else {
            kprintf("Invalid Input: %s\n", debugToken);
        }
    }
}



//-----------------------------------------------------
//! Ping a CPU.
//! Most trivially ping a core and wait for a response.
//-----------------------------------------------------
static void DebugPing(void)
{
    context = "ping";

    while (true) {
        DebugGetToken();

        if (MATCH("x")) return;

        if (MATCH("help")) {
            kprintf("Enter the core number (0-3) to issue an IPI Ping\n");
            kprintf("    (You cannot ping the current core)\n");

            continue;
        }

        if (MATCH("0") || MATCH("1") || MATCH("2") || MATCH("3")) {
            int target = debugToken[0] - '0';

            if (GetCpuCore() == target) {
                kprintf("Unable to ping myself\n");
                return;
            }

            IpiSend(target, IPI_DEBUG, DBG_PING, 0, 0);

            for (int i = 0; i < 10; i ++) {
                if (!IpiWaitForAck(target, 100)) {
                    kprintf("Response from core %d received within %d ms\n", target, i * 100);
                    return;
                } else {
                    kprintf("%d ms: No response from core %d\n", i * 100, target);
                }
            }

            kprintf("No Response from core %d\n", target);

            return;
        } else {
            kprintf("Invalid Input: %s\n", debugToken);
        }
    }
}



//--------------------------------------------------------------------------------------
//! Dump the page tables for a given address.
//! Given the address provided by the user, walk the page tables and output the mappings
//! for that address.  This is done in a safe manner which will not page fault.
//--------------------------------------------------------------------------------------
static void DebugPage(void)
{
    context = "page";
    addr64_t addr = 0;

    while (true) {
        addr = 0;

        DebugGetToken();

        if (MATCH("x")) return;

        if (MATCH("help")) {
            kprintf("Enter the address for which to walk the page tables\n");
            kprintf("    (This currently will only work for core 3)\n");
            kprintf("    (Only 4K granules are supported; 64K granules will not report properly)\n");
            kprintf("    (Low memory address [below 0xffff_ff80_0000_0000] do not work)\n");

            continue;
        }

        addr = DebugGetNumber();

        uint64_t sz = (ReadTCR_EL1() >> 16) & 0x3f;
        sz = 64 - sz;

        addr64_t kernelStart = 0xffffffffffffffff - (1ul << sz) + 1;

        if (addr < kernelStart) {
            kprintf("The address %p is before the kernel start of %p\n", addr, kernelStart);
            return;
        }

        __asm__ volatile("dsb ishst\n"
                         "tlbi vmalle1is\n"
                         "dsb ish\n"
                         "isb"                  ::: "memory");

        MmuPrintKernelMapping(addr);

        return;
    }
}



//------------------------------------------
//! Output a guaranteed printable character.
//------------------------------------------
#define PRINTABLE(x) (x < 32 || x > 0x7e ? '.' : x)



//----------------------------------------------------------------
//! Dump memory to the console.
//! Given the address provided by the user, dump the memory at the
//! physical or virtual address.
//----------------------------------------------------------------
static void DebugDumpMem(void)
{
    context = "dump";

    while (true) {
        DebugGetToken();

        if (MATCH("x")) return;

        if (MATCH("help")) {
            kprintf("Dump the contents of memory: 'phys' or 'virt'\n");
            kprintf("    The entire page or frame of the memory will be dumped\n");

            continue;
        }

        if (MATCH("virt")) {
            kprintf("This feature is not yet implemented\n");

            continue;
        }

        if (MATCH("phys")) {
            context = "dump-phys";

            while (true) {
                DebugGetToken();

                if (MATCH("x")) break;

                if (MATCH("help")) {
                    kprintf("Enter the physical memory address to dump (0x40000000 max)\n");

                    continue;
                }

                uint64_t addr = DebugGetNumber();

                if (addr > 0x40000000) {
                    kprintf("Invalid Physical address\n");

                    continue;
                }

                // -- start of 4K physical page frame
                addr &= ~0xfff;

                // -- offset to linear mapping
                uint8_t *b = (uint8_t *)PhysicalToVirtual((void *)addr);


                kprintf("Physical Memory Dump:\n");
                kprintf(ATTR_BOLD "      00 01 02 03 04 05 06 07   08 09 0a 0b 0c 0d 0e 0f   |   01234567 89abcdef\n" ATTR_NORMAL);
                kprintf("\n");

                for (int i = 0; i < 0x1000; i += 16) {
                    kprintf("%.3x:  ", i);
                    kprintf("%.2x %.2x %.2x %.2x %.2x %.2x %.2x %.2x   ",
                            b[i +  0], b[i +  1], b[i +  2], b[i +  3], b[i +  4], b[i +  5], b[i +  6], b[i +  7]);
                    kprintf("%.2x %.2x %.2x %.2x %.2x %.2x %.2x %.2x   |   ",
                            b[i +  8], b[i +  9], b[i + 10], b[i + 11], b[i + 12], b[i + 13], b[i + 14], b[i + 15]);


                    kprintf("%c", PRINTABLE(b[i +  0]));
                    kprintf("%c", PRINTABLE(b[i +  1]));
                    kprintf("%c", PRINTABLE(b[i +  2]));
                    kprintf("%c", PRINTABLE(b[i +  3]));
                    kprintf("%c", PRINTABLE(b[i +  4]));
                    kprintf("%c", PRINTABLE(b[i +  5]));
                    kprintf("%c", PRINTABLE(b[i +  6]));
                    kprintf("%c", PRINTABLE(b[i +  7]));
                    kprintf(" %c", PRINTABLE(b[i +  8]));
                    kprintf("%c", PRINTABLE(b[i +  9]));
                    kprintf("%c", PRINTABLE(b[i + 10]));
                    kprintf("%c", PRINTABLE(b[i + 11]));
                    kprintf("%c", PRINTABLE(b[i + 12]));
                    kprintf("%c", PRINTABLE(b[i + 13]));
                    kprintf("%c", PRINTABLE(b[i + 14]));
                    kprintf("%c\n", PRINTABLE(b[i + 15]));
                }

                return;
            }
        }
    }
}
#undef PRINTABLE



//--------------------------------------------------------------------
//! Query the status of the PMM.
//! Dump the critical statistics of the Physical Memory Manager (PMM).
//--------------------------------------------------------------------
static void DebugQueryPmm(void)
{
    context = "pmm";

    while (true) {
        DebugGetToken();

        if (MATCH("x")) return;

        if (MATCH("help")) {
            kprintf("Query the status of the PMM\n");

            continue;
        }

        if (MATCH("stat")) {
            PmmPrintStat();
            return;
        }
    }
}



//--------------------------------------------------
//! Query the status of the kernel heap
//! Dump the critical statistics of the Kernel Heap.
//--------------------------------------------------
static void DebugHeap(void)
{
    context = "heap";

    while (true) {
        DebugGetToken();

        if (MATCH("x")) return;

        if (MATCH("help")) {
            kprintf("Query the status of the kernel heap\n");
            kprintf("   info\n");
            kprintf("   stat\n");

            continue;
        }

        if (MATCH("stat")) {
            kprintf("Check the health of the Heap (no response is clean)\n");
            HeapCheckHealth();
            return;
        }

        if (MATCH("info")) {
            DumpHeapInfo();
            return;
        }
    }
}



//----------------------------------------------------------------------
//! Query the status of the mmu registers
//! Get the contents of and output the meaning of several MMU registers.
//----------------------------------------------------------------------
static void DebugMmu(void)
{
    context = "mmu";

    while (true) {
        DebugGetToken();

        if (MATCH("x")) return;

        if (MATCH("help")) {
            kprintf("Query the status of the mmu registers\n");
            kprintf("   TTBRL0_EL1\n");
            kprintf("   TTBRL1_EL1\n");
            kprintf("   TCR_EL1\n");
            kprintf("   MAIR_EL1\n");

            continue;
        }

        if (MATCH("ttbr0_el1")) {
            kprintf("TTBR0_el1: %p\n", ReadTTBR0_EL1());
            continue;
        }

        if (MATCH("ttbr1_el1")) {
            kprintf("TTBR1_el1: %p\n", ReadTTBR1_EL1());
            continue;
        }

        if (MATCH("tcr_el1")) {
            uint64_t tcr = ReadTCR_EL1();
            kprintf("TCR_EL1: %p\n", tcr);
            kprintf("  IPS (2:0): 0x%x\n", (tcr >> 32) & 0b111);
            kprintf("  TG1 (1:0): 0x%x\n", (tcr >> 30) & 0b11);
            kprintf("  SH1 (1:0): 0x%x\n", (tcr >> 28) & 0b11);
            kprintf("  ORGN1 (1:0): 0x%x\n", (tcr >> 26) & 0b11);
            kprintf("  IRGN1 (1:0): 0x%x\n", (tcr >> 24) & 0b11);
            kprintf("  EPD1 (0): 0x%x\n", (tcr >> 23) & 0b1);
            kprintf("  A1 (0): 0x%x\n", (tcr >> 22) & 0b1);
            kprintf("  T1SZ (5:0): 0x%x\n", (tcr >> 16) & 0b111111);
            kprintf("  TG0 (1:0): 0x%x\n", (tcr >> 14) & 0b11);
            kprintf("  SH0 (1:0): 0x%x\n", (tcr >> 12) & 0b11);
            kprintf("  ORGN0 (1:0): 0x%x\n", (tcr >> 10) & 0b11);
            kprintf("  IRGN0 (1:0): 0x%x\n", (tcr >> 8) & 0b11);
            kprintf("  EPD0 (1:0): 0x%x\n", (tcr >> 7) & 0b1);
            kprintf("  T0SZ (5:0): 0x%x\n", (tcr >> 0) & 0b111111);
            continue;
        }

        if (MATCH("mair_el1")) {
            kprintf("MAIR_EL1: %p\n", ReadMAIR_EL1());
            continue;
        }
    }
}



//-------------------------------------------------------------------------------
//! Query the status of known processes
//! Query the contents of and output the meaning of several process and scheduler
//! structures.
//-------------------------------------------------------------------------------
static void DebugProc(void)
{
    context = "proc";

    while (true) {
        DebugGetToken();

        if (MATCH("x")) return;

        if (MATCH("help")) {
            kprintf("Query the status of know processes\n");
            kprintf("   stat        dump all processes in the process table\n");
            kprintf("   ready       dump the processes in the ready queue\n");
            kprintf("   blocked     dump the processes in the blocked queue\n");
            kprintf("   delayed     dump the processes in teh delayed queue\n");

            continue;
        }

        if (MATCH("stat")) {
            DumpProcTable();
            continue;
        }

        if (MATCH("ready")) {
            DumpReadyQueue();
            continue;
        }

        if (MATCH("blocked")) {
            DumpBlockedQueue();
            continue;
        }

        if (MATCH("delayed")) {
            DumpDelayedQueue();
            continue;
        }
    }
}



//-------------------------------------------------------------
//! Query the status of the CPU structure
//! Read the contents of and output the data contained in the
//! CPU abstraction data structures.  This menu tree is subject
//! to the contents of @ref core.
//-------------------------------------------------------------
static void DebugCpu(void)
{
    context = "cpu";

    while (true) {
        DebugGetToken();

        if (MATCH("x")) return;

        if (MATCH("help")) {
            kprintf("Query the status of the selected cpu structure\n");
            kprintf("   stat\n");
            kprintf("   log\n");

            continue;
        }

        if (MATCH("stat")) {
            int target = core;

            if (GetCpuCore() == target) {
                IpiComm_t *tgt = ipiToCore[GetCpuCore()];
                memcpy(tgt->buffer, &cpu[GetCpuCore()], sizeof(struct PerCpuData_t));
                goto exit;
            }

            IpiSend(target, IPI_DEBUG, DBG_CPU_STATE, 0, 0);

            for (int i = 0; i < 10; i ++) {
                if (!IpiWaitForAck(target, 100)) {
                    goto exit;
                } else {
                    kprintf("%d ms: No response from core %d\n", i * 100, target);
                }
            }

            kprintf("No Response from core %d\n", target);

            continue;
        }


        if (MATCH("log")) {
            PrintLog(core);
            continue;
        }
    }

    //
    // -- dump the contents of the CPU struct
    //    -----------------------------------
exit:
    IpiComm_t *reply = ipiToCore[core];
    kprintf("Per-CPU Data from core %d\n", core);
    kprintf("========================\n");

    struct PerCpuData_t *payload = (struct PerCpuData_t *)reply->buffer;
    kprintf("Core ID............: %d\n", payload->coreId);
    kprintf("Online.............: %s\n", payload->online ? "yes" : "no");
    kprintf("Current Thread name: %-32.32s\n", payload->curThread->name);
    kprintf("Idle Thread name...: %-32.32s\n", payload->idleThread->name);
    kprintf("IRQ Stack..........: %p\n", payload->irqStack);
    kprintf("FIQ Stack..........: %p\n", payload->fiqStack);
    kprintf("Preempt Count......: %d\n", payload->preemptCount);
    kprintf("Needs Reschedule...: %s\n", payload->needResched ? "yes" : "no");
    kprintf("Core Paused?.......: %s\n", payload->idle ? "yes" : "no");
    kprintf("Timer Ticks........: %ld\n", payload->timerTicks);
    kprintf("Current Context....: %d\n", payload->context);
    kprintf("Current Process %s at %p\n", payload->curThread->name, payload->curThread);
    kprintf("Idle Process %s at %p\n", payload->idleThread->name, payload->idleThread);
}



//-----------------------------------------------------------
//! Query the status of the per-core registers
//! Read the contents of and output the data contained in the
//! per-core recisters.  This menu tree is subject
//! to the contents of @ref core.
//-----------------------------------------------------------
static void DebugReg(void)
{
    context = "reg";

    while (true) {
        DebugGetToken();

        if (MATCH("x")) return;

        if (MATCH("help")) {
            kprintf("Query the contents of several pre-core registers\n");
            kprintf("   all\n");

            continue;
        }

        if (MATCH("all")) {
            int target = core;

            if (GetCpuCore() == target) {
                IpiComm_t *tgt = ipiToCore[GetCpuCore()];
                CpuReg_t *reg = (CpuReg_t *)tgt->buffer;
                reg->tpidr_el1 = ReadTPIDR_EL1();
                reg->spsr_el1 = ReadSPSR_EL1();
                goto exit;
            }

            IpiSend(target, IPI_DEBUG, DBG_REG, 0, 0);

            for (int i = 0; i < 10; i ++) {
                if (!IpiWaitForAck(target, 100)) {
                    goto exit;
                } else {
                    kprintf("%d ms: No response from core %d\n", i * 100, target);
                }
            }

            kprintf("No Response from core %d\n", target);

            continue;
        }
    }

    //
    // -- dump the contents of the CPU struct
    //    -----------------------------------
exit:
    IpiComm_t *reply = ipiToCore[core];
    kprintf("Per-CPU Register contents %d\n", core);
    kprintf("===========================\n");

    CpuReg_t *payload = (CpuReg_t *)reply->buffer;
    kprintf("tpidr_el1.......: %p\n", payload->tpidr_el1);
    kprintf("spsr_el1........: %p\n", payload->spsr_el1);
}



//------------------------------------------------------------------
//! Query the contents of the @ref ProcessControlBlock_t structures.
//! Given the PID number provided by the user, get the contents of
//! the @ref ProcessControlBlock_t structure and output the data
//! contained within.
//! @note   The cores need to be stopped to use this feature.
//! @see    BreakCores
//------------------------------------------------------------------
static void DebugPid(void)
{
    context = "pid";

    if (!cpu[GetCpuCore()].noResched) {
        kprintf("Not paused\n");
        return;
    }

    while (true) {
        DebugGetToken();

        if (MATCH("x")) return;

        if (MATCH("help")) {
            kprintf("query the status of a PID\n");

            continue;
        }

        uint64_t pid = 0;
        char *digit = debugToken;
        while (*digit) {
            pid = (pid * 10) + (*digit - '0');
            digit ++;
        }

        volatile ProcessControlBlock_t *pcb = ProcessGetPcb(pid);
        if (pcb == NULL) {
            kprintf("Invalid PID\n");
            continue;
        }

        extern const char *stsDesc[];
        extern ProcQueue_t readyQueue;
        extern ProcQueue_t blockedQueue;
        bool onQ = pcb->waitNode.next != &(pcb->waitNode);

        kprintf("Dumping Process %-8d\n", pid);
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
    }
}



//----------------------------------------------------------------------------
//! Pause the cores from executing code.
//! This will cause the cores to stop executing processes, locking them to the
//! @ref PerCpuData_t::idleThread task or the Debugger.  This will continue
//! until the @ref ResumeCores function is executed.
//----------------------------------------------------------------------------
static void BreakCores(void)
{
    int core = GetCpuCore();
    kprintf("Halting the other cores; mine is %d\n", core);

    cpu[core].noResched = true;

    if (core != 0) {
        cpu[0].idle = true;
        IpiSend(0, IPI_SCHEDULE, 0, 0, NULL);
    }

    if (core != 1) {
        cpu[1].idle = true;
        IpiSend(1, IPI_SCHEDULE, 0, 0, NULL);
    }

    if (core != 2) {
        cpu[2].idle = true;
        IpiSend(2, IPI_SCHEDULE, 0, 0, NULL);
    }

    if (core != 3) {
        cpu[3].idle = true;
        IpiSend(3, IPI_SCHEDULE, 0, 0, NULL);
    }


    IpiWaitForAck(0, 100);
    IpiWaitForAck(1, 100);
    IpiWaitForAck(2, 100);
    IpiWaitForAck(3, 100);


    MemoryVisibilityBarrier();
}



//----------------------------------------------------------------------------
//! Resume the cores executing code.
//! This will cause the cores to resume executing processes.
//! @see    BreakCores
//----------------------------------------------------------------------------
static void ResumeCores(void)
{
    cpu[0].noResched = cpu[0].idle = false;
    cpu[1].noResched = cpu[1].idle = false;
    cpu[2].noResched = cpu[2].idle = false;
    cpu[3].noResched = cpu[3].idle = false;

    MemoryVisibilityBarrier();
}



//--------------------------------------------------------------------------
//! This is the main entry point for the debugger.
//! This is the integrated debugger for Century-OS.  It will be a permanent
//! feature of this build until I have most of the kernel working and I have
//! developed a suitable replacement.
//--------------------------------------------------------------------------
void Debugger(void)
{
    kprintf("Century-OS Integeated Debugger\n");

    while (true) {
        context = NULL;
        DebugGetToken();
        if (debugToken[0] == 0) continue;

        // -- commands to process
        if (MATCH("help"))              DebugHelp();
        else if (MATCH("ping"))         DebugPing();
        else if (MATCH("page"))         DebugPage();
        else if (MATCH("core"))         DebugSetCore();
        else if (MATCH("dump"))         DebugDumpMem();
        else if (MATCH("pmm"))          DebugQueryPmm();
        else if (MATCH("heap"))         DebugHeap();
        else if (MATCH("mmu"))          DebugMmu();
        else if (MATCH("proc"))         DebugProc();
        else if (MATCH("cpu"))          DebugCpu();
        else if (MATCH("reg"))          DebugReg();
        else if (MATCH("panic"))        SavePanicEl1("Debugger Panic");
        else if (MATCH("brk"))          BreakCores();
        else if (MATCH("run"))          ResumeCores();
        else if (MATCH("pid"))          DebugPid();
        else kprintf("Invalid input: %s\n", debugToken);
    }
}



//===================================================================================================================
//
//  debugger.h -- The debugger implementation
//
//        Copyright (c)  2025      -- Adam Clark; See LICENSE.md
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2025-Sep-22   #638     0.0.0   ADCL  Initial version
//
//===================================================================================================================



#include "kernel.h"


#define MAX_DEBUG_INPUT 256

char debugInput[MAX_DEBUG_INPUT] = {0};
int readPos = 0;
int writePos = 0;
char debugToken[20] = {0};
char *context = NULL;
int core = 0;


#define MATCH(s) (strcmp(debugToken, (s)) == 0)


#define DEBUGGER_MEM_0      0xffffffff00800000
#define DEBUGGER_MEM_1      0xffffffff00802000
#define DEBUGGER_MEM_2      0xffffffff00804000
#define DEBUGGER_MEM_3      0xffffffff00806000



//
// -- Print a prompt given the context provided
//    -----------------------------------------
static void DebugPrompt(void)
{
    if (context == NULL || context[0] == 0) kprintf(CURSOR_BACK("999") CLEAR_LINE "(%d) > ", core);
    else kprintf(CURSOR_BACK("999") CLEAR_LINE "(%d:%s) > ", core, context);
}



//
// -- Get a number from the input
//    ---------------------------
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



//
// -- Get input from the user, until white space
//    ------------------------------------------
void DebugReadInputLine(void)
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


//
// -- Read input until we reach white space.  drop all leading white space
//    --------------------------------------------------------------------
void DebugGetToken(void)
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


//
// -- Output help on the commands available
//    -------------------------------------
void DebugHelp(void)
{
    kprintf("Debugger Commands:\n");
    kprintf("x               -- can exit back 1 level of prompt\n");
    kprintf("help            -- print this help\n");
    kprintf("ping            -- ping a CPU to make sure it is responding\n");
    kprintf("page            -- output the page tables for a given address\n");
    kprintf("core            -- set the core number for peeking\n");
    kprintf("dump            -- dump 4k of memory (physical or virtual)\n");
    kprintf("pmm             -- query the PMM\n");
}



//
// -- Set the core number for peeking
//    -------------------------------
void DebugSetCore(void)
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



//
// -- Ping a CPU
//    ----------
void DebugPing(void)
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

            IpiSend(target, IPI_PING, 0, 0);
            IpiWaitForAck(target);

            return;
        } else {
            kprintf("Invalid Input: %s\n", debugToken);
        }
    }
}



//
// -- Dump the page tables for a given address
//    ----------------------------------------
void DebugPage(void)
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

        uint64_t entry;

        kprintf("Page Table Translation for Address: %p\n", addr);
        kprintf("\n");
        kprintf(" Level  | Table Address      | Table Index | Size | Page Frame Addr    | Entry Flags\n");
        kprintf("--------+--------------------+-------------+------+--------------------+--------------------------\n");


        entry = ((uint64_t *)MmuL1Table())[MmuL1Offset(addr)];

        if (entry & 1) {
            if (entry & 2) {
                kprintf(" Table1 | %p |      %d\t   |      | %p |\n", MmuL1Table(), MmuL1Offset(addr), entry & 0xfffffffff000);
            } else {
                kprintf(" Block1 | %p |      %d\t   |  1G  | %p | ", MmuL1Table(), MmuL1Offset(addr), entry & 0xfffffffff000);
                kprintf("%s ", entry & (1ul << 54) ? "XN" : "xn");
                kprintf("%s ", entry & (1ul << 11) ? "g" : "G");
                kprintf("%s ", entry & (1ul << 10) ? "AF" : "af");
                kprintf("SH(%x) ", (entry >> 8) & 3);
                kprintf("Attr(%x) ", (entry >> 2) & 7);
                kprintf("\n");

                kprintf(" Offset | %p\n", addr & 0x3fffffff);

                return;
            }
        } else {
            kprintf("   1    | unmapped! \n");

            return;
        }

        entry = ((uint64_t *)MmuL2Table(addr))[MmuL2Offset(addr)];

        if (entry & 1) {
            if (entry & 2) {
                kprintf(" Table2 | %p |      %d\t   |      | %p |\n", MmuL2Table(addr), MmuL2Offset(addr), entry & 0xfffffffff000);
            } else {
                kprintf(" Block2 | %p |      %d\t   |  2M  | %p | ", MmuL2Table(addr), MmuL2Offset(addr), entry & 0xfffffffff000);
                kprintf("%s ", entry & (1ul << 54) ? "XN" : "xn");
                kprintf("%s ", entry & (1ul << 11) ? "g" : "G");
                kprintf("%s ", entry & (1ul << 10) ? "AF" : "af");
                kprintf("SH(%x) ", (entry >> 8) & 3);
                kprintf("Attr(%x) ", (entry >> 2) & 7);
                kprintf("\n");

                kprintf(" Offset | %p\n", addr & 0x1fffff);

                return;
            }
        } else {
            kprintf("   2    | unmapped! \n");

            return;
        }

        entry = ((uint64_t *)MmuL3Table(addr))[MmuL3Offset(addr)];

        if (entry & 1) {
            kprintf("  Page3 | %p |      %d\t   |  4K  | %p | ", MmuL3Table(addr), MmuL3Offset(addr), entry & 0xfffffffff000);
            kprintf("%s ", entry & (1ul << 54) ? "XN" : "xn");
            kprintf("%s ", entry & (1ul << 11) ? "g" : "G");
            kprintf("%s ", entry & (1ul << 10) ? "AF" : "af");
            kprintf("SH(%x) ", (entry >> 8) & 3);
            kprintf("Attr(%x) ", (entry >> 2) & 7);
            kprintf("\n");

            kprintf(" Offset | %p\n", addr & 0xfff);
        } else {
            kprintf("   3    | unmapped! \n");

            return;
        }

        return;
    }
}




//
// -- Dump memory to the console
//    --------------------------
#define PRINTABLE(x) (x < 32 || x > 0x7e ? '.' : x)
void DebugDumpMem(void)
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



//
// -- query the status of the PMM
//    ---------------------------
void DebugQueryPmm(void)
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



//
// -- This is the main entry point for the debugger
//    ---------------------------------------------
void Debugger(void)
{
    kprintf("Century-OS Integeated Debugger\n");

    MmuMapPage(DEBUGGER_MEM_0, PmmAlloc(0).pfn, ((1ul << 54) | (1 << 10) | (0b11 << 8) | (0b000 << 2) | 3));
    MmuMapPage(DEBUGGER_MEM_1, PmmAlloc(0).pfn, ((1ul << 54) | (1 << 10) | (0b11 << 8) | (0b000 << 2) | 3));
    MmuMapPage(DEBUGGER_MEM_2, PmmAlloc(0).pfn, ((1ul << 54) | (1 << 10) | (0b11 << 8) | (0b000 << 2) | 3));
    MmuMapPage(DEBUGGER_MEM_3, PmmAlloc(0).pfn, ((1ul << 54) | (1 << 10) | (0b11 << 8) | (0b000 << 2) | 3));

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
        else kprintf("Invalid input: %s\n", debugToken);
    }
}



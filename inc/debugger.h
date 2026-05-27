//===================================================================================================================
//
//  debugger.h -- This header contains all of the structures and prototypes for the internal debugger.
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



#define DEBUGGER_MEM_0      0xffffffff00800000
#define DEBUGGER_MEM_1      0xffffffff00802000
#define DEBUGGER_MEM_2      0xffffffff00804000
#define DEBUGGER_MEM_3      0xffffffff00806000



//
// -- This is the main entry point for the debugger
//    ---------------------------------------------
void Debugger(void);




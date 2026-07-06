//===================================================================================================================
//
//  debugger.h -- This header contains all of the structures and prototypes for the internal debugger.
//
//        Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2025-Sep-22   #638     0.0.0   ADCL  Initial version
//
//===================================================================================================================



//
// -- Here are the debugging messages
//    -------------------------------
typedef enum {
    DBG_PING,
    DBG_CPU_STATE,
    DBG_REG,
} DebuggingActions_t;







//
// -- This is the main entry point for the debugger
//    ---------------------------------------------
void Debugger(void);




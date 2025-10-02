//===================================================================================================================
//
//  pmm.h -- This file contains the prototypes for the PMM
//
//        Copyright (c)  2025      -- Adam Clark; See LICENSE.md
//
//  Order Size
//  ----- ----
//    0    4K
//    1    8K
//    2   16K
//    3   32K
//    4   64K
//    5   128K
//    6   256K
//    7   512K
//    8    1M
//    9    2M
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2025-Sep-08   #615     0.0.0   ADCL  Initial version
//
//===================================================================================================================



//
// -- To get the compiler to help, typedef a PageFrameNumber type
//    -----------------------------------------------------------
typedef struct pfn_t {                      // this makes the type stronger to have the compiler help out
    uint32_t pfn;
} pfn_t;



//
// -- function prototypes for interacting with the PMM
//    ------------------------------------------------
void PmmInit(void);
pfn_t PmmAlloc(int order);
void PmmFree(pfn_t pfn, int order);
void PmmPrintStat(void);




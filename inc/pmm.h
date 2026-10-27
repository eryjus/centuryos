//===================================================================================================================
//
//! @file pmm.h This file contains the prototypes for the PMM.
//!
//! @copyright      Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//!
//! @details    Order | Size
//!             ----- | ----
//!               0   |  4K
//!               1   |  8K
//!               2   | 16K
//!               3   | 32K
//!               4   | 64K
//!               5   | 128K
//!               6   | 256K
//!               7   | 512K
//!               8   |  1M
//!               9   |  2M
//!
//!     Date     | Tracker | Version | Pgmr | Description
//!  ----------- | ------- | ------- | ---- | ----------------------------------------------------------------------
//!  2025-Sep-08 |  #615   |  0.0.0  | ADCL | Initial version
//
//===================================================================================================================



//----------------------------------
//! definition of what size we want.
//----------------------------------
typedef enum {
    ORD_4K   = 0,   //!< 4K frame
    ORD_8K   = 1,   //!< 8K frame
    ORD_16K  = 2,   //!< 16K frame
    ORD_32K  = 3,   //!< 32K frame
    ORD_64K  = 4,   //!< 64K frame
    ORD_128K = 5,   //!< 128K frame
    ORD_256K = 6,   //!< 256K frame
    ORD_512K = 7,   //!< 512K frame
    ORD_1M   = 8,   //!< 1M frame
    ORD_2M   = 9,   //!< 2M frame
    ORD_UNK  = -1,  //!< Unknown size
} PmmOrder_t;



//------------------------------------------------------------------------------------------------------------
//! To get the compiler to help, typedef a PageFrameNumber type.
//! This trick will help the compiler enforce static types, making a `uint32_t` type a stronger by wrapping it
//! in a non-trivial type (structure).
//------------------------------------------------------------------------------------------------------------
typedef struct pfn_t {
    uint32_t physAddr;          //!< This is the physical address of the frame block, no shifting!
    PmmOrder_t ord;             //!< The order of this frame block
} pfn_t;



//--------------------------------------------------
//  function prototypes for interacting with the PMM
//--------------------------------------------------
void PmmInit(void);
pfn_t PmmAlloc(PmmOrder_t order);
void PmmFree(pfn_t pfn);
void PmmPrintStat(void);




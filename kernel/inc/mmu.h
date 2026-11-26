//===================================================================================================================
//
//  mmu.h -- This file contains the prototypes for the main kernel MMU interface
//
//        Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2025-Sep-10   #615     0.0.0   ADCL  Initial version
//  2025-Sep-30   #345     0.0.0   ADCL  Add a function to clean up loader low memory
//
//===================================================================================================================




// AttrIndx mapping constants
#define MT_DEVICE_nGnRnE   0   //!< 0x00: Device memory, nGnRnE
#define MT_DEVICE_nGnRE    1   //!< 0x04: Device memory, nGnRE
#define MT_NORMAL_NC       2   //!< 0x44: Normal memory, not cached
#define MT_NORMAL          4   //!< 0xff: Normal memory



// Index values for the MAIR register
#define MT_ATTR_DEVICE_nGnRnE       (0x00ul << (8 * MT_DEVICE_nGnRnE))  //!< Index values for Device memory, nGnRnE
#define MT_ATTR_DEVICE_nGnRE        (0x04ul << (8 * MT_DEVICE_nGnRE))   //!< Index values for Device memory, nGnRE
#define MT_ATTR_NORMAL_NC           (0x44ul << (8 * MT_NORMAL_NC))      //!< Index values for Normal memory, no cache
#define MT_ATTR_NORMAL              (0xfful << (8 * MT_NORMAL))         //!< Index values for Normal memory


// The final MAIR contents, pre-calculated by the compiler
#define MAIR_VALUE  ( (0x00UL << (8*MT_DEVICE_nGnRnE)) | \
                      (0x04UL << (8*MT_DEVICE_nGnRE))  | \
                      (0x44UL << (8*MT_NORMAL_NC))     | \
                      (0xffUL << (8*MT_NORMAL)) )                       //!< The MAIR value whish will be stored


// PTE Page definition flags
#define PTE_BLOCK          (1UL << 0)                                   //!< Page Table Block flags
#define PTE_TABLE          (3UL << 0)                                   //!< Page Table with children
#define PTE_PAGE           (3UL << 0)                                   //!< Page Entry

#define PTE_ATTRINDX(n)    ((n) << 2)                                   //!< Attribute Index into MAIR

#define PTE_NS             (1UL << 5)                                   //!< usually 0 for non-secure

#define PTE_AP_EL1_RW      (0UL << 6)                                   //!< EL1 RW Pages: AP[2:1] = 00
#define PTE_AP_EL0_RW      (1UL << 6)                                   //!< EL0 RW Pages: AP[2:1] = 01
#define PTE_AP_EL1_RO      (2UL << 6)                                   //!< EL1 RO Pages: AP[2:1] = 10
#define PTE_AP_EL0_RO      (3UL << 6)                                   //!< EL0 RO Pages: AP[2:1] = 11

#define PTE_SH_INNER       (3UL << 8)                                   //!< Inner Shareable
#define PTE_AF             (1UL << 10)                                  //!< Access Flag
#define PTE_nG             (1UL << 11)                                  //!< not Global (for user)

#define PTE_PXN            (1UL << 53)                                  //!< Privilege execute never
#define PTE_UXN            (1UL << 54)                                  //!< User execute never



//-----------------------------------
//! Kernel Normal Code (RX, EL1 only)
//-----------------------------------
#define PTE_KERNEL_CODE     (PTE_PAGE | PTE_AF | PTE_SH_INNER | PTE_ATTRINDX(MT_NORMAL) | \
                            PTE_AP_EL1_RO | PTE_UXN)



//------------------------------
//! Kernel Normal Read-Only Data
//------------------------------
#define PTE_KERNEL_RODATA   (PTE_PAGE | PTE_AF | PTE_SH_INNER | PTE_ATTRINDX(MT_NORMAL) | \
                            PTE_AP_EL1_RO | PTE_PXN | PTE_UXN)



//-------------------------------
//! Kernel Normal Read/Write Data
//-------------------------------
#define PTE_KERNEL_DATA     (PTE_PAGE | PTE_AF | PTE_SH_INNER | PTE_ATTRINDX(MT_NORMAL) | \
                            PTE_AP_EL1_RW | PTE_PXN | PTE_UXN)



//----------------------------------------------------
//! Kernel Normal Read/Write Data for a 2MB Page Block
//----------------------------------------------------
#define PTE_KERNEL_DATA_2M  (PTE_BLOCK | PTE_AF | PTE_SH_INNER | PTE_ATTRINDX(MT_NORMAL) | \
                            PTE_AP_EL1_RW | PTE_PXN | PTE_UXN)



//----------------------------------------------------
//! Kernel Normal Read/Write Data for a 1GB Page Block
//----------------------------------------------------
#define PTE_KERNEL_DATA_1G  (PTE_BLOCK | PTE_AF | PTE_SH_INNER | PTE_ATTRINDX(MT_NORMAL) | \
                            PTE_AP_EL1_RW | PTE_PXN | PTE_UXN)



//--------------------------
//! Kernel Device Read/Write
//--------------------------
#define PTE_KERNEL_DEVICE   (PTE_PAGE | PTE_AF | PTE_SH_INNER | PTE_ATTRINDX(MT_DEVICE_nGnRnE) | \
                            PTE_AP_EL1_RW | PTE_PXN | PTE_UXN)



//-----------------------------------------------
//! Kernel Device Read/Write for a 2MB Page Block
//-----------------------------------------------
#define PTE_KERNEL_DEVICE_2M    (PTE_BLOCK | PTE_AF | PTE_SH_INNER | PTE_ATTRINDX(MT_DEVICE_nGnRnE) | \
                                PTE_AP_EL1_RW | PTE_PXN | PTE_UXN)



//---------------------------------
//! User Normal Code (RX, EL0 only)
//---------------------------------
#define PTE_USER_CODE       (PTE_PAGE | PTE_AF | PTE_SH_INNER | PTE_nG | PTE_ATTRINDX(MT_NORMAL) | \
                            PTE_AP_EL0_RO | PTE_PXN)      // UXN = 0



//----------------------------
//! User Normal Read-Only Data
//----------------------------
#define PTE_USER_RODATA     (PTE_PAGE | PTE_AF | PTE_SH_INNER | PTE_nG | PTE_ATTRINDX(MT_NORMAL) | \
                            PTE_AP_EL0_RO | PTE_PXN | PTE_UXN)



//-----------------------------
//! User Normal Read/Write Data
//-----------------------------
#define PTE_USER_DATA       (PTE_PAGE | PTE_AF | PTE_SH_INNER | PTE_nG | PTE_ATTRINDX(MT_NORMAL) | \
                            PTE_AP_EL0_RW | PTE_PXN | PTE_UXN)



//
// -- Map pages or page blocks
//    ------------------------
void MmuMapPage(addr64_t addr, uint64_t loc, uint64_t flags);
void MmuMapPageBlock2M(addr64_t addr, uint64_t loc, uint64_t flags);
void MmuBootCleanup(void);
void MmuUnmapKernelPage(addr64_t addr, bool freeFrame);

void MmuMapUserPage(addr64_t ttbr0, addr64_t addr, uint64_t loc, uint64_t flags);
void MmuPrintUserMapping(addr64_t ttbr0, addr64_t addr);
void MmuUnmapUserMemorySpace(addr64_t ttbr0);


//
// -- physical memory mapping inline functions (caller assumes validity of input addresses)
//    -------------------------------------------------------------------------------------
#define BASE_LINEAR_VIRT_ADDR 0xffffffe800000000
inline addr64_t VirtualToPhysical(void *a) { return ((addr64_t)a - BASE_LINEAR_VIRT_ADDR); }
inline void *PhysicalToVirtual(addr64_t a) { return ((void *)a + BASE_LINEAR_VIRT_ADDR); }



//
// -- helper functions for debugging
//    ------------------------------
void MmuPrintKernelMapping(addr64_t addr);


//
// -- Set the `tcr_el1` register for normal operation
//    -----------------------------------------------
void SetTcr_El1(void);



//===================================================================================================================
//!
//! @file      pmm.c This file implements the CPU Physical Memory Manager (PMM)
//!
//! @copyright      Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//!
//! Define some of the internals needed for the PMM itslef, abtracting it here so that the implementation can
//! change as needed as long as the interface remains the same.
//!
//! This implementation is a buddy implementation.  The max frame block size is set to 2M.  This is set as it
//! is also the largest size of page block that can be mapped without mapping all of address space.
//!
//! With 1GB physical RAM and the minimum allocation being 4K, there are a possible 256K total frames which
//! need to be tracked.  This will be done in a mapped array since this must also be done without using the
//! Heap or PMM to keep track of itself.
//!
//! Looking at this a different way, of those 256K total frames, worst case would be that every other 4K frame
//! was free, meaning I need 128K entries for managing free frames using the current config.
//!
//! Ultimately, the question is whether I can get away without the `PageFrame_t` type which contains information
//! about the type of frame and its status?  Yes.
//!
//! Each free frame will have a structure in the beginning which will manage that block as a free block.
//!
//! |    Date     | Tracker | Version | Pgmr | Description                                                      |
//! | ----------- | ------- | ------- | ---- | ---------------------------------------------------------------- |
//! | 2025-Sep-08 |  #615   |  0.0.0  | ADCL | Initial version                                                  |
//! | 2026-Oct-24 |  #816   |  0.0.0  | ADCL | Rewrite the buddy allocation internal structures                 |
//!
//===================================================================================================================



#include "kernel.h"



//-----------------------------------------------------------------------------------------------------------
// Define some of the internals needed for the PMM itslef, abtracting it here so that the implementation can
// change as needed as long as the interface remains the same.
//-----------------------------------------------------------------------------------------------------------


//--------------------------------------------------------------------------------
//! The max order of PMM frame blocks which can be allocated.
//! This max value results in a frame block size of `4096 << PMM_MAX_ORDER`, or 2M
//--------------------------------------------------------------------------------
#define PMM_MAX_ORDER   9                           // 2M



//-----------------------------------------------
//! The max frame address is 1GB, or `(1 << 30)`.
//! The RPi3b has max physical memory of 1GB.
//-----------------------------------------------
#define PMM_MAX_FRAMES  (1 << 30)                   // 1 GiB / 4 KiB




//---------------------------------------------------------------
//! These flags will be used to manage the PMM Page Frame status.
//! @todo       Are these even used??
//---------------------------------------------------------------
typedef enum {
    PMM_FLAG_UNUSED         = (0),          //!< this structure is not used to represent anything meaningful
    PMM_FLAG_FREE_CLEAN     = (1 << 1),     //!< this page frame is free and the contents cleared
    PMM_FLAG_ALLOCATED      = (1 << 2),     //!< this page frame is allocated
    PMM_FLAG_FREE_DIRTY     = (1 << 3),     //!< this page frame is free, but needs to be cleaned
    PMM_FLAG_CORE_PREALLOC  = (1 << 4),     //!< this page frame is free, but pre-alloc to a core for lock-less ops
} PmmFlags_t;



//------------------------------------------------------------------------------------------
//! These flags will be used to manage the PMM Page Frame Zone (in case I need more than 1).
//! @todo       Are these even used??
//------------------------------------------------------------------------------------------
typedef enum {
    PMM_ZONE_NORMAL         = 0,            //!< this is considered normal memory
    PMM_ZONE_DMA            = 1,            //!< this is considered memory for DMA operations
} PmmZones_t;



//---------------------------------------------------------------------------------------
//! Create a NULL PFN for use in lists.
//! The `NULL_PFN` is used to determine that a PFN does not contain a proper frame block.
//---------------------------------------------------------------------------------------
const pfn_t NULL_PFN = { UINT32_MAX, ORD_UNK };



//-------------------------------------------------------------
//! This structure will keep track of each frame on the system.
//-------------------------------------------------------------
typedef struct PageFrameHeader_t {
    PmmFlags_t flags;                       //!< The flags for the Page Frame
    PmmOrder_t order;                       //!< The order of the page frame
    PmmZones_t zone;                        //!< The zone of the page frame
    pfn_t prev;                             //!< The previous page frame in the list
    pfn_t next;                             //!< The next page frame in the list
} PageFrameHeader_t;



//------------------------------------------
//! This is the structure to manage the PMM.
//------------------------------------------
typedef struct PMM_t {
    Spinlock_t lock;                        //!< lock to protect this structure
    bool initialized;                       //!< is the pmm initialized?
    PageFrameHeader_t **freePageFrames;     //!< This is the array of PageFrame buddies
    pfn_t buddies[PMM_MAX_ORDER + 1];       //!< cleared buddies which are ready to allocate as-is
    pfn_t dirties[PMM_MAX_ORDER + 1];       //!< everything will start here; future task will clear these
} PMM_t;



//---------------------------------------------------------------------------
//! This is the sturcture for the actual PMM.
//! This structure is initialized to all 0 values, and @ref PmmInit() will be
//! used to properly decorate this structure for first usage.
//---------------------------------------------------------------------------
PMM_t pmm = { 0 };



//----------------------------------------------
// Some helper functions for Page Frame Numbers.
//----------------------------------------------


//----------------------------------------------------------
//! Check if the `pfn_t` is a NULL pfn.
//! Check the given pfn number to see if it is the NULL_PFN.
//! @param      pfn         The pfn number to check
//! @returns    Whether the pfn number is the @ref NULL_PFN
//----------------------------------------------------------
inline bool IsNullPfn(pfn_t pfn) { return (pfn.physAddr == NULL_PFN.physAddr); }



//----------------------------------------------------------
//! Check if the `pfn_t` is a free pfn.
//! Check the given pfn number to see if it is free.
//! @param      pfn         The pfn number to check
//! @returns    Whether the pfn number is free
//----------------------------------------------------------
inline bool IsFreePageFrame(pfn_t pfn) {
    uint64_t idx = pfn.physAddr >> 12;
    return (pmm.freePageFrames[idx] != NULL);
}



//--------------------------------------------------------------------------------------------------------
//! Given a `pfn_t` variable, convert this to the `PageFrameHeader_t` structure at the start of the frame.
//! Convert a pfn physical address to the virtual address for that PFN number
//! @param      pfn         The pfn number to convert to a virtual address
//! @returns    The virtual address of the PFN number in physical memory
//! @retval     NULL        When the pfn number is the NULL_PFN
//--------------------------------------------------------------------------------------------------------
inline PageFrameHeader_t *GetPageFrameHdr(pfn_t pfn) {
    if (IsNullPfn(pfn)) return NULL;
    return (PageFrameHeader_t *)PhysicalToVirtual((addr64_t)pfn.physAddr);
}



//------------------------------------------------------------------------
//! Make a `pfn_t` value from the `PageFrameHeader` pointer.
//! Take an address of a frame header and turn that into a PFN structure.
//! @param      frame       The virtual address of the frame header
//! @returns    The PFN number of this address
//! @retval     NULL_PFN    When the frame address is NULL
//------------------------------------------------------------------------
inline pfn_t MakePfn(PageFrameHeader_t *frame) {
    if (frame == NULL) return NULL_PFN;
    pfn_t pfn;
    pfn.physAddr = VirtualToPhysical(frame) & 0xffffffff;
    pfn.ord = frame->order;
    return pfn;
}



//----------------------------------------------------------------------------------
//! Given a PFN number, find its buddy
//! For the PFN provided, find its buddy.  Interestingly, this can be done simply by
//! flipping a single bit in the address, determined by the order number.
//! @param      pfn         The PFN of the frame of which to find its buddy
//! @returns    The pfn's buddy
//-----------------------------------------------------------------------------------
inline pfn_t BuddyOf(pfn_t pfn) {
    pfn_t rv;
    rv.physAddr = pfn.physAddr ^ (4096u << pfn.ord);
    rv.ord = pfn.ord;
    return rv;
}



//-------------------------------------------------------------------------
//! Insert a list into the dirty list (even if it is partially clean).
//! Insert a pfn into the dirty list.  In addition, add this pfn number to
//! the `freePageFrames` array, indexed by the 4K block numbere.
//! @param      pfn         The PFN number to isert into the dirty list
//-------------------------------------------------------------------------
static void PmmFreeListInsert(pfn_t pfn)
{
    PageFrameHeader_t *pf = GetPageFrameHdr(pfn);

    pf->order = pfn.ord;
    pf->flags |= PMM_FLAG_FREE_DIRTY;

    pfn_t head = pmm.dirties[pfn.ord];
    pf->next = head;
    pf->prev = NULL_PFN;

    if (!IsNullPfn(head)) {
        GetPageFrameHdr(head)->prev = pfn;
    }

    pmm.dirties[pfn.ord] = pfn;

    uint64_t idx = pfn.physAddr >> 12;
    pmm.freePageFrames[idx] = pf;
}



//-----------------------------------------------------------------------
//! Remove a block from a List.
//! Remove a pfn from either the dirty or buddy list.  At the same time,
//! assume that the pfn is no longer free.  If it does become free again,
//! it will be re-added later (back to the dirty list).
//-----------------------------------------------------------------------
static void PmmFreeListRemove(pfn_t pfn)
{
    PageFrameHeader_t *pf = GetPageFrameHdr(pfn);

    pfn_t prev = pf->prev;
    pfn_t next = pf->next;

    if (!IsNullPfn(prev)) GetPageFrameHdr(prev)->next = next;
    if (!IsNullPfn(next)) GetPageFrameHdr(next)->prev = prev;
    if (pmm.buddies[pfn.ord].physAddr == pfn.physAddr) pmm.buddies[pfn.ord] = next;
    if (pmm.dirties[pfn.ord].physAddr == pfn.physAddr) pmm.dirties[pfn.ord] = next;

    pf->prev = pf->next = NULL_PFN;

    uint64_t idx = pfn.physAddr >> 12;
    pmm.freePageFrames[idx] = NULL;
}



//------------------------------------------------------------------------------------------------------
//! Find higher order with free block.
//! This function will find the next largest available block.  The block will be extracted
//! and divided by other functions.
//! @param      array       The dirty or buddy array from which to find the next higher order.
//! @param      order       The size order of the block we were originally looking for.
//! @returns    The order of the next higher block available.
//! @retval     -1          When nothing was found which could be used at a higher order than requested.
//------------------------------------------------------------------------------------------------------
static int PmmFindHigherOrder(pfn_t *array, int order)
{
    for (int o = order + 1; o <= (int)PMM_MAX_ORDER; o ++) {
        if (!IsNullPfn(array[o])) return o;
    }

    return -1;
}



//-------------------------------------------------------------------------------
//! Split a block at 'from_order' down to 'to_order', inserting leftover buddies
//! Given the order that was found and the order that was specified, halve the
//! block repeatedly until we have a block of the size order we need.
//! @param      array       The array on which the block is found
//! @param      fromOrder   The size order of the block to be split
//! @param      toOrder     The size order we need to allocate
//! @returns    the pfn number of the block to allocate of size `toOrder`
//-------------------------------------------------------------------------------
static pfn_t PmmSplitBlockTo(pfn_t *array, int fromOrder, int toOrder)
{
    // remove head from from_order
    pfn_t pfn = array[fromOrder];

    PmmFreeListRemove(pfn);

    for (int o = fromOrder - 1; o >= toOrder; --o) {
        pfn_t buddy;
        buddy.physAddr = pfn.physAddr ^ (4096u << o);
        buddy.ord = o;

        // -- the two halves: keep lower pfn as the candidate, insert the buddy into free list o
        PmmFreeListInsert(buddy);

        // -- pfn remains the lower-aligned block (if buddy < pfn swap; but XOR ensures lower/upper)
        pfn.physAddr = (pfn.physAddr & ~((4096u << (o + 1)) - 1)); // ensure pfn aligned to 2^(o+1)
    }

    // -- pfn is now the block of toOrder available for allocation (but not inserted)
    PageFrameHeader_t *pf = GetPageFrameHdr(pfn);
    pf->order = toOrder;

    return pfn;
}



//--------------------------------------------------------------------------
//! Given a queue (cleared or dirty), find a block which fits the request.
//! This function will be used to allocate a pfn from an array.  This array
//! will be either the buddy array or the dirty array.  Its general purpose
//! is for code reuse.
//! @param      array       The array from which to allocate a block
//! @param      order       The size order for the block required
//! @returns    The pfn number for the block allocated from the PMM
//! @retval     NULL_PFN    When the PMM is out of memory
//--------------------------------------------------------------------------
static pfn_t PmmAllocFrom(pfn_t *array, int order)
{
    pfn_t pfn;

    if (IsNullPfn(array[order])) {
        int ho = PmmFindHigherOrder(array, order);

        if (ho < 0) {
            return NULL_PFN;
        }

        pfn = PmmSplitBlockTo(array, ho, order);
    } else {
        pfn = array[order];

        PmmFreeListRemove(pfn);
    }

    return pfn;
}



//----------------------------------------------------------------------------------
//! API Function to allocate a contigusous block of memory.
//! This function will allocate a contiguous block of memory based on the following
//! order provided:
//! 0 = 4K
//! 1 = 8K
//! 2 = 16K
//! 3 = 32K
//! 4 = 64K
//! 5 = 128K
//! 6 = 256K
//! 7 = 512K
//! 8 = 1M
//! 9 = 2M
//! @param      order       The size order for the block to be allocated
//! @returns    The pfn number for the allocated block.
//! @retval     NULL_PFN    When the PMM is out of memory
//! @see        @ref PmmOrder_t
//! @see        [Lock Ownership Map](../ref/OwnershipMap.md)
//! @note       The calling function is required to keep track of the sizes allocated.
//----------------------------------------------------------------------------------
pfn_t PmmAlloc(PmmOrder_t order)
{
    // -- earlyPmmLoc is an address in physical memory
    extern uint64_t earlyPmmLoc;

    if (unlikely(!pmm.initialized)) {
        // -- if we get to this point, only core0 is running; no lock required
        pfn_t rv;
        rv.physAddr = (uint32_t)(earlyPmmLoc & 0xffffffff);
        rv.ord = order;
        earlyPmmLoc += (4096u << order);
        return rv;
    }

    pfn_t rv = NULL_PFN;

    if (order > PMM_MAX_ORDER) return NULL_PFN;

    SpinlockLock(&pmm.lock);

    rv = PmmAllocFrom(pmm.buddies, order);

    if (IsNullPfn(rv)) {
        rv = PmmAllocFrom(pmm.dirties, order);

        if (!IsNullPfn(rv)) {
            // -- clear the frame(s) since it is dirty
            uint64_t *ptr = (uint64_t *)PhysicalToVirtual(rv.physAddr);

            for (uint64_t i = 0; i < ((4096u << order) / 8); i ++) ptr[i] = 0;
        }
    }

    SpinlockUnlock(&pmm.lock);

    return rv;
}



//------------------------------------------------------------------------------------
//! API Function to free a contiguous block of physical memory.
//! Return a block of memory back to the PMM.  This process will also look for
//! buddies which are also free and merge them up to @ref PMM_MAX_ORDER.
//! @param      pfn     The pfn to free
//! @note       The calling function is required to keep track of the sizes allocated.
//------------------------------------------------------------------------------------
void PmmFree(pfn_t pfn)
{
    if (pfn.physAddr == 0) return;

    SpinlockLock(&pmm.lock);

    pfn_t cur_pfn = pfn;
    cur_pfn.ord = pfn.ord;
    int cur_order = pfn.ord;

    kprintf("Trying to combine buddy %p\n", pfn.physAddr);

    while (cur_order < (int)PMM_MAX_ORDER) {
        pfn_t buddy = BuddyOf(cur_pfn);
        kprintf(".. checking buddy at %p with order %d; ", buddy.physAddr, buddy.ord);

        if (!IsFreePageFrame(buddy)) break;

        //  remove buddy from free list and merge
        kprintf("found\n");
        PmmFreeListRemove(buddy);

        if (buddy.physAddr < cur_pfn.physAddr) cur_pfn = buddy;

        cur_order++;
        cur_pfn.ord ++;
    }

    //  insert merged block
    kprintf("no more found\n");
    PmmFreeListInsert(cur_pfn);

    SpinlockUnlock(&pmm.lock);
}



//--------------------------------------------------------------------------------
//! Initialize the PMM to take over all physical allocations.
//! This function is called before the heap is available.  Therefore, it cannot
//! allocate any new memory.  All calls to the MMU need to be handled before
//! the @ref earlyPmmLoc is captured.  In short, there are some tight restrictions
//! on this initialization.
//--------------------------------------------------------------------------------
void PmmInit(void)
{
    //  Get the end of normal memory for page frames (device memory)
    uint64_t framesEnd = 0x3f000000;

    //  even though the struct was initialized to NULL, make sure the buddies lists are both empty
    for (int i = 0; i < PMM_MAX_ORDER + 1; i ++) {
        pmm.buddies[i] = NULL_PFN;
        pmm.dirties[i] = NULL_PFN;
    }

    pmm.lock.lock = 0;
    pmm.lock.rank = 150;
    pmm.freePageFrames = (PageFrameHeader_t **)PMM_BUDDY_TABLE;


    //  map the whole of the Page Frames table in 2M increments
    MmuMapPageBlock2M(PMM_BUDDY_TABLE + 0x00000000, framesEnd - 0x00200000, PTE_KERNEL_DATA_2M);
    MmuMapPageBlock2M(PMM_BUDDY_TABLE + 0x00200000, framesEnd - 0x00400000, PTE_KERNEL_DATA_2M);
    framesEnd -= 0x400000;


    //  get the early PMM allocation location (64-bit address in physical memory)
    extern uint64_t earlyPmmLoc;
    addr64_t firstBuddyAddr = earlyPmmLoc;


    kprintf("PMM Init: early init leaves off at %p\n", earlyPmmLoc);
    kprintf("PMM End at %p\n", framesEnd);


    //-----------------------------------------------------------------------
    //  This section will free individual pages until we get to a 2M boundary
    //-----------------------------------------------------------------------
    addr64_t addr = firstBuddyAddr;
    while (addr & ((4096 << PMM_MAX_ORDER) - 1)) {
        kprintf("PMM Init: Freeing 4K block at %p\n", addr);
        pfn_t pfn;

        pfn.physAddr = addr;
        pfn.ord = ORD_4K;

        PmmFree(pfn);

        addr += 4096;
    }


    //--------------------------------------------------------------------------------------
    //  Now for all the 2M blocks (which are the highest order), insert those into the table
    //--------------------------------------------------------------------------------------
    while (addr < framesEnd) {
        //  early break if less than 2M avail for this block
        if (framesEnd - addr < (4096 << PMM_MAX_ORDER)) break;
        kprintf("PMM Init: Freeing 2M block at %p\n", addr);

        pfn_t pfn;

        pfn.physAddr = addr;
        pfn.ord = ORD_2M;

        PmmFree(pfn);

        addr += (4096 << PMM_MAX_ORDER);
    }


    //------------------------------------------------------------------------
    //  now, scavange the rest of the memory until we get to the end of memory
    //------------------------------------------------------------------------
    while (addr < framesEnd) {
        kprintf("PMM Init: Freeing 4K block at %p\n", addr);
        pfn_t pfn;

        pfn.physAddr = addr;
        pfn.ord = ORD_4K;

        PmmFree(pfn);

        addr += 4096;
    }

    kprintf("PMM Init: final pmm early init location at %p\n", earlyPmmLoc);
    pmm.initialized = true;
    PmmPrintStat();
}



//----------------------------------------------------------------------
//! For debugging purposes, print the status of the PMM.
//! This function will walk the PMM tables and perform some basic sanity
//! checks, such as alignment.  It will output some basic statistics
//! for debugging purposes.
//----------------------------------------------------------------------
void PmmPrintStat(void)
{
    kprintf("PMM Status:\n");

    kprintf("The spinlock is currently %s\n", pmm.lock.lock ? "locked" : "unlocked");
    kprintf("The PMM %s initialized\n", pmm.initialized ? "is" : "is not");
    kprintf("\n");

    int cleanCount[PMM_MAX_ORDER + 1];
    int dirtyCount[PMM_MAX_ORDER + 1];
    int failedAlign[PMM_MAX_ORDER + 1];
    uint32_t memAvail = 0;

    SpinlockLock(&pmm.lock);

    for (int i = 0; i < PMM_MAX_ORDER + 1; i ++) {
        cleanCount[i] = dirtyCount[i] = failedAlign[i] = 0;

        pfn_t nextClean = pmm.buddies[i];
        pfn_t nextDirty = pmm.dirties[i];

        while (!IsNullPfn(nextClean) || !IsNullPfn(nextDirty)) {
            if (!IsNullPfn(nextClean)) {
                if (nextClean.physAddr & ((4096 << i) - 1)) failedAlign[i] ++;

                cleanCount[i] ++;
                nextClean = GetPageFrameHdr(nextClean)->next;
                memAvail += (4096 << i);
            }

            if (!IsNullPfn(nextDirty)) {
                if (nextDirty.physAddr & ((4096 << i) - 1)) failedAlign[i] ++;

                dirtyCount[i] ++;
                nextDirty = GetPageFrameHdr(nextDirty)->next;
                memAvail += (4096 << i);
            }
        }
    }

    // -- at this point, we have all the data.  We just need to output the results
    SpinlockUnlock(&pmm.lock);

    memAvail >>= 20;        // convert to MB
    int pct = (memAvail * 100) / (0x40000000 >> 20);

    kprintf("Free memory: %u MB (%d%%)\n", memAvail, pct);
    kprintf("\n");
    kprintf("   Order  | Clean | Dirty | !Align\n");
    kprintf("----------------------------------\n");
    kprintf(" 0   (4K) | %3d   | %3d   | %3d\n", cleanCount[0], dirtyCount[0], failedAlign[0]);
    kprintf(" 1   (8K) | %3d   | %3d   | %3d\n", cleanCount[1], dirtyCount[1], failedAlign[1]);
    kprintf(" 2  (16K) | %3d   | %3d   | %3d\n", cleanCount[2], dirtyCount[2], failedAlign[2]);
    kprintf(" 3  (32K) | %3d   | %3d   | %3d\n", cleanCount[3], dirtyCount[3], failedAlign[3]);
    kprintf(" 4  (64K) | %3d   | %3d   | %3d\n", cleanCount[4], dirtyCount[4], failedAlign[4]);
    kprintf(" 5 (128K) | %3d   | %3d   | %3d\n", cleanCount[5], dirtyCount[5], failedAlign[5]);
    kprintf(" 6 (256K) | %3d   | %3d   | %3d\n", cleanCount[6], dirtyCount[6], failedAlign[6]);
    kprintf(" 7 (512K) | %3d   | %3d   | %3d\n", cleanCount[7], dirtyCount[7], failedAlign[7]);
    kprintf(" 8   (1M) | %3d   | %3d   | %3d\n", cleanCount[8], dirtyCount[8], failedAlign[8]);
    kprintf(" 9   (2M) | %3d   | %3d   | %3d\n", cleanCount[9], dirtyCount[9], failedAlign[9]);
}


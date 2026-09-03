//===================================================================================================================
//
//  pmm.c -- This file implements the CPU Physical Memory Manager (PMM)
//
//        Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//
// Define some of the internals needed for the PMM itslef, abtracting it here so that the implementation can
// change as needed as long as the interface remains the same.
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2025-Sep-08   #615     0.0.0   ADCL  Initial version
//
//===================================================================================================================



#include "kernel.h"



//
// -- Define some of the internals needed for the PMM itslef, abtracting it here so that the implementation can
//    change as needed as long as the interface remains the same.
//    ---------------------------------------------------------------------------------------------------------
#define PMM_MAX_ORDER   9                           // 2M
#define PMM_MAX_FRAMES  ((1 << 30) / 0x1000)     // 1 GiB / 4 KiB



//
// -- These flags will be used to manage the PMM Page Frame status
//    ------------------------------------------------------------
enum {
    PMM_FLAG_UNUSED         = (0),          // this structure is not used to represent anything meaningful
    PMM_FLAG_FREE_CLEAN     = (1 << 1),     // this page frame is free and the contents cleared
    PMM_FLAG_ALLOCATED      = (1 << 2),     // this page frame is allocated
    PMM_FLAG_FREE_DIRTY     = (1 << 3),     // this page frame is free, but needs to be cleaned
    PMM_FLAG_CORE_PREALLOC  = (1 << 4),     // this page frame is free, but pre-alloc to a core for lock-less ops
};



//
// -- These flags will be used to manage the PMM Page Frame Zone (in case I need more than 1)
//    ---------------------------------------------------------------------------------------
enum {
    PMM_ZONE_NORMAL         = 0,            // this is considered normal memory
    PMM_ZONE_DMA            = 1,            // this is considered memory for DMA operations
};



//
// -- Create a NULL PFN for use in lists
//    ----------------------------------
const pfn_t NULL_PFN = { UINT32_MAX };



//
// -- This structure will keep track of each frame on the system
//    ----------------------------------------------------------
typedef struct PageFrame_t {
    uint32_t flags;                         // -- 4 bytes
    uint8_t order;                          // -- 1 byte
    uint8_t zone;                           // -- 1 byte; reserved for future use
    pfn_t prev;                             // -- 4 bytes; index of the prev node (~0 == none)
    pfn_t next;                             // -- 4 bytes; index of the next node (~0 == none)
} PageFrame_t;                              // -- 14 bytes, aligned to 16 bytes by compiler



//
// -- This is the structure to manage the PMM
//    ---------------------------------------
typedef struct PMM_t {
    Spinlock_t lock;                 // -- lock to protect this structure
    bool initialized;                       // -- is the pmm initialized?
    PageFrame_t *pageFrames;                // -- This is the array of PageFrame buddies
    pfn_t buddies[PMM_MAX_ORDER + 1];       // -- cleared buddies which are ready to allocate as-is
    pfn_t dirties[PMM_MAX_ORDER + 1];       // -- everything will start here; future task will clear these
} PMM_t;



//
// -- this is the sturcture for the actual PMM
//    ----------------------------------------
PMM_t pmm = {0};



//
// -- Some helper functions for Page Frame Numbers
//    --------------------------------------------
inline bool IsNullPfn(pfn_t pfn) { return pfn.frameBlock == UINT32_MAX; }
inline pfn_t PhysicalToPfn(addr64_t pa) { pfn_t rv; rv.frameBlock = pa >> 12; return rv; }
inline addr64_t PfnToPhysical(pfn_t pfn) { return ((uint64_t)pfn.frameBlock) << 12; }
inline PageFrame_t *PfnToPageFrame(pfn_t pfn) {
    if (pfn.frameBlock >= PMM_MAX_FRAMES && pfn.frameBlock != UINT32_MAX) {
        kprintf("ERROR: trying to find buddy %x; max = %x\n", pfn.frameBlock, PMM_MAX_FRAMES);
        Halt();
    }
    return &pmm.pageFrames[pfn.frameBlock];
}
inline pfn_t PageFrameToPfn(PageFrame_t *pf) { pfn_t rv; rv.frameBlock = (pf - pmm.pageFrames); return rv; }
inline pfn_t BuddyOf(pfn_t pfn, int order) { pfn_t rv; rv.frameBlock = pfn.frameBlock ^ (1u << order); return rv; }



//
// -- Insert a list into the dirty list (even if it is partially clean)
//    -----------------------------------------------------------------
static void PmmFreeListInsert(int order, pfn_t pfn)
{
    PageFrame_t *pf = PfnToPageFrame(pfn);

    pf->order = order;
    pf->flags |= PMM_FLAG_FREE_DIRTY;

    pfn_t head = pmm.dirties[order];
    pf->next = head;
    pf->prev = NULL_PFN;

    if (!IsNullPfn(head)) {
        PfnToPageFrame(head)->prev = pfn;
    }

    pmm.dirties[order] = pfn;
}



//
// -- Remove a block from a List
//    --------------------------
static void PmmFreeListRemove(int order, pfn_t pfn)
{
    PageFrame_t *pf = PfnToPageFrame(pfn);

    pfn_t prev = pf->prev;
    pfn_t next = pf->next;

    if (!IsNullPfn(prev)) PfnToPageFrame(prev)->next = next;
    if (!IsNullPfn(next)) PfnToPageFrame(next)->prev = prev;
    if (pmm.buddies[order].frameBlock == pfn.frameBlock) pmm.buddies[order] = next;
    if (pmm.dirties[order].frameBlock == pfn.frameBlock) pmm.dirties[order] = next;

    pf->prev = pf->next = NULL_PFN;

    pf->flags &= ~(PMM_FLAG_FREE_CLEAN | PMM_FLAG_FREE_DIRTY);
}



//
// -- find higher order with free block
//    ---------------------------------
static int PmmFindHigherOrder(pfn_t *array, int order)
{
    for (int o = order + 1; o <= (int)PMM_MAX_ORDER; o ++) {
        if (!IsNullPfn(array[o])) return o;
    }

    return -1;
}



//
// -- split a block at 'from_order' down to 'to_order', inserting leftover buddies
//    ----------------------------------------------------------------------------
static pfn_t PmmSplitBlockTo(pfn_t *array, int from_order, int to_order)
{
    // remove head from from_order
    pfn_t pfn = array[from_order];

    PmmFreeListRemove(from_order, pfn);

    for (int o = from_order - 1; o >= to_order; --o) {
        pfn_t buddy;
        buddy.frameBlock = pfn.frameBlock ^ (1U << o);

        // -- the two halves: keep lower pfn as the candidate, insert the buddy into free list o
        PmmFreeListInsert(o, buddy);

        // -- pfn remains the lower-aligned block (if buddy < pfn swap; but XOR ensures lower/upper)
        pfn.frameBlock = (pfn.frameBlock & ~((1U << (o + 1)) - 1)); // ensure pfn aligned to 2^(o+1)
    }

    // -- pfn is now the block of to_order available for allocation (but not inserted)
    PageFrame_t *pf = PfnToPageFrame(pfn);
    pf->flags &= ~(PMM_FLAG_FREE_CLEAN | PMM_FLAG_FREE_DIRTY);
    pf->order = to_order;

    return pfn;
}


//
// -- Given a queue (cleared or dirty), find a block which fits the request
//    ---------------------------------------------------------------------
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

        PmmFreeListRemove(order, pfn);
    }

    // mark allocated
    PfnToPageFrame(pfn)->flags = PMM_FLAG_ALLOCATED;
    PfnToPageFrame(pfn)->order = order;

    return pfn;
}



//
// -- API Function to allocate a contigusous block of memory of the given order:
//    0 = 4K
//    1 = 8K
//    2 = 16K
//    3 = 32K
//    4 = 64K
//    5 = 128K
//    6 = 256K
//    7 = 512K
//    8 = 1M
//    9 = 2M
//    ----------------------------------------------------------------------------
pfn_t PmmAlloc(PmmOrder_t order)
{
    // -- earlyPmmLoc is an address in physical memory
    extern uint64_t earlyPmmLoc;

    if (unlikely(!pmm.initialized)) {
        // -- if we get to this point, only core0 is running; no lock required
        pfn_t rv;
        rv.frameBlock = (uint32_t)(earlyPmmLoc & 0xffffffff);
        earlyPmmLoc += (4096 << order);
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
            uint64_t *ptr = (uint64_t *)PhysicalToVirtual((void *)((addr64_t)rv.frameBlock << 12));

            for (uint64_t i = 0; i < ((4096u << order) / 8); i ++) ptr[i] = 0;
        }
    }

    SpinlockUnlock(&pmm.lock);

    rv.frameBlock <<= 12;

    return rv;
}



//
// -- API Function to free a contiguous block of physical memory
//    ----------------------------------------------------------------------------
void PmmFree(pfn_t pfn, PmmOrder_t order)
{
    SpinlockLock(&pmm.lock);

    pfn_t cur_pfn = pfn;
    int cur_order = order;

    while (cur_order < (int)PMM_MAX_ORDER) {
        pfn_t buddy = BuddyOf(cur_pfn, cur_order);
        PageFrame_t *bpf = PfnToPageFrame(buddy);

        if (!(bpf->flags & (PMM_FLAG_FREE_CLEAN | PMM_FLAG_FREE_DIRTY))) break;
        if (bpf->order != cur_order) break;

        // -- remove buddy from free list and merge
        PmmFreeListRemove(cur_order, buddy);

        if (buddy.frameBlock < cur_pfn.frameBlock) cur_pfn = buddy;

        cur_order++;
    }

    // -- insert merged block
    PmmFreeListInsert(cur_order, cur_pfn);

    SpinlockUnlock(&pmm.lock);
}



//
// -- Initialize the PMM to take over all physical allocations
//    We will need to initilize PMM_MAX_FRAMES PageFrame_t structures.
//    ----------------------------------------------------------------
void PmmInit(void)
{
    // -- Get the end of normal memory for page frames (device memory)
    uint64_t framesEnd = 0x3f000000;

    // -- make sure the buddies lists are both empty; spinlock already 0 (unlocked)
    for (int i = 0; i < PMM_MAX_ORDER + 1; i ++) {
        pmm.buddies[i] = NULL_PFN;
        pmm.dirties[i] = NULL_PFN;
    }
    pmm.lock.lock = 0;
    pmm.pageFrames = (PageFrame_t *)PMM_BUDDY_TABLE;


    // -- map the whole of the Page Frames table in 2M increments
    MmuMapPageBlock2M(PMM_BUDDY_TABLE + 0x00000000, framesEnd - 0x00200000,
            ((1ull << 54) | (1ull << 10) | (0b11ull << 8) | (0b000ull << 2) | 1ull));

    MmuMapPageBlock2M(PMM_BUDDY_TABLE + 0x00200000, framesEnd - 0x00400000,
            ((1ull << 54) | (1ull << 10) | (0b11ull << 8) | (0b000ull << 2) | 1ull));


    // -- get the early PMM allocation location (64-bit address in physical memory)
    extern uint64_t earlyPmmLoc;
//    addr64_t firstBuddyAddr = (earlyPmmLoc + (4096 << PMM_MAX_ORDER)) & ~((4096 << PMM_MAX_ORDER) - 1);
    addr64_t firstBuddyAddr = earlyPmmLoc;
    framesEnd -= 0x400000;


    //-----------------------------------------------------------------------
    //  This section will free individual pages until we get to a 2M boundary
    //-----------------------------------------------------------------------
    addr64_t addr = firstBuddyAddr;
    kprintf("PMM Init: Working to a 2M boundary\n");
    while (addr & ((4096 << PMM_MAX_ORDER) - 1)) {
        kprintf(".", addr);
        PageFrame_t *pf = PfnToPageFrame(PhysicalToPfn(addr));

        pf->flags = 0;
        pf->next = pf->prev = NULL_PFN;
        pf->order = ORD_4K;
        pf->zone = PMM_ZONE_NORMAL;

        PmmFree(PhysicalToPfn(addr), ORD_4K);

        addr += 4096;
    }


    //--------------------------------------------------------------------------------------
    //  Now for all the 2M blocks (which are the highest order), insert those into the table
    //--------------------------------------------------------------------------------------
    kprintf("\nPMM Init: Working 2M blocks\n");
    while (addr < framesEnd) {
        if (framesEnd - addr < (4096 << PMM_MAX_ORDER)) break;
        kprintf(".", addr);

        PageFrame_t *pf = PfnToPageFrame(PhysicalToPfn(addr));

        pf->flags = 0;
        pf->next = pf->prev = NULL_PFN;
        pf->order = ORD_2M;
        pf->zone = PMM_ZONE_NORMAL;

        PmmFree(PhysicalToPfn(addr), PMM_MAX_ORDER);

        addr += (4096 << PMM_MAX_ORDER);
    }


    //------------------------------------------------------------------------
    //  now, scavange the rest of the memory until we get to the end of memory
    //------------------------------------------------------------------------
    kprintf("\nPMM Init: Scavenging any additional pages\n");
    while (addr < framesEnd) {
        kprintf(".", addr);
        PageFrame_t *pf = PfnToPageFrame(PhysicalToPfn(addr));

        pf->flags = 0;
        pf->next = pf->prev = NULL_PFN;
        pf->order = ORD_4K;
        pf->zone = PMM_ZONE_NORMAL;

        PmmFree(PhysicalToPfn(addr), ORD_4K);

        addr += 4096;
    }


    //-------------------------------------------------------------------------------------------
    //  finally for the lower memory, allocate all the used Page Frames and release anything left
    //-------------------------------------------------------------------------------------------
    kprintf("\nPMM Init: Low memory reclaim\n");
    for (volatile addr64_t a = 0; a < firstBuddyAddr; a += 4096) {
        PageFrame_t *pf = PfnToPageFrame(PhysicalToPfn(a));

        pf->flags = 0;
        pf->next = pf->prev = NULL_PFN;
        pf->order = 0;
        pf->zone = PMM_ZONE_NORMAL;

        if (a >= (earlyPmmLoc)) {
            kprintf(".", addr);
            PmmFree(PhysicalToPfn(a), 0);
        }
    }

    pmm.initialized = true;

    PmmPrintStat();
}



//
// -- For debugging purposes, print the status of the PMM
//    ---------------------------------------------------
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
                if (PfnToPhysical(nextClean) & ((4096 << i) - 1)) failedAlign[i] ++;

                cleanCount[i] ++;
                nextClean = PfnToPageFrame(nextClean)->next;
                memAvail += (4096 << i);
            }

            if (!IsNullPfn(nextDirty)) {
                if (PfnToPhysical(nextDirty) & ((4096 << i) - 1)) failedAlign[i] ++;

                dirtyCount[i] ++;
                nextDirty = PfnToPageFrame(nextDirty)->next;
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


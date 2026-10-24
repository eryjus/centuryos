//===================================================================================================================
//
//  heap.c -- the implementation of the heap
//
//        Copyright (c)  2017-2026 -- Adam Clark
//        Licensed under "THE BEER-WARE LICENSE"
//        See License.md for details.
//
// ------------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2026-May-31  Initial           ADCL  Copied from a prior version
//
//===================================================================================================================


#include "kernel.h"


//
// -- This is how much of the heap we will allocate at compile time.  This will really be frames that will be moved
//    during initialization.  This is 16K.
//    -------------------------------------------------------------------------------------------------------------
#define INITIAL_HEAP        (1024 * 16)



//
// -- some local and global variables
//    -------------------------------
addr64_t heapStart = MMU_HEAP_START;              // this is the start in virtual address space
OrderedList_t fixedList[ORDERED_LIST_STATIC];
bool fixedListUsed = 0;
static KHeap_t _heap;
KHeap_t *kHeap = &_heap;
Spinlock_t heapLock = { 0, -1, 0, 100, "Heap" };



//
// -- Assertion failure response
//    --------------------------
bool AssertFailure(const char *expr, const char *msg, const char *file, int line)
{
    kprintf("\n!!! ASSERT FAILURE !!!\n%s(%d) %s %s\n\n", file, line, expr, (msg?msg:""));

    // -- always return false in case this is used in a conditional
    return false;
}



//
// -- Add an ordered list entry to the heap structures
//    ------------------------------------------------
void HeapAddToList(OrderedList_t *entry)
{
    OrderedList_t *wrk, *sav = 0;
    size_t size;

    if (!assert(entry != NULL)) HeapError("NULL entry in HeapAddToList()", "");
    HeapValidateHdr(entry->block, "HeapAddToList() entry");
    // cannot validate heap ptrs as may be empty

    size = entry->size;

    // assume that we are starting at the beginning
    wrk = kHeap->heapMemory;

    if (wrk) {
        if (size >= 512 && kHeap->heap512) wrk = kHeap->heap512;
        if (size >= 1024 && kHeap->heap1K) wrk = kHeap->heap1K;
        if (size >= 4096 && kHeap->heap4K) wrk = kHeap->heap4K;
        if (size >= 16384 && kHeap->heap16K) wrk = kHeap->heap16K;
    } else {
        // special case, nothing in the Ordered List; make it right and leave
        kHeap->heapMemory = entry;
        entry->next = entry->prev = 0;

        if (size >= 512) kHeap->heap512 = entry;
        if (size >= 1024) kHeap->heap1K = entry;
        if (size >= 4096) kHeap->heap4K = entry;
        if (size >= 16384) kHeap->heap16K = entry;

        goto out;
    }

    // in theory, wrk is now optimized for a faster search for the right size
    while (wrk) {    // while we have something to work with...
        if (wrk->size < size) {
            sav = wrk;
            wrk = wrk->next;
            continue;
        }

        // at this point, we need to insert before wrk
        entry->next = wrk;
        entry->prev = wrk->prev;
        if (entry->next) entry->next->prev = entry;
        if (entry->prev) entry->prev->next = entry;

        break;
    }

    // check if we need to add to the end -- special case
    if (!wrk) {
        sav->next = entry;
        entry->prev = sav;
        entry->next = 0;
    }

    // entry inserted; now fix-up the optimized pointers; start with NULLs
    if (!kHeap->heap512 && size >= 512) kHeap->heap512 = entry;
    if (!kHeap->heap1K && size >= 1024) kHeap->heap1K = entry;
    if (!kHeap->heap4K && size >= 4096) kHeap->heap4K = entry;
    if (!kHeap->heap16K && size >= 16384) kHeap->heap16K = entry;

    // fixup the pointer for >= 512 bytes
    if (kHeap->heap512) {
        if (kHeap->heap512->prev && kHeap->heap512->prev->size >= 512) {
            kHeap->heap512 = kHeap->heap512->prev;
        }
    }

    // fixup the pointer for >= 1024 bytes
    if (kHeap->heap1K) {
        if (kHeap->heap1K->prev && kHeap->heap1K->prev->size >= 1024) {
            kHeap->heap1K = kHeap->heap1K->prev;
        }
    }

    // fixup the pointer for >= 4096 bytes
    if (kHeap->heap4K) {
        if (kHeap->heap4K->prev && kHeap->heap4K->prev->size >= 4096) {
            kHeap->heap4K = kHeap->heap4K->prev;
        }
    }

    // fixup the pointer for >= 16384 bytes
    if (kHeap->heap16K) {
        if (kHeap->heap16K->prev && kHeap->heap16K->prev->size >= 16384) {
            kHeap->heap16K = kHeap->heap16K->prev;
        }
    }

out:
    HeapValidatePtr("HeapAddToList() exit");
    HeapValidateHdr(entry->block, "HeapAddToList() at exit");
}




//
// -- Align a block to a Page boundary
//    Split an entry to the first page boundary after allocating the header.  This will result in a free block on the
//    left of the page boundary.  This block may be small and if so will need to be added to the previous block
//    (which is allocated by definition) or at the beginning of the heap memory (special case).
//
//    +------------------------------------------------------------------+
//    |  The entry before splitting.  Split will occur at some location  |
//    |  within the entry.                                               |
//    +------------------------------------------------------------------+
//
//    One of 2 results will occur (as below):
//
//                     Page
//                   Boundary
//                       |
//                       |
//                       V
//    +------------------+-----------------------------------------------+
//    |  A small block   |  A brand new entry inserted into the          |
//    |  too small to    |  ordered list for the remaining free memory.  |
//    |  add as a hole.  |                                               |
//    +------------------+-----------------------------------------------+
//    |  A block of new  |  A brand new entry inserted into the          |
//    |  free memory     |  ordered list for the remaining free memory.  |
//    |  inserted to lst |                                               |
//    +------------------+-----------------------------------------------+
//
//    ---------------------------------------------------------------------------------------------------------------

// -- Align a block to a Page boundary
//    --------------------------------
OrderedList_t *HeapAlignToPage(OrderedList_t *entry)
{
    KHeapHeader_t *newHdr = NULL, *oldHdr = NULL;
    KHeapFooter_t *newFtr = NULL, *oldFtr = NULL;
    size_t leftSize = 0, rightSize = 0;
    OrderedList_t *ret = NULL;

    if (!assert(entry != 0)) HeapError("NULL entry in HeapAlignToPage()", "");
    HeapValidateHdr(entry->block, "HeapAlignToPage()");

    // initialize the working variables
    oldHdr = entry->block;
    newHdr = (KHeapHeader_t *)(HeapCalcPageAdjustment(entry));
    newFtr = (KHeapFooter_t *)((char *)newHdr - sizeof(KHeapFooter_t));
    oldFtr = (KHeapFooter_t *)((char *)oldHdr + oldHdr->size - sizeof(KHeapFooter_t));
    leftSize = (char *)newFtr - (char *)oldHdr + sizeof(KHeapFooter_t);
    rightSize = (char *)oldFtr - (char *)newHdr + sizeof(KHeapFooter_t);

    HeapReleaseEntry(entry);            // will have better one(s) later

    // size the left block properly
    if (leftSize < MIN_HOLE_SIZE) {
        KHeapHeader_t *wrkHdr;

        wrkHdr = ((KHeapFooter_t *)((uint8_t *)oldHdr - sizeof(KHeapFooter_t )))->hdr;

        if ((uint8_t *)wrkHdr >= kHeap->strAddr) {
            KHeapFooter_t sav;
            KHeapFooter_t *tmp = (KHeapFooter_t *)((char *)wrkHdr + wrkHdr->size - sizeof(KHeapFooter_t));

            sav = *tmp;
            wrkHdr->size += leftSize;

            tmp = (KHeapFooter_t *)((char *)wrkHdr + wrkHdr->size - sizeof(KHeapFooter_t));
            *tmp = sav;
            HeapValidateHdr(wrkHdr, "Work Header in HeapAlignToPage()");
        }
        oldHdr = 0;
    } else {
        oldHdr->_magicUnion.magicHole = HEAP_MAGIC;
        oldHdr->_magicUnion.isHole = 1;
        oldHdr->size = leftSize;
        newFtr->hdr = oldHdr;
        newFtr->_magicUnion.magicHole = oldHdr->_magicUnion.magicHole;

        (void)HeapNewListEntry(oldHdr, 1);
        HeapValidateHdr(oldHdr, "Old Header in HeapAlignToPage() else");
    }

    // size the right block properly
    newHdr->_magicUnion.magicHole = HEAP_MAGIC;
    newHdr->_magicUnion.isHole = 1;
    newHdr->size = rightSize;
    oldFtr->hdr = newHdr;
    oldFtr->_magicUnion.magicHole = newHdr->_magicUnion.magicHole;

    ret = HeapNewListEntry(newHdr, 1);
    if (oldHdr) HeapValidateHdr(oldHdr, "Old Header in HeapAlignToPage() at return");
    HeapValidateHdr(newHdr, "New Header in HeapAlignToPage() at return");
    return ret;
}



//
// -- Alloc a block of memory from the heap
//
//    Allocate a number of bytes from the heap, returning a pointer to the block of memory requested.  This block of
//    memory is adjusted for the number of bytes in the header block; the pointer is the first byte beyond the
//    header.
//
//    The following conditions are accounted for in this function:
//    1.  A hole is found that is EXACTLY the size needed (rare) -- allocate it
//    2.  A hole is found that is slightly larger than needed, but not enough space to realistically leave another
//        hole behind -- allocate the hole
//    3.  A hole is found to be too big -- split the hole and allocate the correct amount of heap
//    4.  A hole that is not enough can be found -- return 0
//
//    When a request for memory must be page aligned:
//    5.  A hole before the allocated memory is too small -- add it to the previous block
//    6.  A hole after the allocated memory is too small -- allocate it with the requested memory
//    7.  Both the 2 situations above -- completed both actions
//    8.  A hole is too big -- split it accordingly taking into account the above
//
//    TODO: Fix potential memory leak when multiple small alignments get added to previous blocks that will never
//          be deallocated.
//
//    ---------------------------------------------------------------------------------------------------------------
void *HeapAlloc(size_t size, bool align)
{
    SpinlockLock(&heapLock);
    size_t adjustedSize;
    OrderedList_t *entry;
    KHeapHeader_t *hdr;

    if (size < HEAP_SMALLEST) size = HEAP_SMALLEST;            // must allocate at least 1 byte

    if (size & (BYTE_ALIGNMENT - 1)) {                        // Check for alignment
        size += BYTE_ALIGNMENT;
        size &= ~(BYTE_ALIGNMENT - 1);
    }

    adjustedSize = size + sizeof(KHeapHeader_t) + sizeof(KHeapFooter_t);

again:
    entry = HeapFindHole(adjustedSize, align);

    // -- are we out of memory?
    if (!entry) {
        HeapCheckHealth();
        if(HeapExpand()) goto again;

        SpinlockUnlock(&heapLock);

        kprintf("ERROR: Out of Kernel Heap memory!!\n");
        return 0;
    }

    HeapValidateHdr(entry->block, "HeapAlloc()");
    hdr = entry->block;

    // if we are aligning, take care of it now
    if (align) {
        entry = HeapAlignToPage(entry);        // must reset entry

        if (!entry) {
            entry = 0;
            HeapCheckHealth();
            if(HeapExpand()) goto again;

            SpinlockUnlock(&heapLock);

            kprintf("ERROR: Out of Kernel Heap memory (aligned)!!\n");
            return 0;
        }

        HeapValidateHdr(entry->block, "HeapAlloc() after alignment");
        hdr = entry->block;
    }

    // perfect fit -OR- just a little too big
    if (hdr->size == adjustedSize || adjustedSize - hdr->size < MIN_HOLE_SIZE) {
        KHeapFooter_t *ftr;

        ftr = (KHeapFooter_t *)((uint8_t *)hdr + hdr->size - sizeof(KHeapFooter_t));

        HeapReleaseEntry(entry);
        hdr->_magicUnion.isHole = 0;
        ftr->_magicUnion.isHole = 0;
        HeapValidateHdr(hdr, "Resulting Header before return (good size)");
        HeapCheckHealth();
        CLEAN_HEAP();
        SpinlockUnlock(&heapLock);

        return (void *)((uint8_t *)hdr + sizeof(KHeapHeader_t));
    }

    // the only thing left is that it is too big and needs to be split
    hdr = HeapSplitAt(entry, adjustedSize);        // var entry is no longer valid after call
    HeapValidatePtr("HeapAlloc()");
    HeapValidateHdr(hdr, "Resulting Header before return (big size)");
    HeapCheckHealth();
    CLEAN_HEAP();
    SpinlockUnlock(&heapLock);

    return (void *)((uint8_t *)hdr + sizeof(KHeapHeader_t));
}



//
// -- Calculate the adjustment needed to align to a page
//
//    Calculate the adjustment to align the pointer to a page boundary, not including the header (i.e. after the
//    header)
//
//    ---------------------------------------------------------------------------------------------------------------
size_t HeapCalcPageAdjustment(OrderedList_t *entry)
{
    addr64_t wrkPtr;

    assert(entry != NULL);

    wrkPtr = (addr64_t)entry->block + sizeof(KHeapHeader_t);

    // if not a page aligned block, align it
    if (wrkPtr & (PAGE_SIZE - 1)) {
        wrkPtr = (wrkPtr & (~(PAGE_SIZE - 1))) + PAGE_SIZE; //! next page
    }

    return wrkPtr - sizeof(KHeapHeader_t);
}



//
// -- Execute some sanity checks on the overall heap structures
//
//    Perform several sanity checks on the heap in order to verify its integrity is still good.
//    -----------------------------------------------------------------------------------------


#if DEBUG_HEAP == 1

void HeapCheckHealth(void)
{
    KHeapHeader_t *block;
    KHeapFooter_t *ftr;

    uint32_t numBlocks = 0;
    uint32_t numAlloc = 0;
    uint32_t numFree = 0;
    uint32_t numCorrupt = 0;
    uint32_t ttlAlloc = 0;
    uint32_t ttlFree = 0;
    uint32_t largeSize = 0;

    block = (KHeapHeader_t *)kHeap->strAddr;

    // guaranteed to be at least 1 block
    do {
        ftr = (KHeapFooter_t *)((char*)block + block->size - sizeof(KHeapFooter_t));

        // count the number of blocks regardless of status
        numBlocks ++;


        // now determine if block is corrupt
        if ((block->_magicUnion.magicHole & 0xfffffffe) != HEAP_MAGIC ||
                (ftr->_magicUnion.magicHole & 0xfffffffe) != HEAP_MAGIC) {
            return;
            numCorrupt ++;
        } else if (block->_magicUnion.magicHole != ftr->_magicUnion.magicHole) {
            numCorrupt ++;
        } else if (ftr->hdr != block) {
            numCorrupt ++;
        // now check for free
        } else if (block->_magicUnion.isHole == 1) {
            if (block->entry != 0) {
                numFree ++;
                ttlFree += block->size;

                if (block->size > largeSize) {
                    largeSize = block->size;
                }
            } else {
                numCorrupt ++;
            }
        // now check for alloc
        } else if (block->_magicUnion.isHole == 0) {
            if (block->entry == 0) {
                numAlloc ++;
                ttlAlloc += block->size;
            } else {
                numCorrupt ++;
            }
        }

        block = (KHeapHeader_t *)((char *)block + block->size);
    } while ((uint8_t *)block < kHeap->endAddr);

    if (!numCorrupt) return;
    else while (1);
}


#endif



//
// -- Panic the kernel as the result of a heap error
//    ----------------------------------------------
void HeapError(const char *from, const char *desc)
{
    DisableIRQ();
    kprintf("Heap Error!!! %s - %s\n", from, desc);
    while (true) {}
}




//
// -- Expand the heap size (we have the heap lock)
//    --------------------------------------------
size_t HeapExpand(void)
{
    if (!assert_msg(kHeap->endAddr < kHeap->maxAddr, "All Heap memory allocated; unable to create more")) {
        return 0;
    }

    size_t rv = 0;
    uint8_t *newEnd = kHeap->endAddr + HEAP_SIZE_INCR;
    KHeapHeader_t *hdr = (KHeapHeader_t *)kHeap->endAddr;

    if (newEnd > kHeap->maxAddr) newEnd = kHeap->maxAddr;

    while (kHeap->endAddr < newEnd) {
        pfn_t pfn = PmmAlloc(ORD_4K);
        MmuMapPage((addr64_t)kHeap->endAddr, pfn.frameBlock, PTE_KERNEL_DATA);
        kHeap->endAddr += PAGE_SIZE;
        rv += PAGE_SIZE;
    }

    KHeapFooter_t *ftr = (KHeapFooter_t *)((char *)kHeap->endAddr - sizeof(KHeapFooter_t));

    hdr->size = rv;
    ftr->_magicUnion.magicHole = hdr->_magicUnion.magicHole = HEAP_MAGIC;
    ftr->_magicUnion.isHole = hdr->_magicUnion.isHole = true;
    ftr->hdr = hdr;
    hdr->entry = HeapNewListEntry(hdr, true);

    HeapMergeLeft(hdr);

    HeapCheckHealth();

    return rv;
}




//
// -- Find the best fit hole in the list of holes
//
//    Find the smallest hole that has the size required.  Align the block as necessary and ensure the remaining block
//    is big enough.
//
//    ---------------------------------------------------------------------------------------------------------------
//
//    IMPORTANT PROGRAMMING NOTE:
//    The calling function must guarantee that adjustedSize be >= sizeof(KHeapHeader) + sizeof(KHeapFooter) + 1.
//    This function will not check its validity.
//
//    ---------------------------------------------------------------------------------------------------------------
OrderedList_t *HeapFindHole(size_t adjustedSize, bool align)
{
    OrderedList_t *wrk = NULL;
    size_t wrkSize;

    // First determine the right starting point for searching.
    if (adjustedSize < 512) wrk = kHeap->heapMemory;
    if (adjustedSize >= 512 && adjustedSize < 1024) wrk = kHeap->heap512;
    if (adjustedSize >= 1024 && adjustedSize < 4096) wrk = kHeap->heap1K;
    if (adjustedSize >= 4096 && adjustedSize < 16384) wrk = kHeap->heap4K;
    if (adjustedSize >= 16384) wrk = kHeap->heap16K;

    // in theory, wrk is now optimized for a faster search for the right size
    while (wrk) {    // while we have something to work with...
        if (wrk->size < adjustedSize) {
            wrk = wrk->next;
            continue;
        }

        // first entry of sufficient size and we are not aligning; use it
        if (wrk->size >= adjustedSize && !align) return wrk;

        // at this point, guaranteed to be looking for an aligned block
        // find the real block location; now, calculate the new block size
        wrkSize = wrk->size - (HeapCalcPageAdjustment(wrk) - (addr64_t)wrk->block);

        // check if we have overrun the block
        if (wrkSize <= 0) {
            wrk = wrk->next;
            continue;
        }

        // wrkSize now has the available memory for the block after adjusting
        // for page alignment; remember we pulled the size of the header out
        // check for a fit
        if (wrkSize >= adjustedSize - sizeof(KHeapHeader_t)) return wrk;

        // not big enough yet, move on
        wrk = wrk->next;
    }

    // no memory to allocate
    return 0;
}





//
// -- Free a block of memory back to the heap
//    ---------------------------------------
void HeapFree(void *mem)
{
    OrderedList_t *entry = 0;
    KHeapHeader_t *hdr;
    KHeapFooter_t *ftr;

    if (!mem) return;

    SpinlockLock(&heapLock);
    hdr = (KHeapHeader_t *)((uint8_t *)mem - sizeof(KHeapHeader_t));
    ftr = (KHeapFooter_t *)((uint8_t *)hdr + hdr->size - sizeof(KHeapFooter_t));
    HeapValidateHdr(hdr, "Heap structures have been overrun by data!!");

    HeapCheckHealth();

    if (hdr->_magicUnion.isHole) goto exit;
    if (hdr->_magicUnion.magicHole != HEAP_MAGIC || ftr->_magicUnion.magicHole != HEAP_MAGIC) goto exit;
    if (ftr->hdr != hdr) goto exit;

    HeapCheckHealth();
    entry = HeapMergeRight(hdr);
    HeapCheckHealth();

    entry = HeapMergeLeft(hdr);
    HeapCheckHealth();
    if (entry) hdr = entry->block;        // reset header if changed

    if (!entry) entry = hdr->entry;        // if nothing changes, get this entry

    hdr->_magicUnion.isHole = ftr->_magicUnion.isHole = 1;
    if (entry) HeapAddToList(entry);    // now add to the ordered list
    else (void)HeapNewListEntry(hdr, 1);

exit:
    HeapCheckHealth();
    CLEAN_HEAP();
    SpinlockUnlock(&heapLock);
}




//
// -- Initialize the heap structures
//
//    Create and initialize the internal Century heap structures.
//
//    Please note that we are allocating a starting block of memory statically.  This block is called
//    `heapMemoryBlock`.  The loader will have allocated frames for it but this heap is not located in the right area
//    of virtual address.  So,  part of the responsibility of this initialization step is to unmap these from the
//    kernel binary and then remap them into the Heap virtual address space at 0xd0000000.  By doing this, the
//    kernel should be able to get enough heap operational to begin to send messages, and then add more then the
//    PMM is operational.
//
//    Now, since I am moving the heap from the end of the kernel (which is how this was originally written), to a
//    standalone block of virtual address space, there are some chages that will need to be made.  Fortunately, the
//    design allows for this change relatively easily.
//
//    ---------------------------------------------------------------------------------------------------------------
void HeapInit(void)
{
#if DEBUG_HEAP == 1
    kprintf("Start heap initialization\n");
#endif

    addr64_t vAddr = heapStart;
    addr64_t vLimit = vAddr + INITIAL_HEAP;

#if DEBUG_HEAP == 1
    kprintf("Heap Start Address: %p\n", vAddr);
    kprintf("Heap End Address  : %p\n", vLimit);
#endif

    for ( ; vAddr < vLimit; vAddr += 0x1000) {
        kprintf("Mapping Heap page %p\n",vAddr);
        MmuMapPage(vAddr, PmmAlloc(ORD_4K).frameBlock, PTE_KERNEL_DATA);
        MmuPrintKernelMapping(vAddr);
    }

    // -- Set up the heap structure and list of open blocks
    KHeapFooter_t *tmpFtr;

    for (unsigned int i = 0; i < sizeof(fixedList); i ++) ((uint8_t *)fixedList)[i] = 0;

    kprintf("AFTER FIXED LIST INIT\n");
    for (addr64_t va = MMU_HEAP_START; va < INITIAL_HEAP + MMU_HEAP_START; va += 0x1000) {
        MmuPrintKernelMapping(va);
    }

    // -- Build the first free block which is all allocated
    fixedList[0].block = (KHeapHeader_t *)heapStart;
    fixedList[0].next = 0;
    fixedList[0].prev = 0;
    fixedList[0].size = INITIAL_HEAP;


    kprintf("AFTER FIXED LIST [0]\n");
    for (addr64_t va = MMU_HEAP_START; va < INITIAL_HEAP + MMU_HEAP_START; va += 0x1000) {
        MmuPrintKernelMapping(va);
    }

    _heap.strAddr = (uint8_t *)heapStart;
    _heap.endAddr = ((uint8_t *)_heap.strAddr) + fixedList[0].size;
    _heap.maxAddr = (uint8_t *)MMU_HEAP_END;


    kprintf("AFTER STRUCTURE INIT\n");
    for (addr64_t va = MMU_HEAP_START; va < INITIAL_HEAP + MMU_HEAP_START; va += 0x1000) {
        MmuPrintKernelMapping(va);
    }

    _heap.heapMemory = _heap.heap512 = _heap.heap1K =
            _heap.heap4K = _heap.heap16K = &fixedList[0];


    kprintf("AFTER POINTER ASSIGN\n");
    for (addr64_t va = MMU_HEAP_START; va < INITIAL_HEAP + MMU_HEAP_START; va += 0x1000) {
        MmuPrintKernelMapping(va);
    }

    kprintf("Create the first block\n");
    fixedList[0].block->_magicUnion.magicHole = HEAP_MAGIC;
    fixedList[0].block->_magicUnion.isHole = 1;
    fixedList[0].block->size = fixedList[0].size;
    fixedList[0].block->entry = &fixedList[0];


    kprintf("AFTER BLOCK INIT\n");          // <-- first bad
    for (addr64_t va = MMU_HEAP_START; va < INITIAL_HEAP + MMU_HEAP_START; va += 0x1000) {
        MmuPrintKernelMapping(va);
    }

    kprintf("Create the first footer\n");
    tmpFtr = (KHeapFooter_t *)(((char *)fixedList[0].block) +
            fixedList[0].size - sizeof(KHeapFooter_t));
    kprintf("  Footer Location = %p\n", tmpFtr);

    for (addr64_t va = MMU_HEAP_START; va < INITIAL_HEAP + MMU_HEAP_START; va += 0x1000) {
        MmuPrintKernelMapping(va);
    }

    tmpFtr->_magicUnion.magicHole = fixedList[0].block->_magicUnion.magicHole;
    kprintf("  Populated the magic number; set the first block\n");
    tmpFtr->hdr = fixedList[0].block;

    kprintf("Final initialization\n");
    fixedListUsed = 1;
    kHeap = &_heap;

#if DEBUG_HEAP == 1
    kprintf("Heap Created\n");
    kprintf("  Heap Start Location: %p\n", kHeap->strAddr);
    kprintf("  Current Heap Size..: %p\n", kHeap->endAddr - kHeap->strAddr);
    kprintf("  Heap End Location..: %p\n", kHeap->endAddr);
    kprintf("  Heap Max Size......: %p\n", kHeap->maxAddr - kHeap->strAddr);
    kprintf("  Hdr Address........: %p\n", fixedList[0].block);
    kprintf("  Ftr Address........: %p\n", tmpFtr);
    kprintf("  Block size.........: %x\n", fixedList[0].block->size);

    HeapCheckHealth();
#endif
}



//
// -- Merge this hole with the one on the left
//    ----------------------------------------
OrderedList_t *HeapMergeLeft(KHeapHeader_t *hdr)
{
    KHeapFooter_t *leftFtr = NULL;
    KHeapHeader_t *leftHdr = NULL;
    KHeapFooter_t *thisFtr = NULL;

    if (!assert(hdr != NULL)) HeapError("Bad Header passed into HeapMergeLeft()", "");

    thisFtr = (KHeapFooter_t *)((char *)hdr + hdr->size - sizeof(KHeapFooter_t));
    leftFtr = (KHeapFooter_t *)((char *)hdr - sizeof(KHeapFooter_t));

    // -- Check of this fits before dereferencing the pointer -- may end in `#PF` if first block
    if ((uint8_t *)leftHdr < kHeap->strAddr) return 0;
    leftHdr = leftFtr->hdr;

    if (!leftHdr->_magicUnion.isHole) return 0;        // make sure the left block is a hole

    HeapReleaseEntry(leftHdr->entry);

    leftHdr->size += hdr->size;
    thisFtr->hdr = leftHdr;
    leftHdr->_magicUnion.isHole = thisFtr->_magicUnion.isHole = 1;

    return HeapNewListEntry(leftHdr, 0);
}




//
// -- Merge a new hole with the existing hols on the right side of this one in memory
//    -------------------------------------------------------------------------------
OrderedList_t *HeapMergeRight(KHeapHeader_t *hdr)
{
    KHeapFooter_t *rightFtr;
    KHeapHeader_t *rightHdr;

    if (!assert(hdr != NULL)) HeapError("Bad Header passed into HeapMergeRight()", "");

    rightHdr = (KHeapHeader_t *)((uint8_t *)hdr + hdr->size);
    rightFtr = (KHeapFooter_t *)((uint8_t *)rightHdr + rightHdr->size - sizeof(KHeapFooter_t));

    if ((uint8_t *)rightFtr + sizeof(KHeapFooter_t) > kHeap->endAddr) return 0;
    HeapValidateHdr(rightHdr, "rightHeader in HeapMergeRight()");
    if (!rightHdr->_magicUnion.isHole) return 0;        // make sure the left block is a hole

    HeapReleaseEntry(rightHdr->entry);
    hdr->size += rightHdr->size;
    rightFtr->hdr = hdr;
    hdr->_magicUnion.isHole = rightFtr->_magicUnion.isHole = 1;

    return HeapNewListEntry(hdr, 0);
}




//
// -- Create a new list entry for the hole
//    ------------------------------------
OrderedList_t *HeapNewListEntry(KHeapHeader_t *hdr, bool add)
{
    int i;
    OrderedList_t *ret;
    extern OrderedList_t fixedList[ORDERED_LIST_STATIC];

    assert(hdr != NULL);

    // Assume the hdr to be good; entry does not pass test
    for (i = 0; i < ORDERED_LIST_STATIC; i ++) {
        if (!fixedList[i].block) {
            ret = &fixedList[i];
            ret->block = hdr;
            ret->size = hdr->size;
            ret->next = ret->prev = 0;
            hdr->entry = ret;

            if (add) HeapAddToList(ret);

            HeapValidateHdr(hdr, "Created HeapNewListEntry()");
            return ret;
        }
    }

    HeapError("Unable to allocate a free OrderedList entry", "");
    return 0;
}



//
// -- Release an entry from the ordered list
//
//    Release an OrderedList Entry and put it back in the pool of available entries to use.
//
//    On calling, the contents of entry have the following characteristics:
//    +-----------------------------------------------------------------+
//    | Entry                                                           |
//    +-----------------------------------------------------------------+
//    |  block -- points to proper header                               |
//    |  size  -- the size of the block, with header/footer             |
//    |  prev  -- points to the previous (smaller) block (may be null)  |
//    |  next  -- points to the next (larger) block (may be null)       |
//    +-----------------------------------------------------------------+
//    |  block->entry -- is equal to the parm entry                     |
//    +-----------------------------------------------------------------+
//
//    On exit, the following characteristics:
//    +-----------------------------------------------------------------+
//    | Entry                                                           |
//    +-----------------------------------------------------------------+
//    |  block -- zero                                                  |
//    |  size  -- zero                                                  |
//    |  prev  -- zero [through RemoveFromList()]                       |
//    |  next  -- zero [through RemoveFromList()]                       |
//    +-----------------------------------------------------------------+
//    |  block->entry -- zero                                           |
//    +-----------------------------------------------------------------+
//
//    if on entry, entry->next != null, then entry->next->prev is set to entry->prev.
//
//    if on entry, entry->prev != null, then entry->prev->next is set to entry->next.
//
//   ----------------------------------------------------------------------------------------------------------------
void HeapReleaseEntry(OrderedList_t *entry)
{
    if (!assert(entry != NULL)) HeapError("NULL entry in HeapReleaseEntry()", "");
    HeapValidateHdr(entry->block, "HeapReleaseEntry()");

    // verify removed from list and remove if necessary
    if (entry->next || entry->prev || entry->block->entry) {
        HeapRemoveFromList(entry);
    }

    // clear out the data
    entry->block->entry = 0;
    entry->block = 0;
    entry->size = 0;
}



//
// -- Remove an entry from the Ordered List
//
//    Remove an ordered list entry from the list.
//
//    On calling, the contents of entry have the following characteristics:
//    +-----------------------------------------------------------------+
//    | Entry                                                           |
//    +-----------------------------------------------------------------+
//    |  block -- points to proper header                               |
//    |  size  -- the size of the block, with header/footer             |
//    |  prev  -- points to the previous (smaller) block (may be null)  |
//    |  next  -- points to the next (larger) block (may be null)       |
//    +-----------------------------------------------------------------+
//    |  block->entry -- is equal to the parm entry                     |
//    +-----------------------------------------------------------------+
//
//    On exit, the following characteristics:
//    +-----------------------------------------------------------------+
//    | Entry                                                           |
//    +-----------------------------------------------------------------+
//    |  prev  -- zero                                                  |
//    |  next  -- zero                                                  |
//    +-----------------------------------------------------------------+
//    |  block->entry -- unchanged (an important fact to remember)      |
//    +-----------------------------------------------------------------+
//    |  hKeap->heapMemory -- may be NULL on return if last entry is    |
//    |                       removed                                   |
//    |  hKeap->heap512    -- may be NULL on return if last entry is    |
//    |                       removed or nothing is >= 512 bytes        |
//    |  hKeap->heap4K     -- may be NULL on return if last entry is    |
//    |                       removed or nothing is >= 4096 bytes       |
//    |  hKeap->heap16K    -- may be NULL on return if last entry is    |
//    |                       removed or nothing is >= 16384 bytes      |
//    +-----------------------------------------------------------------+
//
//    if on entry, entry->next != null, then entry->next->prev is set to
//    entry->prev.
//
//    if on entry, entry->prev != null, then entry->prev->next is set to
//    entry->next.
//
//    ---------------------------------------------------------------------------------------------------------------
void HeapRemoveFromList(OrderedList_t *entry)
{
    if (!assert(entry != NULL)) HeapError("NULL entry in HeapRemoveFromList()", "");
    HeapValidateHdr(entry->block, "HeapRemoveFromList()");

    if (kHeap->heapMemory == entry) {
        kHeap->heapMemory = kHeap->heapMemory->next;
    }

    if (kHeap->heap512 == entry) {
        kHeap->heap512 = kHeap->heap512->next;
    }

    if (kHeap->heap1K == entry) {
        kHeap->heap1K = kHeap->heap1K->next;
    }

    if (kHeap->heap4K == entry) {
        kHeap->heap4K = kHeap->heap4K->next;
    }

    if (kHeap->heap16K == entry) {
        kHeap->heap16K = kHeap->heap16K->next;
    }

    if (entry->next) entry->next->prev = entry->prev;
    if (entry->prev) entry->prev->next = entry->next;

    entry->next = entry->prev = 0;
}



//
// -- Split a block to the indicated size
//
//    Split an entry to the provided adjustToSize.  This includes adding a new entry for the newly created hole into
//    the heap list.
//
//    +------------------------------------------------------------------+
//    |  The entry before splitting.  Split will occur at some location  |
//    |  within the entry.                                               |
//    +------------------------------------------------------------------+
//
//    +------------------+-----------------------------------------------+
//    |  The new header  |  A brand new entry inserted into the          |
//    |  and block of    |  ordered list for the remaining free memory.  |
//    |  memory.         |                                               |
//    +------------------+-----------------------------------------------+
//
//    ---------------------------------------------------------------------------------------------------------------
KHeapHeader_t *HeapSplitAt(OrderedList_t *entry, size_t adjustToSize)
{
    KHeapHeader_t *newHdr, *oldHdr;
    KHeapFooter_t *newFtr, *oldFtr;
    size_t newSize;

    if (!assert(entry != NULL)) HeapError("NULL entry in HeapSplitAt()", "");
    HeapValidateHdr(entry->block, "HeapSplitAt()");
    HeapValidatePtr("HeapSplitAt()");

    // initialize the working variables
    oldHdr = entry->block;
    oldFtr = (KHeapFooter_t *)((uint8_t *)oldHdr + oldHdr->size - sizeof(KHeapFooter_t));
    newHdr = (KHeapHeader_t *)((uint8_t *)oldHdr + adjustToSize);
    newFtr = (KHeapFooter_t *)((uint8_t *)newHdr - sizeof(KHeapFooter_t));
    newSize = oldHdr->size - adjustToSize;

    HeapReleaseEntry(entry);        // release entry; will replace with back half

    // size the allocated block properly
    oldHdr->size = adjustToSize;
    oldHdr->_magicUnion.isHole = 0;
    newFtr->hdr = oldHdr;
    newFtr->_magicUnion.magicHole = oldHdr->_magicUnion.magicHole;

    // create the new hole and add it to the list
    newHdr->_magicUnion.magicHole = HEAP_MAGIC;
    newHdr->_magicUnion.isHole = 1;
    newHdr->size = newSize;
    oldFtr->_magicUnion.magicHole = newHdr->_magicUnion.magicHole;
    oldFtr->hdr = newHdr;

    (void)HeapNewListEntry(newHdr, 1);

    // make sure we didn't make a mess
    HeapValidateHdr(oldHdr, "HeapSplitAt [oldHdr]");
    HeapValidateHdr(newHdr, "HeapSplitAt [newHdr]");

    // return the header to the allocated block
    return oldHdr;
}




#if DEBUG_HEAP == 1


//
// -- Validate a heap header block to ensure it has not been overrun
//    --------------------------------------------------------------
void HeapValidateHdr(KHeapHeader_t *hdr, const char *from)
{
    KHeapFooter_t *ftr;

    if (!hdr) {
        HeapError(from, "Unable to validate NULL header");
    }

    if ((char *)hdr < (char *)kHeap->strAddr) {
        HeapError(from, "Heap out of bounds");
    }

    ftr = (KHeapFooter_t *)((char *)hdr + hdr->size - sizeof(KHeapFooter_t));

    if ((hdr->_magicUnion.magicHole & 0xfffffffffffffffe) != HEAP_MAGIC) {
        HeapError(from, "Invalid Heap Header Magic Number");
    }

    if ((ftr->_magicUnion.magicHole & 0xfffffffffffffffe) != HEAP_MAGIC) {
        HeapError(from, "Invalid Heap Footer Magic Number");
    }

    if (hdr->_magicUnion.magicHole != ftr->_magicUnion.magicHole) {
        HeapError(from, "Header/Footer Magic Number/Hole mismatch");
    }

    if (hdr->_magicUnion.isHole == 1 && hdr->entry == 0) {
        HeapError(from, "Heap hole has no ordered list entry");
    }

    if (hdr->_magicUnion.isHole == 0 && hdr->entry != 0) {
        HeapError(from, "Heap allocated block has an ordered list entry");
    }

    if (hdr->entry && hdr->entry->block != hdr) {
        HeapError(from, "Entry does not point to this header");
    }

    if (hdr->entry && hdr->entry->size != hdr->size) {
        HeapError(from, "Header/Entry size mismatch");
    }
}



//
// -- Check the heap structure
//    ------------------------
void HeapValidatePtr(const char *from)
{
    if (!kHeap->heapMemory) {
        HeapError(from, "Start of heapMemory is empty");
    }

    if (!kHeap->heapMemory) return;

    HeapValidateHdr(kHeap->heapMemory->block, from);
}


#endif



//
// -- Dump the heap information
//    -------------------------
void DumpHeapInfo(void)
{
    kprintf("Critical Heap Information:\n");
    kprintf("  Heap Start Location: %p\n", kHeap->strAddr);
    kprintf("  Current Heap Size..: %p\n", kHeap->endAddr - kHeap->strAddr);
    kprintf("  Heap End Location..: %p\n", kHeap->endAddr);
    kprintf("  Heap Max Size......: %p\n", kHeap->maxAddr - kHeap->strAddr);


#if DEBUG_HEAP == 1
    for (int i = 0; i < ORDERED_LIST_STATIC; i ++) {
        if (fixedList[i].block && fixedList[i].block->_magicUnion.isHole == 1) {
            kprintf("    Hole %d at %p is 0x%x bytes\n", i, fixedList[i].block, fixedList[i].block->size);
        }
    }
#endif
}




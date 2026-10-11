//===================================================================================================================
//
//  mmu.boot.s -- This assembly file creates the normal MMU tables for the kernel at 4KL granule size.
//
//        Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//
//  Everything in this source file is called after the stack is set up.  All the normal ABI rules should apply.
//
//  We will be using 38-bit address space for the upper kernel space.  This means that the address space will be
//  from 0xffff_ffc0_0000_0000 to 0xffff_ffff_ffff_ffff.
//
//  Moreover, the address space from 0xffff_ffff_c000_0000 to 0xffff_ffff_ffff_ffff will contain the MMU tables
//  recursive mapping.  Each table will occupy the following address space:
//  * L1: 0xffff_ffff_ffff_f000 to 0xffff_ffff_ffff_ffff
//  * L2: 0xffff_ffff_ffe0_0000 to 0xffff_ffff_ffff_efff
//  * L3: 0xffff_ffff_c000_0000 to 0xffff_ffff_ffcf_ffff
//
//  This is adapted from this resource: https://wiki.osdev.org/Page_Tables#4_KiB_pages_3.
//
//  Additionally, the memory map we will be using (with the help of ChatGPT) is:
//  * 0xffff_ff80_0000_0000 -- kernel code, data, bss, etc.
//  * 0xffff_ff90_0000_0000 -- kernel stacks
//  * 0xffff_ffa0_0000_0000 -- loaded modules (when I get there!)
//  * 0xffff_ffc0_0000_0000 -- kernel heap/slab memory
//  * 0xffff_ffe0_0000_0000 -- MMIO Mapping
//  * 0xffff_ffe8_0000_0000 -- low memory linear mapping (I see the benefit, but have not used this yet)
//  * 0xffff_ffff_0000_0000 -- PMM Metadata & possibly more
//  * 0xffff_ffff_0100_0000 -- Internal 2M log for core 0
//  * 0xffff_ffff_0120_0000 -- Internal 2M log for core 1
//  * 0xffff_ffff_0140_0000 -- Internal 2M log for core 2
//  * 0xffff_ffff_0160_0000 -- Internal 2M log for core 3
//  * 0xffff_ffff_0080_0000 -- Debugger Communication Section
//  * 0xffff_ffff_c000_0000 -- MMU Tables recursive mapping
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2025-Jul-24  Initial   0.0.0   ADCL  Initial version
//  2025-Jul-31  Initial   0.0.0   ADCL  Adapt a version of the MMU manager from Century-64.
//
//===================================================================================================================


    .section    .text.boot
    .globl      EarlyKernelMmuInit
    .globl      EarlyMapStack
    .globl      ttbr1Value
    .globl      EarlyMapPage
    .globl      EarlyPmmAlloc
    .globl      earlyPmmLoc
    .globl      stack1
    .globl      stack2
    .globl      stack3

    .equ        FRAME, 0x1000


    .equ        L1_TABLE_BASE, 0xfffffffffffff000
    .equ        L2_TABLE_BASE, 0xffffffffffe00000
    .equ        L3_TABLE_BASE, 0xffffffffc0000000


    .include    "asm.inc"



//
// -- These are the flag values needed for the Page Descriptors
//    ---------------------------------------------------------
    .align      3
kernelCode:
    .quad       PTE_KERNEL_CODE
kernelRoData:
    .quad       PTE_KERNEL_RODATA
kernelData:
    .quad       PTE_KERNEL_DATA
kernelDevice:
    .quad       PTE_KERNEL_DEVICE
kernelL1Block:
    .quad       PTE_KERNEL_DATA_1G


//===================================================================================================================



//
// -- qword EarlyL1Table(qword addr) -- for any given address, return the vurtual address of the required L1 Table.
//                                      In actuality, this can only be 1 possible address, but let's go through the
//                                      motions anyway.
//
//    Registers:
//    * x0: input = VA; output = L1 Table Base for the VA
//    ---------------------------------------------------------------------------------------------------------------
EarlyL1Table:
    stp     x29, x30, [sp, #-16]!       // Push frame pointer and link register
    mov     x29, sp                     // Set frame pointer to current stack pointer

    mov     x0, L1_TABLE_BASE           // return the L1 Table starting address

    ldp     x29, x30, [sp], #16         // Restore frame pointer and return address
    ret                                 // Return to caller



//===================================================================================================================



//
// -- qword EarlyL2Table(qword addr) -- for any given address, return the virtual address of the required L2 Table.
//
//    Registers:
//    * x0: input = VA; output = L2 Table Base for the VA
//    -------------------------------------------------------------------------------------------------------------

EarlyL2Table:
    stp     x29, x30, [sp, #-16]!       // Push frame pointer and link register
    mov     x29, sp                     // Set frame pointer to current stack pointer

    lsr     x0, x0, #(21 - 3)           // adjust to the L2 part of the address
    and     x0, x0, 0x00000000001ff000  // truncate to the proper bits
    add     x0, x0, #L2_TABLE_BASE      // Offset to the proper table starting address

    ldp     x29, x30, [sp], #16         // Restore frame pointer and return address
    ret                                 // Return to caller



//===================================================================================================================



//
// -- qword EarlyL3Table(qword addr) -- for any given address, return the virtual address of the required L3 Table.
//
//    Registers:
//    * x0: input = VA; output = L3 Table Base for the VA
//    * x1: temp
//    --------------------------------------------------------------------------------------------------------------

EarlyL3Table:
    stp     x29, x30, [sp, #-16]!       // Push frame pointer and link register
    mov     x29, sp                     // Set frame pointer to current stack pointer

    lsr     x0, x0, #(12 - 3)           // adjust to the L3 part of the address
    mov     x1, 0x000000003ffff000      // get the mask for the L3 address part
    and     x0, x0, x1                  // truncate to the proper bits
    mov     x1, #L3_TABLE_BASE          // get the start of the L3 table address range
    add     x0, x0, x1                  // Offset to the proper table starting address

    ldp     x29, x30, [sp], #16         // Restore frame pointer and return address
    ret                                 // Return to caller



//===================================================================================================================


//
// -- qword EarlyL1Offset(qword addr) -- for any given address, return the offset from the start of the table (in
//                                       bytes) for the actual table entry.
//
//    * x0: input = VA; output = L1 Table Offset for the VA
//    ------------------------------------------------------------------------------------------------------------

EarlyL1Offset:
    stp     x29, x30, [sp, #-16]!       // Push frame pointer and link register
    mov     x29, sp                     // Set frame pointer to current stack pointer

    lsr     x0, x0, #(30 - 3)           // shift right 30 bits (less 3 for qwords)
    and     x0, x0, #(511 << 3)         // calc the final address (in qwords)

    ldp     x29, x30, [sp], #16         // Restore frame pointer and return address
    ret                                 // Return to caller



//===================================================================================================================



//
// -- qword EarlyL2Offset(qword addr) -- for any given address, return the offset from the start of the table (in
//                                       bytes) for the actual table entry.
//
//    * x0: input = VA; output = L2 Table Offset for the VA
//    ------------------------------------------------------------------------------------------------------------

EarlyL2Offset:
    stp     x29, x30, [sp, #-16]!       // Push frame pointer and link register
    mov     x29, sp                     // Set frame pointer to current stack pointer

    lsr     x0, x0, #(21 - 3)           // shift right 21 bits (less 3 for qwords)
    and     x0, x0, #(511 << 3)         // calc the final address (in qwords)

    ldp     x29, x30, [sp], #16         // Restore frame pointer and return address
    ret                                 // Return to caller



//===================================================================================================================



//
// -- qword EarlyL3Offset(qword addr) -- for any given address, return the offset from the start of the table (in
//                                       bytes) for the actual table entry.
//
//    * x0: input = VA; output = L3 Table Offset for the VA
//    ------------------------------------------------------------------------------------------------------------

EarlyL3Offset:
    stp     x29, x30, [sp, #-16]!       // Push frame pointer and link register
    mov     x29, sp                     // Set frame pointer to current stack pointer

    lsr     x0, x0, #(12 - 3)           // shift right 21 bits (less 3 for qwords)
    and     x0, x0, #(511 << 3)         // calc the final address (in qwords)

    ldp     x29, x30, [sp], #16         // Restore frame pointer and return address
    ret                                 // Return to caller



//===================================================================================================================



//
// -- keep track of the next frame to allocate
//    ----------------------------------------
    .align      3
earlyPmmLoc:
    .quad       __end



//
// -- This variable keeps track of the TTBR1 tables
//    ---------------------------------------------
    .align      3
ttbr1Value:
    .quad       0



//
// -- The variables to keep track of individual core stacks
//    -----------------------------------------------------
    .align      3
stack1:
    .quad       0

    .align      3
stack2:
    .quad       0

    .align      3
stack3:
    .quad       0



//===================================================================================================================



//
// -- qword EarlyPmmAlloc(void) -- The early allocator before the real PMM takes control
//
//    Registers:
//    * x0 -- output: frame to use
//    * x1 -- temp
//    * x2 -- temp
//    ----------------------------------------------------------------------------------
EarlyPmmAlloc:
    stp     x29, x30, [sp, #-16]!       // Push frame pointer and link register
    mov     x29, sp                     // Set frame pointer to current stack pointer

    adr     x2, earlyPmmLoc             // Get the address of the variable
    ldr     x0, [x2]                    // Get the next frame

    add     x1, x0, #FRAME              // move to the next frame
    str     x1, [x2]                    // store the value for the next allcation

    // -- clear the frame just to make sure there are no side effects
    stp     x0, x1, [sp, #-16]!         // Save x0 and x1 on the stack
    mov     x2, x1                      // move the end loc up to x2
    mov     x1, x0                      // move the start loc up to x1

    bl      Clear                       // clear the frame

    ldp     x0, x1, [sp], #16           // Restore x0 and x1

    ldp     x29, x30, [sp], #16         // Restore frame pointer and return address
    ret                                 // Return to caller



//===================================================================================================================



//
// -- void EarlyMapPage(qword va, qword pa, qword flags) -- Map a Virtual Address (VA) to a frame
//
//    Map the specified virtual address to the specified physical address using the current
//    TTBR1_EL1 table.  `pa` may be passed in as -1, in which case the virtual address is
//    prepared, but not mapped to any physical address.
//
//    This function will check each tree level to ensure that the level is populated (present)
//    and if not, it will create and initialize it.
//
//    For the moment, all the entries will be bitwise or'd with 0x03.
//
//    Registers:
//    * x0  -- input: VA to map (though not required by the ABI, this register is preserved)
//    * x1  -- input: frame to map (though not required by the ABI, this register is preserved)
//    * x2  -- input: page flags (though not required by the ABI, this register is preserved)
//    * x19 -- saved: VA to map
//    * x20 -- saved: frame PA to map
//    * x21 -- saved: Flags for the page
//    * x22 -- saved: current table pointer
//    * x23 -- saved: table offset
//    * x24 -- saved: extra
//    -------------------------------------------------------------------------------------------------
EarlyMapPage:
    stp     x29, x30, [sp, #-16]!       // Push frame pointer and link register
    mov     x29, sp                     // Set frame pointer to current stack pointer
    stp     x19, x20, [sp, #-16]!       // Push x19 (VA save) and x20 (PA save)
    stp     x21, x22, [sp, #-16]!       // Push x21 (Flags save) and x22 (current table pointer)
    stp     x23, x24, [sp, #-16]!       // Push x23 (Table Offset) and x24 (extra)

//-------------------------------------------------------------------------------------------------------------------
// Execute some sanity checks for the values passed in
//-------------------------------------------------------------------------------------------------------------------

    bic     x0, x0, #0xfff              // align the VA properly
    bic     x1, x1, #0xfff              // align the PA properly
    orr     x2, x2, #3                  // make sure the minimum flags are set

    mov     x19, x0                     // save the VA
    mov     x20, x1                     // save the PA
    mov     x21, x2                     // save the flags

//-------------------------------------------------------------------------------------------------------------------
// First, we get the virtual address of the L1 table.  This table is guaranteed to exist since paging is enabled.
// If it was not, we would have much bigger problems long before ever getting to this place in the code.
//-------------------------------------------------------------------------------------------------------------------

.l1:
    bl      EarlyL1Table                // get the address of the L1 table
    mov     x22, x0                     // save the table into the table pointer register


//-------------------------------------------------------------------------------------------------------------------
// Now we have the following state:
// x19 -- the virtual address we want to map
// x20 -- the physical address we want to back the va
// x21 -- the flags we will use the map the page
// x22 -- the virtual address of the L1 table
//
// Now we want to go calculate the offset of the L1 table we want to check.
//-------------------------------------------------------------------------------------------------------------------


    mov     x0, x19                     // get the virtual address we want to map
    bl      EarlyL1Offset               // get the offset into the L1 table
    mov     x23, x0                     // save the offset to the working register



//-------------------------------------------------------------------------------------------------------------------
// x19 -- the virtual address we want to map
// x20 -- the physical address we want to back the va
// x21 -- the flags we will use the map the page
// x22 -- the virtual address of the L1 table
// x23 -- the offset into the L1 table for the entry of interest
//
// The next thing to do is check the entry to make sure it is present.  We can do this as an offset from x22.
//-------------------------------------------------------------------------------------------------------------------

    ldr     x0, [x22, x23]              // get the entry from the table
    and     x0, x0, #1                  // is the entry mapped?
    cbnz    x0, .l2                     // if it is mapped, move the the L2 checks



//-------------------------------------------------------------------------------------------------------------------
// If we made it to this point, we do not have a 'present' L2 table for the virtual address in question.  We need
// to make one.  The registers have the following values:
// x19 -- the virtual address we want to map
// x20 -- the physical address we want to back the va
// x21 -- the flags we will use the map the page
// x22 -- the virtual address of the L1 table
// x23 -- the offset into the L1 table for the entry of interest
//
// So, out next step is to call `EarlyPmmAlloc` to properly create a new table for us.  Then we can insert the
// shiny new table into our structures and continue mapping.
//-------------------------------------------------------------------------------------------------------------------

    bl      EarlyPmmAlloc               // get a new table frame
    orr     x0, x0, x21                 // set the flags properly
    str     x0, [x22, x23]              // store the value in the tables


.l2:
//-------------------------------------------------------------------------------------------------------------------
// now, at this point we know we have a good L2 table and can safely reference it.  Our next step is to get the
// virtual address of this L2 table.  Our registers are currently as follows:
// x19 -- the virtual address we want to map
// x20 -- the physical address we want to back the va
// x21 -- the flags we will use the map the page
// x22 -- the virtual address of the L1 table
// x23 -- the offset into the L1 table for the entry of interest
//
// so we call the function to get the proper L2 table address.
//-------------------------------------------------------------------------------------------------------------------

    mov     x0, x19                     // get the VA we are working with
    bl      EarlyL2Table                // get the table address
    mov     x22, x0                     // save the table in the working register



//-------------------------------------------------------------------------------------------------------------------
// Now we have the following state:
// x19 -- the virtual address we want to map
// x20 -- the physical address we want to back the va
// x21 -- the flags we will use the map the page
// x22 -- the virtual address of the L2 table
// x23 -- not relevant to the current situation
//
// Now we want to go calculate the index of the L2 table we want to check.
//-------------------------------------------------------------------------------------------------------------------

    mov     x0, x19                     // get the VA we are working with
    bl      EarlyL2Offset               // get the offset into the table
    mov     x23, x0                     // save the offset to the working register


//-------------------------------------------------------------------------------------------------------------------
// Now we have the following state:
// x19 -- the virtual address we want to map
// x20 -- the physical address we want to back the va
// x21 -- the flags we will use the map the page
// x22 -- the virtual address of the L2 table
// x23 -- the offset into the L2 table for the entry we are interested in
//
// The next thing to do is check the entry to make sure it is present.  We can do this as an offset from x22.
//-------------------------------------------------------------------------------------------------------------------

    ldr     x0, [x22, x23]              // get the entry from the table
    and     x0, x0, #1                  // is the entry mapped?
    cbnz    x0, .l3                     // if it is mapped, move the the L3 checks



//-------------------------------------------------------------------------------------------------------------------
// If we made it to this point, we do not have a 'present' L2 table for the virtual addr in question.  We need to
// make one.  The registers have the following values:
// x19 -- the virtual address we want to map
// x20 -- the physical address we want to back the va
// x21 -- the flags we will use the map the page
// x22 -- the virtual address of the L2 table
// x23 -- the offset into the L2 table for the entry we are interested in
//
// So, out next step is to call `EarlyPmmAlloc` to properly create a new table for us.  Then we can insert the
// shiny new table into our structures and continue mapping.
//-------------------------------------------------------------------------------------------------------------------

    bl      EarlyPmmAlloc               // get a new table frame
    orr     x0, x0, x21                 // set the flags properly
    str     x0, [x22, x23]              // store the value in the tables



.l3:
//-------------------------------------------------------------------------------------------------------------------
// now, at this point we know we have a good L3 table and can safely reference it.  Our next step is to get the
// virtual address of this L3 table.  Our registers are currently as follows:
// x19 -- the virtual address we want to map
// x20 -- the physical address we want to back the va
// x21 -- the flags we will use the map the page
// x22 -- the virtual address of the L2 table
// x23 -- the offset into the L2 table for the entry we are interested in
//
// first check if we need to actually map an physical frame or allocate a new one
//-------------------------------------------------------------------------------------------------------------------

    cmp     x20, #-1                    // are we getting our own frame?
    b.ne    .map                        // if we have a frame, skipp allocating one


//-------------------------------------------------------------------------------------------------------------------
// If we made it here, we need to allocate a frame from the Early PMM.  Once we do this we will replace the value
// in x22 with our newly minted physical address.  Our registers are currently as follows:
// x19 -- the virtual address we want to map
// x20 -- -1
// x21 -- the flags we will use the map the page
// x22 -- the virtual address of the L2 table
// x23 -- the offset into the L2 table for the entry we are interested in
//
// first check if we need to actually map an physical frame or allocate a new one
//-------------------------------------------------------------------------------------------------------------------


    bl      EarlyPmmAlloc               // get a new frame
    mov     x20, x0                     // save it in the proper register


.map:
//-------------------------------------------------------------------------------------------------------------------
// we got here, so we need to get the virtual address of the L3 table.  Our registers are currently as follows:
// x19 -- the virtual address we want to map
// x20 -- a properly vetted physical frame address
// x21 -- the flags we will use the map the page
// x22 -- the virtual address of the L2 table
// x23 -- the offset into the L2 table for the entry we are interested in
//-------------------------------------------------------------------------------------------------------------------


    mov     x0, x19                     // get the virtual address
    bl      EarlyL3Table                // get the L3 table address
    mov     x22, x0                     // save the table address in the working register


//-------------------------------------------------------------------------------------------------------------------
// Now we have the following state:
// x19 -- the virtual address we want to map
// x20 -- a properly vetted physical frame address
// x21 -- the flags we will use the map the page
// x22 -- the virtual address of the L3 table
// x23 -- not relevant to this table
//
// Now we want to go calculate the index of the L3 table we want to check.
//-------------------------------------------------------------------------------------------------------------------


    mov     x0, x19                     // get the virtual address
    bl      EarlyL3Offset               // get the offset into the L3 table
    mov     x23, x0                     // save this offset into the working register


//-------------------------------------------------------------------------------------------------------------------
// Now we have the following state:
// x19 -- the virtual address we want to map
// x20 -- a properly vetted physical frame address
// x21 -- the flags we will use the map the page
// x22 -- the virtual address of the L3 table
// x23 -- the offset into the L3 table
//
// now all we need to do is map the page.
//-------------------------------------------------------------------------------------------------------------------


    orr     x0, x20, x21                // combine the physical address and the flags
    str     x0, [x22, x23]              // store the value in the L3 table


    dsb     ishst                       // Ensure table write is complete
    tlbi    vae1is, x19                 // Invalidate address in the TLB
    dsb     ish                         // Ensure invalidation completes
    isb                                 // Synchronize execution context


//-------------------------------------------------------------------------------------------------------------------
// clean up and exit, though it is not required, be nice and restore the values of x0, x1, and x2
//-------------------------------------------------------------------------------------------------------------------
.out:
    mov     x0, x19                     // restore x0 to be nice
    mov     x1, x20                     // restore x1 to be nice
    mov     x2, x21                     // restore x2 to be nice

    ldp     x23, x24, [sp], #16         // Restore x23 and x24
    ldp     x21, x22, [sp], #16         // Restore x21 and x22
    ldp     x19, x20, [sp], #16         // Restore x19 and x20
    ldp     x29, x30, [sp], #16         // Restore frame pointer and return address

    ret                                 // Return to caller




//
// -- Complete the Early MMU initialization for the kernel space MMU
//    --------------------------------------------------------------
    .align      3
textStartPhys:
    .quad   __text_start_phys

    .align      3
roDataStartVirt:
    .quad   __rodata_start_virt

    .align      3
dataStartVirt:
    .quad   __data_start_virt

    .align      3
bssEndVirt:
    .quad   __bss_end_virt

    .align      3
timer:
    .quad   0xffffffe001000000



EarlyKernelMmuInit:
    stp     x29, x30, [sp, #-16]!       // Push frame pointer and link register
    mov     x29, sp                     // Set frame pointer to current stack pointer
    stp     x9, x10, [sp, #-16]!        // Push x9 and x10
    stp     x11, x12, [sp, #-16]!       // Push x11 and x12

    bl      EarlyPmmAlloc               // Get a frame for the recursive map
    adr     x1, ttbr1Value              // get the storage location
    str     x0, [x1]                    // and save the value for later

    add     x1, x0, #0xff8              // get the address of the entry which will point to itself

    adr     x2, kernelData              // get the address of the kernelData constants
    ldr     x2, [x2]                    // ... and load the value
    orr     x2, x0, x2                  // or these bits together for the entry contents
    str     x2, [x1]                    // recursively map this entry

    orr     x0, x0, #1                  // set CnP flag (Common not Private)
    msr     ttbr1_el1, x0               // map the MMU tables

    dsb     ish                         // Ensure table write is complete
    tlbi    vmalle1is                   // Invalidate the entire TLB
    dsb     ish                         // Ensure invalidation completes
    isb                                 // Synchronize execution context


    //-------------------------------------------------------------------------------------------------------------
    // -- As of this point, it is expected that we should be able to use the normal high memory to map pages.
    //    From here on out, there should be no need to worry about physical addresses.  We should be able to map
    //    the kernel into upper memory and let it go.
    //-------------------------------------------------------------------------------------------------------------


    adr     x9, kernelData              // get the address holding the kernelData constant
    ldr     x9, [x9]                    // ... and load its value
    adr     x10, kernelCode             // get the address holding the kernelCode
    ldr     x10, [x10]                  // ... and load its value
    adr     x11, kernelRoData           // get the address holding the kernelRoData
    ldr     x11, [x11]                  // ... and load its value
    adr     x12, kernelDevice           // get the address holding the kernelDevice
    ldr     x12, [x12]                  // ... and load its value


    // -- map the first kernel page, data up to the boot location
    mov     x0, 0xffffff8000000000      // the start of the kernel space
    mov     x4, x0                      // save this for later; TODO: REMOVE THIS LINE
    adr     x3, textStartPhys           // get the local address of the text start variable
    ldr     x3, [x3]                    // the start of kernel code
    add     x3, x3, x4                  // TODO: REMOVE THIS LINE WHEN KERNEL IS UPPER MEM

    mov     x1, xzr                     // the first frame to map
    mov     x2, x9                      // set the flags - kernel data


.loop1:
    cmp     x3, x0                      // have we reached the end of this section?
    b.eq    .ktext                      // if so, move on to mapping the kernel code

    bl      EarlyMapPage                // map the page, which preserves x0, x1, and x2


    add     x0, x0, #FRAME              // move to the next page 0xffffffc000000000
    add     x1, x1, #FRAME              // move to the next frame
    b       .loop1                      // iterate


.ktext:
    adr     x3, roDataStartVirt         // the start of read only data
    ldr     x3, [x3]                    // ... and load the value

    mov     x2, x10                     // set the flags - kernel code

.loop2:
    cmp     x3, x0                      // have we reached the end of this section?
    b.eq    .krodata                    // if so, move on to mapping the read only data

    bl      EarlyMapPage                // map the page, which preserves x0, x1, and x2

    add     x0, x0, #FRAME              // move to the next page 0xffffffc000000000
    add     x1, x1, #FRAME              // move to the next frame
    b       .loop2                      // iterate



.krodata:
    adr     x3, dataStartVirt           // the start of r/w data
    ldr     x3, [x3]                    // ... and load the value

    mov     x2, x11                      // set the flags - ro data

.loop3:
    cmp     x3, x0                      // have we reached the end of this section?
    b.eq    .kdata                      // if so, move on to mapping the read/write data

    bl      EarlyMapPage                // map the page, which preserves x0, x1, and x2

    add     x0, x0, #FRAME              // move to the next page 0xffffffc000000000
    add     x1, x1, #FRAME              // move to the next frame
    b       .loop3                      // iterate


.kdata:
    adr     x3, bssEndVirt              // the end of the kernel
    ldr     x3, [x3]                    // ... and load the value

    mov     x2, x9                      // set the flags - data

.loop4:
    cmp     x3, x0                      // have we reached the end of this section?
    b.eq    .map.out                    // if so, move on to mapping the mmio pages

    bl      EarlyMapPage                // map the page, which preserves x0, x1, and x2

    add     x0, x0, #FRAME              // move to the next page 0xffffffc000000000
    add     x1, x1, #FRAME              // move to the next frame
    b       .loop4                      // iterate


.map.out:
    // -- the timer needs to be mapped as a single page
    adr     x0, timer                   // get the address of the timer location
    ldr     x0, [x0]                    // ... and get the value

    mov     x1, 0x40000000              // get the address of the frame

    bl      EarlyMapPage                // map the page


    //
    // -- All of the physical memory needs to be mapped into a single 1GB block at the L1 table.
    //    This will all happen at address `0xffff_ffe8_0000_0000`, which related to the L1 table
    //    entry at location `EarlyL1Table(0xffff_ffe8_0000_0000) + EarlyL1Offset(0xffff_ffe8_0000_0000)`.
    //    That said, this can be statically calculated:
    //
    //    0xffff_ffff_ffff_f000 + ((0xffff_ffe8_0000_0000 >> 27) & (511 << 3))
    //
    //    = 0xffff_ffff_ffff_f000 + ((0xffff_ffe8_0000_0000 >> 27) & 0xff8)
    //    = 0xffff_ffff_ffff_f000 + (0x0000_001f_ffff_fd00 & 0xff8)
    //    = 0xffff_ffff_ffff_f000 + 0xd00
    //    = 0xffff_ffff_ffff_fd00
    //    -----------------------------------------------------------------------------------------------------------


    adr     x0, l1Block                 // get the address of the block location
    ldr     x0, [x0]                    // ... and get the value

    adr     x1, kernelL1Block           // get the entry of the mapping in the MMU
    ldr     x1, [x1]                    // ... and get the value

    str     x1, [x0]                    // complete the mapping

.exit:
    ldp     x11, x12, [sp], #16         // Restore x11 and x12
    ldp     x9, x10, [sp], #16          // Restore x9 and x10
    ldp     x29, x30, [sp], #16         // Restore frame pointer and return address
    ret                                 // Return to caller


//    .align      3
//dataPage:
//    .quad       ((1 << 54) | (1 << 10) | (0b11 << 8) | (0b000 << 2) | 3)
//
//    .align      3
//codePage:
//    .quad       ((1 << 10) | (0b11 << 8) | (0b000 << 2) | 3)
//
//    .align      3
//l1Entry:
//    .quad       ((1 << 54) | (1 << 10) | (0b11 << 8) | (0b000 << 2) | 1)

    .align      3

l1Block:
    .quad       0xfffffffffffffd00
pmmPage:
    .quad       0xffffffffffffc000




//
// -- Each stack is going to be 16K in size.  Each stack will have a guard page before and after
//    the stack. Therefore, the actual working size of the stack will be 8K.  This aligns with the
//    Linux kernel stack size (from what I am told from Google, so take that with a grain of salt).
//
//    Stacks are located at 0xffff_ff90_0000_0000 and are 0x4000 long each.  There can be 67108864
//    kernel stacks.  Excessive, I know.
//
//    The stack number is shifted and then added to the base stack location.
//    x0 <<= 14
//    x0 += 0xffff_ff90_0000_0000
//    Map (x0 + 0x1000) to a new frame
//    Map (x0 + 0x2000) to a new frame
//    x0 += 0x3000 (as the TOS)
//
//    Registers:
//    * x0 - Input: Stack number (0, 1, 2, 3, ..., 65535); output: TOS
//    ---------------------------------------------------------------------------------------------
EarlyMapStack:
    stp     x29, x30, [sp, #-16]!       // Push frame pointer and link register
    mov     x29, sp                     // Set frame pointer to current stack pointer

    bl      EarlyPmmAlloc               // get a new frame
    mov     x1, x0                      // and move the output to the correct frame

    bl      EarlyPmmAlloc               // get another new frame
    mov     x3, x0                      // save this for later
    lsl     x0, x0, #14                 // convert to 16K stack address
    adr     x2, stackBase               // get the address of the stack base
    ldr     x2, [x2]                    // .. and load the value

    add     x0, x0, x2                  // add them both together
    add     x0, x0, #FRAME              // and skip a frame for a guard page

    adr     x2, kernelData              // get the data page flags
    ldr     x2, [x2]                    // and load the value

    bl      EarlyMapPage                // map the page

    mov     x1, x3                      // get the other saved frame
    add     x0, x0, #FRAME              // move to the next frame

    bl      EarlyMapPage                // map this frame as well

    add     x0, x0, #FRAME              // return the start value for the stack

    ldp     x29, x30, [sp], #16         // Restore frame pointer and return address
    ret                                 // Return to caller

    .align      3
stackBase:
    .quad   0xffffff9000000000          // the base address of the stacks



//===================================================================================================================
//
//  mmu.boot.s -- This assembly file creates the normal MMU tables for the kernel at 4KL granule size.
//
//        Copyright (c)  2025      -- Adam Clark; See LICENSE.md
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
//  * 0xffff_ffa0_0000_0000 -- loaded modules (when I get there!)
//  * 0xffff_ffc0_0000_0000 -- kernel heap/slab memory
//  * 0xffff_ffe0_0000_0000 -- low memory linear mapping (I see the benefit, but have not used this yet)
//  * 0xffff_ffff_0000_0000 -- MMU Metadata (not sure what this is yet)
//  * 0xffff_ffff_c000_0000 -- MMU Tables recursive mapping
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2025-Jul-24  Initial   0.0.0   ADCL  Initial version
//
//===================================================================================================================



//
// -- this is early boot code
//    -----------------------
    .section    .text.boot
    .globl      EarlyKernelMmuInit

    .equ        FRAME, 0x1000


//
// -- keep track of the next frame to allocate
//    ----------------------------------------
earlyPmmLoc:
    .quad       __end



//
// -- The early allocator before the real PMM takes control
//
//    Registers:
//    * x0 -- output: frame to use
//    * x1 -- temp
//    * x2 -- temp
//    -----------------------------------------------------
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



//
// -- Calculate the L1 Recursive Entry Address for a given VA
//
//    Registers:
//    * x0 -- input: VA to calc; output: the address of the L1 Entry
//    * x1 -- temp
//    --------------------------------------------------------------
CalcL1AddrRecursive:
    stp     x29, x30, [sp, #-16]!       // Push frame pointer and link register
    mov     x29, sp                     // Set frame pointer to current stack pointer

    lsr     x0, x0, #((9 + 9 + 12) - 3) // shift the address to right to the correct bits
    and     x0, x0, #(0x1ff << 3)       // filter out the excess bits for a proper index

    adr     x1, l1Base                  // get the address of the base table VA
    ldr     x1, [x1]                    // and get its value
    add     x0, x0, x1                  // add the base VA and the offset

    ldp     x29, x30, [sp], #16         // Restore frame pointer and return address
    ret                                 // Return to caller
l1Base:
    .quad       0xfffffffffffff000



//
// -- Calculate the L2 Address for a given VA
//
//    Registers:
//    * x0 -- input: VA to calc; output: the address of the L2 Entry
//    * x1 -- temp
//    --------------------------------------------------------------
CalcL2AddrRecursive:
    stp     x29, x30, [sp, #-16]!       // Push frame pointer and link register
    mov     x29, sp                     // Set frame pointer to current stack pointer

    lsr     x0, x0, #((12 + 9) - 3)     // shift the address to right to the correct bits
    and     x0, x0, #(0x3ffff << 3)     // filter out the excess bits for a proper index

    adr     x1, l2Base                  // get the address of the base table VA
    ldr     x1, [x1]                    // and get its value
    add     x0, x0, x1                  // add the base VA and the offset

    ldp     x29, x30, [sp], #16         // Restore frame pointer and return address
    ret                                 // Return to caller
l2Base:
    .quad       0xffffffffffe00000



//
// -- Calculate the L3 Address for a given VA
//
//    Registers:
//    * x0 -- input: VA to calc; output: the address of the L2 Entry
//    * x1 -- temp
//    --------------------------------------------------------------
CalcL3AddrRecursive:
    stp     x29, x30, [sp, #-16]!       // Push frame pointer and link register
    mov     x29, sp                     // Set frame pointer to current stack pointer

    lsr     x0, x0, #(12 - 3)           // shift the address to right to the correct bits
    and     x0, x0, #(0x7ffffff << 3)   // filter out the excess bits for a proper index

    adr     x1, l3Base                  // get the address of the base table VA
    ldr     x1, [x1]                    // and get its value
    add     x0, x0, x1                  // add the base VA and the offset

    ldp     x29, x30, [sp], #16         // Restore frame pointer and return address
    ret                                 // Return to caller
l3Base:
    .quad       0xffffffffc0000000



//
// -- Map a Virtual Address (VA) to a frame
//
//    This is a dual step process, where the management tables need to be maintained
//    and then the actual address needs to be mapped.
//
//    For an arbitrary 39-bit address (9+9+9+12=39) 0xffffff8000000000
//
//    Registers:
//    * x0 -- input: VA to map
//    * x1 -- input: frame to map
//    * x2 -- input: page flags
//    * x9 -- saved: VA to map
//    * x10 -- saved: frame to map with flags set
//    * x11 -- saved: temp
//    * x12 -- saved: unused
//    -------------------------------------------
EarlyMapPage:
    stp     x29, x30, [sp, #-16]!       // Push frame pointer and link register
    mov     x29, sp                     // Set frame pointer to current stack pointer
    stp     x9, x10, [sp, #-16]!        // Push x9 and x10
    stp     x11, x12, [sp, #-16]!       // Push x11 and x12

    // -- first, save the inputs into more permanent registers
    mov     x9, x0                      // VA to map
    orr     x10, x1, x2                 // target table entry
    orr     x10, x10, #3                // make sure the valid flags are good

    // -- now, make sure the L1 entry points to a good L2 table
    bl      CalcL1AddrRecursive         // get the L1 addr in x0

    dsb     ishst                       // Ensure table write is complete
    tlbi    vae1is, x0                  // Invalidate L3 entry in TLB
    dsb     ish                         // Ensure invalidation completes
    isb                                 // Synchronize execution context

    ldr     x1, [x0]                    // get the L1 Entry
    tst     x1, #1                      // is the marked as a valid table?
brk:
    b.ne    1f                          // if it is good, we can move on

    mov     x11, x0                     // we need to save the L1 address
    bl      EarlyPmmAlloc               // we need a new frame for the address
    orr     x0, x0, #3                  // set this to be a table descriptor
    str     x0, [x11]                   // store the L2 table in the L1 entry address


    // -- next, make sure the L2 entry points to a good L3 table
1:
    mov     x0, x9                      // restore the VA we want to map

    bl      CalcL2AddrRecursive         // get the L2 addr in x0

    dsb     ishst                       // Ensure table write is complete
    tlbi    vae1is, x0                  // Invalidate L2 entry in TLB
    dsb     ish                         // Ensure invalidation completes
    isb                                 // Synchronize execution context

    ldr     x1, [x0]                    // get the L2 Entry
    tst     x1, #1                      // is the marked as a valid table?

    b.ne    2f                          // if it is good, we can move on

    mov     x11, x0                     // we need to save the L2 address
    bl      EarlyPmmAlloc               // we need a new frame for the address
    orr     x0, x0, #3                  // set this to be a table descriptor
    str     x0, [x11]                   // store the L3 table in the L2 entry address


    // -- finally, map our frame into the L3 table
2:
    mov     x0, x9                      // restore the VA we want to map
    bl      CalcL3AddrRecursive         // get the L3 addr in x0

    dsb     ishst                       // Ensure table write is complete
    tlbi    vae1is, x0                  // Invalidate L3 entry in TLB
    dsb     ish                         // Ensure invalidation completes
    isb                                 // Synchronize execution context

    ldr     x1, [x0]                    // get the L3 Entry
    tst     x1, #1                      // is the marked as a valid table?

    b.ne    4f                          // if it is mapped already, nothing to do

3:
    str     x10, [x0]                   // store the L3 table in the L2 entry address

    dsb     ishst                       // Ensure table write is complete
    tlbi    vae1is, x9                  // Invalidate VA entry in TLB
    dsb     ish                         // Ensure invalidation completes
    isb                                 // Synchronize execution context

4:
    ldp     x11, x12, [sp], #16         // Restore x11 and x12
    ldp     x9, x10, [sp], #16          // Restore x9 and x10
    ldp     x29, x30, [sp], #16         // Restore frame pointer and return address
    ret                                 // Return to caller



//
// -- Complete the Early MMU initialization for the kernel space MMU
//    --------------------------------------------------------------
EarlyKernelMmuInit:
    stp     x29, x30, [sp, #-16]!       // Push frame pointer and link register
    mov     x29, sp                     // Set frame pointer to current stack pointer
    stp     x9, x10, [sp, #-16]!        // Push x9 and x10

    bl      EarlyPmmAlloc               // Get a frame for the recursive map
    add     x1, x0, #0xff8              // get the address of the entry which will point to itself

//    b       Halt

    adr     x2, dataPage                // get the address of the datapage constants
    ldr     x2, [x2]                    // ... and load the value
    orr     x2, x0, x2                  // or these bits together for the entry contents
    str     x2, [x1]                    // recursively map this entry

//    b       Halt

    msr     ttbr1_el1, x0               // map the MMU tables

//    b       Halt

    dsb     ish                         // Ensure table write is complete
    tlbi    vmalle1is                   // Invalidate the entire TLB
    dsb     ish                         // Ensure invalidation completes
    isb                                 // Synchronize execution context


    //-------------------------------------------------------------------------------------------------------------
    // -- As of this point, it is expected that we should be able to use the normal high memory to map pages.
    //    From here on out, there should be no need to worry about physical addresses.  We should be able to map
    //    the kernel into upper memory and let it go.
    //-------------------------------------------------------------------------------------------------------------

    adr     x9, dataPage                // get the address holding the datapage constant
    ldr     x9, [x9]                    // ... and load its value


    // -- map the first kernel page
    mov     x0, 0xffffffc000000000      // the start of the kernel space
    mov     x1, xzr                     // the first frame to map
    mov     x2, x9                      // set the flags
    bl      EarlyMapPage



    ldp     x9, x10, [sp], #16          // Restore x9 and x10
    ldp     x29, x30, [sp], #16         // Restore frame pointer and return address
    ret                                 // Return to caller
//dataPage:
    .quad       ((1 << 54) | (1 << 10) | (0b11 << 8) | (0b000 << 2) | 3)
dataPage:
codePage:
//    .quad       ((1 << 10) | (0b11 << 8) | (0b000 << 2) | 3)
    .quad       ((1 << 10) | (0b000 << 2) | 3)



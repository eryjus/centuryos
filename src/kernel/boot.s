//===================================================================================================================
//
//  boot.s -- This is the entry point for the kernel initialization
//
//        Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//
//  This source originally from https://wiki.osdev.org/Raspberry_Pi_Bare_Bones, governed by this disclaimer:
//       https://wiki.osdev.org/OSDev_Wiki:General_disclaimer
//
//  There is a difference between QEMU and real hardware.  QEMU will start all 4 processors at once.  Real hardware
//  will cage the APs until software asks for them to be started.  The first change is to stop the APs from
//  performing any setup.
//
//  This source is getting a bit complicated, so let's walk through what is going on here.  I believe that some
//  of the cores are in quasi-states of initialization as core 0 is performing all the heavy lifting for the MMU
//  initialization.  This may be creating situations where cores 1-3 are not able to properly access memory.  So,
//  to get around this, I think we need to initialize all the cores in parallel.
//
//  At the same time, I think it would be good to factor out several bits of this into functions, not for code
//  reuse but more for overall readablility.  I can do this as long as the functions are only 1 call deep, even
//  before a stack is created.  The link register (x29) will not be overwritten.
//
//  Here is the register usage in this source file (globally):
//   x0 -- 32-bit pointer to the DTB (core 0); 0 for the other cores
//   x1 -- scratch register
//   x2 -- scratch register
//   x3 -- scratch register
//   x4 -- kernel entry point address (_start)
//   x5 --
//   x6 --
//   x7 --
//   x8 --
//   x9 --
//  x10 --
//  x11 --
//  x12 --
//  x13 --
//  x14 --
//  x15 --
//  x16 --
//  x17 --
//  x18 --
//  x19 --
//  x20 --
//  x21 --
//  x22 --
//  x23 --
//  x24 -- core number (0 - 4)
//  x25 -- current exception level (EL)
//  x26 -- 8-byte offset for this core (0, 8, 16, 24)
//  x27 --
//  x28 --
//  x29 -- Frame Register (unused here)
//  x30 -- Link Register (unused here)
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2025-Jul-02  Initial   0.0.0   ADCL  Initial version
//  2025-Jul-04   #584     0.0.0   ADCL  Rename the kernel entry point
//  2025-Jul-05   #595     0.0.0   ADCL  Rename Halt() and make it visible
//  2025-Jul-10   #625     0.0.0   ADCL  Start the MMU identity mapped with 64K page size
//  2025-Sep-28   #640     0.0.0   ADCL  Rename Halt() to be a special low-memory version
//
//===================================================================================================================



//
// -- To keep this in the first portion of the binary
//    -----------------------------------------------
    .globl      _start
    .globl      Core1
    .globl      Core2
    .globl      Core3
    .globl      Clear


    .extern     vectorTable

    .org        0x80000            // -- make sure this is before the .section directive to keep things clean
    .section    .text.boot



//
// -- Entry point for each core in the kernel.
//
//    Registers:
//    * x0 -- 32-bit pointer to the DTB (core 0); 0 for the other cores
//    * x1 -- scratch register
//    * x2 -- scratch register
//    * x3 -- scratch register
//    * x4 -- kernel entry point address (_start)
//    -------------------------------------------------------------------
_start:
    // -- determine if we are the primary CPU (saved for later)
    bl      GetCoreNumber
    bl      StartAllCores

    cbz     x24, noLongerHeld


//-------------------------------------------------------------------------------------------------------------------
// Hold the CPUs until they are started by `kMain()`
// * x0  -- 32-bit pointer to the DTB (core 0); 0 for the other cores
// * x1  -- scratch register
// * x2  -- scratch register
// * x3  -- scratch register
// * x4  -- kernel entry point address (_start)
// * x24 -- The core number
// * x25 -- the base address for starting the cores
//-------------------------------------------------------------------------------------------------------------------

    mov     x25, #0x1d8                 // Get the hold table base address
    add     x25, x25, x24, lsl #3       // ... and add in the offset for this core
hold:
    ldr     x5, [x25]                   // check if we have a place to which to jump
    cbz     x5, 1f                      // if not, loop again
    br      x5                          // ... or jump to that address provided
1:  wfe                                 // wait for an event in a lower power state
    dsb     ish                         // wait for writes to complete
    b       hold                        // iterate



//-------------------------------------------------------------------------------------------------------------------
// Only core 0 makes it to this point directly.  All other cores will go through their own
// initialization routines, which will call these functions.
//-------------------------------------------------------------------------------------------------------------------
noLongerHeld:
    bl      AdjustEL                    // Adjust the EL to be EL1; EL0 fails
    bl      LoadVbar                    // set the exception table
    bl      SetStack                    // set the stack
    bl      SetUpEL1                    // Configure EL1


//-------------------------------------------------------------------------------------------------------------------
// Clear the BSS section for the rest of the kernel.
//-------------------------------------------------------------------------------------------------------------------


    ldr     x1, =__bss_start_phys       // we need to clear the BSS from the starting address
    ldr     x2, =__bss_end_phys         // ... to the ending address
    bl      Clear                       // clear a block of memory


//-------------------------------------------------------------------------------------------------------------------
// Also clear the paging tables so they are initialized.
//-------------------------------------------------------------------------------------------------------------------


    mov     x1, #0x10000                // and we need to clear the paging tables from the starting address
    mov     x2, #0x40000                // ... to the ending address
    bl      Clear                       // clear a block of memory


//-------------------------------------------------------------------------------------------------------------------
// Configure the MMU registers and create the tables for L2 and L3
//-------------------------------------------------------------------------------------------------------------------


    bl      ConfigMMU                   // set up the MMU for this core
    bl      MakeL2Table                 // Go make the Level 2 Table for the MMU
    bl      MakeL3Table                 // Go make both Level 3 Tables for the MMU
    bl      EnableMMU                   // enable the MMU

    bl      EarlyKernelMmuInit          // complete the upper memory setup for the kernel

//-------------------------------------------------------------------------------------------------------------------
// re-read the current EL for debugging in kernel_main
//-------------------------------------------------------------------------------------------------------------------

    mov     x0, xzr                     // this is stack 0
    bl      EarlyMapStack               // get a stack and have it mapped
    mov     sp, x0

    mov     x0, #1                      // this is stack 1, for core 1
    bl      EarlyMapStack               // get a mapped stack
    adr     x1, stack1                  // get the location to store the core 1 stack
    str     x0, [x1]                    // save the stack for core 1

    mov     x0, #2                      // this is stack 2, for core 2
    bl      EarlyMapStack               // get a mapped stack
    adr     x1, stack2                  // get the location to store the core 2 stack
    str     x0, [x1]                    // save the stack for core 2

    mov     x0, #3                      // this is stack 3, for core 3
    bl      EarlyMapStack               // get a mapped stack
    adr     x1, stack3                  // get the location to store the core 3 stack
    str     x0, [x1]                    // save the stack for core 3

    mrs     x1, CurrentEL               // Read CurrentEL into x1
    ubfx    x1, x1, #2, #2              // Extract bits [3:2] to get EL (0, 1, 2, or 3)

    // -- jump to C code, should not return
    mov     x1, xzr                     // clear x1
    mov     x2, xzr                     // clear x2
    mov     x3, xzr                     // clear x3

    b       kMain                       // jump to kMain (will never return)
    b       HaltBoot                    // for failsafe, halt this core



//
// -- Halt the core and enter into a loop
//    -----------------------------------
HaltBoot:
    wfe
    b       HaltBoot



//
// -- Core 1 entry point, set up the stack for that core
//    --------------------------------------------------
Core1:
    mov     x6, #0xe0                   // this is the location for this core
    str     xzr, [x6]                   // signal that this core is started

    bl      AdjustEL                    // Adjust the EL to be EL1; EL0 fails
    bl      LoadVbar                    // set the exception table

    mov     x5, #0x70000                // This is the stack for this core
    mov     sp, x5                      // set the stack

    bl      SetUpEL1                    // Configure EL1
    bl      ConfigMMU
    bl      EnableMMU                   // Enable the MMU here
    bl      ConfigMMU1                  // configure MMU TTBR1

    adr     x1, stack1                  // get the stack for core 1
    ldr     x0, [x1]                    // use the core number for the stack number
    mov     sp, x0                      // and set the stack

    b       Core1Main                   // jmp to the main entry point for this core
    b       HaltBoot



//
// -- Core 2 entry point, set up the stack for that core
//    --------------------------------------------------
Core2:
    mov    x6, #0xe8                    // this is the location for this core
    str    xzr, [x6]                    // signal that this core is started

    bl      AdjustEL                    // Adjust the EL to be EL1; EL0 fails
    bl      LoadVbar                    // set the exception table

    mov     x5, #0x60000                // This is the stack for this core
    mov     sp, x5                      // set the stack

    bl      SetUpEL1                    // Configure EL1
    bl      ConfigMMU
    bl      EnableMMU                   // Enable the MMU here
    bl      ConfigMMU1                  // configure MMU TTBR1

    adr     x1, stack2                  // get the stack for core 2
    ldr     x0, [x1]                    // use the core number for the stack number
    mov     sp, x0                      // and set the stack

    b       Core2Main                   // jmp to the main entry point for this core
    b       HaltBoot



//
// -- Core 3 entry point, set up the stack for that core
//    --------------------------------------------------
Core3:
    mov    x6, #0xf0                    // this is the location for this core
    str    xzr, [x6]                    // signal that this core is started

    bl      AdjustEL                    // Adjust the EL to be EL1; EL0 fails
    bl      LoadVbar                    // set the exception table

    mov     x5, #0x50000                // This is the stack for this core
    mov     sp, x5                      // set the stack

    bl      SetUpEL1                    // Configure EL1
    bl      ConfigMMU
    bl      EnableMMU                   // Enable the MMU here
    bl      ConfigMMU1                  // configure MMU TTBR1

    adr     x1, stack3                  // get the stack for core 3
    ldr     x0, [x1]                    // use the core number for the stack number
    mov     sp, x0                      // and set the stack

    b       Core3Main                   // jmp to the main entry point for this core
    b       HaltBoot


//
// -- Get the current core number, saved in x24
//    -----------------------------------------
GetCoreNumber:
    mrs     x24, MPIDR_EL1          // Read core ID
    and     x24, x24, #0x3          // Mask to get core ID (0–3 for RPi 3B)
    lsl     x26, x24, #3            // shift the core number to the left (mult by 8)
    ret



//
// -- Signal to wake up all cores
//    ---------------------------
StartAllCores:
    // -- start by checking the 0xd8 spin table
    mov     x1, #0xd8                   // release all other hardware cores
    ldr     x2, =_start                 // start address

    str     x2, [x1, 0x08]              // set the start address at 0xe0
    sev

    str     x2, [x1, 0x10]              // set the start address at 0xe8
    sev

    str     x2, [x1, 0x18]              // set the start address at 0xf0
    dmb     sy
    sev                                 // -- wake up the cores

    // -- then check the mailboxes to see if we can wake up the cores
    ldr     x2, =_start
    mov     x1, #0x40000000

    str     w2, [x1, #0x9c]
    str     w2, [x1, #0x8c]             // a new address from grok
    sev

    str     w2, [x1, #0xac]
    str     w2, [x1, #0x90]             // a new address from grok
    sev

    str     w2, [x1, #0xbc]
    str     w2, [x1, #0x94]             // a new address from grok
    sev

    ret



//
// -- This function will set up the upper memory Paging
//    -------------------------------------------------
ConfigMMU1:
    adr     x1, ttbr1Value              // get the address of the top table for TTBR1
    ldr     x0, [x1]                    // ...  and load the value
    orr     x0, x0, #1                  // set CnP flag (Common not Private)
    msr     ttbr1_el1, x0               // map the MMU tables

    dsb     ish                         // Ensure table write is complete
    tlbi    vmalle1is                   // Invalidate the entire TLB
    dsb     ish                         // Ensure invalidation completes
    isb                                 // Synchronize execution context

    ret



//
// -- Enable the MMU for this core
//    ----------------------------
EnableMMU:
    // Ensure all changes are visible
    dsb     sy
    isb


    // Enable MMU in SCTLR_EL1
    mrs     x6, sctlr_el1               // get the current control flags
    orr     x6, x6, #(1 << 0)           // Set M bit to enable MMU
    orr     x6, x6, #(1 << 2)           // Set C bit to enable data caching
    orr     x6, x6, #(1 << 12)          // Set I bit to enable instruction caching
    msr     sctlr_el1, x6               // update the control flags


    // Synchronize and proceed
    isb

    ret



//
// -- Get the current exception level and determine next steps
//    --------------------------------------------------------
AdjustEL:
    msr     SCTLR_EL1, xzr              // Disable MMU & Caches at EL1, our target

    mrs     x25, CurrentEL              // Read CurrentEL into x0
    ubfx    x25, x25, #2, #2            // Extract bits [3:2] to get EL (0, 1, 2, or 3)

    cmp     x25, #0                     // EL0 should not happen and it cannot be handled here
    beq     HaltBoot
    cmp     x25, #2                     // Check for EL2
    beq     el2_entry                   // EL2, jump there
    blo     el1_entry                   // EL1, all good
    b       el3_entry                   // fall through to EL3




//
// -- We are running at EL3 and we need to drop to EL2 to configure those registers
//    -----------------------------------------------------------------------------
el3_entry:
    // -- configure the destination code point
    mrs     x1, SCTLR_EL3
    bic     x1, x1, #(1 << 25)          // Clear EE (big-endian)
    msr     SCTLR_EL3, x1

    adr     x1, el2_entry               // we will drop from EL3 to EL2
    msr     ELR_EL3, x1                 // set the return point

    // -- configure the state for EL2
    mov     x1, xzr                     // clear x3 (endianness)
    mov     x1, #0b1001                 // set EL2 return state
    orr     x1, x1, #0b1111000000       // mask interrupts
    msr     SPSR_EL3, x1                // return state

    mov     x1, xzr
    orr     x1, x1, #(1 << 0)           // NS = 1
    orr     x1, x1, #(1 << 7)           // SMD = 1
    orr     x1, x1, #(1 << 10)          // RW = 1
    msr     SCR_EL3, x1                 // Update the Secure Config Register (SCR)

    // -- set the stack for EL2
    ldr     x1, =_start                 // set up the stack
    msr     SP_EL2, x1                  // right before the startup code
    mov     sp, x1                      // current and destination stack

    // -- go to EL2
    eret


//
// -- We are running at EL2 and we need to drop to EL1 to configure those registers
//    -----------------------------------------------------------------------------
el2_entry:
    mov     x25, 2                      // we may have come from EL3, set to 2

    // -- Configure HCR_EL2 (Hypervisor Configuration Register)
    mov     x1, #(1 << 31)              // RW=1 (EL1 is AArch64)
    msr     HCR_EL2, x1

    mrs     x1, SCTLR_EL2
    bic     x1, x1, #(1 << 25)          // Clear EE
    bic     x1, x1, #(1 << 24)          // Clear E0E
    msr     SCTLR_EL2, x1

    // -- Set SPSR_EL2 for EL1 state
    mov     x1,xzr                      // clear endianness
    mov     x1, #(0b0101)               // EL1h (EL1 with SP_EL1), AArch64
    orr     x1, x1, #(1 << 6)           // Mask FIQ
    orr     x1, x1, #(1 << 7)           // Mask IRQ
    orr     x1, x1, #(1 << 8)           // Mask SError
    orr     x1, x1, #(1 << 9)           // Mask Debug
    msr     SPSR_EL2, x1
    msr     SPSR_EL1, x1                // update EL1 as well

    mrs     x1, SCTLR_EL1
    bic     x1, x1, #(1 << 25)          // Clear EE
    bic     x1, x1, #(1 << 24)          // Clear E0E (EL0 endianness)
    msr     SCTLR_EL1, x1

    // -- Set ELR_EL2 to EL1 entry point
    adr     x1, el1_entry
    msr     ELR_EL2, x1

    // -- Return to EL1
    eret


//
// -- We are running at EL1
//    ---------------------
el1_entry:
    mov     x25, #1                     // we are now at EL1 no matter where we were

    ret



//
// -- Load the VBAR register
//    ----------------------
LoadVbar:
    // -- load the VBAR_EL1 register
    adr     x1, _vectorTable
    ldr     x1, [x1]
    msr     VBAR_EL1, x1
    ret

    .align  6
_vectorTable:
    .quad   vectorTable


//
// -- Set the stack for each core number
//    ----------------------------------
SetStack:
    // -- set stack before anything else
    ldr     x1, =_start                 // stack for core 0
    lsl     x2, x24, #19                // adjust for each core
    sub     x1, x1, x2                  // set the stack top
    mov     sp, x1                      // and update the stack
    ret


//
// -- Set up EL1
//    ----------
SetUpEL1:
    mrs     x1, SCTLR_EL1
    bic     x1, x1, #(1 << 9)           // Clear EE
    bic     x1, x1, #(1 << 25)          // Clear E0E
    msr     SCTLR_EL1, x1
    ret



//
// -- Clear a section of memory
//    -------------------------
Clear:
    // -- clear bss
1:  cmp     x1, x2
    bge     2f
    str     xzr, [x1], #8
    b       1b
2:  ret



//
// -- Configure the early MMU registers
//    ---------------------------------
ConfigMMU:
    //
    // -- Here we are going to define the memory access indirection register (MAIR)
    //    according to the following scheme:
    //    Entry 0 - NORMAL memory
    //    Entry 1 - NORMAL memory, but no caching
    //    Entry 2 - DEVICE memory, nGnRnE (no Gathering, no Reordering, no Early writeback)
    //    Entry 3 - DEVICE memory, nGnRE (no Gathering, no Reordering, Early writeback allowed)
    //    -------------------------------------------------------------------------------------
    mov     x1, xzr                     // clear the register

    mov     x2, #(0b00000100 << 24)     // This is the DEVICE Memory for nGnRE: Attr 3
    orr     x1, x1, x2

    mov     x2, #(0b00000000 << 16)     // This is the DEVICE Memory for nGnRnE: Attr 2
    orr     x1, x1, x2

    mov     x2, #(0b01000100 <<  8)     // This is NORMAL memory, not cachable: Attr 1
    orr     x1, x1, x2

    mov     x2, #(0b11111111 <<  0)     // This is NORMAL memory: Attr 0
    orr     x1, x1, x2

    msr     mair_el1, x1                // Store this constructed value in the MAIR register


    //
    // -- Set TCR_EL1: Configure address space and granule size
    //    -----------------------------------------------------
    mov     x1, xzr                     // clear the register
    mov     x2, #(25 << 16)             // T1SZ: (64-39) = 25 = 1GB address space
    orr     x1, x1, x2

    mov     x2, #(0 << 23)              // EPD1: Enable TTBR1_EL1
    orr     x1, x1, x2

    mov     x2, #(0b10 << 30)           // TG1: 4KB granules
    orr     x1, x1, x2


    mov     x2, #(32 << 0)              // T0SZ: (64-32) 32: 1GB address space
    orr     x1, x1, x2

    mov     x2, #(0 << 7)               // EPD0: Enable TTBR0_EL1
    orr     x1, x1, x2

    mov     x2, #(0b01 << 14)           // TG0: 64KB granules
    orr     x1, x1, x2

    mov     x2, #(0b00 << 32)           // IPS: 32-bit: 1GB physical
    orr     x1, x1, x2

    msr     tcr_el1, x1


    //
    // -- Set TTBR0_EL1: Point to level-1 table
    //    -------------------------------------
    mov     x6, xzr
    mov     x6, #0x10000                // Base address of L1 table
    orr     x6, x6, #1                  // common, not private
    msr     ttbr0_el1, x6


    ret



//
// -- Make the Level 2 table at address 0x10000
//    -----------------------------------------
MakeL2Table:
    //
    // -- Now, I believe this is critical.  We only have 1GB physical memory and we are identity mapping at
    //    this point.  TCR_EL1.T0SZ is set to 32.  This means that this lower table is only going to cover
    //    2 ^ (64-32) bytes, or 4GB, which is more than the memory.  This starts the lookup process at
    //    the **Level 2 Table**!!.  Moreover, this Level 2 Table really only needs to have 8 entries in it
    //    to cover all of RAM.  Each entry in this Level 2 Table will have a Table Descriptor (specific ARM
    //    terminology) format, which will resolve to a Level 3 Table.  In this implementation, the Level 2
    //    Table will reside at address 0x10000.  We are using a 48-bit output address.  Here are the bit
    //    fields for this table:
    //
    //     | Bit(s) | Name          | Value                      |
    //     +--------+---------------+----------------------------+
    //     |   63   | NSTable       | 0b0                        |
    //     |  62:61 | APTable       | 0b00                       |
    //     |   60   | (U)XNTable    | 0b0                        |
    //     |   59   | PXNTable      | 0b0                        |
    //     |  58:51 | Ignored       | 0b00000000                 |
    //     |  50:48 | Res0          | 0b000                      |
    //     |  47:16 | Table Address | Table address & 0xffff0000 |
    //     |  15:12 | Res0          | 0b0000                     |
    //     |  11:2  | Ignored       | 0b0000000000               |
    //     |   1:0  | Type          | 0b11                       |
    //
    //    So, with all of that knowledge, exactly entries do we need to map?  Well, we will need to map the
    //    kernel, which is located at 0x80000.  We also need to map the stacks located at 0x70000, 0x60000,
    //    0x50000, and 0x40000 for each of core 0-3 respectively.  The Level 2 table will be mapped at
    //    0x00000.  The Level 3 tables will be at physical address 0x10000 (kernel) and 0x20000 (MMIO
    //    Addresses).  Only 8 entries are needed at the Level 2 Table to get started, and we will only use
    //    those at indices 0 and 1.  Index 0 will cover from address 0x00000000 to 0x1fffffff and Index 1
    //    will cover from 0x20000000 to 0x3fffffff.  Index 0 covers the kernel, Index 1 covers the MMIO.
    //
    //    VA[31:29] index into the Level 2 Table
    //    VA[28:16] index into the Level 3 Table
    //    VA[15:0] offset into the physical memory page
    //
    //    This next section accomplish all of this work, starting with the Level 2 Table at 0x10000.
    //
    //    The core 1-3 spin tables are located at 0xd8 - 0xf0, so we cannot use Page 0 and have to still
    //    map that.
    //    ---------------------------------------------------------------------------------------------------


    // -- build the entry for index 0x0000
    mov     x1, xzr                     // clear the register first
    orr     x1, x1, #0x20000            // the physical address of the Level 3 Table
    orr     x1, x1, #(3 << 0)           // set the proper entry type

    // -- store this entry in the correct location
    mov     x2, #0x10000                // the physical address of the Level 2 Table
    str     x1, [x2]                    // set the entry to the table


    // -- build the entry for index 0x0001
    mov     x1, xzr                     // clear the register first
    orr     x1, x1, #0x30000            // the physical address of the Level 3 Table
    orr     x1, x1, #(3 << 0)           // set the proper entry type

    // -- store thei entry in the correct location
    mov     x2, #0x10000                // the physical address of the Level 2 Table
    str     x1, [x2, #0x08]             // set the entry to the table

    ret



//
// -- Go make the L3 Tables for the MMU at addresses 0x20000 and 0x30000
//
MakeL3Table:
    //
    // -- Now we can start talking about the Level 3 Tables.  There are 3 of them to work through.  I
    //    am going to take a minimalist approach here and only map the few pages I really need, not all
    //    of them.
    //
    //    Each Page Descriptor (again, specific ARM terminology) will point to a 64K granule page, as
    //    defined in TCR_EL1.TG0 above.  So, this should pull together quite quickly.
    //
    //    The Page Table Descriptor has the following field definition:
    //
    //     | Bit(s) | Name          | Value                                 |
    //     +--------+---------------+---------------------------------------+
    //     |   63   | Ignored       | 0b0                                   |
    //     |  62:59 | PBHA          | 0b00                                  |
    //     |  58:55 | Ignored       | 0b0000 (software use?)                |
    //     |   54   | (U)XN         | 0b0                                   |
    //     |   53   | PXN           | 0b0                                   |
    //     |   52   | Contiguous    | 0b0                                   |
    //     |   51   | DBM           | 0b0                                   |
    //     |   51   | GP            | 0b0                                   |
    //     |  48:48 | Res0          | 0b00                                  |
    //     |  47:16 | Output Addr   | Page Address & 0xffff0000             |
    //     |  15:12 | Res0          | 0b0000                                |
    //     |   11   | NSE or nG     | 0b0                                   |
    //     |   10   | AF            | 0b1                                   |
    //     |   9:8  | SH[1:0]       | 0b00                                  |
    //     |   7:6  | AP[2:1]       | 0b00                                  |
    //     |    5   | NS            | 0b0                                   |
    //     |   4:2  | AttrIndex[2:0]| 0b000 or 0b010 (NORMAL/DEVICE Memory) |
    //     |   1:0  | Type          | 0b11                                  |
    //
    //    Note: This is different than what Grok was insisting.
    //
    //    The following maps are needed:
    //
    //     | Table   | Index  | At Addr | Output Addr | Attr Index     | Usage                 |
    //     +---------+--------+---------+-------------+----------------+-----------------------+
    //     | 0x20000 | 0x0000 | 0x20000 | 0x00000000  | 0b000 (NORMAL) | Level 2 Table         |
    //     | 0x20000 | 0x0001 | 0x20008 | 0x00010000  | 0b000 (NORMAL) | Kernel Level 3 Table  |
    //     | 0x20000 | 0x0002 | 0x20010 | 0x00020000  | 0b000 (NORMAL) | Mailbox Level 3 Table |
    //     | 0x20000 | 0x0003 | 0x20018 | 0x00030000  | 0b000 (NORMAL) | UART Level 3 Table    |
    //     | 0x20000 | 0x0004 | 0x20020 | 0x00040000  | 0b000 (NORMAL) | Stack, core 3         |
    //     | 0x20000 | 0x0005 | 0x20028 | 0x00050000  | 0b000 (NORMAL) | Stack, core 2         |
    //     | 0x20000 | 0x0006 | 0x20030 | 0x00060000  | 0b000 (NORMAL) | Stack, core 1         |
    //     | 0x20000 | 0x0007 | 0x20038 | 0x00070000  | 0b000 (NORMAL) | Stack, core 0         |
    //     | 0x20000 | 0x0008 | 0x20040 | 0x00080000  | 0b000 (NORMAL) | Kernel                |
    //     | 0x20000 | 0x0009 | 0x20048 | 0x00090000  | 0b000 (NORMAL) | Kernel (growth)       |
    //     | 0x20000 | 0x000a | 0x20050 | 0x000a0000  | 0b000 (NORMAL) | Kernel (growth)       |
    //     | 0x30000 | 0x1f00 | 0x3f800 | 0x3f000000  | 0b010 (DEVICE) | Mailbox               |
    //     | 0x30000 | 0x1f20 | 0x3f900 | 0x3f200000  | 0b010 (DEVICE) | UART                  |
    //
    //    This next section accomplish all of this work.
    //    ---------------------------------------------------------------------------------------------------


    // -- build the entry for Table 0x20000, Offset 0x0000, Output Address 0x00000000
    mov     x1, xzr                     // clear the register first
    mov     x2, #0x00000                // The output address for that page
    orr     x1, x1, x2
    orr     x1, x1, #(1 << 10)          // set the AF flag so the entry can be cached
    mov     x2, #(0b000 << 2)           // This is the NORMAL memory
    orr     x1, x1, x2
    orr     x1, x1, #(3 << 0)           // set the proper entry type

    // -- store this entry in the correct location
    mov     x2, #0x20000                // The address of this entry in the tables
    str     x1, [x2]                    // set the entry to the table



    // -- build the entry for Table 0x20000, Offset 0x0008, Output Address 0x00010000
    mov     x1, xzr                     // clear the register first
    mov     x2, #0x10000                // The output address for that page
    orr     x1, x1, x2
    orr     x1, x1, #(1 << 10)          // set the AF flag so the entry can be cached
    mov     x2, #(0b000 << 2)           // This is the NORMAL memory
    orr     x1, x1, x2
    orr     x1, x1, #(3 << 0)           // set the proper entry type

    // -- store this entry in the correct location
    mov     x2, #0x20000                // The address of this entry in the tables
    add     x2, x2, #0x08               //   ... needs to instructions to build
    str     x1, [x2]                    // set the entry to the table



    // -- build the entry for Table 0x20000, Offset 0x0010, Output Address 0x00020000
    mov     x1, xzr                     // clear the register first
    mov     x2, #0x20000                // The output address for that page
    orr     x1, x1, x2
    orr     x1, x1, #(1 << 10)          // set the AF flag so the entry can be cached
    mov     x2, #(0b000 << 2)           // This is the NORMAL memory
    orr     x1, x1, x2
    orr     x1, x1, #(3 << 0)           // set the proper entry type

    // -- store this entry in the correct location
    mov     x2, #0x20000                // The address of this entry in the tables
    add     x2, x2, #0x10               //   ... needs to instructions to build
    str     x1, [x2]                    // set the entry to the table



    // -- build the entry for Table 0x20000, Offset 0x0018, Output Address 0x00030000
    mov     x1, xzr                     // clear the register first
    mov     x2, #0x30000                // The output address for that page
    orr     x1, x1, x2
    orr     x1, x1, #(1 << 10)          // set the AF flag so the entry can be cached
    mov     x2, #(0b000 << 2)           // This is the NORMAL memory
    orr     x1, x1, x2
    orr     x1, x1, #(3 << 0)           // set the proper entry type

    // -- store this entry in the correct location
    mov     x2, #0x20000                // The address of this entry in the tables
    add     x2, x2, #0x18               //   ... needs to instructions to build
    str     x1, [x2]                    // set the entry to the table



    // -- build the entry for Table 0x20000, Offset 0x0020, Output Address 0x00040000
    mov     x1, xzr                     // clear the register first
    mov     x2, #0x40000                // The output address for that page
    orr     x1, x1, x2
    orr     x1, x1, #(1 << 10)          // set the AF flag so the entry can be cached
    mov     x2, #(0b000 << 2)           // This is the NORMAL memory
    orr     x1, x1, x2
    orr     x1, x1, #(3 << 0)           // set the proper entry type

    // -- store this entry in the correct location
    mov     x2, #0x20000                // The address of this entry in the tables
    add     x2, x2, #0x20               //   ... needs to instructions to build
    str     x1, [x2]                    // set the entry to the table



    // -- build the entry for Table 0x20000, Offset 0x0028, Output Address 0x00050000
    mov     x1, xzr                     // clear the register first
    mov     x2, #0x50000                // The output address for that page
    orr     x1, x1, x2
    orr     x1, x1, #(1 << 10)          // set the AF flag so the entry can be cached
    mov     x2, #(0b000 << 2)           // This is the NORMAL memory
    orr     x1, x1, x2
    orr     x1, x1, #(3 << 0)           // set the proper entry type

    // -- store this entry in the correct location
    mov     x2, #0x20000                // The address of this entry in the tables
    add     x2, x2, #0x28               //   ... needs to instructions to build
    str     x1, [x2]                    // set the entry to the table



    // -- build the entry for Table 0x20000, Offset 0x0030, Output Address 0x00060000
    mov     x1, xzr                     // clear the register first
    mov     x2, #0x60000                // The output address for that page
    orr     x1, x1, x2
    orr     x1, x1, #(1 << 10)          // set the AF flag so the entry can be cached
    mov     x2, #(0b000 << 2)           // This is the NORMAL memory
    orr     x1, x1, x2
    orr     x1, x1, #(3 << 0)           // set the proper entry type

    // -- store this entry in the correct location
    mov     x2, #0x20000                // The address of this entry in the tables
    add     x2, x2, #0x30               //   ... needs to instructions to build
    str     x1, [x2]                    // set the entry to the table



    // -- build the entry for Table 0x20000, Offset 0x0038, Output Address 0x00070000
    mov     x1, xzr                     // clear the register first
    mov     x2, #0x70000                // The output address for that page
    orr     x1, x1, x2
    orr     x1, x1, #(1 << 10)          // set the AF flag so the entry can be cached
    mov     x2, #(0b000 << 2)           // This is the NORMAL memory
    orr     x1, x1, x2
    orr     x1, x1, #(3 << 0)           // set the proper entry type

    // -- store this entry in the correct location
    mov     x2, #0x20000                // The address of this entry in the tables
    add     x2, x2, #0x38               //   ... needs to instructions to build
    str     x1, [x2]                    // set the entry to the table



    // -- build the entry for Table 0x20000, Offset 0x0040, Output Address 0x00080000
    mov     x1, xzr                     // clear the register first
    mov     x2, #0x80000                // The output address for that page
    orr     x1, x1, x2
    orr     x1, x1, #(1 << 10)          // set the AF flag so the entry can be cached
    mov     x2, #(0b000 << 2)           // This is the NORMAL memory
    orr     x1, x1, x2
    orr     x1, x1, #(3 << 0)           // set the proper entry type

    // -- store this entry in the correct location
    mov     x2, #0x20000                // The address of this entry in the tables
    add     x2, x2, #0x40               //   ... needs to instructions to build
    str     x1, [x2]                    // set the entry to the table



    // -- build the entry for Table 0x20000, Offset 0x0048, Output Address 0x00090000
    mov     x1, xzr                     // clear the register first
    mov     x2, #0x90000                // The output address for that page
    orr     x1, x1, x2
    orr     x1, x1, #(1 << 10)          // set the AF flag so the entry can be cached
    mov     x2, #(0b000 << 2)           // This is the NORMAL memory
    orr     x1, x1, x2
    orr     x1, x1, #(3 << 0)           // set the proper entry type

    // -- store this entry in the correct location
    mov     x2, #0x20000                // The address of this entry in the tables
    add     x2, x2, #0x48               //   ... needs to instructions to build
    str     x1, [x2]                    // set the entry to the table



    // -- build the entry for Table 0x20000, Offset 0x0050, Output Address 0x000a0000
    mov     x1, xzr                     // clear the register first
    mov     x2, #0xa0000                // The output address for that page
    orr     x1, x1, x2
    orr     x1, x1, #(1 << 10)          // set the AF flag so the entry can be cached
    mov     x2, #(0b000 << 2)           // This is the NORMAL memory
    orr     x1, x1, x2
    orr     x1, x1, #(3 << 0)           // set the proper entry type

    // -- store this entry in the correct location
    mov     x2, #0x20000                // The address of this entry in the tables
    add     x2, x2, #0x50               //   ... needs to instructions to build
    str     x1, [x2]                    // set the entry to the table



    // -- build the entry for Table 0x20000, Offset 0x0058, Output Address 0x000b0000
    mov     x1, xzr                     // clear the register first
    mov     x2, #0xb0000                // The output address for that page
    orr     x1, x1, x2
    orr     x1, x1, #(1 << 10)          // set the AF flag so the entry can be cached
    mov     x2, #(0b000 << 2)           // This is the NORMAL memory
    orr     x1, x1, x2
    orr     x1, x1, #(3 << 0)           // set the proper entry type

    // -- store this entry in the correct location
    mov     x2, #0x20000                // The address of this entry in the tables
    add     x2, x2, #0x58               //   ... needs to instructions to build
    str     x1, [x2]                    // set the entry to the table



    // -- build the entry for Table 0x20000, Offset 0x0060, Output Address 0x000c0000
    mov     x1, xzr                     // clear the register first
    mov     x2, #0xc0000                // The output address for that page
    orr     x1, x1, x2
    orr     x1, x1, #(1 << 10)          // set the AF flag so the entry can be cached
    mov     x2, #(0b000 << 2)           // This is the NORMAL memory
    orr     x1, x1, x2
    orr     x1, x1, #(3 << 0)           // set the proper entry type

    // -- store this entry in the correct location
    mov     x2, #0x20000                // The address of this entry in the tables
    add     x2, x2, #0x60               //   ... needs to instructions to build
    str     x1, [x2]                    // set the entry to the table



    // -- build the entry for Table 0x20000, Offset 0x0068, Output Address 0x000d0000
    mov     x1, xzr                     // clear the register first
    mov     x2, #0xd0000                // The output address for that page
    orr     x1, x1, x2
    orr     x1, x1, #(1 << 10)          // set the AF flag so the entry can be cached
    mov     x2, #(0b000 << 2)           // This is the NORMAL memory
    orr     x1, x1, x2
    orr     x1, x1, #(3 << 0)           // set the proper entry type

    // -- store this entry in the correct location
    mov     x2, #0x20000                // The address of this entry in the tables
    add     x2, x2, #0x68               //   ... needs to instructions to build
    str     x1, [x2]                    // set the entry to the table



    // -- build the entry for Table 0x20000, Offset 0x0070, Output Address 0x000e0000
    mov     x1, xzr                     // clear the register first
    mov     x2, #0xe0000                // The output address for that page
    orr     x1, x1, x2
    orr     x1, x1, #(1 << 10)          // set the AF flag so the entry can be cached
    mov     x2, #(0b000 << 2)           // This is the NORMAL memory
    orr     x1, x1, x2
    orr     x1, x1, #(3 << 0)           // set the proper entry type

    // -- store this entry in the correct location
    mov     x2, #0x20000                // The address of this entry in the tables
    add     x2, x2, #0x70               //   ... needs to instructions to build
    str     x1, [x2]                    // set the entry to the table



    // -- build the entry for Table 0x20000, Offset 0x0078, Output Address 0x000f0000
    mov     x1, xzr                     // clear the register first
    mov     x2, #0xf0000                // The output address for that page
    orr     x1, x1, x2
    orr     x1, x1, #(1 << 10)          // set the AF flag so the entry can be cached
    mov     x2, #(0b000 << 2)           // This is the NORMAL memory
    orr     x1, x1, x2
    orr     x1, x1, #(3 << 0)           // set the proper entry type

    // -- store this entry in the correct location
    mov     x2, #0x20000                // The address of this entry in the tables
    add     x2, x2, #0x78               //   ... needs to instructions to build
    str     x1, [x2]                    // set the entry to the table



    // -- build the entry for Table 0x20000, Offset 0x0080, Output Address 0x00100000
    mov     x1, xzr                     // clear the register first
    mov     x2, #0x100000               // The output address for that page
    orr     x1, x1, x2
    orr     x1, x1, #(1 << 10)          // set the AF flag so the entry can be cached
    mov     x2, #(0b000 << 2)           // This is the NORMAL memory
    orr     x1, x1, x2
    orr     x1, x1, #(3 << 0)           // set the proper entry type

    // -- store this entry in the correct location
    mov     x2, #0x20000                // The address of this entry in the tables
    add     x2, x2, #0x80               //   ... needs to instructions to build
    str     x1, [x2]                    // set the entry to the table



    // -- build the entry for Table 0x20000, Offset 0x0088, Output Address 0x00110000
    mov     x1, xzr                     // clear the register first
    mov     x2, #0x110000               // The output address for that page
    orr     x1, x1, x2
    orr     x1, x1, #(1 << 10)          // set the AF flag so the entry can be cached
    mov     x2, #(0b000 << 2)           // This is the NORMAL memory
    orr     x1, x1, x2
    orr     x1, x1, #(3 << 0)           // set the proper entry type

    // -- store this entry in the correct location
    mov     x2, #0x20000                // The address of this entry in the tables
    add     x2, x2, #0x88               //   ... needs to instructions to build
    str     x1, [x2]                    // set the entry to the table


    ret

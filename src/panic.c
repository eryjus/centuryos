//===================================================================================================================
//
//! @file       panic.c         Panic stop the kernel from an unrecoverable error
//!
//! @copyright      Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//!
//! |    Date     | Tracker | Version | Pgmr | Description                                                      |
//! | ----------- | ------- | ------- | ---- | ---------------------------------------------------------------- |
//! | 2025-Jul-04 |  #595   |  0.0.0  | ADCL | Initial version                                                  |
//
//===================================================================================================================


#include "kernel.h"



//--------------------------------------------------------------------------------------
//! Spinlock used to prevent race conditions in Panic().
//! The @ref panicLock spinlock is used to mitigate a race condition when multiple cores
//! fault at exactly the same moment.
//--------------------------------------------------------------------------------------
static Spinlock_t panicLock;



//---------------------------------------------------------------
//! This is a common array of strings.
//! This array of strings are used in several internal functions.
//---------------------------------------------------------------
static const char *set[] = { "Recoverable (UER)", "", "Uncontainable (UC)", "Restartable (UEO)" };



//------------------------------------------------------------------------------
//! Interpret the `SPSR_EL1` register for the panic dump.
//! This function parses and interprets the contents of the `SPSR_EL1` register.
//------------------------------------------------------------------------------
static void DumpSPSR_EL1(void)
{
    uint64_t spsr_el1;

    spsr_el1 = ReadSPSR_EL1();

    //
    // -- output the Mode and execution state values
    //    ------------------------------------------
    kprintf("SPSR: %p\n", spsr_el1);
    kprintf("   Mode (M)  . . . . . . . : %x (", spsr_el1 & 0x1f);

    switch (spsr_el1 & 0x1f) {
        case 0b00000:   kprintf("EL0t");        break;
        case 0b00100:   kprintf("EL1t");        break;
        case 0b00101:   kprintf("EL1h");        break;
        case 0b01000:   kprintf("EL2t");        break;
        case 0b01001:   kprintf("EL2h");        break;
        case 0b01100:   kprintf("EL3t");        break;
        case 0b01101:   kprintf("EL3h");        break;
        default:        kprintf("Unknown)");    break;
    }
    kprintf(")\t\t");
    kprintf("   If-Then . . . . . . . . : %x\n",
            (((spsr_el1 >> 10) & 0x3f) << 2) || ((spsr_el1 >> 25) & 3));


    kprintf("   Execution State . . . . : AArch%s\t\t", (spsr_el1 & (1 << 4)) ? "32" : "64");
    kprintf("   Software Step . . . . . : %s\n", (spsr_el1 & (1 << 21)) ? "ON" : "off");

    kprintf("   Endianness  . . . . . . : %s-endian\t", (spsr_el1 & (1 << 9)) ? "Big" : "Little");
    kprintf("   Privileged Access Never : %s\n", (spsr_el1 & (1 << 22)) ? "ON" : "off");

    kprintf("   Interrupt Masks . . . . : %c %c %c\t\t",
            (spsr_el1 & (1 << 6)) ? 'F' : 'f', // F
            (spsr_el1 & (1 << 7)) ? 'I' : 'i', // I
            (spsr_el1 & (1 << 8)) ? 'A' : 'a'); // A
    kprintf("   Speculative Store Bypass: %s\n", (spsr_el1 & (1 << 23)) ? "ON" : "off");

    kprintf("   Condition Flags . . . . : %c %c %c %c %c %c\t",
            (spsr_el1 & (1 << 31)) ? 'N' : 'n', // N
            (spsr_el1 & (1 << 30)) ? 'Z' : 'z', // Z
            (spsr_el1 & (1 << 29)) ? 'C' : 'c', // C
            (spsr_el1 & (1 << 28)) ? 'V' : 'v', // V
            (spsr_el1 & (1 << 27)) ? 'Q' : 'q', // Q
            (spsr_el1 & (1 << 5)) ? 'T' : 't'); // Thumb
    kprintf("   Data Independent Timing : %s\n", (spsr_el1 & (1 << 24)) ? "ON" : "off");

    kprintf("   Illegal Execution . . . : %s\n", (spsr_el1 & (1 << 20)) ? "IL" : "il");
}



//----------------------------------------------------------
//! Interpret the exception class for the panic dump.
//! This function parses and interprets the exception class.
//----------------------------------------------------------
static void DumpExceptionClass(uint32_t ec)
{
    const char *ecString[] = {
        "Unknown",                                                                  // 0b000000
        "Trapped WF* instruction",                                                  // 0b000001
        "",                                                                         // 0b000010
        "Other trapped MCR or MRC access with (coproc = 0b1111)",                   // 0b000011
        "Other trapped MCRR or MRRC access with (coproc = 0b1111)",                 // 0b000100
        "Trapped MCR or MRC access with (coproc = 0b1110)",                         // 0b000101
        "Trapped LDC or STC access",                                                // 0b000110
        "Access to SME, SVE, Adv-SIMD or floating point trapped by control reg",    // 0b000111
        "",                                                                         // 0b001000
        "",                                                                         // 0b001001
        "Trapped execution of other instruction not covered by other EC values",    // 0b001010
        "",                                                                         // 0b001011
        "Trapped MRRC access with (coproc = 0b1110)",                               // 0b001100
        "Branch target exception",                                                  // 0b001101
        "Illegal execution state",                                                  // 0b001110
        "",                                                                         // 0b001111
        "",                                                                         // 0b010000
        "SVC instruction in AArch32",                                               // 0b010001
        "",                                                                         // 0b010010
        "",                                                                         // 0b010011
        "Other trapped MSRR or MRRS instruction",                                   // 0b010100
        "SVC instruction in AArch64",                                               // 0b010101
        "",                                                                         // 0b010110
        "",                                                                         // 0b010111
        "Other trapped MSR, MRS, or system instruction",                            // 0b011000
        "Other access to SVE functionality trapped by control reg",                 // 0b011001
        "",                                                                         // 0b011010
        "Access to TSTART from EL0 when...",                                        // 0b011011
        "Exception from PAC fail",                                                  // 0b011100
        "Other access to SME functionality trapped by control reg",                 // 0b011101
        "",                                                                         // 0b011110
        "",                                                                         // 0b011111
        "Instruction Abort from a lower Exception Level",                           // 0b100000
        "Instruction Abort without Exception Level change",                         // 0b100001
        "PC alignment fault",                                                       // 0b100010
        "",                                                                         // 0b100011
        "Data Abort from a lower Exception Level",                                  // 0b100100
        "Data Abort without Exception Level change",                                // 0b100101
        "SP alignment fault",                                                       // 0b100110
        "Memory operation exception",                                               // 0b100111
        "Trapped floating point exception from AArch32",                            // 0b101000
        "",                                                                         // 0b101001
        "",                                                                         // 0b101010
        "",                                                                         // 0b101011
        "Trapped floating point exception from AArch64",                            // 0b101100
        "GCS exception",                                                            // 0b101101
        "",                                                                         // 0b101110
        "SError exception",                                                         // 0b101111
        "Breakpoint exception from a lower Exception Level",                        // 0b110000
        "Breakpoint exception without Exception Level change",                      // 0b110001
        "Software Step exception from a lower Exception Level",                     // 0b110010
        "Software Step exception without Exception Level change",                   // 0b110011
        "Watchpoint exception from a lower Exception Level",                        // 0b110100
        "Watchpoint exception without Exception Level change",                      // 0b110101
        "",                                                                         // 0b110110
        "",                                                                         // 0b110111
        "BKPT instruction executed in AArch32",                                     // 0b111000
        "",                                                                         // 0b111001
        "",                                                                         // 0b111010
        "",                                                                         // 0b111011
        "BRK instruction executed in AArch64",                                      // 0b111100
        "Profiling exception",                                                      // 0b111101
        "",                                                                         // 0b111110
        "",                                                                         // 0b111111
    };

    kprintf("   Exception Class  : %x (%s)\n", ec, ecString[ec]);
}


//--------------------------------------------------------------------------------------------------
//! For a WF* instruction, interpret the `ISS` contents.
//! This function parses and interprets the contents of the `ISS` when related to a WF* instruction.
//--------------------------------------------------------------------------------------------------
static void WfInstructionException(uint32_t iss)
{
    kprintf("      COND Valid? . : %s\t", iss & (1 << 24) ? "yes" : "no");
    kprintf("      COND  . . . . : %x\n", (iss >> 20) & 0xf);
    kprintf("      Reg Valid?  . : %s\t", iss & (1 << 2) ? "yes" : "no");
    kprintf("      Reg . . . . . : %d\n", (iss >> 5) & 0x1f);
    kprintf("      WF%c%c Trapped\n", iss & 0x1 ? 'E' : 'I', iss & 0x2 ? 'T' : ' ');
}



//--------------------------------------------------------------------------------------------------
//! For a MCR/MRC access, interpret the `ISS` contents.
//! This function parses and interprets the contents of the `ISS` when related to MCR/MRC access.
//--------------------------------------------------------------------------------------------------
static void McrMrcAccessException(uint32_t iss)
{
    kprintf("      COND Valid? . : %s\t", iss & (1 << 24) ? "yes" : "no");
    kprintf("      COND  . . . . : %x\n", (iss >> 20) & 0xf);
    kprintf("      OPC2  . . . . : %x\t", (iss >> 17) & 0x7);
    kprintf("      OPC1  . . . . : %x\n", (iss >> 14) & 0x7);
    kprintf("      CRn . . . . . : %x\t", (iss >> 10) & 0xf);
    kprintf("      Rt  . . . . . : %x\n", (iss >>  5) & 0x1f);
    kprintf("      CRm . . . . . : %x\t", (iss >>  1) & 0xf);
    kprintf("      Direction . . : %s\n", iss & 1 ? "Read" : "Write");
}



//--------------------------------------------------------------------------------------------------
//! For a MCRR/MRRC access, interpret the `ISS` contents.
//! This function parses and interprets the contents of the `ISS` when related to MCRR/MRRC access.
//--------------------------------------------------------------------------------------------------
static void McrrMrrcAccessException(uint32_t iss)
{
    kprintf("      COND Valid? . : %s\t", iss & (1 << 24) ? "yes" : "no");
    kprintf("      COND  . . . . : %x\n", (iss >> 20) & 0xf);
    kprintf("      OPC1  . . . . : %x\t", (iss >> 16) & 0xf);
    kprintf("      Rt2 . . . . . : %x\n", (iss >> 10) & 0x1f);
    kprintf("      Rt  . . . . . : %x\n", (iss >> 5) & 0x1f);
    kprintf("      CRm . . . . . : %x\t", (iss >> 1) & 0xf);
    kprintf("      Direction . . : %s\n", iss & 1 ? "Read" : "Write");
}



//--------------------------------------------------------------------------------------------------
//! For a LDC/STC access, interpret the `ISS` contents.
//! This function parses and interprets the contents of the `ISS` when related to LDC/STC.
//--------------------------------------------------------------------------------------------------
static void LdcStcException(uint32_t iss)
{
    const char *am[] = {
        "immediate unindexed",
        "immediate post-indexed",
        "immediate offset",
        "immediate pre-indexed",
        "Trapped STC or LDC32, encoding reserved",
        "",
        "Trapped STC, encoding reserved",
        "",
    };

    kprintf("      COND Valid? . : %s\t", iss & (1 << 24) ? "yes" : "no");
    kprintf("      COND  . . . . : %x\n", (iss >> 20) & 0xf);
    kprintf("      imm8  . . . . : %x\t", (iss >> 12) & 0xff);
    kprintf("      Rn  . . . . . : %x\n", (iss >> 5) & 0x1f);
    kprintf("      Offset  . . . : %s\t", iss & (1 << 4) ? "add" : "sub");
    kprintf("      AM  . . . . . : %x\n", am[(iss >> 1) & 0x7]);
    kprintf("      Direction . . : %s\n", iss & 1 ? "Read" : "Write");
}



//-----------------------------------------------------------------------------------------------------------
//! For a Floating Point Exception, interpret the `ISS` contents.
//! This function parses and interprets the contents of the `ISS` when related to a Floating Point Exception.
//-----------------------------------------------------------------------------------------------------------
static void FloatingPointException(uint32_t iss)
{
    kprintf("      COND Valid? . : %s\t", iss & (1 << 24) ? "yes" : "no");
    kprintf("      COND  . . . . : %x\n", (iss >> 20) & 0xf);
}



//---------------------------------------------------------------------------------------------------
//! For a Branch Exception, interpret the `ISS` contents.
//! This function parses and interprets the contents of the `ISS` when related to a branch exception.
//---------------------------------------------------------------------------------------------------
static void BranchException(uint32_t iss)
{
    kprintf("      BTYPE . . . . : %x\n", iss & 0x3);
}



//--------------------------------------------------------------------------------------------------
//! For an SVC/HVC, interpret the `ISS` contents.
//! This function parses and interprets the contents of the `ISS` when related to an SVC/HVC.
//--------------------------------------------------------------------------------------------------
static void SvcHvcException(uint32_t iss)
{
    kprintf("      imm16 . . . . : %x\n", iss & 0xffff);
}



//-----------------------------------------------------------------------------------------------------
//! For a MCRR/MRRC 128 access, interpret the `ISS` contents.
//! This function parses and interprets the contents of the `ISS` when related to MCRR/MRRC 128 access.
//-----------------------------------------------------------------------------------------------------
static void McrrMrrc128Exception(uint32_t iss)
{
    kprintf("      OP0 . . . . . : %x\n", (iss >> 20) & 0x3);
    kprintf("      OP2 . . . . . : %x\t", (iss >> 17) & 0x7);
    kprintf("      OP1 . . . . . : %x\n", (iss >> 14) & 0x7);
    kprintf("      CRn . . . . . : %x\t", (iss >> 10) & 0xf);
    kprintf("      Rt  . . . . . : %x\n", (iss >>  6) & 0xf);
    kprintf("      CRm . . . . . : %x\t", (iss >>  1) & 0xf);
    kprintf("      Direction . . : %s\n", iss & 1 ? "Read" : "Write");
}



//-----------------------------------------------------------------------------------------------------
//! For a MCR/MRC 128 access, interpret the `ISS` contents.
//! This function parses and interprets the contents of the `ISS` when related to MCR/MRC 128 access.
//-----------------------------------------------------------------------------------------------------
static void McrMrc128Exception(uint32_t iss)
{
    kprintf("      OP0 . . . . . : %x\n", (iss >> 20) & 0x3);
    kprintf("      OP2 . . . . . : %x\t", (iss >> 17) & 0x7);
    kprintf("      OP1 . . . . . : %x\n", (iss >> 14) & 0x7);
    kprintf("      CRn . . . . . : %x\t", (iss >> 10) & 0xf);
    kprintf("      Rt  . . . . . : %x\n", (iss >>  5) & 0x1f);
    kprintf("      CRm . . . . . : %x\t", (iss >>  1) & 0xf);
    kprintf("      Direction . . : %s\n", iss & 1 ? "Read" : "Write");
}



//-----------------------------------------------------------------------------------------------------
//! For a TSTART Exception, interpret the `ISS` contents.
//! This function parses and interprets the contents of the `ISS` when related to a TSTART exception.
//-----------------------------------------------------------------------------------------------------
static void TstartException(uint32_t iss)
{
    kprintf("      Rd  . . . . . : %x\n", (iss >>  5) & 0x1f);
}



//
// -- Dump the contents of ISS when handling an exception from a PAC fail
//    -------------------------------------------------------------------
//-----------------------------------------------------------------------------------------------------
//! For a PAC fail, interpret the `ISS` contents.
//! This function parses and interprets the contents of the `ISS` when related to a PAC fail.
//-----------------------------------------------------------------------------------------------------
static void PacFailException(uint32_t iss)
{
    kprintf("      Data not Instr: %s\n", iss & 2 ? "Data" : "Instruction");
    kprintf("      AB Key  . . . : %c\n", iss & 2 ? 'B' : 'A');
}



//-----------------------------------------------------------------------------------------------------
//! For an SME Exception, interpret the `ISS` contents.
//! This function parses and interprets the contents of the `ISS` when related to an SME exception.
//-----------------------------------------------------------------------------------------------------
static void SmeException(uint32_t iss)
{
    kprintf("      SMTC  . . . . : %x\n", iss & 0x7);
}



//-----------------------------------------------------------------------------------------------------
//! For an Instruction Abort, interpret the `ISS` contents.
//! This function parses and interprets the contents of the `ISS` when related to an Instruction Abort.
//-----------------------------------------------------------------------------------------------------
static void InstructionAbort(uint32_t iss)
{
    const char *ifsc[] = {
        "Address Size Fault, L0 or TTBR",
        "Address Size Fault, L1",
        "Address Size Fault, L2",
        "Address Size Fault, L3",
        "Translation Fault, L0",
        "Translation Fault, L1",
        "Translation Fault, L2",
        "Translation Fault, L3",
        "Access Flag Fault, L0",
        "Access Flag Fault, L1",
        "Access Flag Fault, L2",
        "Access Flag Fault, L3",
        "Permission Fault, L0",
        "Permission Fault, L1",
        "Permission Fault, L2",
        "Permission Fault, L3",
        "Synchronous External Abort, not on table walk",
        ""
        "Synchronous External Abort, L(-2)",
        "Synchronous External Abort, L(-1)",
        "Synchronous External Abort, L0",
        "Synchronous External Abort, L1",
        "Synchronous External Abort, L2",
        "Synchronous External Abort, L3",
        "Synchronous Parity or ECC, not on table walk",
        "",
        "",
        "Synchronous Parity or ECC, L(-1)",
        "Synchronous Parity or ECC, L0",
        "Synchronous Parity or ECC, L1",
        "Synchronous Parity or ECC, L2",
        "Synchronous Parity or ECC, L3",
        "",
        "",
        "Granule Protection Fault, L(-2)",
        "Granule Protection Fault, L(-1)",
        "Granule Protection Fault, L0",
        "Granule Protection Fault, L1",
        "Granule Protection Fault, L2",
        "Granule Protection Fault, L3",
        "Granule Protection Fault, not on table walk",
        "Address Size Fault, L(-1)",
        "Translation Fault, L(-2)",
        "Translation Fault, L(-1)",
        "Address Size Fault, L(-2)",
        "",
        "",
        "",
        "TLB Conflict Abort",
        "Unsupported atomic hardware update fault",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
    };

    kprintf("      PFAR valid? . : %s\t", iss & (1 << 14) ? "yes" : "no");
    kprintf("      Synch Error Tp: %s\n", set[(iss >> 11) & 3]);
    kprintf("      FAR valid?  . : %s\t", iss & (1 << 10) ? "no" : "yes");
    kprintf("      Ext Abort . . : %s\n", iss & (1 <<  9) ? "yes" : "no");
    kprintf("      Stage1 PTW  . : %s\t", iss & (1 <<  7) ? "yes" : "no");
    kprintf("      Instr Fault St: %x (%s)\n", iss & 0x3f, ifsc[iss & 0x3f]);
}



//---------------------------------------------------------------------------------------------
//! For a Data Abort, interpret the `ISS` contents.
//! This function parses and interprets the contents of the `ISS` when related to a Data Abort.
//---------------------------------------------------------------------------------------------
static void DataAbort(uint32_t iss)
{
    const char *sas[] = { "byte", "halfword", "word", "doubleword" };
    const char *dfsc[] = {
        "Address Size Fault, L0 or TTBR",
        "Address Size Fault, L1",
        "Address Size Fault, L2",
        "Address Size Fault, L3",
        "Translation Fault, L0",
        "Translation Fault, L1",
        "Translation Fault, L2",
        "Translation Fault, L3",
        "Access Flag Fault, L0",
        "Access Flag Fault, L1",
        "Access Flag Fault, L2",
        "Access Flag Fault, L3",
        "Permission Fault, L0",
        "Permission Fault, L1",
        "Permission Fault, L2",
        "Permission Fault, L3",
        "Synchronous External Abort, not on table walk",
        ""
        "Synchronous External Abort, L(-2)",
        "Synchronous External Abort, L(-1)",
        "Synchronous External Abort, L0",
        "Synchronous External Abort, L1",
        "Synchronous External Abort, L2",
        "Synchronous External Abort, L3",
        "Synchronous Parity or ECC, not on table walk",
        "",
        "",
        "Synchronous Parity or ECC, L(-1)",
        "Synchronous Parity or ECC, L0",
        "Synchronous Parity or ECC, L1",
        "Synchronous Parity or ECC, L2",
        "Synchronous Parity or ECC, L3",
        "",
        "",
        "Granule Protection Fault, L(-2)",
        "Granule Protection Fault, L(-1)",
        "Granule Protection Fault, L0",
        "Granule Protection Fault, L1",
        "Granule Protection Fault, L2",
        "Granule Protection Fault, L3",
        "Granule Protection Fault, not on table walk",
        "Address Size Fault, L(-1)",
        "Translation Fault, L(-2)",
        "Translation Fault, L(-1)",
        "Address Size Fault, L(-2)",
        "",
        "",
        "",
        "TLB Conflict Abort",
        "Unsupported atomic hardware update fault",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
    };

    uint32_t isv = iss & (1 << 24);
    kprintf("      Is valid? . . : %s\t", isv ? "yes" : "no");
    if (isv) {
        kprintf("      Synd Sign Ext : %s\t", iss & (1 << 21));
        kprintf("      Synd Acc Sz . : %s\n", sas[(iss >> 22) & 3]);
        kprintf("      Synd Xfer Reg : %x\t", (iss >> 16) & 0x1f);
        kprintf("      GPR Size  . . : %d bits\t", iss & (1 << 15) ? 64 : 32);
        kprintf("      Acq/Rel . . . : %s\n", iss & (1 << 14) ? "yes" : "no");
    } else {
        kprintf("      FAR Precise . : %s\t", iss & (1 << 15) ? "no" : "yes");
        kprintf("      PFAR valid? . : %s\n", iss & (1 << 14) ? "yes" : "no");
    }

    kprintf("      FAR valid?  . : %s\t", iss & (1 << 10) ? "no" : "yes");
    kprintf("      Ext Abort . . : %s\t", iss & (1 <<  9) ? "yes" : "no");
    kprintf("      Synch Error Tp: %s\n", set[(iss >> 11) & 3]);
    kprintf("      Cache Maint . : %s\t", iss & (1 <<  8) ? "yes" : "no");
    kprintf("      Stage1 PTW  . : %s\t", iss & (1 <<  7) ? "yes" : "no");
    kprintf("      Read/Write  . : %s\n", iss & (1 <<  6) ? "write" : "read");
    kprintf("      Data Fault Sts: %x (%s)\n", iss & 0x3f, dfsc[iss & 0x3f]);
}



//-------------------------------------------------------------------------------------------------------
//! For a MEMCPY/SET Exception, interpret the `ISS` contents.
//! This function parses and interprets the contents of the `ISS` when related to a MEMCPY/SET Exception.
//-------------------------------------------------------------------------------------------------------
static void MemCpySetException(uint32_t iss)
{
    kprintf("      Mem Instr . . : %s\n", iss & (1 << 24) ? "SET*" : "CPY*");
    kprintf("      Is SetG . . . : %s\n", iss & (1 << 23) ? "yes" : "no");
    kprintf("      Options . . . : %x\n", (iss >> 19) & 0xf);
    kprintf("      From Epilog . : %s\n", iss & (1 << 18) ? "yes" : "no");
    kprintf("      Wrong option  : %s\n", iss & (1 << 17) ? "yes" : "no");
    kprintf("      Algorithm . . : %c\n", iss & (1 << 16) ? 'A' : 'B');
    kprintf("      Dest Reg  . . : %x\n", (iss >> 10) & 0x1f);
    kprintf("      Src Reg . . . : %x\n", (iss >>  5) & 0x1f);
    kprintf("      Size Reg  . . : %x\n", iss & 0x1f);
}



//-------------------------------------------------------------------------------------------------------------------
//! For a Trapped Floating Point Exception, interpret the `ISS` contents.
//! This function parses and interprets the contents of the `ISS` when related to a Trapped Floating Point Exception.
//-------------------------------------------------------------------------------------------------------------------
static void TrappedFloatingPointException(uint32_t iss)
{
    uint32_t tfv = iss & (1 << 23);

    kprintf("      TF valid? . . : %s\t", tfv ? "yes" : "no");
    kprintf("      VECITR  . . . : %x\n", (iss >> 8) & 0x7);

    if (tfv) {
        kprintf("      Inp Denormal  : %s\n", iss & (1 << 7) ? "yes" : "no");
        kprintf("      Inexact FP Exc: %s\n", iss & (1 << 4) ? "yes" : "no");
        kprintf("      UnderFl FP Exc: %s\n", iss & (1 << 3) ? "yes" : "no");
        kprintf("      OverFl FP Exc : %s\n", iss & (1 << 2) ? "yes" : "no");
        kprintf("      Div by 0 Exc  : %s\n", iss & (1 << 1) ? "yes" : "no");
        kprintf("      Invcalid Op . : %s\n", iss & 1 ? "yes" : "no");
    }
}



//------------------------------------------------------------------------------------------------
//! For a GCS Exception, interpret the `ISS` contents.
//! This function parses and interprets the contents of the `ISS` when related to a GCS Exception.
//------------------------------------------------------------------------------------------------
static void GcsException(uint32_t iss)
{
    const char *iTyp [] = {
        "GCSDCE from procedure return w/o authentication",
        "GCSDCE from GCSPOPM instr",
        "GCSDCE from from procedure return w/ keyA",
        "GCSDCE from from procedure return w/ keyB",
        "GCSDCE from GCSSS1 instr",
        "GCSDCE from GCSSS2 instr",
        "",
        "",
        "GCSDCE from GCSPOPCX instr",
        "GCSDCE from GCSPOPX instr",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
        "",
    };

    uint32_t gcsExTyp = (iss >> 20) & 0xf;

    kprintf("      GCS Ex Typ. . : %x\n", (iss >> 20) & 0xf);

    switch (gcsExTyp) {
    case 0b0000:
        kprintf("      Rn  . . . . . : %x\n", (iss >> 5) & 0x1f);
        kprintf("      Instr Typ . . : %x (%s)\n", iss & 0x1f, iTyp[iss & 0x1f]);
        break;

    case 0b0001:
        break;

    case 0b0010:
        kprintf("      RAddr . . . . : %x\n", (iss >> 10) & 0x1f);
        kprintf("      RValue  . . . : %x\n", (iss >> 5) & 0x1f);
        break;

    default:
        break;
    }
}



//----------------------------------------------------------------------------------------------------
//! For an SError Exception, interpret the `ISS` contents.
//! This function parses and interprets the contents of the `ISS` when related to an SError Exception.
//----------------------------------------------------------------------------------------------------
static void Serror(uint32_t iss)
{
    uint32_t ids = iss & (1 << 24);
    uint32_t dfsc_serror = iss & 0x3f;
    const char *wuStr[] = {
        "Not a store instruction",
        "",
        "Store Instruction which did not update location",
        "Store Instruction which updated the location",
    };
    const char *aetStr[] = {
        "Uncontainable (UC)",
        "Unrecoverable (UEU)",
        "Restartable (UEO)",
        "Recoverable (UER)",
        "",
        "",
        "Corrected (CE)",
        "",
    };

    if (!ids) {
        if (dfsc_serror == 0b010001) {
            kprintf("      ELR_ELx . . . : %s\n", iss & (1 << 18) ? "Synchronous" : "Asynchronous");
            kprintf("      Write Update  : %x (%s)\n", (iss >> 16) & 3, wuStr[(iss >> 16) & 3]);
            kprintf("      FAR Valid?  . : %s\n", iss & (1 << 15) ? "yes" : "no");
            kprintf("      PFAR Valid? . : %s\n", iss & (1 << 14) ? "yes" : "no");
            kprintf("      Impl Err Sync : %s\n", iss & (1 << 13) ? "yes" : "no");
            kprintf("      Async Err Typ : %s\n", aetStr[(iss >> 10) & 7]);
            kprintf("      External Abort: %s\n", iss & (1 << 9) ? "yes" : "no");
            kprintf("      WnR Valid?  . : %s\n", iss & (1 << 7) ? "yes" : "no");
            kprintf("      Read/Write  . : %s\n", iss & (1 << 7) ? "write" : "read");
        }
    }

    if ((iss & 0x3f) == 0b010001) {
        kprintf("      Asynchronous SError Exception\n");
    } else {
        kprintf("      Uncategorized Exception\n");
    }
}



//-------------------------------------------------------------------------------------------------------
//! For a Breakpoint Exception, interpret the `ISS` contents.
//! This function parses and interprets the contents of the `ISS` when related to a Breakpoint Exception.
//-------------------------------------------------------------------------------------------------------
static void BreakpointException(uint32_t iss)
{
    kprintf("      IFSC  . . . . : %s\n", iss & 0x3f);
}



//-------------------------------------------------------------------------------------------------------
//! For a Software Step, interpret the `ISS` contents.
//! This function parses and interprets the contents of the `ISS` when related to a Software Step.
//-------------------------------------------------------------------------------------------------------
static void SoftwareStep(uint32_t iss)
{
    kprintf("      EX Valid  . . : %s\n", iss & (1 << 24) ? "yes" : "no");
    kprintf("      Load Exclusive: %s\n", iss & (1 <<  6) ? "yes" : "no");
    kprintf("      IFSC  . . . . : %s\n", iss & 0x3f);
}



//---------------------------------------------------------------------------------------------
//! For a Watchpoint, interpret the `ISS` contents.
//! This function parses and interprets the contents of the `ISS` when related to a Watchpoint.
//---------------------------------------------------------------------------------------------
static void Watchpoint(uint32_t iss)
{
    kprintf("      Watchpoint #  : %x\n", (iss >> 18) & 0x3f);
    kprintf("      Wpt valid?  . : %s\n", iss & (1 << 17) ? "yes" : "no");
    kprintf("      Wpt false pos : %s\n", iss & (1 << 16) ? "yes" : "no");
    kprintf("      FAR imprecise : %s\n", iss & (1 << 15) ? "yes" : "no");
    kprintf("      FAR not valid : %s\n", iss & (1 << 10) ? "yes" : "no");
    kprintf("      Cache Maint . : %s\n", iss & (1 <<  8) ? "yes" : "no");
    kprintf("      Read/Write  . : %s\n", iss & (1 <<  6) ? "write" : "read");

    if ((iss & 0x3f) == 0b100010) {
        kprintf("      Debug Exception\n");
    }
}



//---------------------------------------------------------------------------------------------------------
//! For a Breakpoint Instruction, interpret the `ISS` contents.
//! This function parses and interprets the contents of the `ISS` when related to a Breakpoint Instruction.
//---------------------------------------------------------------------------------------------------------
static void BreakpointInstruction(uint32_t iss)
{
    kprintf("      Comment . . . : %x\n", iss);
}



//------------------------------------------------------------------------------------------------------
//! For a Profiling Exception, interpret the `ISS` contents.
//! This function parses and interprets the contents of the `ISS` when related to a Profiling Exception.
//------------------------------------------------------------------------------------------------------
static void ProfilingException(uint32_t iss)
{
    kprintf("      Sync  . . . . : %s\n", iss & 1 ? "yes" : "no");
}



//-----------------------------------------------------------------------
//! Dump the contents of the `ESR_EL1` (Exception Symdrome Register)
//! Interpret the contents of the `ESR_EL1` (Exception Symdrome Register)
//-----------------------------------------------------------------------
static void DumpESR_EL1(uint64_t esr)
{
    uint32_t ec = (esr >> 26) & 0x3f;
    uint32_t iss = esr & 0x1ffffff;
    uint32_t iss2 = (esr >> 32) & 0x7fffff;

    DumpExceptionClass(ec);


    // -- Handle interpreting the ISS based on the Exception Class (ec)
    kprintf("   ISS  . . . . . . : %x\n", iss);

    switch (ec) {
    default:
    case 0b000000:  // fall through
    case 0b001010:  // fall through
    case 0b001110:  // fall through
    case 0b011001:  // fall through
    case 0b100010:  // fall through
    case 0b100110:                                      break;

    case 0b000001:  WfInstructionException(iss);        break;

    case 0b000011:  // fall through
    case 0b000101:  // fall through
    case 0b001100:  McrMrcAccessException(iss);         break;

    case 0b000100:  McrrMrrcAccessException(iss);       break;

    case 0b000110:  LdcStcException(iss);               break;

    case 0b000111:  FloatingPointException(iss);        break;

    case 0b001101:  BranchException(iss);               break;

    case 0b010001:  // fall through
    case 0b010101:  SvcHvcException(iss);               break;

    case 0b010100:  McrrMrrc128Exception(iss);          break;

    case 0b011000:  McrMrc128Exception(iss);            break;

    case 0b011011:  TstartException(iss);               break;

    case 0b011100:  PacFailException(iss);              break;

    case 0b011101:  SmeException(iss);                  break;

    case 0b100000:  // fall through
    case 0b100001:  InstructionAbort(iss);              break;

    case 0b100100:  // fall through
    case 0b100101:  DataAbort(iss);                     break;

    case 0b100111:  MemCpySetException(iss);            break;

    case 0b101000:  // fall through
    case 0b101100:  TrappedFloatingPointException(iss); break;

    case 0b101101:  GcsException(iss);                  break;

    case 0b101111:  Serror(iss);                        break;

    case 0b110000:  // fall through
    case 0b110001:  BreakpointException(iss);           break;

    case 0b110010:  // fall through
    case 0b110011:  SoftwareStep(iss);                  break;

    case 0b110100:  // fall through
    case 0b110101:  Watchpoint(iss);                    break;

    case 0b111000:  // fall through
    case 0b111100:  BreakpointInstruction(iss);         break;

    case 0b111101:  ProfilingException(iss);            break;
    }


    kprintf("   ISS2   . . . . . : %x\n", iss2);
    if (ec == 0b100100 || ec == 0b100101) {
        kprintf("      HDBSSF  . . . : %s\t", iss2 & (1 >> 11) ? "yes" : "no");
        kprintf("      Canonical Tag : %s\t", iss2 & (1 >> 10) ? "yes" : "no");
        kprintf("      NoTagAccess . : %s\n", iss2 & (1 >>  9) ? "yes" : "no");
        kprintf("      GCS . . . . . : %s\t", iss2 & (1 >>  8) ? "yes" : "no");
        kprintf("      AssuredOnly . : %s\t", iss2 & (1 >>  7) ? "yes" : "no");
        kprintf("      Overlay . . . : %s\n", iss2 & (1 >>  6) ? "yes" : "no");
        kprintf("      Dirty . . . . : %s\t", iss2 & (1 >>  5) ? "yes" : "no");
        kprintf("      Xs Register . : %d\n", iss2 & 0x1f);
    } else if (ec == 0b100000 || ec == 0b100001) {
        kprintf("      HDBSSF  . . . : %s\t", iss2 & (1 >> 11) ? "yes" : "no");
        kprintf("      AssuredOnly . : %s\t", iss2 & (1 >>  7) ? "yes" : "no");
        kprintf("      Overlay . . . : %s\n", iss2 & (1 >>  6) ? "yes" : "no");
    } else if (ec == 0b110100 || ec == 0b110100) {
        kprintf("      GCS . . . . . : %s\n", iss2 & (1 >>  8) ? "yes" : "no");
    }


    kprintf("   Instruction Size : %d bits\n", esr & (1 << 25) ? 32 : 16);
    kprintf("\n");
}



//---------------------------------------------------------------------------------
//! Panic stop the kernel, halting all the cores
//! This function will halt the enture OS, panic-stopping all cores from executing.
//! Debugging information is dumped to the UART.
//---------------------------------------------------------------------------------
void Panic(void)
{
    extern void UartPutS_NoLock(const char *str);

    // -- is is technically possible that more than 1 core fault
    //    out at the exact same time.  Mitigate a race.
    DisableInterrupts();
    SpinlockLock(&panicLock);

    scheduleEnable = false;
    MemoryVisibilityBarrier();          // make sure the write is visible before proceeding

    if (GetCpuCore() != 0 && cpu[GetCpuCore()].online) MmioWrite32(ARM_CORE_MBOX_SET(0, 0), 0xffffffff);
    if (GetCpuCore() != 1 && cpu[GetCpuCore()].online) MmioWrite32(ARM_CORE_MBOX_SET(1, 1), 0xffffffff);
    if (GetCpuCore() != 2 && cpu[GetCpuCore()].online) MmioWrite32(ARM_CORE_MBOX_SET(2, 2), 0xffffffff);
    if (GetCpuCore() != 3 && cpu[GetCpuCore()].online) MmioWrite32(ARM_CORE_MBOX_SET(3, 3), 0xffffffff);

    DataSynchronizationBarrier();           // make sure the mailbox writes are visible

    while (MmioRead32(ARM_CORE_MBOX_RD_CLR(0, 0)) ||
            MmioRead32(ARM_CORE_MBOX_RD_CLR(1, 1)) ||
            MmioRead32(ARM_CORE_MBOX_RD_CLR(2, 2)) ||
            MmioRead32(ARM_CORE_MBOX_RD_CLR(3, 3))) {
        DataSynchronizationBarrier();       // make sure any updates to the mailboxes are visible
    }

    spinlockUart0->lock = 0;            // this is a force unlock of the UART spinlock so to output crash report

    kprintf("Core 0: %32s\n", cpu[0].curThread->name);
    kprintf("Core 1: %32s\n", cpu[1].curThread->name);
    kprintf("Core 2: %32s\n", cpu[2].curThread->name);
    kprintf("Core 3: %32s\n", cpu[3].curThread->name);

    // -- force unlock the uart so we can output to it
    const char *err = cpu[GetCpuCore()].panicMsg;
    MemoryVisibilityBarrier();          // make sure the write is visible before proceeding

    kprintf(ATTR_BG_WHITE ATTR_FG_RED ATTR_BOLD ATTR_ITALICS "\nCentury-OS Crash Report" ATTR_NORMAL "\n");
    kprintf("Error message located at %p\n", err);
    kprintf("%s\n\n", err);
    kprintf("Exception Core %d\n", ReadMPIDR_EL1() & 0x03);
    kprintf("Exception PCB at %p:\n", cpu[GetCpuCore()].curThread);
    kprintf("   Process name: %s\n", cpu[GetCpuCore()].curThread->name);
    kprintf("   Exception return point: %p\n", cpu[GetCpuCore()].curThread->context.elr_el1);
    kprintf("\n");

    uint64_t esr = ReadESR_EL1();
    kprintf("Raw ESR_EL1: %p\n", esr);

    DumpESR_EL1(esr);

    addr64_t far = ReadFAR_EL1();
    kprintf("Fault Address: %p\t\t", far);

    uint64_t elr = ReadELR_EL1();
    kprintf("Program Counter: %p\n", elr);

    uint64_t current_el = ReadCurrentEL();
    DumpSPSR_EL1();
    kprintf("\nCurrent EL: %d\n", (current_el >> 2) & 0x3);
    kprintf("TTBR0_EL1: %p\n", ReadTTBR0_EL1());
    kprintf("TTBR1_EL1: %p\n", ReadTTBR1_EL1());

    uint64_t tcr = ReadTCR_EL1();
    kprintf("TCR_EL1: %p\n", tcr);
    kprintf("  IPS   (34:32): 0x%x\n", (tcr >> 32) & 0b111);
    kprintf("  TG1   (31:30): 0x%x\n", (tcr >> 30) & 0b11);
    kprintf("  SH1   (29:28): 0x%x\n", (tcr >> 28) & 0b11);
    kprintf("  ORGN1 (27:26): 0x%x\n", (tcr >> 26) & 0b11);
    kprintf("  IRGN1 (25:24): 0x%x\n", (tcr >> 24) & 0b11);
    kprintf("  EPD1  (23)   : 0x%x\n", (tcr >> 23) & 0b1);
    kprintf("  A1    (22)   : 0x%x\n", (tcr >> 22) & 0b1);
    kprintf("  T1SZ  (21:16): 0x%x\n", (tcr >> 16) & 0b111111);
    kprintf("  TG0   (15:14): 0x%x\n", (tcr >> 14) & 0b11);
    kprintf("  SH0   (13:12): 0x%x\n", (tcr >> 12) & 0b11);
    kprintf("  ORGN0 (11:10): 0x%x\n", (tcr >> 10) & 0b11);
    kprintf("  IRGN0 (9:8)  : 0x%x\n", (tcr >> 8)  & 0b11);
    kprintf("  EPD0  (7)    : 0x%x\n", (tcr >> 7)  & 0b1);
    kprintf("  T0SZ  (5:0)  : 0x%x\n", (tcr >> 0)  & 0b111111);

    if (far <= 0xffffffff) {
        MmuPrintUserMapping(ReadTTBR0_EL1(), far);
    } else if (far >= 0xffffff8000000000) {
        MmuPrintKernelMapping(far);
    }

    AArch64Context_t *ctx = &(cpu[GetCpuCore()].curThread->context);

    kprintf("\nGeneral Purpose Registers\n");
    kprintf(" X0: %p\t", ctx->x0);
    kprintf(" X1: %p\t", ctx->x1);
    kprintf(" X2: %p\t", ctx->x2);
    kprintf(" X3: %p\n", ctx->x3);
    kprintf(" X4: %p\t", ctx->x4);
    kprintf(" X5: %p\t", ctx->x5);
    kprintf(" X6: %p\t", ctx->x6);
    kprintf(" X7: %p\n", ctx->x7);
    kprintf(" X8: %p\t", ctx->x8);
    kprintf(" X9: %p\t", ctx->x9);
    kprintf("X10: %p\t", ctx->x10);
    kprintf("X11: %p\n", ctx->x11);
    kprintf("X12: %p\t", ctx->x12);
    kprintf("X13: %p\t", ctx->x13);
    kprintf("X14: %p\t", ctx->x14);
    kprintf("X15: %p\n", ctx->x15);
    kprintf("X16: %p\t", ctx->x16);
    kprintf("X17: %p\t", ctx->x17);
    kprintf("X18: %p\t", ctx->x18);
    kprintf("X19: %p\n", ctx->x19);
    kprintf("X20: %p\t", ctx->x20);
    kprintf("X21: %p\t", ctx->x21);
    kprintf("X22: %p\t", ctx->x22);
    kprintf("X23: %p\n", ctx->x23);
    kprintf("X24: %p\t", ctx->x24);
    kprintf("X25: %p\t", ctx->x25);
    kprintf("X26: %p\t", ctx->x26);
    kprintf("X27: %p\n", ctx->x27);
    kprintf("X28: %p\t", ctx->x28);
    kprintf("X29: %p\t", ctx->x29);
    kprintf("X30: %p\t", ctx->x30);
    kprintf(" SP: %p\n\n", ctx->sp_el1);

    uint64_t *sp = (uint64_t *)ReadSP();
    int cnt = 0;
    kprintf("Currnet stack dump at: %p\n", sp);

    for (int i = 0; i < 20; i ++) {
        kprintf(" [%3d] (%p): %p\n", i, &(sp[i]), sp[i]);
        if (((uint64_t)(&(sp[i])) & 0xffff) == 0xfff0) break;
        if (sp[i] == 0) if (++ cnt > 20) break;
    }

    uint64_t *esp = (uint64_t *)cpu[GetCpuCore()].curThread->context.sp_el1;
    kprintf("\nSaved stack dump at: %p\n", esp);

    cnt = 0;
    for (int i = 0; i < 20; i ++) {
        kprintf(" [%3d] (%p): %p\n", i, &(esp[i]), esp[i]);
        if (((uint64_t)(&(esp[i])) & 0xfff) == 0xff0) break;
        if (((uint64_t)(&(sp[i])) & 0xffff) == 0xfff0) break;
        if (sp[i] == 0) if (++ cnt > 20) break;
    }
    kprintf("\n");

    // Basic stack trace
    uint64_t fp = ctx->x29;
    int count = 0;
    kprintf("Stack Traceback for %p\n", fp);
    while (fp && ++count < 50) {
        uint64_t lr = *(uint64_t *)(fp + 8); // Return address
        kprintf("  %p\n", lr);
        fp = *(uint64_t *)fp; // Next frame
    }
    kprintf("\n");

    extern uint64_t __text_start_virt, __text_end_virt, __rodata_start_virt, __rodata_end_virt;
    extern uint64_t __data_start_virt, __data_end_virt, __bss_start_virt, __bss_end_virt;

    kprintf("Text  : %p-%p\n", &__text_start_virt, &__text_end_virt);
    kprintf("ROData: %p-%p\n", &__rodata_start_virt, &__rodata_end_virt);
    kprintf("Data  : %p-%p\n", &__data_start_virt, &__data_end_virt);
    kprintf("BSS   : %p-%p\n", &__bss_start_virt, &__bss_end_virt);
    kprintf("Heap  : %p-%p\n\n", kHeap->strAddr, kHeap->endAddr);

    kprintf(ATTR_NORMAL);

    extern void UartPutS_NoLock(const char *str);

    kprintf("\n\nCore 0 Log:\n");
    UartPutS_NoLock((const char *)(LOG_CORE_0));
    kprintf("\n\nCore 1 Log:\n");
    UartPutS_NoLock((const char *)(LOG_CORE_1));
    kprintf("\n\nCore 2 Log:\n");
    UartPutS_NoLock((const char *)(LOG_CORE_2));
    kprintf("\n\nCore 3 Log:\n");
    UartPutS_NoLock((const char *)(LOG_CORE_3));

    kprintf("=== Dump complete ===\n\n");

    Halt();
}


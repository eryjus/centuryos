//===================================================================================================================
//
//! @file       regs.h      This header contains inline functions for accessing AArch64 system registers from C
//!
//! @copyright          Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//!
//! |    Date     | Tracker | Version | Pgmr | Description                                                      |
//! | ----------- | ------- | ------- | ---- | ---------------------------------------------------------------- |
//! | 2025-Jul-09 |  #605   |  0.0.0  | ADCL | Initial version                                                  |
//! | 2025-Sep-30 |  #345   |  0.0.0  | ADCL | Add Read/Write for TCR_EL1                                       |
//
//===================================================================================================================



//-----------------------------
//  Simple AArch64 Instructions
//-----------------------------


//--------------------------------------------------
//! Data Memory Barrier at the System Level.
//! @deprecated     Use @ref MemoryVisibilityBarrier
//--------------------------------------------------
inline void DMB_SY(void) { __asm__ volatile("dmb sy" ::: "memory"); }



//-------------------------------------------------------------------------------
//! Data Synchronization Barrier at the Inner Sharable Level for reads and wites.
//! @deprecated     Use @ref DataSynchronizationBarrier
//-------------------------------------------------------------------------------
inline void DSB_ISH(void) { __asm__ volatile("dsb ish" ::: "memory"); }



//------------------------------------------------------------------------------
//! Data Synchronization Barrier at the Inner Sharable Level for writes (store).
//! @deprecated     Use @ref DataSynchronizationBarrier
//------------------------------------------------------------------------------
inline void DSB_ISHST(void) { __asm__ volatile("dsb ishst" ::: "memory"); }



//---------------------------------------------------
//! Data Synchronization Barrier at the System Level.
//! @deprecated     Use @ref DataSynchronizationBarrier
//---------------------------------------------------
inline void DSB_SY(void) { __asm__ volatile("dsb sy" ::: "memory"); }



//------------------------------------------------------------
//! Instrucftion Synchronization Barrier.
//! @deprecated     Use @ref InstructionSynchronizationBarrier
//------------------------------------------------------------
inline void ISB(void) { __asm__ volatile("isb" ::: "memory"); }



//-------------
//! Send Event.
//-------------
inline void SEV(void) { __asm__ volatile("dmb sy\n sev" ::: "memory"); }



//----------------------------------------------------
//! Translation Lookaside Buffer Invalidate for VAAE1.
//----------------------------------------------------
inline void TLBI_VAAE1(uint64_t a) { __asm__ volatile("tlbi vaae1, %0" :: "r"(a) : "memory"); }



//--------------------------------------------------------
//! Translation Lookaside Buffer Invalidate for VMALLE1IS.
//--------------------------------------------------------
inline void TLBI_VMALLE1IS(void) { __asm__ volatile("tlbi    vmalle1is" ::: "memory"); }



//-----------------
//! Wait for Event.
//-----------------
inline void WFE(void) { __asm__ volatile("dmb sy\n wfe" ::: "memory"); }



//---------------------------------------------------------------------------------------------------------
//! Data Memory Barrier at the System Level.
//! This is the most common used data barrier.  It is used for ordering stores/loads when sequence matters.
//---------------------------------------------------------------------------------------------------------
inline void MemoryVisibilityBarrier(void) { DMB_SY(); ISB(); }



//---------------------------------------------------------------------------------------------
//! Data Synchronization Barrier at the System Level.
//! This provides all the guarantees of @ref MemoryVisibilityBarrier, but also ensures that the
//! write is complete across all cores before moving on.
//---------------------------------------------------------------------------------------------
inline void DataSynchronizationBarrier(void) { DSB_SY(); }



//----------------------------------------------------------
//! Instruction Synchronization Barrier.
//! This provides guaranteed the sequencing of instructions.
//----------------------------------------------------------
inline void InstructionSynchronizationBarrier(void) { ISB(); }



//------------------------------------------------------------
//! Read the Generic ARM Counter Frequency.
//! This register is provided so that software can discover
//! the frequency of the system counter. It must be programmed
//! with this value as part of system initialization. The
//! value of the register is not interpreted by hardware.
//------------------------------------------------------------
inline uint32_t ReadCntFreq_EL0(void) {
    uint64_t rv;
    __asm__ volatile("dsb sy\n mrs %0, CNTFRQ_EL0" : "=r"(rv) :: "memory");
    return (uint32_t)rv;
}



//------------------------------------------------------
//! Read the Generic ARM Counter Control Register (EL0).
//! Control register for the EL1 physical timer.
//------------------------------------------------------
inline uint64_t ReadCntpCtl_EL0(void) {
    uint64_t rv;
    __asm__ volatile("dsb sy\n mrs %0, CNTP_CTL_EL0" : "=r"(rv) :: "memory");
    return rv;
}



//-------------------------------------------------------------------------------------
//! Read the Generic ARM Counter Physical Count Register.
//! Reads of CNTPCT_EL0 return the 64-bit physical count value minus a physical offset.
//-------------------------------------------------------------------------------------
inline uint64_t ReadCntpCt_EL0(void) {
    uint64_t rv;
    __asm__ volatile("dsb sy\n mrs %0, CNTPCT_EL0" : "=r"(rv) :: "memory");
    return rv;
}



//------------------------------------
//! Read the Current Exception Level.
//! Holds the current Exception level.
//------------------------------------
inline uint64_t ReadCurrentEL(void) {
    uint64_t rv;
    __asm__ volatile("dsb sy\n mrs %0, CurrentEL" : "=r"(rv) :: "memory");
    return rv;
}



//------------------------------------------------------------------
//! Read the Exception Link Register (EL1).
//! When taking an exception to EL1, holds the address to return to.
//------------------------------------------------------------------
inline uint64_t ReadELR_EL1(void) {
    uint64_t rv;
    __asm__ volatile("dsb sy\n mrs %0, ELR_EL1" : "=r"(rv) :: "memory");
    return rv;
}



//-----------------------------------------------------------
//! Read the Exception Syndrome Register (EL1).
//! Holds syndrome information for an exception taken to EL1.
//-----------------------------------------------------------
inline uint64_t ReadESR_EL1(void) {
    uint64_t rv;
    __asm__ volatile("dsb sy\n mrs %0, ESR_EL1" : "=r"(rv) :: "memory");
    return rv;
}



//------------------------------------------------------------------------
//! Read the Fault Address Register (EL1).
//! Holds the faulting Virtual Address for all synchronous Instruction
//! Abort exceptions, Data Abort exceptions, PC alignment fault exceptions
//! and Watchpoint exceptions that are taken to EL1.
//------------------------------------------------------------------------
inline uint64_t ReadFAR_EL1(void) {
    uint64_t rv;
    __asm__ volatile("dsb sy\n mrs %0, FAR_EL1" : "=r"(rv) :: "memory");
    return rv;
}



//-----------------------------------------------------------------------
//! Read the Memory Attribute Indirection Register (EL1).
//! Provides the memory attribute encodings corresponding to the possible
//! AttrIndx values in a Long-descriptor format translation table entry
//! for stage 1 translations at EL1.
//-----------------------------------------------------------------------
inline uint64_t ReadMAIR_EL1(void) {
    uint64_t rv;
    __asm__ volatile("dsb sy\n mrs %0, MAIR_EL1" : "=r"(rv) :: "memory");
    return rv;
}



//---------------------------------------------------------------------------------
//! Read the Multiprocessor Affinity Register (EL1).
//! In a multiprocessor system, provides an additional PE identification mechanism.
//---------------------------------------------------------------------------------
inline uint64_t ReadMPIDR_EL1(void) {
    uint64_t rv;
    __asm__ volatile("dsb sy\n mrs %0, MPIDR_EL1" : "=r"(rv) :: "memory");
    return rv;
}



//--------------------------------------------------------------------
//! Read the System Control Register
//! Holds several system control flags
//--------------------------------------------------------------------
inline uint64_t ReadSctlr_EL1(void) {
    uint64_t rv;
    __asm__ volatile("dsb sy\n mrs %0, SCTLR_EL1" : "=r"(rv) :: "memory");
    return rv;
}



//--------------------------------------------------------------------
//! Read the Saved Program Status Register (EL1).
//! Holds the saved process state when an exception is taken to EL1.
//--------------------------------------------------------------------
inline uint64_t ReadSPSR_EL1(void) {
    uint64_t rv;
    __asm__ volatile("dsb sy\n mrs %0, SPSR_EL1" : "=r"(rv) :: "memory");
    return rv;
}



//--------------------------------------------------------------------
//! Read the Translation Control Register (EL1).
//! The control register for stage 1 of the EL1&0 translation regime.
//--------------------------------------------------------------------
inline uint64_t ReadTCR_EL1(void) {
    uint64_t rv;
    __asm__ volatile("dsb sy\n mrs %0, TCR_EL1" : "=r"(rv) :: "memory");
    return rv;
}




//----------------------------------------------------------------------
//! Read the EL1 Software Thread ID Register.
//! Provides a location where software executing at EL1 can store thread
//! identifying information, for OS management purposes.
//! @note   The PE makes no use of this register.
//----------------------------------------------------------------------
inline uint64_t ReadTPIDR_EL1(void) {
    uint64_t rv;
    __asm__ volatile("dsb sy\n mrs %0, TPIDR_EL1" : "=r"(rv) :: "memory");
    return rv;
}



//------------------------------------------------------------------------
//! Read the Translation Table Base Register 0 (EL1).
//! Holds the base address of the translation table for the initial lookup
//! for stage 1 of the translation of an address from the lower VA range
//! in the EL1&0 translation regime, and other information for this
//! translation regime.
//------------------------------------------------------------------------
inline uint64_t ReadTTBR0_EL1(void) {
    uint64_t rv;
    __asm__ volatile("dsb sy\n mrs %0, TTBR0_EL1" : "=r"(rv) :: "memory");
    return rv;
}



//------------------------------------------------------------------------
//! Read the Translation Table Base Register 1 (EL1).
//! Holds the base address of the translation table for the initial lookup
//! for stage 1 of the translation of an address from the higher VA range
//! in the EL1&0 translation regime, and other information for this
//! translation regime.
//------------------------------------------------------------------------
inline uint64_t ReadTTBR1_EL1(void) {
    uint64_t rv;
    __asm__ volatile("dsb sy\n mrs %0, TTBR1_EL1" : "=r"(rv) :: "memory");
    return rv;
}



//------------------------------------------------------------------------
//! Read the Vector Base Address Register (EL1).
//! Holds the vector base address for any exception that is taken to EL1.
//------------------------------------------------------------------------
inline uint64_t ReadVBAR_EL1(void) {
    uint64_t rv;
    __asm__ volatile("dsb sy\n mrs %0, VBAR_EL1" : "=r"(rv) :: "memory");
    return rv;
}



//------------------------------------------------------------------------
//! Read the Current Core Number where core is executing.
//! Extract the Core Number from the TPIDR_EL1 register.
//------------------------------------------------------------------------
inline int GetCpuCore(void) { return ((struct PerCpuData_t *)ReadTPIDR_EL1())->coreId; }



//------------------------------------------------------------------------
//! Read the value from the Stack Pointer Register.
//------------------------------------------------------------------------
inline uint64_t ReadSP(void) {
    uint64_t rv;
    __asm__ volatile("mov %0, sp" : "=r"(rv) :: "memory");
    return rv;
}



//------------------------------------------------------------------------
//! Read the Interrupt Mask Bits from the Status Register.
//! Allows access to the interrupt mask bits.
//! @note   This function will shift the DAIF bits down to the lowest 4
//!         bits when returning the value.
//------------------------------------------------------------------------
inline uint64_t ReadDaif(void) {
    uint64_t rv;
    __asm__ volatile("mrs %0, daif" : "=r"(rv) :: "memory");
    return (rv >> 6);
}



//------------------------------------------------------------------------------------------
//! Disable Interrupt Requests and return the prior `I` flag.
//! Disables Interrupt Requests (IRQ) interrupts by masking the flag in the Status Register.
//! The prior value is returned to allow for nested @ref DisableIRQ calls.  By carefully
//! keeping track of this value, interrupts can be re-enabled at the proper time on exiting
//! the call stack.
//! @returns        The value of the `I` flag from @ref ReadDaif.
//! @retval     0   Interrupts were enabled before the call to @ref DisableIRQ.
//! @retval     2   Interrupts were disabled before the call to @ref DisableIRQ.
//! @note   This function will shift the DAIF bits down to the lowest 4
//!         bits when returning the value.
//------------------------------------------------------------------------------------------
inline uint64_t DisableIRQ(void) {
    uint64_t rv;
    __asm__ volatile ("mrs %0, daif\n isb\n msr daifset, #2" : "=r"(rv) :: "memory");
    return (rv >> 6) & 2;
}



//------------------------------------------------------------------------------------------
//! Restore Interrupt Requests from a prior `I` flag.
//! Restores Interrupt Requests (IRQ) interrupts checking the prior value provided and if
//! the `I` bit is clear, IRQ interrupts will be enabled
//! @param      v   The value of the `I` flag from @ref DisableIRQ.
//------------------------------------------------------------------------------------------
inline void RestoreIRQ(uint64_t v) {
    if ((v & 2) == 0) __asm__ volatile ("msr daifclr, #2" ::: "memory");
}



//------------------------------------------------------------------------------------------
//! Disable Fast Interrupt Requests and return the prior `F` flag.
//! Disables Fast Interrupt Requests (FIQ) interrupts by masking the flag in the Status Register.
//! The prior value is returned to allow for nested @ref DisableFIQ calls.  By carefully
//! keeping track of this value, interrupts can be re-enabled at the proper time on exiting
//! the call stack.
//! @returns        The value of the `F` flag from @ref ReadDaif.
//! @retval     0   Interrupts were enabled before the call to @ref DisableFIQ.
//! @retval     1   Interrupts were disabled before the call to @ref DisableFIQ.
//! @note   This function will shift the DAIF bits down to the lowest 4
//!         bits when returning the value.
//------------------------------------------------------------------------------------------
inline uint64_t DisableFIQ(void) {
    uint64_t rv;
    __asm__ volatile ("mrs %0, daif\n msr daifset, #1" : "=r"(rv) :: "memory");
    return (rv >> 6) & 1;

}



//------------------------------------------------------------------------------------------
//! Restore Fast Interrupt Requests from a prior `F` flag.
//! Restores Fast Interrupt Requests (IRQ) interrupts checking the prior value provided and
//! if the `F` bit is clear, IRQ interrupts will be enabled
//! @param      v   The value of the `F` flag from @ref DisableFIQ.
//------------------------------------------------------------------------------------------
inline void RestoreFIQ(uint64_t v) { if ((v & 1) == 0) __asm__ volatile ("msr daifclr, #1" ::: "memory"); }



//--------------------------------------------------------
//! Disable all interrupts from any source.
//! Disables all interrupts from any source.  Sources are:
//! * Debugging exceptions (D)
//! * SError or execution error aborts (A)
//! * IRQ interrupts (I)
//! * FIQ interrupts (F)
//--------------------------------------------------------
inline void DisableInterrupts(void) { __asm__ volatile ("msr daifset, #0xf" ::: "memory"); }



//--------------------------------------------------------
//! Enable all interrupts from any source.
//! Enables all interrupts from any source.  Sources are:
//! * Debugging exceptions (D)
//! * SError or execution error aborts (A)
//! * IRQ interrupts (I)
//! * FIQ interrupts (F)
//--------------------------------------------------------
inline void EnableInterrupts(void) { __asm__ volatile ("msr daifclr, #0xf" ::: "memory"); }



//------------------------------------------------------------------------
//! Write to the Counter-timer Physical Timer CompareValue Register (EL0).
//! Holds the compare value for the EL1 physical timer.
//------------------------------------------------------------------------
inline void WriteCntpCval_EL0(uint32_t t) {
    __asm__ volatile("msr CNTP_CVAL_EL0, %0" :: "r"(t));
}



//------------------------------------------------------------------------
//! Write to the Counter-timer Physical Timer TimerValue Register (EL0).
//! Holds the timer value for the EL1 physical timer.
//------------------------------------------------------------------------
inline void WriteCntpTval_EL0(uint32_t t) {
    __asm__ volatile("msr CNTP_TVAL_EL0, %0" :: "r"(t));
}



//------------------------------------------------------------------------
//! Write to the Counter-timer Physical Timer Control Register (EL0).
//! Control register for the EL1 physical timer.  (Errata?)
//------------------------------------------------------------------------
inline void WriteCntpCtl_EL0(uint32_t v) {
    __asm__ volatile("msr CNTP_CTL_EL0, %0" :: "r"(v));
}



//------------------------------------------------------------------------
//! Write to the Translation Control Register (EL1).
//! The control register for stage 1 of the EL1&0 translation regime.
//------------------------------------------------------------------------
inline void WriteTCR_EL1(uint64_t v) {
    __asm__ volatile("msr TCR_EL1, %0" :: "r"(v));
}



//------------------------------------------------------------------------
//! Write to the EL1 Software Thread ID Register.
//! Provides a location where software executing at EL1 can store thread
//! identifying information, for OS management purposes.
//! @note    PE makes no use of this register.
//------------------------------------------------------------------------
inline void WriteTPIDR_EL1(uint64_t v) {
    __asm__ volatile("msr TPIDR_EL1, %0" :: "r"(v));
}



//------------------------------------------------------------------------
//! Write to the Translation Table Base Register 0 (EL1).
//! Holds the base address of the translation table for the initial lookup
//! for stage 1 of the translation of an address from the lower VA range
//! in the EL1&0 translation regime, and other information for this
//! translation regime.
//------------------------------------------------------------------------
inline void WriteTTBR0_EL1(uint64_t v) {
    __asm__ volatile("msr TTBR0_EL1, %0" :: "r"(v));
}



//------------------------------------------------------------------------
//! Write to the Translation Table Base Register 1 (EL1).
//! Holds the base address of the translation table for the initial lookup
//! for stage 1 of the translation of an address from the higher VA range
//! in the EL1&0 translation regime, and other information for this
//! translation regime.
//------------------------------------------------------------------------
inline void WriteTTBR1_EL1(uint64_t v) {
    __asm__ volatile("msr TTBR1_EL1, %0" :: "r"(v));
}



//------------------------------------------------------------------------------------------
//! This is a structure of several register contents.
//! This structure is used for communication with the debugger.  It will contain the values
//! of all the interesting registers the debugger is looking for and will develop over time.
//------------------------------------------------------------------------------------------
typedef struct {
    uint64_t tpidr_el1;         //!< The contents of the @ref tpidr_el1 register.
    uint64_t spsr_el1;          //!< The contents of the @ref spsr_el1 register.
} CpuReg_t;



//-----------------------
//  Some other prototypes
//-----------------------
void DumpTcr_El1(void);




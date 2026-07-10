//===================================================================================================================
//
//  regs.h -- This header contains inline functions for accessing AArch64 system registers from C
//
//        Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2025-Jul-09   #605     0.0.0   ADCL  Initial version
//  2025-Sep-30   #345     0.0.0   ADCL  Add Read/Write for TCR_EL1
//
//===================================================================================================================



//
// -- Memory Barrier instructions
//    ---------------------------
inline void DSB_ISH(void) { __asm__ volatile("dsb ish" ::: "memory"); }
inline void DSB_ISHST(void) { __asm__ volatile("dsb ishst" ::: "memory"); }
inline void DSB_SY(void) { __asm__ volatile("dsb sy" ::: "memory"); }
inline void ISB(void) { __asm__ volatile("isb" ::: "memory"); }
inline void TLBI_ALLE1(void) { __asm__ volatile("tlbi alle1" ::: "memory"); }
inline void TLBI_VAELIS(uint64_t a) { __asm__ volatile("tlbi vaae1, %0" :: "r"(a) : "memory"); }
inline void TLBI_VMALLE1IS(void) { __asm__ volatile("tlbi    vmalle1is" ::: "memory"); }



//
// -- These are some helper functions to access Special Registers
//    -----------------------------------------------------------
inline uint32_t ReadCntFreq_EL0(void) {
    uint64_t rv; __asm__ volatile("mrs %0, CNTFRQ_EL0" : "=r"(rv) :: "memory"); return (uint32_t)rv;
}
inline uint64_t ReadCntpCtl_EL0(void) {
    uint64_t rv; __asm__ volatile("mrs %0, CNTP_CTL_EL0" : "=r"(rv) :: "memory"); return rv;
}
inline uint64_t ReadCntpCt_EL0(void) {
    uint64_t rv; __asm__ volatile("mrs %0, CNTPCT_EL0" : "=r"(rv) :: "memory"); return rv;
}
inline uint64_t ReadCurrentEL(void) {
    uint64_t rv; __asm__ volatile("mrs %0, CurrentEL" : "=r"(rv) :: "memory"); return rv;
}
inline uint64_t ReadELR_EL1(void) {
    uint64_t rv; __asm__ volatile("mrs %0, ELR_EL1" : "=r"(rv) :: "memory"); return rv;
}
inline uint64_t ReadESR_EL1(void) {
    uint64_t rv; __asm__ volatile("mrs %0, ESR_EL1" : "=r"(rv) :: "memory"); return rv;
}
inline uint64_t ReadFAR_EL1(void) {
    uint64_t rv; __asm__ volatile("mrs %0, FAR_EL1" : "=r"(rv) :: "memory"); return rv;
}
inline uint64_t ReadMAIR_EL1(void) {
    uint64_t rv; __asm__ volatile("mrs %0, MAIR_EL1" : "=r"(rv) :: "memory"); return rv;
}
inline uint64_t ReadMPIDR_EL1(void) {
    uint64_t rv; __asm__ volatile("mrs %0, MPIDR_EL1" : "=r"(rv) :: "memory"); return rv;
}
inline uint64_t ReadSPSR_EL1(void) {
    uint64_t rv; __asm__ volatile("mrs %0, SPSR_EL1" : "=r"(rv) :: "memory"); return rv;
}
inline uint64_t ReadTCR_EL1(void) {
    uint64_t rv; __asm__ volatile("mrs %0, TCR_EL1" : "=r"(rv) :: "memory"); return rv;
}
inline uint64_t ReadTPIDR_EL1(void) {
    uint64_t rv; __asm__ volatile("mrs %0, TPIDR_EL1" : "=r"(rv) :: "memory"); return rv;
}
inline uint64_t ReadTTBR0_EL1(void) {
    uint64_t rv; __asm__ volatile("mrs %0, TTBR0_EL1" : "=r"(rv) :: "memory"); return rv;
}
inline uint64_t ReadTTBR1_EL1(void) {
    uint64_t rv; __asm__ volatile("mrs %0, TTBR1_EL1" : "=r"(rv) :: "memory"); return rv;
}
inline uint64_t ReadVBAR_EL1(void) {
    uint64_t rv; __asm__ volatile("mrs %0, VBAR_EL1" : "=r"(rv) :: "memory"); return rv;
}

inline int GetCpuCore(void) { return ((struct PerCpuData_t *)ReadTPIDR_EL1())->coreId; }


//
// -- functions to read specific registers
//    ------------------------------------
inline uint64_t ReadSP(void) {
    uint64_t rv; __asm__ volatile("mov %0, sp" : "=r"(rv) :: "memory"); return rv;
}
inline uint64_t ReadX29(void) {
    uint64_t rv; __asm__ volatile("mov %0, x29" : "=r"(rv) :: "memory"); return rv;
}
inline uint64_t ReadDaif(void) {
    uint64_t rv; __asm__ volatile("msr daif, %0" : "=r"(rv) :: "memory"); return rv;
}
inline void DisableIrq(void) { __asm__ volatile ("msr daifset, #2" ::: "memory"); }
inline void DisableFiq(void) { __asm__ volatile ("msr daifset, #1" ::: "memory"); }
inline void EnableIrq(void) { __asm__ volatile ("msr daifclr, #2" ::: "memory"); }
inline void EnableFiq(void) { __asm__ volatile ("msr daifclr, #1" ::: "memory"); }
inline void UnmaskIrq(void) {
    uint64_t spsr;
    __asm__ volatile("mrs %0, SPSR_EL1" : "=r"(spsr) :: "memory");
    spsr &= (~(1<<7));
    __asm__ volatile("msr SPSR_EL1, %0" :: "r"(spsr) : "memory");
}



//
// -- Functions to write to system registers
//    --------------------------------------
inline void WriteCntpCval_EL0(uint32_t t) {
    __asm__ volatile("msr CNTP_CVAL_EL0, %0" :: "r"(t));
}
inline void WriteCntpTval_EL0(uint32_t t) {
    __asm__ volatile("msr CNTP_TVAL_EL0, %0" :: "r"(t));
}
inline void WriteCntpCtl_EL0(uint32_t v) {
    __asm__ volatile("msr CNTP_CTL_EL0, %0" :: "r"(v));
}
inline void WriteTCR_EL1(uint64_t v) {
    __asm__ volatile("msr TCR_EL1, %0" :: "r"(v));
}
inline void WriteTPIDR_EL1(uint64_t v) {
    __asm__ volatile("msr TPIDR_EL1, %0" :: "r"(v));
}
inline void WriteTTBR0_EL1(uint64_t v) {
    __asm__ volatile("msr TTBR0_EL1, %0" :: "r"(v));
}
inline void WriteTTBR1_EL1(uint64_t v) {
    __asm__ volatile("msr TTBR1_EL1, %0" :: "r"(v));
}



//
// -- This is a structure of several register contents
//    ------------------------------------------------
typedef struct {
    uint64_t tpidr_el1;
    uint64_t spsr_el1;
} CpuReg_t;


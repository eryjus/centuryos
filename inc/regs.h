//===================================================================================================================
//
//  regs.h -- This header contains inline functions for accessing AArch64 system registers from C
//
//        Copyright (c)  2025      -- Adam Clark; See LICENSE.md
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2025-Jul-09   #605     0.0.0   ADCL  Initial version
//
//===================================================================================================================



//
// -- These are some helper functions to access Special Registers
//    -----------------------------------------------------------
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
inline uint64_t ReadMPIDR_EL1(void) {
    uint64_t rv; __asm__ volatile("mrs %0, MPIDR_EL1" : "=r"(rv) :: "memory"); return rv;
}
inline uint64_t ReadSPSR_EL1(void) {
    uint64_t rv; __asm__ volatile("mrs %0, SPSR_EL1" : "=r"(rv) :: "memory"); return rv;
}


//
// -- functions to read specific registers
//    ------------------------------------
inline uint64_t ReadSP(void) {
    uint64_t rv; __asm__ volatile("mov %0, sp" : "=r"(rv) :: "memory"); return rv;
}
inline uint64_t ReadX29(void) {
    uint64_t rv; __asm__ volatile("mov %0, x29" : "=r"(rv) :: "memory"); return rv;
}



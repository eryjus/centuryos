//===================================================================================================================
//
//  kernel.h -- This header contains all of the kernel definitions
//
//        Copyright (c)  2025      -- Adam Clark; See LICENSE.md
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2025-Jul-04   #586     0.0.0   ADCL  Initial version
//  2025-Jul-04   #587     0.0.0   ADCL  Add in uart0 header information
//  2025-Jul-04   #593     0.0.0   ADCL  Clarify an address type
//  2025-Jul-04   #594     0.0.0   ADCL  Add stdarg.h for kprintf()
//
//===================================================================================================================


#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>
#include <stdbool.h>



//
// -- The addr64_t type is used to clarify an address from a number data element
//    --------------------------------------------------------------------------
typedef uint64_t addr64_t;



//
// -- Exception structure for the handlers
//    ------------------------------------
struct exception_t {
    uint64_t x29;
    uint64_t x30;
    uint64_t x27;
    uint64_t x28;
    uint64_t x25;
    uint64_t x26;
    uint64_t x23;
    uint64_t x24;
    uint64_t x21;
    uint64_t x22;
    uint64_t x19;
    uint64_t x20;
    uint64_t x17;
    uint64_t x18;
    uint64_t x15;
    uint64_t x16;
    uint64_t x13;
    uint64_t x14;
    uint64_t x11;
    uint64_t x12;
    uint64_t x9;
    uint64_t x10;
    uint64_t x7;
    uint64_t x8;
    uint64_t x5;
    uint64_t x6;
    uint64_t x3;
    uint64_t x4;
    uint64_t x2;
    uint64_t xzr;
    uint64_t x0;
    uint64_t x1;
};



//
// -- This is a spinlock
//    ------------------
struct spinlock_t {
    uint32_t lock;
};



//
// -- Here are the addresses for the MMIO interfaces
//    ----------------------------------------------
enum
{
    // The offsets for reach register.
    GPIO_BASE = 0x200000,

    // Offsets to each CPIO register
    GPIO_GPFSEL0    = (GPIO_BASE + 0x00),           // -- GPIO Function Select 0
    GPIO_GPFSEL1    = (GPIO_BASE + 0x04),           // -- GPIO Function Select 1
    GPIO_GPFSEL2    = (GPIO_BASE + 0x08),           // -- GPIO Function Select 2
    GPIO_GPFSEL3    = (GPIO_BASE + 0x0c),           // -- GPIO Function Select 3
    GPIO_GPFSEL4    = (GPIO_BASE + 0x10),           // -- GPIO Function Select 4
    GPIO_GPFSEL5    = (GPIO_BASE + 0x14),           // -- GPIO Function Select 5


    // Controls actuation of pull up/down to ALL GPIO pins.
    GPPUD = (GPIO_BASE + 0x94),

    // Controls actuation of pull up/down for specific GPIO pin.
    GPPUDCLK0 = (GPIO_BASE + 0x98),

    // The base address for UART.
    UART0_BASE = (GPIO_BASE + 0x1000), // for raspi4 0xFE201000, raspi2 & 3 0x3F201000, and 0x20201000 for raspi1

    // The offsets for reach register for the UART.
    UART0_DR     = (UART0_BASE + 0x00),
    UART0_RSRECR = (UART0_BASE + 0x04),
    UART0_FR     = (UART0_BASE + 0x18),
    UART0_ILPR   = (UART0_BASE + 0x20),
    UART0_IBRD   = (UART0_BASE + 0x24),
    UART0_FBRD   = (UART0_BASE + 0x28),
    UART0_LCRH   = (UART0_BASE + 0x2C),
    UART0_CR     = (UART0_BASE + 0x30),
    UART0_IFLS   = (UART0_BASE + 0x34),
    UART0_IMSC   = (UART0_BASE + 0x38),
    UART0_RIS    = (UART0_BASE + 0x3C),
    UART0_MIS    = (UART0_BASE + 0x40),
    UART0_ICR    = (UART0_BASE + 0x44),
    UART0_DMACR  = (UART0_BASE + 0x48),
    UART0_ITCR   = (UART0_BASE + 0x80),
    UART0_ITIP   = (UART0_BASE + 0x84),
    UART0_ITOP   = (UART0_BASE + 0x88),
    UART0_TDR    = (UART0_BASE + 0x8C),

    // The offsets for Mailbox registers
    MBOX_BASE    = 0xB880,
    MBOX_READ    = (MBOX_BASE + 0x00),
    MBOX_STATUS  = (MBOX_BASE + 0x18),
    MBOX_WRITE   = (MBOX_BASE + 0x20)
};



//
// -- Here are some important ANSI escape sequences
//    ---------------------------------------------
#define ESC                         "\x1b["
#define CLEAR_SCREEN                ESC "2J"
#define CLEAR_SCREEN_BEGIN          ESC "1J"
#define CLEAR_SCREEN_END            ESC "J"
#define CLEAR_LINE                  ESC "2K"
#define CLEAR_LINE_BEGIN            ESC "1K"
#define CLEAR_LINE_END              ESC "K"

#define CURSOR_UP_1                 ESC "A"
#define CURSOR_UP(n)                ESC n "A"
#define CURSOR_DOWN_1               ESC "B"
#define CURSOR_DOWN(n)              ESC n "B"
#define CURSOR_FORWARD_1            ESC "C"
#define CURSOR_FORWARD(n)           ESC n "C"
#define CURSOR_BACK_1               ESC "D"
#define CURSOR_BACK(n)              ESC n "D"
#define SET_CURSOR_POS(r,c)         ESC r ";" c "H"

#define ATTR_NORMAL                 ESC "0m"
#define ATTR_BOLD                   ESC "1m"
#define ATTR_LIGHT                  ESC "2m"
#define ATTR_ITALICS                ESC "3m"
#define ATTR_UNDERLINE              ESC "4m"
#define ATTR_SLOW_BLINK             ESC "5m"
#define ATTR_FAST_BLINK             ESC "6m"
#define ATTR_REVERSE                ESC "7m"
#define ATTR_STRIKE                 ESC "9m"
#define ATTR_MEDIUM                 ESC "22m"
#define ATTR_FG_BLACK               ESC "30m"
#define ATTR_FG_RED                 ESC "31m"
#define ATTR_FG_GREEN               ESC "32m"
#define ATTR_FG_YELLOW              ESC "33m"
#define ATTR_FG_BLUE                ESC "34m"
#define ATTR_FG_MAGENTA             ESC "35m"
#define ATTR_FG_CYAN                ESC "36m"
#define ATTR_FG_WHITE               ESC "37m"
#define ATTR_FG_DEFAULT             ESC "39m"
#define ATTR_BG_BLACK               ESC "40m"
#define ATTR_BG_RED                 ESC "41m"
#define ATTR_BG_GREEN               ESC "42m"
#define ATTR_BG_YELLOW              ESC "43m"
#define ATTR_BG_BLUE                ESC "44m"
#define ATTR_BG_MAGENTA             ESC "45m"
#define ATTR_BG_CYAN                ESC "46m"
#define ATTR_BG_WHITE               ESC "47m"
#define ATTR_BG_DEFAULT             ESC "49m"



//
// -- Prototypes for MMIO
//    -------------------
void MmioInit(int raspi);
void MmioWrite(addr64_t reg, uint32_t data);
uint32_t MmioRead(addr64_t reg);



//
// -- Prototypes for the UART0
//    ------------------------
void UartInit(int raspi);
void UartPutC(unsigned char c);
void UartPutC_NoLock(unsigned char c);
unsigned char UartGetC(void);
void UartPutS(const char* str);



//
// -- kprintf() for use with outputting formatted strings
//    ---------------------------------------------------
size_t strlen(const char *s);
int kprintf(const char *fmt, ...);
int ksprintf(char *buffer, const char *fmt, ...);


//
// -- panic the kernel and halt all processing
//    ----------------------------------------
void Panic(const char *err, struct exception_t *reg) __attribute__((noreturn));


//
// -- Halt the cpu
//    ------------
void Halt(void) __attribute__((noreturn));


//
// -- spinlocks and spinlock functions
//    --------------------------------
extern struct spinlock_t *spinlockUart0;

void SpinlockLock(struct spinlock_t *l);
void SpinlockUnlock(struct spinlock_t *l);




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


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
    GPIO_BASE       = 0x200000,

    // Offsets to each CPIO register
    GPIO_GPFSEL0    = (GPIO_BASE + 0x00),           // -- GPIO Function Select 0
    GPIO_GPFSEL1    = (GPIO_BASE + 0x04),           // -- GPIO Function Select 1
    GPIO_GPFSEL2    = (GPIO_BASE + 0x08),           // -- GPIO Function Select 2
    GPIO_GPFSEL3    = (GPIO_BASE + 0x0c),           // -- GPIO Function Select 3
    GPIO_GPFSEL4    = (GPIO_BASE + 0x10),           // -- GPIO Function Select 4
    GPIO_GPFSEL5    = (GPIO_BASE + 0x14),           // -- GPIO Function Select 5


    // Controls actuation of pull up/down to ALL GPIO pins.
    GPPUD           = (GPIO_BASE + 0x94),

    // Controls actuation of pull up/down for specific GPIO pin.
    GPPUDCLK0       = (GPIO_BASE + 0x98),

    // The base address for UART.
    UART0_BASE      = (GPIO_BASE + 0x1000), // for raspi4 0xFE201000, raspi2 & 3 0x3F201000, and 0x20201000 for raspi1

    // The offsets for reach register for the UART.
    UART0_DR        = (UART0_BASE + 0x00),
    UART0_RSRECR    = (UART0_BASE + 0x04),
    UART0_FR        = (UART0_BASE + 0x18),
    UART0_ILPR      = (UART0_BASE + 0x20),
    UART0_IBRD      = (UART0_BASE + 0x24),
    UART0_FBRD      = (UART0_BASE + 0x28),
    UART0_LCRH      = (UART0_BASE + 0x2C),
    UART0_CR        = (UART0_BASE + 0x30),
    UART0_IFLS      = (UART0_BASE + 0x34),
    UART0_IMSC      = (UART0_BASE + 0x38),
    UART0_RIS       = (UART0_BASE + 0x3C),
    UART0_MIS       = (UART0_BASE + 0x40),
    UART0_ICR       = (UART0_BASE + 0x44),
    UART0_DMACR     = (UART0_BASE + 0x48),
    UART0_ITCR      = (UART0_BASE + 0x80),
    UART0_ITIP      = (UART0_BASE + 0x84),
    UART0_ITOP      = (UART0_BASE + 0x88),
    UART0_TDR       = (UART0_BASE + 0x8C),

    // The offsets for Mailbox registers
    MBOX_BASE       = 0xB880,
    MBOX_READ       = (MBOX_BASE + 0x00),
    MBOX_STATUS     = (MBOX_BASE + 0x18),
    MBOX_WRITE      = (MBOX_BASE + 0x20),


    // -- BCM283x system timer
    SYS_TIMER_BASE  = 0x3000,
    SYS_TIMER_CS    = (SYS_TIMER_BASE + 0x00),        // Control/Status
    SYS_TIMER_CLO   = (SYS_TIMER_BASE + 0x04),        // Counter low  (1 MHz)
    SYS_TIMER_CHI   = (SYS_TIMER_BASE + 0x08),        // Counter high
    SYS_TIMER_C0    = (SYS_TIMER_BASE + 0x0C),
    SYS_TIMER_C1    = (SYS_TIMER_BASE + 0x10),        // We'll use C1
    SYS_TIMER_C2    = (SYS_TIMER_BASE + 0x14),
    SYS_TIMER_C3    = (SYS_TIMER_BASE + 0x18),


    // BCM283x interrupt controller block
    IRQ_BASE            = 0x00B20,
    IRQ_BASIC_PENDING   = (IRQ_BASE + 0x00),
    IRQ_PENDING1        = (IRQ_BASE + 0x04),           // IRQs 0–31
    IRQ_PENDING2        = (IRQ_BASE + 0x08),           // IRQs 32–63
    IRQ_FIQ_CONTROL     = (IRQ_BASE + 0x0C),
    IRQ_ENABLE1         = (IRQ_BASE + 0x10),           // Enable 0–31
    IRQ_ENABLE2         = (IRQ_BASE + 0x14),           // Enable 32–63
    IRQ_ENABLE_BASIC    = (IRQ_BASE + 0x18),
    IRQ_DISABLE1        = (IRQ_BASE + 0x1C),
    IRQ_DISABLE2        = (IRQ_BASE + 0x20),
    IRQ_DISABLE_BASIC   = (IRQ_BASE + 0x24),



    // -- BCM283x ARM Timer/IRQ per Core addresses
    ARM_BASE                = 0x01000000,

    ARM_CONTROL             = (ARM_BASE + 0x0000),
    ARM_PRESCALER           = (ARM_BASE + 0x0008),
    ARM_GPU_INT_ROUTER      = (ARM_BASE + 0x000c),
    ARM_PERF_MON_INT_SET    = (ARM_BASE + 0x0010),
    ARM_PERF_MON_INT_CLR    = (ARM_BASE + 0x0014),
    ARM_CORE_TIMER_LSB      = (ARM_BASE + 0x001c),
    ARM_CORE_TIMER_MSB      = (ARM_BASE + 0x0020),
    ARM_LOCAL_INT_ROUTING0  = (ARM_BASE + 0x0024),
    ARM_AXI_OSTANDING_CNTR  = (ARM_BASE + 0x002c),
    ARM_AXI_OSTANDING_IRQ   = (ARM_BASE + 0x0030),
    ARM_LOCAL_TIMER_CTL_STS = (ARM_BASE + 0x0034),
    ARM_LOCAL_TIMER_WR_FLG  = (ARM_BASE + 0x0038),
    ARM_CORE_TIMER_INT_CTLn = (ARM_BASE + 0x0040),
    ARM_CORE_MBOX_INT_CTLn  = (ARM_BASE + 0x0050),
    ARM_CORE_IRQ_SOURCEn    = (ARM_BASE + 0x0060),
    ARM_CORE_FIQ_SOURCEn    = (ARM_BASE + 0x0070),
    ARM_CORE0_MBOX_SETn     = (ARM_BASE + 0x0080),
    ARM_CORE1_MBOX_SETn     = (ARM_BASE + 0x0090),
    ARM_CORE2_MBOX_SETn     = (ARM_BASE + 0x00a0),
    ARM_CORE3_MBOX_SETn     = (ARM_BASE + 0x00b0),
    ARM_CORE0_MBOX_RD_CLRn  = (ARM_BASE + 0x00c0),
    ARM_CORE1_MBOX_RD_CLRn  = (ARM_BASE + 0x00d0),
    ARM_CORE2_MBOX_RD_CLRn  = (ARM_BASE + 0x00e0),
    ARM_CORE3_MBOX_RD_CLRn  = (ARM_BASE + 0x00f0),
};


#define ARM_CORE_TIMER_INT_CTL(n)       (ARM_CORE_TIMER_INT_CTLn + ((n) * 4))
#define ARM_CORE_MBOX_INT_CTL(n)        (ARM_CORE_MBOX_INT_CTLn + ((n) * 4))
#define ARM_CORE_IRQ_SOURCE(n)          (ARM_CORE_IRQ_SOURCEn + ((n) * 4))
#define ARM_CORE_FIQ_SOURCE(n)          (ARM_CORE_FIQ_SOURCEn + ((n) * 4))
#define ARM_CORE0_MBOX_SET(n)           (ARM_CORE0_MBOX_SETn + ((n) * 4))
#define ARM_CORE1_MBOX_SET(n)           (ARM_CORE1_MBOX_SETn + ((n) * 4))
#define ARM_CORE2_MBOX_SET(n)           (ARM_CORE2_MBOX_SETn + ((n) * 4))
#define ARM_CORE3_MBOX_SET(n)           (ARM_CORE3_MBOX_SETn + ((n) * 4))
#define ARM_CORE0_MBOX_RD_CLR(n)        (ARM_CORE0_MBOX_RD_CLRn + ((n) * 4))
#define ARM_CORE1_MBOX_RD_CLR(n)        (ARM_CORE1_MBOX_RD_CLRn + ((n) * 4))
#define ARM_CORE2_MBOX_RD_CLR(n)        (ARM_CORE2_MBOX_RD_CLRn + ((n) * 4))
#define ARM_CORE3_MBOX_RD_CLR(n)        (ARM_CORE3_MBOX_RD_CLRn + ((n) * 4))
#define ARM_CORE_MBOX_SET(c,n)          (ARM_CORE0_MBOX_SETn + ((c) * 16) + ((n) * 4))
#define ARM_CORE_MBOX_RD_CLR(c,n)       (ARM_CORE0_MBOX_RD_CLRn + ((c) * 16) + ((n) * 4))


// SYS_TIMER_CS bits to clear matches (write-1-to-clear)
#define SYS_TIMER_M0     (1u << 0)
#define SYS_TIMER_M1     (1u << 1)
#define SYS_TIMER_M2     (1u << 2)
#define SYS_TIMER_M3     (1u << 3)


/* System Timer compare → IRQ numbers (group 1, 0..31) */
#define IRQ_TIMER_C0        0   // System Timer Compare 0
#define IRQ_TIMER_C1        1   // System Timer Compare 1  ← we use this
#define IRQ_TIMER_C2        2
#define IRQ_TIMER_C3        3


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
extern uint64_t MMIO_BASE;
void MmioInit(int raspi);
inline void MmioWrite32(addr64_t reg, uint32_t data) { *(volatile uint32_t*)(MMIO_BASE + reg) = data; }
inline uint32_t MmioRead32(addr64_t reg) { return *(volatile uint32_t*)(MMIO_BASE + reg); }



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
int kprintf(const char *fmt, ...);


//
// -- panic the kernel and halt all processing
//    ----------------------------------------
void Panic(const char *err, struct exception_t *reg) __attribute__((noreturn));


//
// -- handle FIQ/IRQs
//    ---------------
void IrqHandler(const char *err, struct exception_t *reg);
void FiqHandler(const char *err, struct exception_t *reg);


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
// -- physical memory mapping inline functions (caller assumes validity of input addresses)
//    -------------------------------------------------------------------------------------
#define BASE_LINEAR_VIRT_ADDR 0xffffffe800000000
inline void *VirtualToPhysical(void *a) { return (a - BASE_LINEAR_VIRT_ADDR); }
inline void *PhysicalToVirtual(void *a) { return (a + BASE_LINEAR_VIRT_ADDR); }



//
// -- Common functions normally available in the C-library
//    ----------------------------------------------------
extern int strcmp(const char *s1, const char *s2);



#include "cpu.h"
#include "regs.h"
#include "pic.h"
#include "pmm.h"
#include "mmu.h"

#include "debugger.h"


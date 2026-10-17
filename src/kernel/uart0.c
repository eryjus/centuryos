//===================================================================================================================
//
//  uart0.c -- This file handles the functions for the UART0
//
//        Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2025-Jul-04   #587     0.0.0   ADCL  Initial version
//  2025-Jul-06   #598     0.0.0   ADCL  Address an issue with the enter key when echoing characters
//
//===================================================================================================================

#include "kernel.h"



//
// -- This is the uart-specific config data
//    -------------------------------------
typedef struct UartConfig_t {
    uint32_t baud;
    uint32_t dataBits;
    uint32_t stopBits;
} UartConfig_t;



//
// -- Loop <delay> times in a way that the compiler won't optimize away
//    -----------------------------------------------------------------
static void Delay(int32_t count)
{
    __asm__ volatile("__delay_%=: subs %[count], %[count], #1; bne __delay_%=\n"
                 : "=r"(count) : [count] "0"(count) : "cc");
}



//
// -- A Mailbox message with set clock rate of PL011 to 3MHz tag
//    ----------------------------------------------------------
static volatile unsigned int __attribute__((aligned(16))) mbox[9] = {
    9 * 4, 0, 0x38002, 12, 8, 2, 4000000, 0, 0};



//
// -- Initialize UART0
//    ----------------
void Uart0Init(CharDriver_t *dev, void *config)
{
    if (config != NULL) dev->specificConfig = config;

    spinlockUart0->rank = 999;

    UartConfig_t *cfg = (UartConfig_t *)dev->specificConfig;

    // Disable UART0.
    MmioWrite32(UART0_CR, 0x00000000);
    // Setup the GPIO pin 14 && 15.

    // Disable pull up/down for all GPIO pins & delay for 150 cycles.
    MmioWrite32(GPPUD, 0x00000000);
    Delay(150);

    // Disable pull up/down for pin 14,15 & delay for 150 cycles.
    MmioWrite32(GPPUDCLK0, (1 << 14) | (1 << 15));
    Delay(150);

    // Write 0 to GPPUDCLK0 to make it take effect.
    MmioWrite32(GPPUDCLK0, 0x00000000);

    // Clear pending interrupts.
    MmioWrite32(UART0_ICR, 0x7Ff);

    // Set integer & fractional part of baud rate.
    // Divider = UART_CLOCK/(16 * Baud)
    // Fraction part register = (Fractional part * 64) + 0.5
    // Baud = 115200.

    // For Raspi3 and 4 the UART_CLOCK is system-clock dependent by default.
    // Set it to 4Mhz so that we can consistently set the baud rate
    // Assumes arm_boost=1 in config.txt
    // UART_CLOCK = 40000000;

    unsigned int r = (unsigned int)((((addr64_t)(&mbox)) & ~0xf) | 8);
    // wait until we can talk to the VC
    while (MmioRead32(MBOX_STATUS) & 0x80000000) { }

    // send our message to property channel and wait for the response
    MmioWrite32(MBOX_WRITE, r);

    // Divider = 4000000 / (16 * 115200) = 2.170 = 2.
    uint32_t d = 4000000 / (16 * cfg->baud);
    MmioWrite32(UART0_IBRD, d);

    // Fractional part register = (.170 * 64) + 0.5 = 11.38 = 0xb.
    uint64_t f = (((((4000000ul * 1000) / (16 * cfg->baud)) - (d * 1000)) * 64) + 500) / 1000;
    MmioWrite32(UART0_FBRD, f);

    // Enable FIFO & 8 bit data transmission (1 stop bit, no parity).
    MmioWrite32(UART0_LCRH, (1 << 4) | (1 << 5) | (1 << 6));

    // Mask all interrupts.
    MmioWrite32(UART0_IMSC, (1 << 1) | (1 << 4) | (1 << 5) | (1 << 6) |
                              (1 << 7) | (1 << 8) | (1 << 9) | (1 << 10));

    // Set the GPIO Pins to be used for alternate function 0
    MmioWrite32(GPIO_GPFSEL1, (0b100<<15) | (0b100<<12));

    // Enable UART0, receive & transfer part of UART.
    MmioWrite32(UART0_CR, (1 << 0) | (1 << 8) | (1 << 9));

    spinlockUart0->name = "UART0";
}



//
// -- Put a character to the serial port without obtaining a lock first
//    -----------------------------------------------------------------
void UartPutC_NoLock(unsigned char c)
{
    // Wait for UART to become ready to transmit.
    while (MmioRead32(UART0_FR) & (1 << 5)) { }
    MmioWrite32(UART0_DR, c);

    // -- 598: when the enter key is pressed, we need a new line.
    if (c == '\r')
        UartPutC_NoLock('\n');
}



//
// -- Put a character to the serial port, locking first
//    -------------------------------------------------
void UartPutC(unsigned char c)
{
    SpinlockLock(spinlockUart0);
    UartPutC_NoLock(c);
    SpinlockUnlock(spinlockUart0);
}



//
// -- Get a character from the serial port
//    ------------------------------------
unsigned char UartGetC(void)
{
    // Wait for UART to have received something.
    while (MmioRead32(UART0_FR) & (1 << 4)) { }
    unsigned char rv = MmioRead32(UART0_DR);
    return rv;
}



//
// -- Write a string to the serial port
//    ---------------------------------
void UartPutS(const char *str)
{
    SpinlockLock(spinlockUart0);
    for (size_t i = 0; str[i] != '\0'; i++)
        UartPutC_NoLock((unsigned char)str[i]);
    SpinlockUnlock(spinlockUart0);
}



//
// -- Write a string to the serial port
//    ---------------------------------
void UartPutS_NoLock(const char *str)
{
    for (size_t i = 0; str[i] != '\0'; i++)
        UartPutC_NoLock((unsigned char)str[i]);
}



//
// -- write a buffer of bytes to the port
//    -----------------------------------
static int Uart0Write(CharDriver_t */*driver*/, const uint8_t *data, uint32_t len)
{
    SpinlockLock(spinlockUart0);
    for (uint32_t i = 0; i < len; i++)
        UartPutC_NoLock((unsigned char)data[i]);
    SpinlockUnlock(spinlockUart0);

    return 0;
}



//
// -- read to a buffer a number of bytes from the port
//    ------------------------------------------------
static int Uart0Read(CharDriver_t */*driver*/, uint8_t *data, uint32_t len)
{
    for (uint32_t i = 0; i < len; i++) {
        data[i] = UartGetC();

        if (data[i] == '\r' || data[i] == '\n') return i + 1;
    }

    return len;
}



//
// -- Get the status of the UART
//    --------------------------
static uint8_t Uart0GetStatus(CharDriver_t *)
{
    return MmioRead32(UART0_FR) & 0xff;
}



//
// -- This is the UART-specific configuration
//    ---------------------------------------
UartConfig_t uart0Cfg = {
    .baud = 115200,
    .dataBits = 8,
    .stopBits = 1,
};



//
// -- This is the basic definition of the uart 0 driver
//    -------------------------------------------------
CharDriver_t uart0Driver = {
    .type = DEV_UART,
    .hwBase = UART0_BASE,
    .specificConfig = &uart0Cfg,
    .buffer = NULL,
    .bufferSize = 0,
    .status = 0,
    .Init = Uart0Init,
    .Write = Uart0Write,
    .Read = Uart0Read,
    .GetStatus = Uart0GetStatus,
};



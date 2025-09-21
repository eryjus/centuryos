//===================================================================================================================
//
//  uart0.c -- This file handles the functions for the UART0
//
//        Copyright (c)  2025      -- Adam Clark; See LICENSE.md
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
void UartInit(int raspi)
{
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
    if (raspi >= 3)
    {
        // UART_CLOCK = 40000000;
        unsigned int r = (unsigned int)((((addr64_t)(&mbox)) & ~0xf) | 8);
        // wait until we can talk to the VC
        while (MmioRead32(MBOX_STATUS) & 0x80000000)
        {
        }
        // send our message to property channel and wait for the response
        MmioWrite32(MBOX_WRITE, r);
//        while ((MmioRead32(MBOX_STATUS) & 0x40000000) || MmioRead32(MBOX_READ) != r)
        {
        }
    }

    // Divider = 4000000 / (16 * 115200) = 2.170 = 2.
    MmioWrite32(UART0_IBRD, 2);
    // Fractional part register = (.170 * 64) + 0.5 = 11.38 = 0xb.
    MmioWrite32(UART0_FBRD, 0xb);

    // Enable FIFO & 8 bit data transmission (1 stop bit, no parity).
    MmioWrite32(UART0_LCRH, (1 << 4) | (1 << 5) | (1 << 6));

    // Mask all interrupts.
    MmioWrite32(UART0_IMSC, (1 << 1) | (1 << 4) | (1 << 5) | (1 << 6) |
                              (1 << 7) | (1 << 8) | (1 << 9) | (1 << 10));

    // Set the GPIO Pins to be used for alternate function 0
    MmioWrite32(GPIO_GPFSEL1, (0b100<<15) | (0b100<<12));


    // Enable UART0, receive & transfer part of UART.
    MmioWrite32(UART0_CR, (1 << 0) | (1 << 8) | (1 << 9));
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
        MmioWrite32(UART0_DR, '\n');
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



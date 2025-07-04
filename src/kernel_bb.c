
#include "kernel.h"





void kernel_main(uint64_t dtb_ptr32, uint64_t x1, uint64_t x2, uint64_t x3)
{
	// initialize UART for Raspi3
	UartInit(3);
	UartPutS("Hello, kernel World!\r\n");

	if (x1 == 0) UartPutS("0\r\n");
	if (x1 == 1) UartPutS("1\r\n");
	if (x1 == 2) UartPutS("2\r\n");
	if (x1 == 3) UartPutS("3\r\n");

	while (1)
		UartPutC(UartGetC());
}



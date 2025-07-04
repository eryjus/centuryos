ENTRY(_start)

SECTIONS
{
    . = 0x80000;

    .text :
    {
        KEEP(*(.text.boot))
        *(.text)
        . = ALIGN(4096); /* align to page size */
    }

    .rodata :
    {
        *(.rodata)
        . = ALIGN(4096); /* align to page size */
    }

    .data :
    {
        *(.data)
        . = ALIGN(4096); /* align to page size */
    }

    .bss :
    {
        __bss_start = .;
        bss = .;
        *(.bss)
        . = ALIGN(4096); /* align to page size */
        __bss_end = .;
        __bss_size = __bss_end - __bss_start;
        __end = .;
    }
}

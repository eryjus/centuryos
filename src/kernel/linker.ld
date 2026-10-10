/*=================================================================================================================*/
/*                                                                                                                 */
/*  linker.ld -- This is the linker script for the kernel                                                          */
/*                                                                                                                 */
/*        Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md                                                   */
/*                                                                                                                 */
/*  This source originally from https://wiki.osdev.org/Raspberry_Pi_Bare_Bones, governed by this disclaimer:       */
/*       https://wiki.osdev.org/OSDev_Wiki:General_disclaimer                                                      */
/*                                                                                                                 */
/* --------------------------------------------------------------------------------------------------------------- */
/*                                                                                                                 */
/*     Date      Tracker  Version  Pgmr  Description                                                               */
/*  -----------  -------  -------  ----  ------------------------------------------------------------------------- */
/*  2025-Jul-02  Initial   0.0.0   ADCL  Initial version                                                           */
/*  2025-Jul-04   #588     0.0.0   ADCL  Added PHDRS to fix RWX warning                                            */
/*  2025-Jul-04   #592     0.0.0   ADCL  Fix the size of the .text section                                         */
/*  2025-Jul-04   #595     0.0.0   ADCL  Add the section limits back in                                            */
/*                                                                                                                 */
/*=================================================================================================================*/



/*
 * -- Set the entry point
 *    -------------------
 */
ENTRY(_start)

KERNEL_CODE_BASE = 0xffffff8000000000;


/*
 * -- Define program headers for separate segments
 *    --------------------------------------------
 */
PHDRS
{
    boot PT_LOAD FLAGS(5);    /* RX: Read + Execute (5 = R + X) */
    text PT_LOAD FLAGS(5);    /* RX: Read + Execute (5 = R + X) */
    rodata PT_LOAD FLAGS(4);  /* R: Read-only (4 = R) */
    data PT_LOAD FLAGS(6);    /* RW: Read + Write (6 = R + W) */
}



SECTIONS
{
    . = 0x80000;


    /*
     * -- The boot section, keep the boot code right up front
     *    ---------------------------------------------------
     */
    .boot :
    {
        __text_start_virt = . + KERNEL_CODE_BASE;
        __text_start_phys = .;
        *(.text.boot)
        . = ALIGN(4096); /* align to page size */
    } :boot

    . += KERNEL_CODE_BASE;

    /*
     * -- The text section, keep the boot code right up front
     *    ---------------------------------------------------
     */
    .text : AT(ADDR(.text) - KERNEL_CODE_BASE)
    {
        *(EXCLUDE_FILE (*boot.o) .text)
        . = ALIGN(4096); /* align to page size */
        __text_end_virt = .;
        __text_end_phys = . - KERNEL_CODE_BASE;
    } :text


    /*
     * -- Read only data, like code but not executable
     *    --------------------------------------------
     */
    .rodata : AT(ADDR(.rodata) - KERNEL_CODE_BASE)
    {
        __rodata_start_virt = .;
        __rodata_start_phys = . - KERNEL_CODE_BASE;
        *(.rodata .rodata.*)
        . = ALIGN(4096); /* align to page size */
        __rodata_end_virt = .;
        __rodata_end_phys = . - KERNEL_CODE_BASE;
    } :rodata

    /*
     * -- data, read and write
     *    --------------------
     */
    .data : AT(ADDR(.data) - KERNEL_CODE_BASE)
    {
        __data_start_virt = .;
        __data_start_phys = . - KERNEL_CODE_BASE;
        *(.data)
        . = ALIGN(4096); /* align to page size */
        __data_end_virt = .;
        __data_end_phys = . - KERNEL_CODE_BASE;
    } :data

    /*
     * -- additional data, initialized to 0
     *    ---------------------------------
     */
    .bss : AT(ADDR(.bss) - KERNEL_CODE_BASE)
    {
        __bss_start_virt = .;
        __bss_start_phys = . - KERNEL_CODE_BASE;
        *(.bss)
        . = ALIGN(4096); /* align to page size */
        __bss_end_virt = .;
        __bss_end_phys = . - KERNEL_CODE_BASE;
        __bss_size = __bss_end_virt - __bss_start_virt;
        __end = . - KERNEL_CODE_BASE;
    } :data


    /*
     * -- Discard unwanted sections
     *    ------------------------
     */
    /DISCARD/ : {
        *(.text) /* Discard stray .text sections not in .text.boot */
        *(.comment)
        *(.note*)
        *(.eh_frame)
        *(.rel.*)
        *(.rela.*)
    }
}

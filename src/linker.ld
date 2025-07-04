/*=================================================================================================================*/
/*                                                                                                                 */
/*  linker.ld -- This is the linker script for the kernel                                                          */
/*                                                                                                                 */
/*        Copyright (c)  2025      -- Adam Clark; See LICENSE.md                                                   */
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
/*                                                                                                                 */
/*=================================================================================================================*/



/*
 * -- Set the entry point
 *    -------------------
 */
ENTRY(_start)


/*
 * -- Define program headers for separate segments
 *    --------------------------------------------
 */
PHDRS
{
    text PT_LOAD FLAGS(5);    /* RX: Read + Execute (5 = R + X) */
    rodata PT_LOAD FLAGS(4);  /* R: Read-only (4 = R) */
    data PT_LOAD FLAGS(6);    /* RW: Read + Write (6 = R + W) */
}



SECTIONS
{
    . = 0x80000;

    /*
     * -- The text section, keep the boot code right up front
     *    ---------------------------------------------------
     */
    .text :
    {
        *(.text.boot)
        *(EXCLUDE_FILE (*boot.o) .text)
        . = ALIGN(4096); /* align to page size */
    } :text


    /*
     * -- Read only data, like code but not executable
     *    --------------------------------------------
     */
    .rodata :
    {
        *(.rodata .rodata.*)
        . = ALIGN(4096); /* align to page size */
    } :rodata

    /*
     * -- data, read and write
     *    --------------------
     */
    .data :
    {
        *(.data)
        . = ALIGN(4096); /* align to page size */
    } :data

    /*
     * -- additional data, initialized to 0
     *    ---------------------------------
     */
    .bss :
    {
        __bss_start = .;
        *(.bss)
        . = ALIGN(4096); /* align to page size */
        __bss_end = .;
        __bss_size = __bss_end - __bss_start;
        __end = .;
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

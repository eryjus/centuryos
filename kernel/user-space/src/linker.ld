/*=================================================================================================================*/
/*                                                                                                                 */
/*  linker.ld -- This is the linker script for the user-space programs                                             */
/*                                                                                                                 */
/*        Copyright (c)       2026 -- Adam Clark; See LICENSE.md                                                   */
/*                                                                                                                 */
/* --------------------------------------------------------------------------------------------------------------- */
/*                                                                                                                 */
/*     Date      Tracker  Version  Pgmr  Description                                                               */
/*  -----------  -------  -------  ----  ------------------------------------------------------------------------- */
/*  2026-Oct-08  Initial   0.0.0   ADCL  Initial version                                                           */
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
    . = 0x10000;                /* normal starting point for user programs */



    /*
     * -- The text section, keep the entry code code right up front
     *    ---------------------------------------------------------
     */
    .text :
    {
        _textStart = .;
        *(.entry)
        *(.text .text.*)
        . = ALIGN(4096); /* align to page size */
    } :text



    /*
     * -- Read only data, like code but not executable
     *    --------------------------------------------
     */
    .rodata :
    {
        _roStart = .;
        *(.rodata .rodata.*)
        . = ALIGN(4096); /* align to page size */
    } :rodata



    /*
     * -- data, read and write
     *    --------------------
     */
    .data :
    {
        _dataStart = .;
        *(.data)
        . = ALIGN(4096); /* align to page size */
    } :data



    /*
     * -- additional data, initialized to 0
     *    ---------------------------------
     */
    .bss :
    {
        _bssStart = .;
        *(.bss)
        . = ALIGN(4096); /* align to page size */
        _bssEnd = .;
    } :data



    /*
     * -- Discard unwanted sections
     *    ------------------------
     */
    /DISCARD/ : {
/*        *(.text) /* Discard stray .text sections not in .text.boot */
        *(.comment)
        *(.note*)
        *(.eh_frame)
        *(.rel.*)
        *(.rela.*)
        *(.debug*)
    }
}



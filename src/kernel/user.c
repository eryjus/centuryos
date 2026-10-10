//===================================================================================================================
//
//!  @file  user.c      This file implements the components need to load/launch a user program
//!
//!  @copyright     Copyright (c)       2026 -- Adam Clark; See LICENSE.md
//!
//!  @details
//!
//!     Date     | Tracker | Version | Pgmr | Description
//!  ----------- | ------- | ------- | ---- | ----------------------------------------------------------------------
//!  2026-Oct-09 |  #785   |  0.0.0  | ADCL | Initial version
//
//===================================================================================================================



#include "kernel.h"



//----------------------------------------------------------------------------------
//! This structure is a normalized view of the first 5 quad words of a user program.
//! This structure is used to determine the number of frames needed for the user
//! program (until we have a proper ELF loader).  The difference between each
//! marker in this section divided by 4096 is the number of 4K frames that will
//! need to be mapped for each section.
//----------------------------------------------------------------------------------
typedef struct {
    uint64_t bMain;             //!< Code to branch to the main entry point, with pad
    addr64_t textStart;         //!< The start of the text section (RX)
    addr64_t roStart;           //!< The start of the rodata section (R)
    addr64_t dataStart;         //!< The start of the data section (RW)
    addr64_t bssStart;          //!< The start of the bss section (RW; NOBITS)
    addr64_t bssEnd;            //!< The end of the program
} UserPgm_t;




ProcessControlBlock_t *LaunchUserProgram(const char *name, void *image)
{
    UserPgm_t *img = (UserPgm_t *)image;
    uint64_t text = (img->roStart - img->textStart) / 4096;
    uint64_t ro = (img->dataStart - img->roStart) / 4096;
    uint64_t data = (img->bssStart - img->dataStart) / 4096;
    uint64_t bss = (img->bssEnd - img->bssStart) / 4096;
    addr64_t ttbr0 = PmmAlloc(ORD_4K).frameBlock;
    addr64_t loc = text;

    for (uint64_t i = 0; i < text; i ++) {
        // map the text section
        pfn_t frame = PmmAlloc(ORD_4K);
        memcpy(PhysicalToVirtual(frame.frameBlock), image, 4096);
        MmuMapUserPage(ttbr0, loc, frame.frameBlock, ((1 << 10) | (0b11 << 8) | (0b01 << 6) | (0b011 << 2) | 3));
        loc += 4096;
        image += 4096;
    }

    for (uint64_t i = 0; i < ro; i ++) {
        // map the rodata section
        pfn_t frame = PmmAlloc(ORD_4K);
        memcpy(PhysicalToVirtual(frame.frameBlock), image, 4096);
        MmuMapUserPage(ttbr0, loc, frame.frameBlock, ((1 << 10) | (0b11 << 8) | (0b01 << 6) | (0b011 << 2) | 3));
        loc += 4096;
        image += 4096;
    }

    for (uint64_t i = 0; i < data; i ++) {
        // map the data section
        pfn_t frame = PmmAlloc(ORD_4K);
        memcpy(PhysicalToVirtual(frame.frameBlock), image, 4096);
        MmuMapUserPage(ttbr0, loc, frame.frameBlock, ((1 << 10) | (0b11 << 8) | (0b01 << 6) | (0b011 << 2) | 3));
        loc += 4096;
        image += 4096;
    }

    for (uint64_t i = 0; i < bss; i ++) {
        // map the bss section
        pfn_t frame = PmmAlloc(ORD_4K);
        memcpy(PhysicalToVirtual(frame.frameBlock), image, 4096);
        MmuMapUserPage(ttbr0, loc, frame.frameBlock, ((1 << 10) | (0b11 << 8) | (0b01 << 6) | (0b011 << 2) | 3));
        loc += 4096;
        image += 4096;
    }


    return CreateProcess(name, (void (*)(void))text, PROCESS_TYPE_USER, PROCESS_PTY_MED, ttbr0);
}






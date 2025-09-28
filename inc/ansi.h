//===================================================================================================================
//
//  ansi.h -- This header contains all ANSI escape codes
//
//        Copyright (c)  2025      -- Adam Clark; See LICENSE.md
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2025-Sep-28   #619     0.0.0   ADCL  Initial version
//
//===================================================================================================================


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



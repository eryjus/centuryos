#! /usr/bin/env bash

cleanup() {
    exec 3<&-
    printf "$SHOW\n"
    print_at '24' '1' ""

    read -n 1 -s -r -p "Press any key to continue..."
    echo

    exit 1
}


init_screen() {
    # Colors
    RED='\e[31m'
    GREEN='\e[32m'
    YELLOW='\e[33m'
    BLUE='\e[34m'
    MAGENTA='\e[35m'
    CYAN='\e[36m'
    WHITE='\e[37m'
    RESET='\e[0m'

    # Styles
    BOLD='\e[1m'
    DIM='\e[2m'
    UNDERLINE='\e[4m'
    BLINK='\e[5m'
    REVERSE='\e[7m'
    HOME='\e[H'
    HIDE='\e[?25l'
    SHOW='\e[?25h'


    clear
    printf "$HIDE$HOME"

    print_at '1' '1' $file

    print_at '2' '3' 'Cores   Count'
    print_at '3' '5' '0'
    print_at '4' '5' '1'
    print_at '5' '5' '2'
    print_at '6' '5' '3'

    print_num '3' '10' 0
    print_num '4' '10' 0
    print_num '5' '10' 0
    print_num '6' '10' 0


    print_at '2' '18' 'Procs   Count'
    print_at '3' '20' 'A'
    print_at '4' '20' 'B'
    print_at '5' '20' 'C'
    print_at '6' '20' 'D'
    print_at '7' '20' 'E'
    print_at '8' '20' 'F'
    print_at '9' '20' 'G'
    print_at '10' '20' 'H'
    print_at '11' '20' 'I'
    print_at '12' '20' 'J'
    print_at '13' '20' 'K'
    print_at '14' '20' 'L'
    print_at '15' '20' 'M'
    print_at '16' '20' 'N'
    print_at '17' '20' 'O'
    print_at '18' '20' 'P'
    print_at '19' '20' 'Q'
    print_at '20' '20' 'R'
    print_at '21' '20' 'S'
    print_at '22' '20' 'T'
    print_at '23' '17' 'Other'

    print_num '3' '25' 0
    print_num '4' '25' 0
    print_num '5' '25' 0
    print_num '6' '25' 0
    print_num '7' '25' 0
    print_num '8' '25' 0
    print_num '9' '25' 0
    print_num '10' '25' 0
    print_num '11' '25' 0
    print_num '12' '25' 0
    print_num '13' '25' 0
    print_num '14' '25' 0
    print_num '15' '25' 0
    print_num '16' '25' 0
    print_num '17' '25' 0
    print_num '18' '25' 0
    print_num '19' '25' 0
    print_num '20' '25' 0
    print_num '21' '25' 0
    print_num '22' '25' 0
    print_num '23' '25' 0
}


print_num() {
    # $1 = line; $2 = col; $3 = num
    printf "\e[%s;%sH" $1 $2
    printf "%6d" $(($3))
    printf "$RESET"
}


print_at() {
    # $1 = line; $2 = col; $3 = text
    printf "\e[%s;%sH" $1 $2
    printf "%s" "$3"
    printf "$RESET"
}


inc_0() {
    ((CPU0++))
    print_num '3' '10' $CPU0
}

inc_1() {
    ((CPU1++))
    print_num '4' '10' $CPU1
}

inc_2() {
    ((CPU2++))
    print_num '5' '10' $CPU2
}

inc_3() {
    ((CPU3++))
    print_num '6' '10' $CPU3
}


inc_A() {
    ((PROCA++))
    print_num '3' '25' $PROCA
}

inc_B() {
    ((PROCB++))
    print_num '4' '25' $PROCB
}

inc_C() {
    ((PROCC++))
    print_num '5' '25' $PROCC
}

inc_D() {
    ((PROCD++))
    print_num '6' '25' $PROCD
}

inc_E() {
    ((PROCE++))
    print_num '7' '25' $PROCE
}

inc_F() {
    ((PROCF++))
    print_num '8' '25' $PROCF
}

inc_G() {
    ((PROCG++))
    print_num '9' '25' $PROCG
}

inc_H() {
    ((PROCH++))
    print_num '10' '25' $PROCH
}

inc_I() {
    ((PROCI++))
    print_num '11' '25' $PROCI
}

inc_J() {
    ((PROCJ++))
    print_num '12' '25' $PROCJ
}

inc_K() {
    ((PROCK++))
    print_num '13' '25' $PROCK
}

inc_L() {
    ((PROCL++))
    print_num '14' '25' $PROCL
}

inc_M() {
    ((PROCM++))
    print_num '15' '25' $PROCM
}

inc_N() {
    ((PROCN++))
    print_num '16' '25' $PROCN
}

inc_O() {
    ((PROCO++))
    print_num '17' '25' $PROCO
}

inc_P() {
    ((PROCP++))
    print_num '18' '25' $PROCP
}

inc_Q() {
    ((PROCQ++))
    print_num '19' '25' $PROCQ
}

inc_R() {
    ((PROCR++))
    print_num '20' '25' $PROCR
}

inc_S() {
    ((PROCS++))
    print_num '21' '25' $PROCS
}

inc_T() {
    ((PROCT++))
    print_num '22' '25' $PROCT
}

inc_OTHER() {
    ((OTHER++))
    print_num '23' '25' $OTHER
}


trap cleanup INT


PARSE=0
CPU0=0
CPU1=0
CPU2=0
CPU3=0
PROCA=0
PROCB=0
PROCC=0
PROCD=0
PROCE=0
PROCF=0
PROCG=0
PROCH=0
PROCI=0
PROCJ=0
PROCK=0
PROCL=0
PROCM=0
PROCN=0
PROCO=0
PROCP=0
PROCQ=0
PROCR=0
PROCS=0
PROCT=0
OTHER=0
file=$1


exec 3< $1

init_screen

while IFS= read -r -d '' -n 1 -u 3 char; do
    if [[ $char = "@" ]]; then
        PARSE=1
        continue
    fi

    if [[ $char = "#" ]]; then
        PARSE=0
        continue
    fi

    if [[ $PARSE = "1" ]]; then
        if [[ $char = "0" ]]; then
            inc_0
            continue
        fi

        if [[ $char = "1" ]]; then
            inc_1
            continue
        fi

        if [[ $char = "2" ]]; then
            inc_2
            continue
        fi

        if [[ $char = "3" ]]; then
            inc_3
            continue
        fi

        if [[ $char = "A" ]]; then
            inc_A
            continue
        fi

        if [[ $char = "B" ]]; then
            inc_B
            continue
        fi

        if [[ $char = "C" ]]; then
            inc_C
            continue
        fi

        if [[ $char = "D" ]]; then
            inc_D
            continue
        fi

        if [[ $char = "E" ]]; then
            inc_E
            continue
        fi

        if [[ $char = "F" ]]; then
            inc_F
            continue
        fi

        if [[ $char = "G" ]]; then
            inc_G
            continue
        fi

        if [[ $char = "H" ]]; then
            inc_H
            continue
        fi

        if [[ $char = "I" ]]; then
            inc_I
            continue
        fi

        if [[ $char = "J" ]]; then
            inc_J
            continue
        fi

        if [[ $char = "K" ]]; then
            inc_K
            continue
        fi

        if [[ $char = "L" ]]; then
            inc_L
            continue
        fi

        if [[ $char = "M" ]]; then
            inc_M
            continue
        fi

        if [[ $char = "N" ]]; then
            inc_N
            continue
        fi

        if [[ $char = "O" ]]; then
            inc_O
            continue
        fi

        if [[ $char = "P" ]]; then
            inc_P
            continue
        fi

        if [[ $char = "Q" ]]; then
            inc_Q
            continue
        fi

        if [[ $char = "R" ]]; then
            inc_R
            continue
        fi

        if [[ $char = "S" ]]; then
            inc_S
            continue
        fi

        if [[ $char = "T" ]]; then
            inc_T
            continue
        fi

        inc_OTHER
    fi
done

cleanup




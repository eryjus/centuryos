#####################################################################################################################
##
##  Makefile -- This is the core makefile for creating the Century-OS
##
##        Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
##
##  The basic folder layout here is going to be as follows:
##
## -----------------------------------------------------------------------------------------------------------------
##
##     Date      Tracker  Version  Pgmr  Description
##  -----------  -------  -------  ----  ---------------------------------------------------------------------------
##  2025-Jul-02  Initial   0.0.0   ADCL  Initial version
##
#####################################################################################################################


.SILENT:


##
## -- This is the default rule, to compile everything
##    -----------------------------------------------
.PHONY: all
all: init
	tup
	cd doc && doxygen Doxygen && cd ..


##
## -- This rule will make sure that up is initialized and that we have created all the proper variants
##    ------------------------------------------------------------------------------------------------
.PHONY: init
init: Tuprules.tup
	if [ ! -f .tup/db ]; then `tup init`; fi;



Tuprules.tup: Makefile
	echo "WS = "`pwd` > $@


## ==================================================================================================================


##
## == These rules make the rpi3b architecture
##    =======================================


##
## -- This is the rule to build the rpi3b bootable image
##    --------------------------------------------------
.PHONY: rpi3b
rpi3b: init
	tup


##
## -- Run the rpi3b executable on real hardware
##    -----------------------------------------
.PHONY: run
run: rpi3b
	qemu-system-aarch64 -M raspi3b -serial stdio -kernel kernel/bin/kernel8.elf



##
## -- Run & log the rpi3b executable on real hardware
##    -----------------------------------------------
.PHONY: log
log: rpi3b
	qemu-system-aarch64 -M raspi3b -serial stdio -D qemu.log -d in_asm,cpu,int,exec,page -kernel kernel/bin/kernel8.elf
	util/split-log qemu.log




##
## -- Set up QEMU for a GDB session
##    -----------------------------
.PHONY: debug
debug: rpi3b
	qemu-system-aarch64 -M raspi3b -serial stdio -kernel kernel/bin/kernel8.elf -s



##
## -- Set up QEMU for a GDB session for stepping
##    ------------------------------------------
.PHONY: step
step: rpi3b
	qemu-system-aarch64 -M raspi3b -serial stdio -kernel kernel/bin/kernel8.elf -s -S




##
## -- Run the rpi3b test tst00001
##    ---------------------------
.PHONY: tst00001
tst00001: rpi3b
	qemu-system-aarch64 -M raspi3b -serial stdio -kernel kernel/test/bin/tst00001.elf



##
## -- Run the rpi3b test tst00002
##    ---------------------------
.PHONY: tst00002
tst00002: rpi3b
	qemu-system-aarch64 -M raspi3b -serial stdio -kernel kernel/test/bin/tst00002.elf


##
## -- Run the rpi3b test tst00003
##    ---------------------------
.PHONY: tst00003
tst00003: rpi3b
	qemu-system-aarch64 -M raspi3b -serial stdio -kernel kernel/test/bin/tst00003.elf


##
## -- Run the rpi3b test tst00004
##    ---------------------------
.PHONY: tst00004
tst00004: rpi3b
	qemu-system-aarch64 -M raspi3b -serial stdio -kernel kernel/test/bin/tst00004.elf


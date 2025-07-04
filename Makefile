#####################################################################################################################
##
##  Makefile -- This is the core makefile for creating the Century-OS
##
##        Copyright (c)  2025      -- Adam Clark; See LICENSE.md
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
	qemu-system-aarch64 -M raspi3b -serial stdio -kernel bin/kernel8.elf



##
## -- Run & log the rpi3b executable on real hardware
##    -----------------------------------------------
.PHONY: log
log: rpi3b
	qemu-system-aarch64 -M raspi3b -serial stdio -D qemu.log -d in_asm,guest_errors,strace,nochain,cpu,int,exec -kernel bin/kernel8.elf



# About Century-OS

This is yet another iteration of the Century-OS, this one targeting a RaspberryPi 3b running in `aarch64` (64-bit) mode.  Like all the other iterations prior to this one, I have no clue what I am doing.  So, I'm just making crap up as I go along.

I am no expert and if you want to do anything with what I have written, it is solely for your own entertainment.


---

Inspiration and guidance for this Operating System is taken from <u>Operating Systems Design and Implementation, Third Edition</u>, also known as <u>The Minix Book</u>.  I am not interested in copying and/or porting Minix3 to call it "CenturyOS".  However, this book was intended to be a text book for teaching and I am going to use it as such.


## Directory Structure

Minix provides the following source directory structure in the book, all of which are under the `src/` folder:

* `include/`
* `include/sys/`
* `include/minix/`
* `include/ibm/`
* `kernel/`
* `kernel/system/`
* `drivers/`
* `drivers/libdriver/`
* `drivers/memory/`
* `drivers/at_wini/`
* `drivers/tty/`
* `servers/pm/`
* `servers/fs/`


`src/inlcude/minix` should become `src/include/cent-os` in my case.
`src/include/ibm` should become `src/include/rpi3b` in my case.
`src/drivers/at_wini` should become `src/drivers/dwc2` (USB) in my case.




#include <stdbool.h>

void main(void)
{
    while (true) {
        __asm__ volatile("dmb sy\n wfe" ::: "memory");
    }
}



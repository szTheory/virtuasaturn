/* Host driver: runs kernel_main and prints the 17 result words, one per line,
 * as eight lowercase hex digits. Built only with the host compiler. */
#include <stdio.h>

#include "kernel.h"

volatile uint32_t host_results[KERNEL_RESULT_COUNT];

int main(void)
{
    unsigned int i;

    kernel_main();
    for (i = 0U; i < KERNEL_RESULT_COUNT; i++) {
        (void)printf("%08x\n", (unsigned int)host_results[i]);
    }
    return 0;
}

#include <limits.h>
#include <stdio.h>

/*
 * Host-only undefined-behavior probe (Phase 20, never compiled for the target).
 * It performs one signed integer overflow between two marker lines. Built with
 * the same flags as the expectation build (halting address and undefined
 * behavior sanitizers, no recovery), it must stop with a sanitizer report and a
 * nonzero status before the second marker; a build that recovered or had no
 * sanitizer would print both markers and return 0. Volatile operands keep the
 * compiler from folding the addition. Nothing here touches files, the network
 * or a device.
 */
int main(void)
{
    volatile int largest = INT_MAX;
    volatile int one = 1;
    volatile int sum = 0;

    (void)printf("before\n");
    (void)fflush(stdout);
    sum = largest + one;
    (void)printf("after\n");
    (void)fflush(stdout);
    (void)sum;
    return 0;
}

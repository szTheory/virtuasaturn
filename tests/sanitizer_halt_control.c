#include <limits.h>
#include <stdio.h>
#include <string.h>

/*
 * Must-fail control for halting sanitizer builds (Phase 19 D-09). Without
 * arguments it prints two marker lines and returns 0. With --overflow it
 * performs one signed integer overflow between them: a halting UBSan build
 * stops before the second marker, a build that only reports (recover mode)
 * or has no sanitizer prints it. Volatile operands keep the compiler from
 * folding the addition. Nothing here touches files, the network or a device.
 */
int main(int argc, char **argv)
{
    int overflow = argc == 2 && strcmp(argv[1], "--overflow") == 0;
    volatile int largest = INT_MAX;
    volatile int one = 1;
    volatile int sum = 0;

    if (argc > 2 || (argc == 2 && !overflow)) {
        (void)fprintf(stderr, "sanitizer_halt_control: usage: [--overflow]\n");
        return 2;
    }
    (void)printf("before\n");
    (void)fflush(stdout);
    if (overflow) {
        sum = largest + one;
    }
    (void)printf("after\n");
    (void)fflush(stdout);
    (void)sum;
    return 0;
}

/* Shared header for the original freestanding SH-2 comparison kernels.
 *
 * One kernel source serves two builds. On the target it stores each result
 * word with a volatile write at 0x06020000 + 4 * i. On the host (VS_KERNEL_HOST)
 * it stores into host_results, which host_main.c defines and prints.
 * Kernels use no writable globals on the target path: the linker script places
 * only .text and .rodata.
 */
#ifndef VS_KERNEL_H
#define VS_KERNEL_H

#include <stdint.h>

#define KERNEL_RESULT_COUNT 17u

#ifdef VS_KERNEL_HOST
extern volatile uint32_t host_results[KERNEL_RESULT_COUNT];
#define KERNEL_RESULT(i) (host_results[(i)])
#else
#define KERNEL_RESULT(i) (((volatile uint32_t *)0x06020000u)[(i)])
#endif

/* Empty asm statement that hides a pointer's value from the optimizer, so
 * table loads and the arithmetic over them are not folded away at compile time. */
#define KERNEL_OPAQUE(p) __asm__ volatile("" : "+r"(p))

void kernel_main(void);

#endif

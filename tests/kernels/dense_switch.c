/* Original kernel: a switch over a dense range of small integers, which the
 * compiler lowers to an indirect jump through a table, driven over indices
 * that include gaps and out-of-range values so the default arm runs too.
 * No undefined or implementation-defined behavior: all arithmetic is
 * unsigned and every index is masked below 32. */
#include "kernel.h"

#define NOINLINE __attribute__((noinline))

static NOINLINE uint32_t pick(uint32_t index, uint32_t x)
{
    switch (index) {
    case 0u:  return x + 0x11u;
    case 1u:  return x ^ 0x2222u;
    case 2u:  return (x << 3) | 1u;
    case 3u:  return x - 0x333u;
    case 4u:  return (x >> 5) ^ 0x44u;
    case 5u:  return x * 5u;
    case 6u:  return ~x;
    case 7u:  return x + (x >> 1);
    case 8u:  return (x << 8) ^ 0x88u;
    case 9u:  return x ^ (x << 9);
    case 10u: return 0u - x;
    case 11u: return (x & 0xf0f0f0f0u) | 0xbu;
    case 12u: return x + 0xccccu;
    case 13u: return (x >> 13) + (x << 13);
    case 14u: return x ^ 0xeeeeeeeeu;
    case 16u: return x + 0x1010u;
    case 17u: return (x << 1) ^ x;
    case 19u: return x - 0x1313u;
    case 20u: return (x >> 2) + 0x14u;
    case 22u: return x ^ 0x16161616u;
    default:  return x + index;
    }
}

void kernel_main(void)
{
    const uint32_t offset[2] = {0u, 5u};
    const uint32_t *shift = offset;
    uint32_t r[KERNEL_RESULT_COUNT];
    uint32_t acc;
    uint32_t i;
    uint32_t k;

    KERNEL_OPAQUE(shift);

    for (k = 0u; k < 16u; k++) {
        uint32_t value = 0x9e3779b9u * (k + 1u);

        for (i = 0u; i < 32u; i++) {
            value = pick((i + k + shift[k & 1u]) & 31u, value) ^ i;
        }
        r[k] = value;
    }
    acc = 0x9e3779b9u;
    for (i = 0u; i < 16u; i++) {
        acc = ((acc << 5) | (acc >> 27)) ^ r[i];
    }
    r[16] = acc;
    for (i = 0u; i < KERNEL_RESULT_COUNT; i++) {
        KERNEL_RESULT(i) = r[i];
    }
}

/* Original kernel: every signed and unsigned comparison relation over all
 * ordered pairs of a fixed operand table, plus test and bit-test idioms
 * (AND-is-zero, single-bit tests, sign and zero tests, any-equal-byte) feeding
 * result bits. Several results shift each outcome into a history word, so the
 * order of outcomes matters, not only their count. No undefined or
 * implementation-defined behavior. */
#include "kernel.h"

static const uint32_t k_word[8] = {
    0x00000000u, 0x00000001u, 0x7fffffffu, 0x80000000u,
    0xffffffffu, 0x12345678u, 0x0000ff80u, 0xdeadbeefu
};
static const int32_t k_signed[8] = {
    0, 1, -1, 2147483647, -2147483647 - 1, 100, -100, 32767
};

static uint32_t has_equal_byte(uint32_t a, uint32_t b)
{
    const uint32_t x = a ^ b;

    return (uint32_t)(((x - 0x01010101u) & ~x & 0x80808080u) != 0u);
}

void kernel_main(void)
{
    const uint32_t *word = k_word;
    const int32_t *sgn = k_signed;
    uint32_t r[KERNEL_RESULT_COUNT];
    uint32_t acc;
    uint32_t i;
    uint32_t j;

    KERNEL_OPAQUE(word);
    KERNEL_OPAQUE(sgn);

    for (i = 0u; i < KERNEL_RESULT_COUNT; i++) {
        r[i] = 0u;
    }
    for (i = 0u; i < 8u; i++) {
        for (j = 0u; j < 8u; j++) {
            const uint32_t a = word[i];
            const uint32_t b = word[j];
            const int32_t x = sgn[i];
            const int32_t y = sgn[j];

            r[0] += (uint32_t)(a == b);
            r[1] += (uint32_t)(a != b);
            r[2] += (uint32_t)(a < b);
            r[3] = (r[3] << 1) ^ (uint32_t)(a <= b);
            r[4] += (uint32_t)(a > b);
            r[5] = (r[5] << 1) ^ (uint32_t)(a >= b);
            r[6] += (uint32_t)(x < y);
            r[7] = (r[7] << 1) ^ (uint32_t)(x <= y);
            r[8] += (uint32_t)(x > y);
            r[9] = (r[9] << 1) ^ (uint32_t)(x >= y);
            r[10] += (uint32_t)((a & b) == 0u);
            r[11] = (r[11] << 1) ^ ((a >> j) & 1u);
            r[12] += (uint32_t)(x > 0) + 2u * (uint32_t)(x < 0) + 4u * (uint32_t)(x == 0);
            r[13] = (r[13] << 1) ^ (uint32_t)((b & (1u << i)) != 0u);
            r[14] += has_equal_byte(a, b);
            r[15] ^= (uint32_t)((a & 0x80000000u) != 0u) << (i ^ j);
        }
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

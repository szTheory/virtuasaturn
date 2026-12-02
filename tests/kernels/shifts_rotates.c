/* Original kernel: logical and arithmetic shifts by variable and constant
 * counts below 32, and rotates built from shifts, over fixed operand tables.
 * No undefined or implementation-defined behavior: every operand is unsigned,
 * every shift count is below 32, and the arithmetic right shift is built from
 * a logical shift plus a sign-fill mask instead of a signed right shift. */
#include "kernel.h"

static const uint32_t k_word[8] = {
    0x00000000u, 0x00000001u, 0x7fffffffu, 0x80000000u,
    0xffffffffu, 0x12345678u, 0x0000ff80u, 0xdeadbeefu
};
static const uint8_t k_count[8] = {0u, 1u, 2u, 5u, 8u, 16u, 24u, 31u};

/* Arithmetic right shift of a 32-bit pattern; n is 0..31. */
static uint32_t asr(uint32_t a, uint32_t n)
{
    const uint32_t fill = 0u - (a >> 31);

    return (a >> n) | ((fill << 1) << (31u - n));
}

static uint32_t rotl(uint32_t a, uint32_t n)
{
    return n == 0u ? a : ((a << n) | (a >> (32u - n)));
}

static uint32_t rotr(uint32_t a, uint32_t n)
{
    return n == 0u ? a : ((a >> n) | (a << (32u - n)));
}

void kernel_main(void)
{
    const uint32_t *word = k_word;
    const uint8_t *count = k_count;
    uint32_t r[KERNEL_RESULT_COUNT];
    uint32_t acc;
    uint32_t i;

    KERNEL_OPAQUE(word);
    KERNEL_OPAQUE(count);

    for (i = 0u; i < KERNEL_RESULT_COUNT; i++) {
        r[i] = 0u;
    }
    for (i = 0u; i < 8u; i++) {
        const uint32_t a = word[i];
        const uint32_t n = count[i];
        const uint32_t m = count[(i + 3u) & 7u];

        r[0] += a << n;
        r[1] ^= a >> n;
        r[2] += asr(a, n);
        r[3] ^= rotl(a, n);
        r[4] += rotr(a, m);
        r[5] += a << 2;
        r[6] ^= a >> 2;
        r[7] += a << 8;
        r[8] ^= a >> 8;
        r[9] += a << 16;
        r[10] ^= a >> 16;
        r[11] += asr(a, 1u);
        r[12] ^= asr(a, 4u);
        r[13] += rotl(a, 1u) ^ rotr(a, 8u);
        r[14] += asr(a, 31u) + (a >> 31);
        r[15] ^= asr(a, m) + (a << m);
    }
    acc = 0x9e3779b9u;
    for (i = 0u; i < 16u; i++) {
        acc = rotl(acc, 5u) ^ r[i];
    }
    r[16] = acc;
    for (i = 0u; i < KERNEL_RESULT_COUNT; i++) {
        KERNEL_RESULT(i) = r[i];
    }
}

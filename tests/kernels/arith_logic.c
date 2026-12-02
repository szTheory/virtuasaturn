/* Original kernel: add, subtract, negate, and, or, xor, not, shifts, byte
 * swap, sign and zero extension of 8- and 16-bit values, and signed and
 * unsigned compares over fixed operand tables. No undefined or
 * implementation-defined behavior: unsigned arithmetic only, shift counts
 * below 32, and widening conversions of signed table entries. */
#include "kernel.h"

static const uint32_t k_word[8] = {
    0x00000000u, 0x00000001u, 0x7fffffffu, 0x80000000u,
    0xffffffffu, 0x12345678u, 0x0000ff80u, 0xdeadbeefu
};
static const int32_t k_signed[8] = {
    0, 1, -1, 2147483647, -2147483647 - 1, 100, -100, 32767
};
static const int8_t k_s8[8] = {0, 1, -1, 127, -128, 64, -64, -2};
static const uint8_t k_u8[8] = {0u, 1u, 255u, 127u, 128u, 64u, 192u, 254u};
static const int16_t k_s16[8] = {0, 1, -1, 32767, -32768, 256, -256, -2};
static const uint16_t k_u16[8] = {0u, 1u, 65535u, 32767u, 32768u, 256u, 65280u, 65534u};

static uint32_t rotate_left5(uint32_t value)
{
    return (value << 5) | (value >> 27);
}

void kernel_main(void)
{
    const uint32_t *word = k_word;
    const int32_t *sgn = k_signed;
    const int8_t *s8 = k_s8;
    const uint8_t *u8 = k_u8;
    const int16_t *s16 = k_s16;
    const uint16_t *u16 = k_u16;
    uint32_t r[KERNEL_RESULT_COUNT];
    uint32_t acc;
    uint32_t i;

    KERNEL_OPAQUE(word);
    KERNEL_OPAQUE(sgn);
    KERNEL_OPAQUE(s8);
    KERNEL_OPAQUE(u8);
    KERNEL_OPAQUE(s16);
    KERNEL_OPAQUE(u16);

    for (i = 0u; i < KERNEL_RESULT_COUNT; i++) {
        r[i] = 0u;
    }
    for (i = 0u; i < 8u; i++) {
        const uint32_t a = word[i];
        const uint32_t b = word[(i + 1u) & 7u];
        const uint32_t c = word[(i + 3u) & 7u];

        r[0] += a + b;
        r[1] ^= a - c;
        r[2] ^= 0u - a;
        r[3] += a & b;
        r[4] += a | b;
        r[5] += a ^ c;
        r[6] += ~a;
        r[7] += (uint32_t)(int32_t)s8[i];
        r[8] += (uint32_t)u8[i];
        r[9] += (uint32_t)(int32_t)s16[i];
        r[10] += (uint32_t)u16[i];
        r[11] ^= a >> i;
        r[12] += a << (i * 3u);
        r[13] ^= ((a >> 24) | ((a >> 8) & 0x0000ff00u) | ((a << 8) & 0x00ff0000u) | (a << 24)) + i;
        r[14] += (uint32_t)(sgn[i] < sgn[(i + 1u) & 7u]);
        r[15] += (uint32_t)(word[i] < word[(i + 1u) & 7u]);
    }
    acc = 0x9e3779b9u;
    for (i = 0u; i < 16u; i++) {
        acc = rotate_left5(acc) ^ r[i];
    }
    r[16] = acc;
    for (i = 0u; i < KERNEL_RESULT_COUNT; i++) {
        KERNEL_RESULT(i) = r[i];
    }
}

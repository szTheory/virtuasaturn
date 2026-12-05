/* Original kernel: controlled indexed byte/word loads and stores, sign and
 * zero extension, ordinary arithmetic and logic, shifts, and low/high signed
 * and unsigned products. The immutable tables are hidden from constant
 * folding, and volatile local arrays keep the narrow accesses observable.
 * Every host expression is defined by C17: unsigned wrap is intentional and
 * the signed 64-bit product is in range. */
#include "kernel.h"

static const uint32_t k_wide[2] = {0x89abcdefu, 0x00010003u};
static const int8_t k_s8[2] = {127, -128};
static const uint8_t k_u8[2] = {0x7fu, 0x80u};
static const int16_t k_s16[2] = {32767, -128};
static const uint16_t k_u16[2] = {0x7fffu, 0x8000u};
static const int32_t k_signed[2] = {123456789, -23456789};

void kernel_main(void)
{
    const uint32_t *wide = k_wide;
    const int8_t *s8 = k_s8;
    const uint8_t *u8 = k_u8;
    const int16_t *s16 = k_s16;
    const uint16_t *u16 = k_u16;
    const int32_t *signed_words = k_signed;
    volatile int8_t byte_signed[2];
    volatile uint8_t byte_unsigned[2];
    volatile int16_t word_signed[2];
    volatile uint16_t word_unsigned[2];
    uint32_t result[KERNEL_RESULT_COUNT] = {0u};
    uint32_t index;
    uint32_t a;
    uint32_t b;
    uint64_t product_unsigned;
    int64_t product_signed;
    uint64_t product_signed_bits;

    KERNEL_OPAQUE(wide);
    KERNEL_OPAQUE(s8);
    KERNEL_OPAQUE(u8);
    KERNEL_OPAQUE(s16);
    KERNEL_OPAQUE(u16);
    KERNEL_OPAQUE(signed_words);

    a = wide[0];
    b = wide[1];
    index = b & 1u;

    byte_signed[index] = s8[index];
    byte_unsigned[index] = u8[index];
    word_signed[index] = s16[index];
    word_unsigned[index] = u16[index];

    result[0] = (uint32_t)(int32_t)byte_signed[index];
    result[1] = (uint32_t)(int32_t)word_signed[index];
    result[2] = (uint32_t)byte_unsigned[index];
    result[3] = (uint32_t)word_unsigned[index];
    result[4] = a + b;
    result[5] = a - b;
    result[6] = a ^ b;
    result[7] = a & b;
    result[8] = a | b;
    result[9] = a << 3u;
    result[10] = a >> 5u;
    result[11] = a * b;

    product_unsigned = (uint64_t)a * (uint64_t)b;
    product_signed = (int64_t)signed_words[0] * (int64_t)signed_words[1];
    product_signed_bits = (uint64_t)product_signed;
    result[12] = (uint32_t)product_unsigned;
    result[13] = (uint32_t)(product_unsigned >> 32u);
    result[14] = (uint32_t)product_signed_bits;
    result[15] = (uint32_t)(product_signed_bits >> 32u);
    result[16] = a + (b << 2u);

    KERNEL_RESULT(0u) = result[0];
    KERNEL_RESULT(1u) = result[1];
    KERNEL_RESULT(2u) = result[2];
    KERNEL_RESULT(3u) = result[3];
    KERNEL_RESULT(4u) = result[4];
    KERNEL_RESULT(5u) = result[5];
    KERNEL_RESULT(6u) = result[6];
    KERNEL_RESULT(7u) = result[7];
    KERNEL_RESULT(8u) = result[8];
    KERNEL_RESULT(9u) = result[9];
    KERNEL_RESULT(10u) = result[10];
    KERNEL_RESULT(11u) = result[11];
    KERNEL_RESULT(12u) = result[12];
    KERNEL_RESULT(13u) = result[13];
    KERNEL_RESULT(14u) = result[14];
    KERNEL_RESULT(15u) = result[15];
    KERNEL_RESULT(16u) = result[16];
}

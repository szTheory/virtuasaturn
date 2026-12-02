/* Original kernel: 32x32 products to the low word and to a 64-bit result
 * (unsigned and signed, through explicit casts), and unsigned and signed
 * division and remainder over a fixed operand table, which GCC lowers to
 * libgcc's division routines on this target. No undefined or
 * implementation-defined behavior: divisors are never zero, the signed
 * dividend table never meets a divisor of -1 (so INT_MIN / -1 cannot occur),
 * every signed table entry is written as an in-range literal, and 64-bit
 * accumulation is unsigned. */
#include "kernel.h"

static const uint32_t k_ua[8] = {
    0x00000000u, 0x00000001u, 0x7fffffffu, 0x80000000u,
    0xffffffffu, 0x12345678u, 0x0000ff80u, 0xdeadbeefu
};
static const uint32_t k_ud[8] = {1u, 2u, 3u, 7u, 10u, 255u, 65536u, 0xfffffffeu};
static const int32_t k_sa[8] = {
    0, 1, -1, 2147483647, -2147483647 - 1, 100, -100, 32767
};
static const int32_t k_sd[8] = {1, 2, -2, 3, -3, 7, 100, -100};
static const int32_t k_sm[8] = {0, 1, -1, 46341, -46341, 65535, -65536, 12345};

void kernel_main(void)
{
    const uint32_t *ua = k_ua;
    const uint32_t *ud = k_ud;
    const int32_t *sa = k_sa;
    const int32_t *sd = k_sd;
    const int32_t *sm = k_sm;
    uint32_t r[KERNEL_RESULT_COUNT];
    uint64_t wide_u = 0u;
    uint64_t wide_s = 0u;
    uint32_t acc;
    uint32_t i;

    KERNEL_OPAQUE(ua);
    KERNEL_OPAQUE(ud);
    KERNEL_OPAQUE(sa);
    KERNEL_OPAQUE(sd);
    KERNEL_OPAQUE(sm);

    for (i = 0u; i < KERNEL_RESULT_COUNT; i++) {
        r[i] = 0u;
    }
    for (i = 0u; i < 8u; i++) {
        const uint32_t a = ua[i];
        const uint32_t b = ua[(i + 1u) & 7u];
        const uint32_t d = ud[i];
        const int32_t x = sa[i];
        const int32_t y = sd[i];
        const int32_t p = sm[i];
        const int32_t q = sm[(i + 3u) & 7u];
        const uint64_t prod_u = (uint64_t)a * (uint64_t)b;
        const uint64_t prod_s = (uint64_t)((int64_t)p * (int64_t)q);

        r[0] += a * b;
        r[1] ^= (uint32_t)prod_u;
        r[2] += (uint32_t)(prod_u >> 32);
        r[3] ^= (uint32_t)prod_s;
        r[4] += (uint32_t)(prod_s >> 32);
        r[5] += a / d;
        r[6] ^= a % d;
        r[7] += (uint32_t)(x / y);
        r[8] ^= (uint32_t)(x % y);
        r[9] += (uint32_t)((int64_t)x * (int64_t)y);
        r[10] ^= (uint32_t)((uint32_t)p * (uint32_t)q);
        r[11] += (a / d) * d + (a % d);
        r[12] ^= (uint32_t)(x / y) * (uint32_t)y + (uint32_t)(x % y);
        wide_u += prod_u;
        wide_s += prod_s;
        r[13] += (b + d) / (d | 1u);
        r[14] ^= (uint32_t)((x / 3) + (x % 7));
        r[15] += (a >> 16) * (b & 0xffffu);
    }
    r[13] += (uint32_t)wide_u;
    r[14] ^= (uint32_t)(wide_u >> 32);
    r[15] += (uint32_t)wide_s ^ (uint32_t)(wide_s >> 32);
    acc = 0x9e3779b9u;
    for (i = 0u; i < 16u; i++) {
        acc = ((acc << 5) | (acc >> 27)) ^ r[i];
    }
    r[16] = acc;
    for (i = 0u; i < KERNEL_RESULT_COUNT; i++) {
        KERNEL_RESULT(i) = r[i];
    }
}

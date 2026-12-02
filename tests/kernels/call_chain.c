/* Original kernel: a bounded chain of non-inlined calls and returns (depth 8),
 * a bounded recursion (depth 6), a call with more arguments than argument
 * registers (stack-passed), and calls through a read-only table of function
 * pointers. No undefined or implementation-defined behavior; all arithmetic
 * is unsigned and the recursion bound is a fixed constant. */
#include "kernel.h"

#define NOINLINE __attribute__((noinline))

static const uint32_t k_word[8] = {
    0x00000000u, 0x00000001u, 0x7fffffffu, 0x80000000u,
    0xffffffffu, 0x12345678u, 0x0000ff80u, 0xdeadbeefu
};

static uint32_t rotl5(uint32_t v)
{
    return (v << 5) | (v >> 27);
}

static NOINLINE uint32_t chain7(uint32_t a, uint32_t b)
{
    return rotl5(a) ^ (b + 7u);
}

static NOINLINE uint32_t chain6(uint32_t a, uint32_t b)
{
    return chain7(a + b, b ^ 0x6u) + 6u;
}

static NOINLINE uint32_t chain5(uint32_t a, uint32_t b)
{
    return chain6(a ^ b, b + 5u) ^ a;
}

static NOINLINE uint32_t chain4(uint32_t a, uint32_t b)
{
    return chain5(a + 4u, b ^ a) + b;
}

static NOINLINE uint32_t chain3(uint32_t a, uint32_t b)
{
    return chain4(rotl5(a), b + 3u) ^ 0x33u;
}

static NOINLINE uint32_t chain2(uint32_t a, uint32_t b)
{
    return chain3(a ^ 0x22u, b + a) + 2u;
}

static NOINLINE uint32_t chain1(uint32_t a, uint32_t b)
{
    return chain2(a + b, b ^ 0x11u) ^ b;
}

static NOINLINE uint32_t chain0(uint32_t a, uint32_t b)
{
    return chain1(a, b + 1u) + a;
}

/* Bounded recursion: n is at most 6. */
static NOINLINE uint32_t recurse(uint32_t n, uint32_t v)
{
    if (n == 0u) {
        return v;
    }
    return recurse(n - 1u, rotl5(v) ^ n) + n;
}

/* Six arguments: the last two are passed on the stack. */
static NOINLINE uint32_t many_args(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e, uint32_t f)
{
    return (a + b * 3u) ^ (c - d) ^ (e << 3) ^ (f >> 2);
}

static NOINLINE uint32_t via_add(uint32_t a, uint32_t b)
{
    return a + b;
}

static NOINLINE uint32_t via_xor(uint32_t a, uint32_t b)
{
    return a ^ rotl5(b);
}

static NOINLINE uint32_t via_sub(uint32_t a, uint32_t b)
{
    return a - b;
}

static NOINLINE uint32_t via_mix(uint32_t a, uint32_t b)
{
    return rotl5(a) + (b ^ 0x5au);
}

static uint32_t (*const k_table[4])(uint32_t, uint32_t) = {via_add, via_xor, via_sub, via_mix};

void kernel_main(void)
{
    const uint32_t *word = k_word;
    uint32_t (*const *table)(uint32_t, uint32_t) = k_table;
    uint32_t r[KERNEL_RESULT_COUNT];
    uint32_t acc;
    uint32_t i;

    KERNEL_OPAQUE(word);
    KERNEL_OPAQUE(table);

    for (i = 0u; i < 8u; i++) {
        const uint32_t a = word[i];
        const uint32_t b = word[(i + 1u) & 7u];

        r[i] = chain0(a, b);
        r[8u + i] = recurse(i % 7u, a) ^ many_args(a, b, i, a, b, i + 9u);
    }
    r[16] = 0u;
    acc = 0x9e3779b9u;
    for (i = 0u; i < 16u; i++) {
        acc = table[i & 3u](acc, r[i]);
    }
    r[16] = acc;
    for (i = 0u; i < KERNEL_RESULT_COUNT; i++) {
        KERNEL_RESULT(i) = r[i];
    }
}

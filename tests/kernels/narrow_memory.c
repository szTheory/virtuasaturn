/* Original kernel: byte, word and long loads and stores through local arrays
 * (stack storage, no writable globals) with indexed and pointer-walking
 * addressing, and explicit sign and zero extension. Signed arrays are filled
 * only from in-range signed table entries and unsigned arrays only through
 * defined unsigned truncation, so no conversion is implementation-defined.
 * No type punning: each array is read through its own type. */
#include "kernel.h"

static const uint32_t k_word[8] = {
    0x00000000u, 0x00000001u, 0x7fffffffu, 0x80000000u,
    0xffffffffu, 0x12345678u, 0x0000ff80u, 0xdeadbeefu
};
static const int8_t k_s8[8] = {0, 1, -1, 127, -128, 64, -64, -2};
static const int16_t k_s16[8] = {0, 1, -1, 32767, -32768, 256, -256, -2};
static const int32_t k_s32[8] = {
    0, 1, -1, 2147483647, -2147483647 - 1, 100, -100, 32767
};

void kernel_main(void)
{
    const uint32_t *word = k_word;
    const int8_t *s8 = k_s8;
    const int16_t *s16 = k_s16;
    const int32_t *s32 = k_s32;
    int8_t lb[16];
    uint8_t ub[16];
    int16_t lw[16];
    uint16_t uw[16];
    int32_t ll[16];
    uint32_t ul[16];
    int8_t *pb = lb;
    int16_t *pw = lw;
    int32_t *pl = ll;
    uint32_t r[KERNEL_RESULT_COUNT];
    uint32_t acc;
    uint32_t i;

    KERNEL_OPAQUE(word);
    KERNEL_OPAQUE(s8);
    KERNEL_OPAQUE(s16);
    KERNEL_OPAQUE(s32);
    KERNEL_OPAQUE(pb);
    KERNEL_OPAQUE(pw);
    KERNEL_OPAQUE(pl);

    for (i = 0u; i < KERNEL_RESULT_COUNT; i++) {
        r[i] = 0u;
    }
    /* Stores of every width, through indexed addressing. */
    for (i = 0u; i < 16u; i++) {
        const uint32_t a = word[i & 7u];
        const uint32_t k = (i * 5u) & 15u;

        pb[k] = s8[(i * 3u) & 7u];
        ub[i] = (uint8_t)(a >> (8u * (i & 3u)));
        pw[k] = s16[(i * 5u) & 7u];
        uw[i] = (uint16_t)(a >> (16u * (i & 1u)));
        pl[k] = s32[(i * 7u) & 7u];
        ul[i] = a ^ (a >> 7);
    }
    /* Indexed loads with sign and zero extension. */
    for (i = 0u; i < 16u; i++) {
        r[0] += (uint32_t)(int32_t)pb[i];
        r[1] += (uint32_t)ub[i];
        r[2] += (uint32_t)(int32_t)pw[i];
        r[3] += (uint32_t)uw[i];
        r[4] += (uint32_t)pl[i];
        r[5] ^= ul[i] + i;
        r[6] += (uint32_t)(int32_t)pb[15u - i] ^ (uint32_t)ub[15u - i];
        r[7] ^= (uint32_t)(int32_t)pw[(i * 3u) & 15u] + (uint32_t)uw[(i * 5u) & 15u];
    }
    /* Pointer-walking forward and backward (post-increment and pre-decrement forms). */
    {
        const int8_t *fb = pb;
        const int16_t *fw = pw;
        const int32_t *fl = pl;
        const uint8_t *fu = ub;

        for (i = 0u; i < 16u; i++) {
            r[8] += (uint32_t)(int32_t)*fb++;
            r[9] ^= (uint32_t)*fu++;
            r[10] += (uint32_t)(int32_t)*fw++;
            r[11] ^= (uint32_t)*fl++;
        }
        for (i = 0u; i < 16u; i++) {
            r[12] += (uint32_t)(int32_t)*--fb;
            r[13] ^= (uint32_t)(int32_t)*--fw;
            r[14] += (uint32_t)*--fl;
            r[15] ^= (uint32_t)*--fu;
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

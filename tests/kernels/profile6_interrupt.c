/* Additive compiled-C profile-6 interrupt guest (Phase 27, plan 27-02).
 *
 * This is an oracle, not the required deliverable: the original assembly guest
 * (tests/fixtures/profile6-interrupt/program.s) remains the binding proof. The
 * C guest mirrors the assembly guest's register-window writes and handler
 * behaviour so the builder can cross-check that both produce the same
 * HBlank/VBlank-OUT/Timer 0 counters. Its completion marker is deliberately
 * distinct (0x432B4D4B) so the two result blocks cannot be confused.
 *
 * The guest writes a four-entry vector table into WorkRAM at 0x06001000
 * (VBR = 0x06001000, vectors 0x40..0x43 at offsets 0x100..0x10c), sets
 * IMS = 0x0000BFF1 / T0C = 101 / T1MD = 1 through the admitted SCU window,
 * clears SR I3-I0, and SLEEPs until the second VBlank-OUT sets the done word.
 * Handlers use __attribute__((interrupt_handler)) so the compiler emits RTE.
 *
 * No writable globals: the linker script admits only .text and .rodata.
 * This is a software-model observation, not Saturn hardware evidence. */
#include <stdint.h>

#define P6_RESULT ((volatile uint32_t *)0x06020000u)
#define P6_VECTORS ((volatile uint32_t *)0x06001000u)
#define P6_VBR UINT32_C(0x06001000)
#define P6_IMS ((volatile uint32_t *)0x25fe00a0u)
#define P6_T0C ((volatile uint32_t *)0x25fe0090u)
#define P6_T1MD ((volatile uint32_t *)0x25fe0098u)

#define P6_HBLANK_MARKER UINT32_C(0x48424c4b)
#define P6_TIMER_MARKER UINT32_C(0x54304d4b)
#define P6_ERROR_MARKER UINT32_C(0x45525252)
#define P6_COMPLETION_MARKER UINT32_C(0x432b4d4b)

/* Vector 0x40 (VBlank-IN, level 15) is masked by IMS and must never run. */
void p6_vblank_in_handler(void) __attribute__((interrupt_handler));
void p6_vblank_out_handler(void) __attribute__((interrupt_handler));
void p6_hblank_handler(void) __attribute__((interrupt_handler));
void p6_timer0_handler(void) __attribute__((interrupt_handler));

void p6_vblank_in_handler(void)
{
    P6_RESULT[7] = P6_ERROR_MARKER;
}

void p6_vblank_out_handler(void)
{
    uint32_t count = P6_RESULT[1] + 1u;
    P6_RESULT[1] = count;
    if (count == 2u) {
        P6_RESULT[4] = 1u;
    }
}

void p6_hblank_handler(void)
{
    P6_RESULT[0] = P6_RESULT[0] + 1u;
    P6_RESULT[6] = P6_HBLANK_MARKER;
}

void p6_timer0_handler(void)
{
    P6_RESULT[2] = P6_RESULT[2] + 1u;
    P6_RESULT[5] = P6_TIMER_MARKER;
}

static void p6_write_sr(uint32_t value)
{
    __asm__ volatile("ldc %0, sr" : : "r"(value) : "memory");
}

static void p6_write_vbr(uint32_t value)
{
    __asm__ volatile("ldc %0, vbr" : : "r"(value) : "memory");
}

static void p6_sleep(void)
{
    __asm__ volatile("sleep" : : : "memory");
}

void kernel_main(void)
{
    uint32_t index;

    P6_VECTORS[0x40] = (uint32_t)(uintptr_t)p6_vblank_in_handler;
    P6_VECTORS[0x41] = (uint32_t)(uintptr_t)p6_vblank_out_handler;
    P6_VECTORS[0x42] = (uint32_t)(uintptr_t)p6_hblank_handler;
    P6_VECTORS[0x43] = (uint32_t)(uintptr_t)p6_timer0_handler;
    p6_write_vbr(P6_VBR);
    p6_write_sr(0u);

    for (index = 0u; index < 17u; ++index) {
        P6_RESULT[index] = 0u;
    }

    *P6_IMS = UINT32_C(0x0000bff1);
    *P6_T0C = 101u;
    *P6_T1MD = 1u;

    while (P6_RESULT[4] != 1u) {
        p6_sleep();
    }

    P6_RESULT[3] = P6_COMPLETION_MARKER;
    p6_write_sr(UINT32_C(0x000000f0));
    for (;;) {
        p6_sleep();
    }
}

#ifndef VIRTUASATURN_SH2_H
#define VIRTUASATURN_SH2_H

/*
 * Internal SH-2 execution seam (Phase 20, CPU-01/CPU-02).
 *
 * INTERNAL: this header is not installed and is not part of include/virtuasaturn/core.h.
 * Symbols are prefixed vs_core_ (bus services implemented in core.c) and vs_sh2_ (CPU
 * execution implemented in sh2.c). They are non-static only so the two translation units
 * can call each other; every function takes an instance pointer that consumers cannot
 * construct (vs_instance is opaque), and none is a supported interface.
 *
 * The CPU calls the core bus directly (no function-pointer table). The core keeps the
 * memory map, devices, the guest fault record and the tick loop.
 */

#include "virtuasaturn/core.h"

#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint32_t registers[16];
    uint32_t pc;
    uint32_t pr;
    uint32_t sr;
    uint32_t gbr;
    uint32_t vbr;
    uint32_t mach;
    uint32_t macl;
    uint32_t delay_pending;
    uint32_t delay_target;
    uint32_t interrupt_inhibit_next;
    uint32_t waiting_for_interrupt;
} vs_cpu;

#define VS_SH2_SR_T UINT32_C(0x00000001)
#define VS_SH2_SR_S UINT32_C(0x00000002)
#define VS_SH2_SR_Q UINT32_C(0x00000100)
#define VS_SH2_SR_M UINT32_C(0x00000200)
#define VS_SH2_SR_I UINT32_C(0x000000f0)
#define VS_SH2_SR_WRITABLE UINT32_C(0x000003f3)

typedef enum {
    VS_SH2_INTERRUPT_REFUSED,
    VS_SH2_INTERRUPT_ENTERED,
    VS_SH2_INTERRUPT_FAULT
} vs_sh2_interrupt_result;

/* Which instruction-gating rules an instance's profile selects. */
typedef enum {
    VS_SH2_RULES_DIAGNOSTIC,
    VS_SH2_RULES_SHARED,
    VS_SH2_RULES_DIRECT,
    VS_SH2_RULES_PROFILE6
} vs_sh2_rules;

/* Profile rules for an instance. */
vs_sh2_rules vs_core_rules(const vs_instance *instance);

/* Test-injected private maskable entry and its shared, side-effect-free gate. */
vs_sh2_interrupt_result vs_sh2_enter_interrupt(vs_instance *instance, vs_cpu *cpu,
                                               uint32_t source_level, uint32_t vector_number);
/* Profile-6 SLEEP wake entry: same entry, but a waiting CPU may accept. Clears
 * waiting_for_interrupt only on VS_SH2_INTERRUPT_ENTERED. */
vs_sh2_interrupt_result vs_sh2_wake_interrupt(vs_instance *instance, vs_cpu *cpu,
                                              uint32_t source_level, uint32_t vector_number);
int vs_core_interrupt_request_eligible(const vs_instance *instance, const vs_cpu *cpu,
                                       uint32_t source_level);

/* Fetch one 16-bit instruction word. Direct profiles fetch through the admitted
 * WorkRAM-H bus; diagnostic profiles through the original low-image window.
 * Returns 1 and stores the word, or returns 0 when the address is not fetchable. */
int vs_core_fetch16(const vs_instance *instance, uint32_t address, uint16_t *out_word);

/* Guest data read of width 1, 2 or 4. Stores the big-endian bytes zero-extended and
 * returns 1, or returns 0 on a refusal. A typed SCSP refusal is recorded in the sticky
 * data fault (see vs_core_data_fault) before the 0 return. */
int vs_core_read(vs_instance *instance, uint32_t address, size_t width, uint32_t *out_value);

/* Guest data write of width 1, 2 or 4; 1 on success, 0 on refusal. */
int vs_core_write(vs_instance *instance, uint32_t address, size_t width, uint32_t value);

/* Profile-6 exception entry: preflight SR write, PC write and vector read, then
 * commit the prepared frame. Returns 1 with the handler address, or 0 with the
 * first refused access kind/address; failure changes no memory. */
int vs_core_exception_frame(vs_instance *instance, uint32_t stack_pointer,
                            uint32_t saved_pc, uint32_t saved_sr,
                            uint32_t vector_address, uint32_t *out_handler,
                            vs_guest_fault_kind *out_fault_kind,
                            uint32_t *out_fault_address);

/* Profile-10-only address-error routing gate. Returns 1 only for profile 10, so
 * the four data/fetch alignment and range faults divert to VBR+0x24 there and
 * stay terminal on profiles 1-9. */
int vs_core_address_error_routing(const vs_instance *instance);

/* Record the guest fault for the current tick. */
void vs_core_record_fault(vs_instance *instance, vs_guest_fault_kind kind, uint32_t pc,
                          uint32_t opcode, uint32_t opcode_valid, uint32_t address,
                          uint32_t address_valid);

/* The sticky typed data-path refusal set by a failed vs_core_read or vs_core_write.
 * Returns VS_GUEST_FAULT_NONE when none is recorded; otherwise the kind, with its
 * address stored in *out_address. */
vs_guest_fault_kind vs_core_data_fault(const vs_instance *instance, uint32_t *out_address);

/* Execute one instruction of one CPU. One decoder is shared by all profiles and CPU
 * contexts; every faulting operand is checked before commit. */
void vs_sh2_step(vs_instance *instance, vs_cpu *cpu);

#endif

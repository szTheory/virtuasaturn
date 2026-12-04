#ifndef VIRTUASATURN_SH2_NONCONTROL_VECTORS_H
#define VIRTUASATURN_SH2_NONCONTROL_VECTORS_H

#include <stddef.h>
#include <stdint.h>

#define SH2NC_NO_REGISTER UINT8_MAX
#define SH2NC_MEMORY_SPAN_CAPACITY 8U

typedef struct {
    uint32_t address;
    size_t size;
    uint8_t before[SH2NC_MEMORY_SPAN_CAPACITY];
    uint8_t after[SH2NC_MEMORY_SPAN_CAPACITY];
} sh2nc_memory_span;

typedef struct {
    const char *name;
    uint16_t guest_word;
    const char *manual_section;
    uint8_t destination_register;
    uint8_t source_register;
    uint32_t destination_before;
    uint32_t source_before;
    uint32_t initial_sr;
    uint32_t expected_destination;
    uint32_t expected_sr;
    uint32_t expected_pc_offset;
    uint32_t initial_delay_pending;
    uint32_t initial_delay_target_offset;
    uint32_t expected_delay_pending;
    uint32_t expected_delay_target_offset;
    uint32_t expected_waiting_for_interrupt;
    uint64_t expected_consumed_ticks;
    uint64_t expected_consumed_instructions;
    vs_advance_stop_reason expected_stop_reason;
    vs_guest_fault_kind expected_fault_kind;
    uint32_t expected_fault_pc_valid;
    uint32_t expected_fault_pc_offset;
    uint32_t expected_fault_opcode_valid;
    uint32_t expected_fault_opcode;
    uint32_t expected_fault_address_valid;
    uint32_t expected_fault_address;
    const sh2nc_memory_span *memory_spans;
    size_t memory_span_count;
} sh2nc_vector;

static const sh2nc_memory_span sh2nc_sentinel_span[] = {
    {
        .address = UINT32_C(0x06020020),
        .size = 4U,
        .before = {UINT8_C(0xa1), UINT8_C(0xb2), UINT8_C(0xc3), UINT8_C(0xd4)},
        .after = {UINT8_C(0xa1), UINT8_C(0xb2), UINT8_C(0xc3), UINT8_C(0xd4)}
    }
};

#define SH2NC_SUCCESS_VECTOR(case_name, word, section, destination, source, dest_before, src_before, \
                             sr_before, dest_after, sr_after, pc_offset, delay_pending, delay_target, \
                             delay_pending_after, delay_target_after, waiting_after, stop) \
    { \
        .name = (case_name), .guest_word = (word), .manual_section = (section), \
        .destination_register = (destination), .source_register = (source), \
        .destination_before = (dest_before), .source_before = (src_before), \
        .initial_sr = (sr_before), .expected_destination = (dest_after), .expected_sr = (sr_after), \
        .expected_pc_offset = (pc_offset), .initial_delay_pending = (delay_pending), \
        .initial_delay_target_offset = (delay_target), \
        .expected_delay_pending = (delay_pending_after), \
        .expected_delay_target_offset = (delay_target_after), \
        .expected_waiting_for_interrupt = (waiting_after), \
        .expected_consumed_ticks = UINT64_C(1), .expected_consumed_instructions = UINT64_C(1), \
        .expected_stop_reason = (stop), .expected_fault_kind = VS_GUEST_FAULT_NONE, \
        .expected_fault_pc_valid = UINT32_C(0), .expected_fault_pc_offset = UINT32_C(0), \
        .expected_fault_opcode_valid = UINT32_C(0), .expected_fault_opcode = UINT32_C(0), \
        .expected_fault_address_valid = UINT32_C(0), .expected_fault_address = UINT32_C(0), \
        .memory_spans = sh2nc_sentinel_span, .memory_span_count = 1U \
    }

#define SH2NC_FAULT_VECTOR(case_name, word, section, destination, source, dest_before, src_before, \
                           sr_before, pc_offset, delay_pending, delay_target, fault_kind, \
                           fault_pc_offset, fault_opcode, fault_address_valid, fault_address) \
    { \
        .name = (case_name), .guest_word = (word), .manual_section = (section), \
        .destination_register = (destination), .source_register = (source), \
        .destination_before = (dest_before), .source_before = (src_before), \
        .initial_sr = (sr_before), .expected_destination = (dest_before), \
        .expected_sr = (sr_before), .expected_pc_offset = (pc_offset), \
        .initial_delay_pending = (delay_pending), \
        .initial_delay_target_offset = (delay_target), \
        .expected_delay_pending = (delay_pending), \
        .expected_delay_target_offset = (delay_target), \
        .expected_waiting_for_interrupt = UINT32_C(0), \
        .expected_consumed_ticks = UINT64_C(1), .expected_consumed_instructions = UINT64_C(1), \
        .expected_stop_reason = VS_ADVANCE_STOP_GUEST_FAULT, \
        .expected_fault_kind = (fault_kind), \
        .expected_fault_pc_valid = UINT32_C(1), .expected_fault_pc_offset = (fault_pc_offset), \
        .expected_fault_opcode_valid = UINT32_C(1), .expected_fault_opcode = (fault_opcode), \
        .expected_fault_address_valid = (fault_address_valid), \
        .expected_fault_address = (fault_address), \
        .memory_spans = sh2nc_sentinel_span, .memory_span_count = 1U \
    }

/* Rev. 5 manual section references describe base SH-2 semantics, not hardware
 * measurements. Later instruction-family plans add their vectors beside the
 * implementation that makes each form executable. */
static const sh2nc_vector sh2nc_vectors[] = {
    SH2NC_SUCCESS_VECTOR("MOVT T=0 with other writable SR bits", UINT16_C(0x0229),
        "Renesas Rev. 5 sec. 6.1.38", 2U, SH2NC_NO_REGISTER, UINT32_C(0xdeadbeef), UINT32_C(0),
        UINT32_C(0x000003f2), UINT32_C(0), UINT32_C(0x000003f2), 2U, 0U, 0U, 0U, 0U, 0U,
        VS_ADVANCE_STOP_BUDGET_EXHAUSTED),
    SH2NC_SUCCESS_VECTOR("MOVT T=1 with other writable SR bits", UINT16_C(0x0229),
        "Renesas Rev. 5 sec. 6.1.38", 2U, SH2NC_NO_REGISTER, UINT32_C(0xdeadbeef), UINT32_C(0),
        UINT32_C(0x000003f3), UINT32_C(1), UINT32_C(0x000003f3), 2U, 0U, 0U, 0U, 0U, 0U,
        VS_ADVANCE_STOP_BUDGET_EXHAUSTED),
    SH2NC_SUCCESS_VECTOR("CMP/EQ sets T and masks reserved SR bits", UINT16_C(0x3010),
        "Renesas Rev. 5 sec. 6.1.16", 0U, 1U, UINT32_C(5), UINT32_C(5),
        UINT32_MAX, UINT32_C(5), UINT32_C(0x000003f3), 2U, 0U, 0U, 0U, 0U, 0U,
        VS_ADVANCE_STOP_BUDGET_EXHAUSTED),
    SH2NC_SUCCESS_VECTOR("CMP/EQ clears T and masks reserved SR bits", UINT16_C(0x3010),
        "Renesas Rev. 5 sec. 6.1.16", 0U, 1U, UINT32_C(6), UINT32_C(5),
        UINT32_MAX, UINT32_C(6), UINT32_C(0x000003f2), 2U, 0U, 0U, 0U, 0U, 0U,
        VS_ADVANCE_STOP_BUDGET_EXHAUSTED),
    SH2NC_SUCCESS_VECTOR("legacy NOP", UINT16_C(0x0009), "Renesas Rev. 5 sec. 6.1.44",
        SH2NC_NO_REGISTER, SH2NC_NO_REGISTER, UINT32_C(0), UINT32_C(0), UINT32_C(0x000003f2),
        UINT32_C(0), UINT32_C(0x000003f2), 2U, 0U, 0U, 0U, 0U, 0U,
        VS_ADVANCE_STOP_BUDGET_EXHAUSTED),
    SH2NC_SUCCESS_VECTOR("legacy NOP resolves a pending delay slot", UINT16_C(0x0009),
        "Renesas Rev. 5 sec. 6.1.44", SH2NC_NO_REGISTER, SH2NC_NO_REGISTER, UINT32_C(0), UINT32_C(0),
        UINT32_C(0x000003f2), UINT32_C(0), UINT32_C(0x000003f2), 6U, 1U, 6U, 0U, 0U, 0U,
        VS_ADVANCE_STOP_BUDGET_EXHAUSTED),
    SH2NC_SUCCESS_VECTOR("legacy SLEEP waits after one bounded step", UINT16_C(0x001b),
        "Renesas Rev. 5 sec. 6.1.61", SH2NC_NO_REGISTER, SH2NC_NO_REGISTER, UINT32_C(0), UINT32_C(0),
        UINT32_C(0x000003f2), UINT32_C(0), UINT32_C(0x000003f2), 2U, 0U, 0U, 0U, 0U, 1U,
        VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT),
    SH2NC_SUCCESS_VECTOR("MOV immediate sign-extends into R1", UINT16_C(0xe105),
        "Renesas Rev. 5 sec. 6.1.34", 1U, SH2NC_NO_REGISTER, UINT32_C(0x11110001), UINT32_C(0),
        UINT32_C(0x000003f2), UINT32_C(5), UINT32_C(0x000003f2), 2U, 0U, 0U, 0U, 0U, 0U,
        VS_ADVANCE_STOP_BUDGET_EXHAUSTED),
    SH2NC_SUCCESS_VECTOR("MOV register copies R2 to R3", UINT16_C(0x6323),
        "Renesas Rev. 5 sec. 6.1.33", 3U, 2U, UINT32_C(0xdeadbeef), UINT32_C(0x87654321),
        UINT32_C(0x000003f2), UINT32_C(0x87654321), UINT32_C(0x000003f2), 2U, 0U, 0U, 0U, 0U, 0U,
        VS_ADVANCE_STOP_BUDGET_EXHAUSTED),
    SH2NC_SUCCESS_VECTOR("ADD immediate wraps as unsigned 32-bit state", UINT16_C(0x7401),
        "Renesas Rev. 5 sec. 6.1.2", 4U, SH2NC_NO_REGISTER, UINT32_MAX, UINT32_C(0),
        UINT32_C(0x000003f3), UINT32_C(0), UINT32_C(0x000003f3), 2U, 0U, 0U, 0U, 0U, 0U,
        VS_ADVANCE_STOP_BUDGET_EXHAUSTED),
    SH2NC_SUCCESS_VECTOR("ADD register adds R2 into R3", UINT16_C(0x332c),
        "Renesas Rev. 5 sec. 6.1.2", 3U, 2U, UINT32_C(7), UINT32_C(9),
        UINT32_C(0x000003f2), UINT32_C(16), UINT32_C(0x000003f2), 2U, 0U, 0U, 0U, 0U, 0U,
        VS_ADVANCE_STOP_BUDGET_EXHAUSTED)
};

#undef SH2NC_SUCCESS_VECTOR
#undef SH2NC_FAULT_VECTOR

#endif

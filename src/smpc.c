/*
 * Retail SMPC command engine (Phase 71, BOOT-05).
 *
 * A pure register model: no host clock, no second timer, no allocation. The
 * guest reaches it through vs_core_read/vs_core_write on the retail instance;
 * the model answers the manual's byte map and completes an accepted command at
 * the top of the next deterministic tick. Every refusal is a typed
 * VS_GUEST_FAULT_DATA_RANGE that commits nothing.
 */

#include "smpc.h"

#include <string.h>

/* The manual's command codes (SMPC ST-169-R1 p.12 Tables 2.1-2.3). This is the
 * single decode point: a later plan adds a code here, not a second if-chain.
 * INTBACK 0x10 is added by Plan 02 and is a typed refusal in this plan. */
static const uint8_t smpc_commands[] = {
    UINT8_C(0x00), /* MSHON */
    UINT8_C(0x02), /* SSHON */
    UINT8_C(0x03), /* SSHOFF */
    UINT8_C(0x06), /* SNDON */
    UINT8_C(0x07), /* SNDOFF */
    UINT8_C(0x08), /* CDON */
    UINT8_C(0x09), /* CDOFF */
    UINT8_C(0x18), /* NMIREQ */
    UINT8_C(0x19), /* RESENAB */
    UINT8_C(0x1a)  /* RESDISA */
};

#define VS_SMPC_COMMAND_COUNT (sizeof smpc_commands / sizeof smpc_commands[0])

static int smpc_command_known(uint8_t code)
{
    size_t index;

    for (index = 0U; index < VS_SMPC_COMMAND_COUNT; ++index)
        if (smpc_commands[index] == code) return 1;
    return 0;
}

/* Resolves either alias to the register-block offset. */
static int smpc_offset(uint32_t address, uint32_t *out_offset)
{
    if (address >= VS_SMPC_REG_BASE && address < VS_SMPC_REG_BASE + VS_SMPC_REG_BYTES) {
        *out_offset = address - VS_SMPC_REG_BASE;
        return 1;
    }
    if (address >= VS_SMPC_ALIAS_BASE && address < VS_SMPC_ALIAS_BASE + VS_SMPC_REG_BYTES) {
        *out_offset = address - VS_SMPC_ALIAS_BASE;
        return 1;
    }
    return 0;
}

static int smpc_ireg_index(uint32_t offset, uint32_t *out_index)
{
    if (offset >= VS_SMPC_IREG0 && offset <= VS_SMPC_IREG6 && (offset & 1U) != 0U) {
        *out_index = (offset - VS_SMPC_IREG0) / 2U;
        return 1;
    }
    return 0;
}

static int smpc_oreg_index(uint32_t offset, uint32_t *out_index)
{
    if (offset >= VS_SMPC_OREG0 && offset <= VS_SMPC_OREG31 && (offset & 1U) != 0U) {
        *out_index = (offset - VS_SMPC_OREG0) / 2U;
        return 1;
    }
    return 0;
}

static vs_guest_fault_kind smpc_refuse(uint32_t address, uint32_t *fault_address)
{
    if (fault_address != NULL) *fault_address = address;
    return VS_GUEST_FAULT_DATA_RANGE;
}

int vs_smpc_in_window(uint32_t address)
{
    uint32_t offset;

    return smpc_offset(address, &offset);
}

void vs_smpc_reset(vs_smpc *s)
{
    if (s == NULL) return;
    (void)memset(s, 0, sizeof(*s));
}

vs_guest_fault_kind vs_smpc_read(const vs_smpc *s, uint32_t address, size_t size,
                                 uint32_t *value, uint32_t *fault_address)
{
    uint32_t offset;
    uint32_t index;

    if (s == NULL || value == NULL || size != 1U || !smpc_offset(address, &offset))
        return smpc_refuse(address, fault_address);

    switch (offset) {
    case VS_SMPC_SF:
        *value = (uint32_t)(s->sf & UINT8_C(1));
        return VS_GUEST_FAULT_NONE;
    case VS_SMPC_SR:
        *value = (uint32_t)s->sr;
        return VS_GUEST_FAULT_NONE;
    case VS_SMPC_PDR1:
        *value = (uint32_t)s->pdr1;
        return VS_GUEST_FAULT_NONE;
    case VS_SMPC_PDR2:
        *value = (uint32_t)s->pdr2;
        return VS_GUEST_FAULT_NONE;
    default:
        break;
    }
    if (smpc_oreg_index(offset, &index)) {
        *value = (uint32_t)s->oreg[index];
        return VS_GUEST_FAULT_NONE;
    }
    /* SR, OREG, PDR and SF are the only readable bytes; COMREG, IREG and the
     * remaining parallel-I/O registers refuse a read. */
    return smpc_refuse(address, fault_address);
}

vs_guest_fault_kind vs_smpc_write(vs_smpc *s, uint32_t address, size_t size,
                                  uint32_t value, uint64_t tick, uint32_t *fault_address)
{
    uint32_t offset;
    uint32_t index;
    const uint8_t byte = (uint8_t)value;

    if (s == NULL || size != 1U || !smpc_offset(address, &offset))
        return smpc_refuse(address, fault_address);

    switch (offset) {
    case VS_SMPC_SF:
        /* The SH-2 can only set SF (01H); the SMPC clears it on completion.
         * Every other value and every other bit is refused. */
        if (byte != UINT8_C(1)) return smpc_refuse(address, fault_address);
        s->sf = UINT8_C(1);
        return VS_GUEST_FAULT_NONE;
    case VS_SMPC_PDR1:
        s->pdr1 = byte;
        return VS_GUEST_FAULT_NONE;
    case VS_SMPC_PDR2:
        s->pdr2 = byte;
        return VS_GUEST_FAULT_NONE;
    case VS_SMPC_DDR1:
        s->ddr1 = byte;
        return VS_GUEST_FAULT_NONE;
    case VS_SMPC_DDR2:
        s->ddr2 = byte;
        return VS_GUEST_FAULT_NONE;
    case VS_SMPC_IOSEL:
        s->iosel = byte;
        return VS_GUEST_FAULT_NONE;
    case VS_SMPC_EXLE:
        s->exle = byte;
        return VS_GUEST_FAULT_NONE;
    case VS_SMPC_COMREG:
        /* A COMREG write executes at once, so an idle write is accepted with no
         * prior SF or IREG access (the measured first BIOS access is exactly
         * that). A busy engine, an unknown code and an unrepresentable due tick
         * refuse without changing state. */
        if (s->busy != 0U || !smpc_command_known(byte) || tick == UINT64_MAX)
            return smpc_refuse(address, fault_address);
        s->pending_command = byte;
        s->sf = UINT8_C(1);
        s->busy = 1U;
        s->due = tick + 1U;
        return VS_GUEST_FAULT_NONE;
    default:
        break;
    }
    if (smpc_ireg_index(offset, &index)) {
        s->ireg[index] = byte;
        return VS_GUEST_FAULT_NONE;
    }
    /* SR and OREG are read-only; an even address or a gap is unmodelled. */
    return smpc_refuse(address, fault_address);
}

int vs_smpc_tick(vs_smpc *s, uint64_t tick)
{
    if (s == NULL || s->busy == 0U || tick < s->due) return 0;
    s->oreg[VS_SMPC_OREG_COUNT - 1U] = s->pending_command;
    s->sr = 0U;
    s->sf = 0U;
    s->busy = 0U;
    s->due = 0U;
    s->pending_command = 0U;
    return 0;
}

int vs_smpc_modelled_offset(uint32_t offset)
{
    if (offset == VS_SMPC_COMREG || offset == VS_SMPC_SR || offset == VS_SMPC_SF)
        return 1;
    if (offset >= VS_SMPC_IREG0 && offset <= VS_SMPC_IREG6 && (offset & 1U) != 0U)
        return 1;
    if (offset >= VS_SMPC_OREG0 && offset <= VS_SMPC_OREG31 && (offset & 1U) != 0U)
        return 1;
    if (offset >= VS_SMPC_PDR1 && offset <= VS_SMPC_EXLE && (offset & 1U) != 0U)
        return 1;
    return 0;
}

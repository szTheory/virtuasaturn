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

/* The command's documented effect class. The effect is applied at completion,
 * never at issue: the guest observes it on the tick after the COMREG write. */
enum smpc_kind {
    SMPC_KIND_ACK,          /* acknowledge with OREG31 only */
    SMPC_KIND_SLAVE,        /* slave power: slave_on */
    SMPC_KIND_SOUND,        /* sound reset: sndres and OREG10 */
    SMPC_KIND_CD,           /* CD reset: cdres and OREG11 */
    SMPC_KIND_RESET_ENABLE, /* reset enable: reset_enable */
    SMPC_KIND_INTBACK       /* INTBACK status/area/pad payload */
};

/* The manual's command codes and documented effects (SMPC ST-169-R1 p.12
 * Tables 2.1-2.3, pp.22-34, p.40). This is the single decode point: a later
 * plan adds a row here, not a second if-chain. `enable` is the on/released
 * value for the paired commands and is unused for the acknowledgements. */
typedef struct {
    uint8_t code;
    uint8_t kind;
    uint8_t enable;
} smpc_command;

static const smpc_command smpc_commands[] = {
    {UINT8_C(0x00), SMPC_KIND_ACK, 0U},          /* MSHON */
    {UINT8_C(0x02), SMPC_KIND_SLAVE, 1U},        /* SSHON */
    {UINT8_C(0x03), SMPC_KIND_SLAVE, 0U},        /* SSHOFF */
    {UINT8_C(0x06), SMPC_KIND_SOUND, 1U},        /* SNDON */
    {UINT8_C(0x07), SMPC_KIND_SOUND, 0U},        /* SNDOFF */
    {UINT8_C(0x08), SMPC_KIND_CD, 1U},           /* CDON */
    {UINT8_C(0x09), SMPC_KIND_CD, 0U},           /* CDOFF */
    {UINT8_C(0x10), SMPC_KIND_INTBACK, 0U},      /* INTBACK */
    {UINT8_C(0x18), SMPC_KIND_ACK, 0U},          /* NMIREQ */
    {UINT8_C(0x19), SMPC_KIND_RESET_ENABLE, 1U}, /* RESENAB */
    {UINT8_C(0x1a), SMPC_KIND_RESET_ENABLE, 0U}  /* RESDISA */
};

#define VS_SMPC_COMMAND_COUNT (sizeof smpc_commands / sizeof smpc_commands[0])

/* Returns the table row for a documented code or NULL for an unknown one. */
static const smpc_command *smpc_command_find(uint8_t code)
{
    size_t index;

    for (index = 0U; index < VS_SMPC_COMMAND_COUNT; ++index)
        if (smpc_commands[index].code == code) return &smpc_commands[index];
    return NULL;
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
        if (s->busy != 0U || smpc_command_find(byte) == NULL || tick == UINT64_MAX)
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
    const smpc_command *command;

    if (s == NULL || s->busy == 0U || tick < s->due) return 0;
    /* Apply the documented effect of the completed command. Only the named
     * model bytes and flags change; no device outside the SMPC model starts or
     * stops. OREG31 always carries the command code last so pad or status data
     * can never overwrite it. */
    command = smpc_command_find(s->pending_command);
    if (command != NULL) {
        switch (command->kind) {
        case SMPC_KIND_SLAVE:
            s->slave_on = command->enable;
            break;
        case SMPC_KIND_SOUND:
            s->sndres = command->enable;
            s->oreg[10] = command->enable != 0U ? UINT8_C(0x37) : UINT8_C(0x36);
            break;
        case SMPC_KIND_CD:
            s->cdres = command->enable;
            s->oreg[11] = command->enable != 0U ? UINT8_C(0x40) : UINT8_C(0x00);
            break;
        case SMPC_KIND_RESET_ENABLE:
            s->reset_enable = command->enable;
            break;
        case SMPC_KIND_INTBACK:
            /* Status/area/pad payload is built by Task 2. */
            break;
        case SMPC_KIND_ACK:
            break;
        }
        s->oreg[VS_SMPC_OREG_COUNT - 1U] = s->pending_command;
    }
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

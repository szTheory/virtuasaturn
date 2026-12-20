/*
 * Retail HLE CD block (Phase 73, BOOT-07).
 *
 * A pure register model: no host clock, no second timer, no allocation, no
 * file access. The guest reaches it through vs_core_read/vs_core_write on the
 * retail instance; the model answers the manual's CS2 window and completes an
 * accepted command at the top of the next deterministic tick. Every refusal is
 * a typed VS_GUEST_FAULT_DATA_RANGE that commits nothing.
 */

#include "cd.h"

#include <string.h>

/* The command's model response shape. This is the single decode point: a later
 * plan adds a row here, not a second if-chain. */
enum cd_response {
    CD_RESPONSE_HARDWARE_INFO
};

typedef struct {
    uint8_t code;
    uint16_t hirq;
    uint8_t response;
} cd_command;

static const cd_command cd_commands[] = {
    {UINT8_C(0x01), VS_CD_HIRQ_CMOK, CD_RESPONSE_HARDWARE_INFO} /* Get Hardware Info */
};

#define VS_CD_COMMAND_COUNT (sizeof cd_commands / sizeof cd_commands[0])

/* Returns the table row for a modelled opcode or NULL for an unknown one. */
static const cd_command *cd_command_find(uint8_t code)
{
    size_t index;

    for (index = 0U; index < VS_CD_COMMAND_COUNT; ++index)
        if (cd_commands[index].code == code) return &cd_commands[index];
    return NULL;
}

/* Resolves either control alias to the register-block offset. */
static int cd_control_offset(uint32_t address, uint32_t *out_offset)
{
    if (address >= VS_CD_REG_BASE && address < VS_CD_REG_BASE + VS_CD_REG_BYTES) {
        *out_offset = address - VS_CD_REG_BASE;
        return 1;
    }
    if (address >= VS_CD_REG_ALIAS && address < VS_CD_REG_ALIAS + VS_CD_REG_BYTES) {
        *out_offset = address - VS_CD_REG_ALIAS;
        return 1;
    }
    return 0;
}

static vs_guest_fault_kind cd_refuse(uint32_t address, uint32_t *fault_address)
{
    if (fault_address != NULL) *fault_address = address;
    return VS_GUEST_FAULT_DATA_RANGE;
}

/* Applies a recognized command's model response at completion. */
static void cd_apply(vs_cd *s, const cd_command *command)
{
    switch (command->response) {
    case CD_RESPONSE_HARDWARE_INFO:
        s->cr[0] = (uint16_t)((uint16_t)s->status << 8U);
        s->cr[1] = UINT16_C(0x0201);
        s->cr[2] = UINT16_C(0x0000);
        s->cr[3] = UINT16_C(0x0400);
        break;
    }
}

int vs_cd_in_window(uint32_t address)
{
    return (address >= VS_CD_REG_BASE && address < VS_CD_REG_BASE + VS_CD_REG_BYTES) ||
           (address >= VS_CD_REG_ALIAS && address < VS_CD_REG_ALIAS + VS_CD_REG_BYTES) ||
           (address >= VS_CD_DATA_PORT_BASE && address < VS_CD_DATA_PORT_BASE + UINT32_C(4)) ||
           (address >= VS_CD_DATA_PORT_ALIAS && address < VS_CD_DATA_PORT_ALIAS + UINT32_C(4)) ||
           (address >= VS_CD_INFO_PORT_BASE && address < VS_CD_INFO_PORT_BASE + UINT32_C(2)) ||
           (address >= VS_CD_INFO_PORT_ALIAS && address < VS_CD_INFO_PORT_ALIAS + UINT32_C(2));
}

void vs_cd_reset(vs_cd *s)
{
    if (s == NULL) return;
    (void)memset(s, 0, sizeof(*s));
    s->hirq = VS_CD_RESET_HIRQ;
    s->hirqmask = UINT16_C(0x0000);
    s->cr[0] = UINT16_C(0x0043); /* 'C' */
    s->cr[1] = UINT16_C(0x4442); /* 'DB' */
    s->cr[2] = UINT16_C(0x4c4f); /* 'LO' */
    s->cr[3] = UINT16_C(0x434b); /* 'CK' */
    s->status = VS_CD_STATUS_PAUSE;
    s->satauth = UINT8_C(0);
    s->pending = UINT8_C(0);
    s->last_refusal = (uint8_t)VS_CD_REFUSAL_NONE;
    s->fad = VS_CD_MODEL_FAD;
}

vs_guest_fault_kind vs_cd_read(vs_cd *s, uint32_t address, size_t size,
                               uint32_t *value, uint32_t *fault_address)
{
    uint32_t offset;

    /* The control registers are the only readable registers modelled here;
     * the data and info ports have no staged data, so a read is a typed
     * refusal rather than a silent zero. */
    if (s == NULL || value == NULL || size != 2U || !cd_control_offset(address, &offset))
        return cd_refuse(address, fault_address);

    switch (offset) {
    case VS_CD_HIRQ:
        *value = (uint32_t)s->hirq;
        return VS_GUEST_FAULT_NONE;
    case VS_CD_HIRQMASK:
        *value = (uint32_t)s->hirqmask;
        return VS_GUEST_FAULT_NONE;
    case VS_CD_CR1:
        *value = (uint32_t)s->cr[0];
        return VS_GUEST_FAULT_NONE;
    case VS_CD_CR2:
        *value = (uint32_t)s->cr[1];
        return VS_GUEST_FAULT_NONE;
    case VS_CD_CR3:
        *value = (uint32_t)s->cr[2];
        return VS_GUEST_FAULT_NONE;
    case VS_CD_CR4:
        *value = (uint32_t)s->cr[3];
        return VS_GUEST_FAULT_NONE;
    default:
        break;
    }
    /* DTR (+0x00), the unmodelled gaps and MPEGRGB (+0x28) refuse. */
    return cd_refuse(address, fault_address);
}

vs_guest_fault_kind vs_cd_write(vs_cd *s, uint32_t address, size_t size,
                                uint32_t value, uint64_t tick,
                                uint32_t *fault_address)
{
    uint32_t offset;

    if (s == NULL || size != 2U || !cd_control_offset(address, &offset))
        return cd_refuse(address, fault_address);

    switch (offset) {
    case VS_CD_HIRQ:
        /* Write 0 clears a bit; a 1 leaves it set. */
        s->hirq = (uint16_t)(s->hirq & (uint16_t)value);
        return VS_GUEST_FAULT_NONE;
    case VS_CD_HIRQMASK:
        s->hirqmask = (uint16_t)value;
        return VS_GUEST_FAULT_NONE;
    case VS_CD_CR1:
        s->cr[0] = (uint16_t)value;
        return VS_GUEST_FAULT_NONE;
    case VS_CD_CR2:
        s->cr[1] = (uint16_t)value;
        return VS_GUEST_FAULT_NONE;
    case VS_CD_CR3:
        s->cr[2] = (uint16_t)value;
        return VS_GUEST_FAULT_NONE;
    case VS_CD_CR4:
        /* Only CR4 triggers. A busy engine refuses without changing a response
         * register; the refusal code is recorded for the command log. */
        if ((s->hirq & VS_CD_HIRQ_CMOK) == 0U) {
            s->last_command = (uint8_t)(s->cr[0] & UINT16_C(0x00ff));
            s->last_refusal = (uint8_t)VS_CD_REFUSAL_BUSY;
            return cd_refuse(address, fault_address);
        }
        if (tick == UINT64_MAX) {
            s->last_command = (uint8_t)(s->cr[0] & UINT16_C(0x00ff));
            s->last_refusal = (uint8_t)VS_CD_REFUSAL_UNMODELLED;
            return cd_refuse(address, fault_address);
        }
        s->cr[3] = (uint16_t)value;
        s->command = (uint8_t)(s->cr[0] & UINT16_C(0x00ff));
        s->last_command = s->command;
        s->last_refusal = (uint8_t)VS_CD_REFUSAL_NONE;
        s->pending = UINT8_C(1);
        s->hirq = (uint16_t)(s->hirq & (uint16_t)~VS_CD_HIRQ_CMOK);
        s->due = tick + 1U;
        return VS_GUEST_FAULT_NONE;
    default:
        break;
    }
    /* DTR, the gaps, MPEGRGB and both read-only ports refuse a write. */
    return cd_refuse(address, fault_address);
}

int vs_cd_tick(vs_cd *s, uint64_t tick)
{
    const cd_command *command;

    if (s == NULL || s->pending == 0U || tick < s->due) return 0;

    command = cd_command_find(s->command);
    if (command == NULL) {
        /* Unmodelled opcode: restore the handshake only; CR1-CR4 keep their
         * latched values. */
        s->hirq = (uint16_t)(s->hirq | VS_CD_HIRQ_CMOK);
        s->last_refusal = (uint8_t)VS_CD_REFUSAL_UNKNOWN_COMMAND;
        s->pending = UINT8_C(0);
        s->due = 0U;
        return 1;
    }

    cd_apply(s, command);
    s->hirq = (uint16_t)(s->hirq | command->hirq);
    s->last_refusal = (uint8_t)VS_CD_REFUSAL_NONE;
    s->pending = UINT8_C(0);
    s->due = 0U;
    return 1;
}

int vs_cd_irq_pending(const vs_cd *s)
{
    return s != NULL && (s->hirq & s->hirqmask) != 0U;
}

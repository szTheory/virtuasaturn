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
    CD_RESPONSE_STATUS,
    CD_RESPONSE_HARDWARE_INFO,
    CD_RESPONSE_TOC,
    CD_RESPONSE_SESSION_INFO,
    CD_RESPONSE_INIT,
    CD_RESPONSE_END_TRANSFER,
    CD_RESPONSE_PLAY,
    CD_RESPONSE_SET_CONNECTION,
    CD_RESPONSE_RESET_SELECTOR,
    CD_RESPONSE_SECTOR_NUMBER,
    CD_RESPONSE_GET_DELETE,
    CD_RESPONSE_COPY_ERROR,
    CD_RESPONSE_ABORT_FILE,
    CD_RESPONSE_AUTHENTICATE,
    CD_RESPONSE_AUTH_STATUS
};

typedef struct {
    uint8_t code;
    uint16_t hirq;
    uint8_t response;
} cd_command;

/* The ordered BIOS command subset. The opcodes follow MAME saturn_cd_hle.cpp
 * cd_exec_command and Yabause cs2.c; no Sega text giving them was found.
 * `static const` is the only decode point and leaves no writable file-scope
 * data for core_determinism_lint. */
static const cd_command cd_commands[] = {
    {UINT8_C(0x01), VS_CD_HIRQ_CMOK, CD_RESPONSE_HARDWARE_INFO},          /* Get Hardware Info */
    {UINT8_C(0x00), VS_CD_HIRQ_CMOK, CD_RESPONSE_STATUS},                 /* Get CD Status */
    {UINT8_C(0x02), VS_CD_HIRQ_CMOK | VS_CD_HIRQ_DRDY, CD_RESPONSE_TOC},  /* Get TOC */
    {UINT8_C(0x03), VS_CD_HIRQ_CMOK, CD_RESPONSE_SESSION_INFO},           /* Get Session Info */
    {UINT8_C(0xe0), VS_CD_HIRQ_CMOK | VS_CD_HIRQ_CSCT | VS_CD_HIRQ_EFLS,
     CD_RESPONSE_AUTHENTICATE},                                          /* Authenticate Device */
    {UINT8_C(0xe1), VS_CD_HIRQ_CMOK, CD_RESPONSE_AUTH_STATUS},           /* Get Auth Status */
    {UINT8_C(0x04), VS_CD_HIRQ_CMOK | VS_CD_HIRQ_ESEL | VS_CD_HIRQ_EFLS |
                        VS_CD_HIRQ_ECPY | VS_CD_HIRQ_EHST,
     CD_RESPONSE_INIT},                                                  /* Initialize CD System */
    {UINT8_C(0x48), VS_CD_HIRQ_CMOK | VS_CD_HIRQ_ESEL, CD_RESPONSE_RESET_SELECTOR}, /* Reset Selector */
    {UINT8_C(0x75), VS_CD_HIRQ_CMOK | VS_CD_HIRQ_EFLS, CD_RESPONSE_ABORT_FILE},     /* Abort File */
    {UINT8_C(0x06), VS_CD_HIRQ_CMOK | VS_CD_HIRQ_EHST, CD_RESPONSE_END_TRANSFER},   /* End Data Transfer */
    {UINT8_C(0x67), VS_CD_HIRQ_CMOK, CD_RESPONSE_COPY_ERROR},            /* Get Copy Error */
    {UINT8_C(0x30), VS_CD_HIRQ_CMOK | VS_CD_HIRQ_ESEL, CD_RESPONSE_SET_CONNECTION}, /* Set Connection */
    {UINT8_C(0x10), VS_CD_HIRQ_CMOK, CD_RESPONSE_PLAY},                  /* Play Disc */
    {UINT8_C(0x51), VS_CD_HIRQ_CMOK, CD_RESPONSE_SECTOR_NUMBER},         /* Get Sector Number */
    {UINT8_C(0x63), VS_CD_HIRQ_CMOK | VS_CD_HIRQ_EHST | VS_CD_HIRQ_DRDY,
     CD_RESPONSE_GET_DELETE}                                             /* Get/Delete Sector */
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

/* The 24-bit Play start position is the CR1 low byte (the high byte holds the
 * command) and CR2. See cd.h for its encoding and source. */
#define CD_PLAY_FAD_MODE UINT32_C(0x00800000)
#define CD_PLAY_FAD_BITS UINT32_C(0x007fffff)
#define CD_PLAY_KEEP UINT32_C(0x00ffffff)

static uint32_t cd_play_start(const vs_cd *s)
{
    return ((uint32_t)(s->cr[0] & UINT16_C(0x00ff)) << 16U) | (uint32_t)s->cr[1];
}

/* Requests of a recognized command that the model does not cover: an MPEG
 * (CR2 low = 1) request to the authentication commands, and a Play that starts
 * at a track/index position or keeps the current one. */
static int cd_unmodelled_request(const vs_cd *s, uint8_t response)
{
    if (response == CD_RESPONSE_AUTHENTICATE || response == CD_RESPONSE_AUTH_STATUS)
        return (s->cr[1] & UINT16_C(0x00ff)) == UINT16_C(0x0001);
    if (response == CD_RESPONSE_PLAY) {
        const uint32_t start = cd_play_start(s);
        return (start & CD_PLAY_FAD_MODE) == 0U || start == CD_PLAY_KEEP;
    }
    return 0;
}

/* The TOC command needs an installed TOC and the sector command needs an
 * installed sector source; without them the command is a NO_SOURCE refusal. */
static int cd_needs_source(const vs_cd *s, uint8_t response)
{
    if (response == CD_RESPONSE_TOC) return s->toc_size == 0U;
    if (response == CD_RESPONSE_GET_DELETE) return s->source.read == NULL;
    return 0;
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

/* The standard report (model policy): CR1 = status << 8, CR2 = (control/adr
 * << 8) | track, CR3 = (index << 8) | (FAD >> 16), CR4 = FAD low. */
static void cd_standard_report(vs_cd *s)
{
    s->cr[0] = (uint16_t)((uint16_t)s->status << 8U);
    s->cr[1] = (uint16_t)(((uint16_t)VS_CD_MODEL_CONTROL << 8U) |
                          (uint16_t)VS_CD_MODEL_TRACK);
    s->cr[2] = (uint16_t)(((uint16_t)VS_CD_MODEL_INDEX << 8U) |
                          (uint16_t)(s->fad >> 16U));
    s->cr[3] = (uint16_t)(s->fad & UINT32_C(0xffff));
}

/* Applies a recognized command's model response at completion. */
static void cd_apply(vs_cd *s, const cd_command *command)
{
    switch (command->response) {
    case CD_RESPONSE_STATUS:
        cd_standard_report(s);
        break;
    case CD_RESPONSE_HARDWARE_INFO:
        s->cr[0] = (uint16_t)((uint16_t)s->status << 8U);
        s->cr[1] = UINT16_C(0x0201);
        s->cr[2] = UINT16_C(0x0000);
        s->cr[3] = UINT16_C(0x0400);
        break;
    case CD_RESPONSE_SESSION_INFO: {
        /* Session number is the CR1 low byte; the disc has one session. */
        const uint32_t session = (uint32_t)(s->cr[0] & UINT16_C(0x00ff));
        s->cr[0] = (uint16_t)((uint16_t)s->status << 8U);
        s->cr[1] = UINT16_C(0x0000);
        s->cr[2] = UINT16_C(0x0100);
        s->cr[3] = session == 1U ? (uint16_t)(s->fad & UINT32_C(0xffff))
                                 : UINT16_C(0x0000);
        break;
    }
    case CD_RESPONSE_INIT:
        s->status = VS_CD_STATUS_PAUSE; /* SEEK then PAUSE; final state */
        cd_standard_report(s);
        break;
    case CD_RESPONSE_END_TRANSFER: {
        /* A transfer has no bytes left: report count 0 and end the staged
         * transfer. The completion also pins the model FAD, matching the
         * command's end-of-transfer state. */
        const uint32_t count = UINT32_C(0);
        s->data_fad = s->fad;
        /* End the staged transfer: a non-zero CR4 must not re-arm the count. */
        s->data_remaining = UINT32_C(0);
        s->fifo_offset = 0U;
        s->fifo_length = 0U;
        s->cr[0] = (uint16_t)(((uint16_t)s->status << 8U) |
                              (uint16_t)((count >> 16U) & UINT32_C(0xffff)));
        s->cr[1] = (uint16_t)(count & UINT32_C(0xffff));
        s->cr[2] = UINT16_C(0x0000);
        s->cr[3] = UINT16_C(0x0000);
        break;
    }
    case CD_RESPONSE_PLAY:
        /* Only FAD mode reaches here; the mode bit is not part of the FAD. */
        s->fad = cd_play_start(s) & CD_PLAY_FAD_BITS;
        s->status = VS_CD_STATUS_PLAY;
        cd_standard_report(s);
        break;
    case CD_RESPONSE_SET_CONNECTION:
    case CD_RESPONSE_RESET_SELECTOR:
        cd_standard_report(s);
        break;
    case CD_RESPONSE_SECTOR_NUMBER:
        s->cr[0] = (uint16_t)((uint16_t)s->status << 8U);
        s->cr[1] = UINT16_C(0x0000);
        s->cr[2] = UINT16_C(0x0000);
        /* Blocks available in the staged transfer. With no installed source
         * there is nothing to transfer, so the count stays 0. */
        s->cr[3] = s->source.read != NULL
                       ? (uint16_t)(s->data_remaining & UINT32_C(0xffff))
                       : UINT16_C(0x0000);
        break;
    case CD_RESPONSE_COPY_ERROR:
        s->cr[0] = (uint16_t)((uint16_t)s->status << 8U);
        s->cr[1] = UINT16_C(0x0000);
        s->cr[2] = UINT16_C(0x0000);
        s->cr[3] = UINT16_C(0x0000);
        break;
    case CD_RESPONSE_ABORT_FILE:
        s->status = VS_CD_STATUS_PAUSE;
        cd_standard_report(s);
        break;
    case CD_RESPONSE_AUTHENTICATE:
        /* Fabricate the original-Saturn result; never touch the security ring
         * or any sector source. */
        s->satauth = UINT8_C(4);
        cd_standard_report(s);
        break;
    case CD_RESPONSE_AUTH_STATUS:
        s->cr[0] = (uint16_t)((uint16_t)s->status << 8U);
        s->cr[1] = UINT16_C(0x0004); /* original-Saturn result */
        s->cr[2] = UINT16_C(0x0000);
        s->cr[3] = UINT16_C(0x0000);
        break;
    case CD_RESPONSE_TOC:
        /* 204 words follow through the info port. */
        s->cr[0] = (uint16_t)((uint16_t)s->status << 8U);
        s->cr[1] = UINT16_C(0x00cc);
        s->cr[2] = UINT16_C(0x0000);
        s->cr[3] = UINT16_C(0x0000);
        s->toc_offset = 0U;
        break;
    case CD_RESPONSE_GET_DELETE:
        /* Stage the transfer from the model FAD and the CR4 sector count; the
         * standard report overwrites CR4, so capture the count first. */
        s->data_fad = s->fad;
        s->data_remaining = (uint32_t)s->cr[3];
        s->fifo_offset = 0U;
        s->fifo_length = 0U;
        cd_standard_report(s);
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
    /* The installed source, the TOC and the source-call accounting survive a
     * reset; only the register, handshake and transfer state is reset. */
    s->hirq = VS_CD_RESET_HIRQ;
    s->hirqmask = UINT16_C(0x0000);
    s->cr[0] = UINT16_C(0x0043); /* 'C' */
    s->cr[1] = UINT16_C(0x4442); /* 'DB' */
    s->cr[2] = UINT16_C(0x4c4f); /* 'LO' */
    s->cr[3] = UINT16_C(0x434b); /* 'CK' */
    s->command = UINT8_C(0);
    s->pending = UINT8_C(0);
    s->status = VS_CD_STATUS_PAUSE;
    s->satauth = UINT8_C(0);
    s->last_command = UINT8_C(0);
    s->last_refusal = (uint8_t)VS_CD_REFUSAL_NONE;
    s->due = UINT64_C(0);
    s->fad = VS_CD_MODEL_FAD;
    s->toc_offset = 0U;
    s->data_fad = UINT32_C(0);
    s->data_remaining = UINT32_C(0);
    s->fifo_offset = 0U;
    s->fifo_length = 0U;
}

/* Serves one longword from the staged sector FIFO. When the FIFO is empty and
 * a transfer is staged, one raw sector is fetched through the host callback,
 * its MODE1 user bytes [16,2064) are copied into the FIFO, and the transfer
 * counters advance. A missing source, a missing/refused sector or a non-MODE1
 * sector is a typed refusal that commits no FIFO byte and no transfer counter
 * (the source-call accounting still counts the attempt). */
static vs_guest_fault_kind cd_read_data(vs_cd *s, uint32_t address,
                                        uint32_t *value, uint32_t *fault_address)
{
    uint8_t raw[VS_CD_SECTOR_BYTES];
    vs_cd_sector_status status;

    if (s->fifo_offset >= s->fifo_length) {
        if (s->data_remaining == 0U || s->source.read == NULL)
            return cd_refuse(address, fault_address);
        status = s->source.read(s->source.context, s->data_fad, raw);
        ++s->source_calls;
        if (status != VS_CD_SECTOR_OK || raw[15] != UINT8_C(1))
            return cd_refuse(address, fault_address);
        (void)memcpy(s->fifo, raw + VS_CD_USER_OFFSET, VS_CD_USER_BYTES);
        s->fifo_offset = 0U;
        s->fifo_length = VS_CD_USER_BYTES;
        --s->data_remaining;
        ++s->data_fad;
    }
    /* Big-endian: the guest's big-endian longword store preserves sector
     * order. 2048 is a multiple of 4, so four bytes are always available. */
    *value = ((uint32_t)s->fifo[s->fifo_offset] << 24U) |
             ((uint32_t)s->fifo[s->fifo_offset + 1U] << 16U) |
             ((uint32_t)s->fifo[s->fifo_offset + 2U] << 8U) |
             (uint32_t)s->fifo[s->fifo_offset + 3U];
    s->fifo_offset += 4U;
    return VS_GUEST_FAULT_NONE;
}

vs_guest_fault_kind vs_cd_read(vs_cd *s, uint32_t address, size_t size,
                               uint32_t *value, uint32_t *fault_address)
{
    uint32_t offset;

    if (s == NULL || value == NULL) return cd_refuse(address, fault_address);

    if (cd_control_offset(address, &offset)) {
        if (offset == UINT32_C(0)) {
            /* DTR at the control-window base: a longword FIFO read; a 16-bit
             * access is a typed refusal. */
            if (size != 4U) return cd_refuse(address, fault_address);
            return cd_read_data(s, address, value, fault_address);
        }
        if (size != 2U) return cd_refuse(address, fault_address);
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
        /* The unmodelled gaps and MPEGRGB (+0x28) refuse. */
        return cd_refuse(address, fault_address);
    }

    if (address == VS_CD_DATA_PORT_BASE || address == VS_CD_DATA_PORT_ALIAS) {
        if (size != 4U) return cd_refuse(address, fault_address);
        return cd_read_data(s, address, value, fault_address);
    }

    if (address == VS_CD_INFO_PORT_BASE || address == VS_CD_INFO_PORT_ALIAS) {
        /* A TOC word is a 16-bit read at the even base only; a byte,
         * longword or odd-address access refuses and does not advance. */
        if (size != 2U || s->toc_size == 0U || s->toc_offset + 2U > s->toc_size)
            return cd_refuse(address, fault_address);
        *value = ((uint32_t)s->toc[s->toc_offset] << 8U) |
                 (uint32_t)s->toc[s->toc_offset + 1U];
        s->toc_offset += 2U;
        return VS_GUEST_FAULT_NONE;
    }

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
        /* Only CR4 triggers. An in-flight command refuses a new trigger
         * without changing a response register; CMOK is the guest-visible
         * acknowledge bit (write 0 clears it) and must not double as the busy
         * flag, or a guest that acknowledges a completion wedges the engine.
         * The refusal code is recorded for the command log. */
        if (s->pending != 0U) {
            s->last_command = (uint8_t)(s->cr[0] >> 8U);
            s->last_refusal = (uint8_t)VS_CD_REFUSAL_BUSY;
            return cd_refuse(address, fault_address);
        }
        if (tick == UINT64_MAX) {
            s->last_command = (uint8_t)(s->cr[0] >> 8U);
            s->last_refusal = (uint8_t)VS_CD_REFUSAL_UNMODELLED;
            return cd_refuse(address, fault_address);
        }
        s->cr[3] = (uint16_t)value;
        s->command = (uint8_t)(s->cr[0] >> 8U);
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
         * latched values. A refused completion returns 2 so the guest
         * boundary can surface it instead of masking it as an accepted
         * command. */
        s->hirq = (uint16_t)(s->hirq | VS_CD_HIRQ_CMOK);
        s->last_refusal = (uint8_t)VS_CD_REFUSAL_UNKNOWN_COMMAND;
        s->pending = UINT8_C(0);
        s->due = 0U;
        return 2;
    }

    /* A request outside the model is a typed refusal that leaves CR1-CR4
     * unchanged. */
    if (cd_unmodelled_request(s, command->response)) {
        s->hirq = (uint16_t)(s->hirq | VS_CD_HIRQ_CMOK);
        s->last_refusal = (uint8_t)VS_CD_REFUSAL_UNMODELLED;
        s->pending = UINT8_C(0);
        s->due = 0U;
        return 2;
    }

    /* The TOC and sector-transfer commands need the installed TOC or source:
     * a typed refusal that restores CMOK and leaves CR1-CR4 unchanged. */
    if (cd_needs_source(s, command->response)) {
        s->hirq = (uint16_t)(s->hirq | VS_CD_HIRQ_CMOK);
        s->last_refusal = (uint8_t)VS_CD_REFUSAL_NO_SOURCE;
        s->pending = UINT8_C(0);
        s->due = 0U;
        return 2;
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

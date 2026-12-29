#ifndef VIRTUASATURN_CD_H
#define VIRTUASATURN_CD_H

/*
 * Private HLE CD block seam for the retail boot probe (Phase 73, BOOT-07).
 *
 * INTERNAL: this header is not installed and is not part of
 * include/virtuasaturn/core.h. The functions have external linkage in the
 * installed archive so the retail translation units share one model, so they
 * carry the project's vs_cd_ prefix; they are not public API.
 *
 * Register map (every communication register is 16 bits). Source limits: CD
 * Block User's Manual ST-162-062094 §3.1 Table 3.1 p.27 lists the data
 * transfer and HIRQ registers (DATATRNS, HIRQREQ, HIRQMSK, MPEGRGB), not
 * CR1-CR4. No Sega text giving command opcodes or the CR1-CR4 layout was found;
 * that layout (command code in the CR1 high byte, its first parameter in the
 * low byte) follows the MAME, Yabause and Beetle Saturn command decode.
 *
 * Play (0x10) start position: the 24 bits formed by the CR1 low byte and CR2.
 * Bit 23 set selects FAD mode and the FAD is the low 23 bits; bit 23 clear is a
 * track/index position; 0xFFFFFF keeps the current position. Only FAD mode is
 * modelled and the other two are typed refusals. This encoding is an emulator
 * cross-check (the same three decoders), not Sega text; MAME and Beetle keep
 * 23 FAD bits, Yabause only the low 20. The end position and play mode in
 * CR3-CR4 are ignored.
 *
 *   control window 0x05890000 / cache-through 0x25890000
 *     HIRQ      +0x08  16-bit R/W (write 0 clears a bit)
 *     HIRQMASK  +0x0C  16-bit R/W (1 = interrupt enabled)
 *     CR1       +0x18  16-bit R/W (a write latches a command/parameter)
 *     CR2       +0x1C  16-bit R/W
 *     CR3       +0x20  16-bit R/W
 *     CR4       +0x24  16-bit R/W (a write triggers the latched command)
 *     MPEGRGB   +0x28  MPEG-card only; unmodelled here
 *   data port       0x05818000 / 0x25818000  longword, read-only FIFO
 *   info port       0x05898000 / 0x25898000  word, read-only TOC/info
 *
 * A command is latched by CR1-CR3 writes and triggered only by the CR4 write;
 * it completes at the top of the next deterministic tick (due = tick + 1). A
 * command issued while another is in flight (`pending`) is a typed busy
 * refusal; HIRQ CMOK is the guest-visible acknowledge bit and never gates
 * issue, so a guest write of 0 to HIRQ cannot wedge the engine. An
 * unmodelled command byte is a typed refusal that restores CMOK and clears
 * pending while CR1-CR4 keep their latched values. Every refusal is a typed
 * VS_GUEST_FAULT_DATA_RANGE that commits nothing; the public fault enum is
 * frozen, so the model keeps its own refusal code for the command log.
 *
 * Reset policy: HIRQ 0x0BC1, HIRQMASK 0x0000, CR1-CR4 spell "CDBLOCK", status
 * PAUSE with a disc present, model FAD 150 (track 1). The HIRQ reset pattern
 * diverges between references; 0x0BC1 is the documented dev-guide policy and
 * the real-asset run names the first access if it is wrong.
 *
 * The CD interrupt is the OR of HIRQ & HIRQMASK, delivered as SCU external
 * A-Bus input 16 (vector 0x50, level 7, IMS bit 15). The raise is a pure
 * function of the deterministic tick; no host clock exists.
 */

#include <stddef.h>
#include <stdint.h>

#include "virtuasaturn/core.h"

#define VS_CD_REG_BASE UINT32_C(0x05890000)
#define VS_CD_REG_ALIAS UINT32_C(0x25890000)
#define VS_CD_REG_BYTES UINT32_C(0x2c)
#define VS_CD_DATA_PORT_BASE UINT32_C(0x05818000)
#define VS_CD_DATA_PORT_ALIAS UINT32_C(0x25818000)
#define VS_CD_INFO_PORT_BASE UINT32_C(0x05898000)
#define VS_CD_INFO_PORT_ALIAS UINT32_C(0x25898000)

/* Sector geometry: a MODE1/2352 raw sector is 2352 bytes, of which the 2048
 * user bytes start at raw offset 16 (12-byte sync + 3-byte address + 1-byte
 * mode). The TOC is 102 four-byte entries; the bounded track table holds at
 * most 99 tracks (entries 99-101 are metadata and lead-out). */
#define VS_CD_SECTOR_BYTES 2352U
#define VS_CD_USER_BYTES 2048U
#define VS_CD_USER_OFFSET 16U
#define VS_CD_TOC_BYTES 408U
#define VS_CD_MAX_TRACKS 99U

#define VS_CD_HIRQ UINT32_C(0x08)
#define VS_CD_HIRQMASK UINT32_C(0x0c)
#define VS_CD_CR1 UINT32_C(0x18)
#define VS_CD_CR2 UINT32_C(0x1c)
#define VS_CD_CR3 UINT32_C(0x20)
#define VS_CD_CR4 UINT32_C(0x24)
#define VS_CD_MPEGRGB UINT32_C(0x28)

/* HIRQ bit masks (ST-162 §3.1 pp.28-29). */
#define VS_CD_HIRQ_CMOK UINT16_C(0x0001)
#define VS_CD_HIRQ_DRDY UINT16_C(0x0002)
#define VS_CD_HIRQ_ESEL UINT16_C(0x0004)
#define VS_CD_HIRQ_EHST UINT16_C(0x0008)
#define VS_CD_HIRQ_ECPY UINT16_C(0x0010)
#define VS_CD_HIRQ_EFLS UINT16_C(0x0020)
#define VS_CD_HIRQ_CSCT UINT16_C(0x0040)
#define VS_CD_HIRQ_MPED UINT16_C(0x0080)

/* Status codes (MAME saturn_cd_hle.cpp:70-101; Yabause cs2.c:52-66). */
#define VS_CD_STATUS_BUSY UINT8_C(0x00)
#define VS_CD_STATUS_PAUSE UINT8_C(0x01)
#define VS_CD_STATUS_STANDBY UINT8_C(0x02)
#define VS_CD_STATUS_PLAY UINT8_C(0x03)
#define VS_CD_STATUS_SEEK UINT8_C(0x04)
#define VS_CD_STATUS_SCAN UINT8_C(0x05)
#define VS_CD_STATUS_OPEN UINT8_C(0x06)
#define VS_CD_STATUS_NODISC UINT8_C(0x07)
#define VS_CD_STATUS_RETRY UINT8_C(0x08)
#define VS_CD_STATUS_ERROR UINT8_C(0x09)
#define VS_CD_STATUS_FATAL UINT8_C(0x0a)
#define VS_CD_STATUS_PERI UINT8_C(0x20)
#define VS_CD_STATUS_TRANS UINT8_C(0x40)
#define VS_CD_STATUS_WAIT UINT8_C(0x80)
#define VS_CD_STATUS_REJECT UINT8_C(0xff)

/* Model policy for the standard report and reset (FAD 150, track 1). */
#define VS_CD_MODEL_FAD UINT32_C(150)
#define VS_CD_MODEL_TRACK UINT8_C(0x01)
#define VS_CD_MODEL_CONTROL UINT8_C(0x41)
#define VS_CD_MODEL_INDEX UINT8_C(0x01)
#define VS_CD_RESET_HIRQ UINT16_C(0x0bc1)

/* Internal refusal codes, recorded in the command log. They never leave the
 * model: every refusal is a typed VS_GUEST_FAULT_DATA_RANGE at the guest
 * boundary and the public fault enum stays frozen. */
typedef enum {
    VS_CD_REFUSAL_NONE = 0,
    VS_CD_REFUSAL_UNKNOWN_COMMAND,
    VS_CD_REFUSAL_BUSY,
    VS_CD_REFUSAL_NO_SOURCE,
    VS_CD_REFUSAL_BAD_SECTOR,
    VS_CD_REFUSAL_BAD_WIDTH,
    VS_CD_REFUSAL_UNMODELLED
} vs_cd_refusal;

/* A host-supplied sector reader. The probe owns the descriptor and reads the
 * verified bin; the core only calls this callback, so no file access enters
 * the deterministic machine. A reader returns OK with one 2352-byte raw sector
 * in `out`, or a typed status that becomes a refusal. */
typedef enum {
    VS_CD_SECTOR_OK = 0,
    VS_CD_SECTOR_UNAVAILABLE,
    VS_CD_SECTOR_OUT_OF_RANGE,
    VS_CD_SECTOR_AUDIO
} vs_cd_sector_status;

typedef vs_cd_sector_status (*vs_cd_sector_reader)(
    void *context, uint32_t fad, uint8_t out[VS_CD_SECTOR_BYTES]);

typedef struct {
    vs_cd_sector_reader read;
    void *context;
} vs_cd_sector_source;

/* Register and handshake state. `pending` is nonzero between an accepted CR4
 * write and the completion tick; `due` is that tick. `command` holds the
 * latched opcode. `last_command`/`last_refusal` are log fields so a later
 * discovery record can name a command or refusal.
 *
 * The provider fields hold the installed source and TOC (preserved across
 * vs_cd_reset), the staged transfer (data_fad/data_remaining), the one-sector
 * user-data FIFO, the TOC word cursor and the source-call accounting. */
typedef struct {
    uint16_t hirq;
    uint16_t hirqmask;
    uint16_t cr[4];
    uint8_t command;
    uint8_t pending;
    uint8_t status;
    uint8_t satauth;
    uint8_t last_command;
    uint8_t last_refusal;
    uint64_t due;
    uint32_t fad;
    vs_cd_sector_source source;
    uint8_t toc[VS_CD_TOC_BYTES];
    size_t toc_size;
    size_t toc_offset;
    uint32_t data_fad;
    uint32_t data_remaining;
    uint8_t fifo[VS_CD_USER_BYTES];
    size_t fifo_offset;
    size_t fifo_length;
    uint32_t source_calls;
} vs_cd;

/* Covers the control window and both aliases, the data port and both aliases,
 * and the info port and both aliases. Only the window predicate is permissive;
 * read/write validate width, offset and access class. */
int vs_cd_in_window(uint32_t address);

/* Installs the documented reset values and clears the handshake. */
void vs_cd_reset(vs_cd *s);

/* 16-bit-only access to HIRQ, HIRQMASK and CR1-CR4. A wrong width, a write to
 * a read-only port, an unmodelled offset or a data/info read with no staged
 * data is a typed refusal that commits nothing; a refused read leaves *value
 * unchanged. The data port (0x05818000 or the DTR at 0x05890000, and their
 * aliases) serves one longword of MODE1 user data per read; the info port
 * (0x05898000 and its alias) serves one TOC word per 16-bit read. A byte,
 * longword or odd-address info-port access and a 16-bit data-port access are
 * typed refusals. */
vs_guest_fault_kind vs_cd_read(vs_cd *s, uint32_t address, size_t size,
                               uint32_t *value, uint32_t *fault_address);
vs_guest_fault_kind vs_cd_write(vs_cd *s, uint32_t address, size_t size,
                                uint32_t value, uint64_t tick,
                                uint32_t *fault_address);

/* One call per consumed tick, before the CPU step. Completes a due command:
 * CR1-CR4 and the command's HIRQ bits are set, CMOK is restored, pending is
 * cleared. Returns 1 on an accepted completion, 2 on a refused completion
 * (unknown opcode, missing TOC/source or the MPEG path) and 0 otherwise. A
 * refused completion still restores the handshake and leaves CR1-CR4 latched,
 * but the caller must surface it as a typed guest fault and record its
 * refusal rather than treat it as accepted. */
int vs_cd_tick(vs_cd *s, uint64_t tick);

/* Returns 1 when an unmasked HIRQ bit is pending (HIRQ & HIRQMASK != 0). The
 * core raises SCU external input 16 on this signal, independent of the
 * completion return, so a completion masked at the SCU is delivered on the
 * first tick after the guest unmasks it. */
int vs_cd_irq_pending(const vs_cd *s);

#endif

#ifndef VIRTUASATURN_SMPC_H
#define VIRTUASATURN_SMPC_H

/*
 * Private SMPC seam for the retail boot probe (Phase 71, BOOT-05).
 *
 * INTERNAL: this header is not installed and is not part of
 * include/virtuasaturn/core.h. The functions have external linkage in the
 * installed archive so the retail translation units share one model, so they
 * carry the project's vs_smpc_ prefix; they are not public API.
 *
 * Register map (source fact, SMPC User's Manual ST-169-R1 p.5 Figure 1.3):
 *   COMREG      0x1F               8-bit write-only
 *   SR          0x61               8-bit read-only
 *   SF          0x63               8-bit read/write, bit 0 only (write 01H only)
 *   IREG0-6     0x01..0x0D odd     8-bit write-only
 *   OREG0-31    0x21..0x5F odd     8-bit read-only
 *   PDR1/PDR2   0x75/0x77          8-bit read/write
 *   DDR1/DDR2   0x79/0x7B          8-bit write-only
 *   IOSEL/EXLE  0x7D/0x7F          8-bit write-only
 *
 * Source correction: CONTEXT.md's shorthand (SR 0x01, SF 0x03, IREG0-6
 * 0x21-0x2F) is superseded by its own "exact addresses and widths from the
 * primary manual" clause; the manual's map above governs. Every access is one
 * byte. An even address, a gap, a wrong width, a write-only read, a read-only
 * write or a span that leaves the window is a typed
 * VS_GUEST_FAULT_DATA_RANGE refusal that commits nothing. The public fault
 * enum in include/virtuasaturn/core.h is frozen, so no new kind is added.
 *
 * Reset policy: every documented register reads 0 after reset and the engine
 * is idle. The manual leaves some resets undefined; zero is model policy.
 *
 * Completion policy: an accepted COMREG write consumes the current tick and
 * completes at the top of the next deterministic tick (due = tick + 1). No
 * host clock and no second timer exist.
 *
 * INTBACK model policy (SMPC ST-169-R1 pp.37-43, p.40, p.66 Figure 3.13):
 *   - OREG9 reports the Europe area code 0x0C (manual p.40). The owner
 *     descriptor's area E and region_flags AEL and the disc's AEL symbols are
 *     media facts, not SMPC registers; there is no separate language byte.
 *   - OREG1-7 carry a fixed, valid timestamp (1995-01-01 00:00:00). It is
 *     model policy and never read from the host clock.
 *   - The manual prints two SR layouts: the status page (PEN=0, SR 0x40) and
 *     the peripheral-control page (PEN=1, SR 0xC0 plus P2MD/P1MD). IREG1 bit 3
 *     (PEN) selects which layout is returned.
 *   - IREG0 bit 0 selects status acquisition; IREG0 must be 0 or 1 and IREG2
 *     must be 0xF0. Any other value is a typed refusal that commits nothing.
 */

#include <stddef.h>
#include <stdint.h>

#include "virtuasaturn/core.h"

#define VS_SMPC_REG_BASE UINT32_C(0x20100000)
#define VS_SMPC_REG_BYTES UINT32_C(0x80)
/* Cache-through alias of the same 128-byte register block. */
#define VS_SMPC_ALIAS_BASE UINT32_C(0x00100000)

#define VS_SMPC_IREG0 UINT32_C(0x01)
#define VS_SMPC_IREG1 UINT32_C(0x03)
#define VS_SMPC_IREG2 UINT32_C(0x05)
#define VS_SMPC_IREG3 UINT32_C(0x07)
#define VS_SMPC_IREG4 UINT32_C(0x09)
#define VS_SMPC_IREG5 UINT32_C(0x0b)
#define VS_SMPC_IREG6 UINT32_C(0x0d)
#define VS_SMPC_COMREG UINT32_C(0x1f)
#define VS_SMPC_OREG0 UINT32_C(0x21)
#define VS_SMPC_OREG31 UINT32_C(0x5f)
#define VS_SMPC_SR UINT32_C(0x61)
#define VS_SMPC_SF UINT32_C(0x63)
#define VS_SMPC_PDR1 UINT32_C(0x75)
#define VS_SMPC_PDR2 UINT32_C(0x77)
#define VS_SMPC_DDR1 UINT32_C(0x79)
#define VS_SMPC_DDR2 UINT32_C(0x7b)
#define VS_SMPC_IOSEL UINT32_C(0x7d)
#define VS_SMPC_EXLE UINT32_C(0x7f)

#define VS_SMPC_IREG_COUNT 7U
#define VS_SMPC_OREG_COUNT 32U

/* INTBACK parameters and documented result constants (SMPC ST-169-R1
 * pp.37-43, p.40, p.66). */
#define VS_SMPC_INTBACK_CODE UINT8_C(0x10)
#define VS_SMPC_INTBACK_IREG0_MASK UINT8_C(0x01)
#define VS_SMPC_INTBACK_IREG2_REQUIRED UINT8_C(0xf0)
#define VS_SMPC_INTBACK_PEN UINT8_C(0x08)
#define VS_SMPC_INTBACK_P1MD_SHIFT 4U
#define VS_SMPC_INTBACK_P2MD_SHIFT 6U
#define VS_SMPC_INTBACK_PMD_MASK UINT8_C(0x03)
#define VS_SMPC_AREA_EUROPE UINT8_C(0x0c)
/* Fixed INTBACK status payload (SMPC ST-169-R1 pp.39-40). The timestamp is
 * model policy, never a host clock: 1995-01-01 00:00:00 in BCD bytes. */
#define VS_SMPC_TIMESTAMP_YEAR_HIGH UINT8_C(0x19)
#define VS_SMPC_TIMESTAMP_YEAR_LOW UINT8_C(0x95)
#define VS_SMPC_TIMESTAMP_MONTH UINT8_C(0x01)
#define VS_SMPC_TIMESTAMP_DAY UINT8_C(0x01)
#define VS_SMPC_TIMESTAMP_HOURS UINT8_C(0x00)
#define VS_SMPC_TIMESTAMP_MINUTES UINT8_C(0x00)
#define VS_SMPC_TIMESTAMP_SECONDS UINT8_C(0x00)
#define VS_SMPC_CARTRIDGE_CODE UINT8_C(0x00)
/* OREG12-15 are the SMEM block; zero is the documented model value. */
#define VS_SMPC_SMEM_ZERO UINT8_C(0x00)
#define VS_SMPC_STATUS_RESET_DISABLED UINT8_C(0x40)
#define VS_SMPC_STATUS_SNDRES UINT8_C(0x36)
#define VS_SMPC_STATUS_CDRES UINT8_C(0x40)
#define VS_SMPC_SR_STATUS UINT8_C(0x40)
#define VS_SMPC_SR_PERIPHERAL_BASE UINT8_C(0xc0)

/* Register state and the command handshake. `busy` is nonzero between an
 * accepted COMREG write and the completion tick; `due` is that tick. The
 * documented command effects are applied at completion: SSHON/SSHOFF set
 * `slave_on`, SNDON/SNDOFF set `sndres` and OREG10 (0x37/0x36), CDON/CDOFF set
 * `cdres` and OREG11 (0x40/0x00), RESENAB/RESDISA set `reset_enable`, and
 * MSHON/NMIREQ acknowledge with OREG31 only. `pending_ireg0`/`pending_ireg1`
 * snapshot the validated INTBACK parameters at acceptance so a later IREG write
 * cannot change the completed result. No device effect is invented. */
typedef struct {
    uint8_t ireg[VS_SMPC_IREG_COUNT];
    uint8_t oreg[VS_SMPC_OREG_COUNT];
    uint8_t sr;
    uint8_t sf;
    uint8_t pdr1, pdr2;
    uint8_t ddr1, ddr2;
    uint8_t iosel, exle;
    uint8_t pending_command;
    uint8_t pending_ireg0;
    uint8_t pending_ireg1;
    uint32_t busy;
    uint64_t due;
    uint32_t reset_enable;
    uint32_t slave_on;
    uint32_t sndres;
    uint32_t cdres;
} vs_smpc;

/* The register window, including the cache-through alias. Only the window
 * predicate is permissive; the read/write functions validate width, offset and
 * access class. */
int vs_smpc_in_window(uint32_t address);

/* Resolves either alias to the register-block offset. Returns 1 and stores the
 * offset for an address inside either window, or 0 outside both. The single
 * definition shared by the model and the core admission branches. */
int vs_smpc_offset(uint32_t address, uint32_t *out_offset);

/* Zeroes every documented register and clears busy, due and the model flags. */
void vs_smpc_reset(vs_smpc *s);

/* Byte-only admission. A refusal returns VS_GUEST_FAULT_DATA_RANGE, writes the
 * accessed address to *fault_address when non-NULL, and commits no state; a
 * refused read leaves *value unchanged. */
vs_guest_fault_kind vs_smpc_read(const vs_smpc *s, uint32_t address, size_t size,
                                 uint32_t *value, uint32_t *fault_address);
vs_guest_fault_kind vs_smpc_write(vs_smpc *s, uint32_t address, size_t size,
                                  uint32_t value, uint64_t tick, uint32_t *fault_address);

/* One call per consumed tick, before the CPU step. Completes a due command:
 * OREG31 = the command code, the documented effect applied, SF and busy
 * cleared. Returns 1 when the completed command is INTBACK (Plan 03 raises the
 * SCU source from that signal) and 0 otherwise. */
int vs_smpc_tick(vs_smpc *s, uint64_t tick);

/* Returns 1 only for an exact documented byte offset (IREG0-6, COMREG,
 * OREG0-31, SR, SF, parallel I/O) and 0 for every even address and gap. The
 * predicate is offset-only: the caller supplies the offset from whichever alias
 * was used. Plan 04 stubs only unmodelled offsets. */
int vs_smpc_modelled_offset(uint32_t offset);

#endif

/*
 * SMPC self-tests of the boot probe (--smpc-self-test).
 */

#include "retail_probe.h"

/* ---- Retail SMPC self-test ---- */
#define PROBE_SMPC_CHECKS 128U

static int smpc_read_byte(vs_instance *instance, uint32_t address, uint32_t *out_value)
{
    uint32_t value = PROBE_SCU_SENTINEL;

    if (!vs_core_read(instance, address, 1U, &value)) return 0;
    *out_value = value;
    return 1;
}

static int smpc_write_byte(vs_instance *instance, uint32_t address, uint32_t value)
{
    return vs_core_write(instance, address, 1U, value);
}

/* A refused write must report the typed kind at the accessed address and leave
 * the engine state unchanged; the caller asserts the surviving register. */
static int smpc_write_refused(vs_instance *instance, uint32_t address, size_t width,
                              uint32_t value, vs_guest_fault_kind expected)
{
    uint32_t fault_address = 0;

    if (vs_core_write(instance, address, width, value)) return 0;
    return vs_core_data_fault(instance, &fault_address) == expected &&
           fault_address == address;
}

/* A refused read must leave the caller's destination untouched and report the
 * expected typed kind at the accessed address. */
static int smpc_read_refused(vs_instance *instance, uint32_t address, size_t width,
                             vs_guest_fault_kind expected)
{
    uint32_t value = PROBE_SCU_SENTINEL;
    uint32_t fault_address = 0;

    if (vs_core_read(instance, address, width, &value)) return 0;
    if (value != PROBE_SCU_SENTINEL) return 0;
    return vs_core_data_fault(instance, &fault_address) == expected &&
           fault_address == address;
}

/* Issues one command through the guest path and advances the two ticks the
 * next-tick completion needs: due = issue tick + 1 and the completion is
 * checked at the top of the following iteration, so the issue tick alone does
 * not complete it. */
static int smpc_issue_command(vs_instance *instance, uint8_t code)
{
    vs_advance_result result;

    if (!smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_COMREG, code)) return 0;
    if (vs_instance_advance(instance, UINT64_C(1), &result) != VS_OK ||
        result.fault_kind != VS_GUEST_FAULT_NONE)
        return 0;
    return vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK &&
           result.fault_kind == VS_GUEST_FAULT_NONE;
}

/* One command answered with OREG31 equal to its code and an optional OREG
 * effect byte. */
static int smpc_command_answers(vs_instance *instance, uint8_t code,
                                uint32_t effect_offset, uint32_t effect_value)
{
    uint32_t value = 0U;

    if (!smpc_issue_command(instance, code)) return 0;
    if (!smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_OREG31, &value) ||
        value != (uint32_t)code)
        return 0;
    if (effect_offset == 0U) return 1;
    return smpc_read_byte(instance, VS_SMPC_REG_BASE + effect_offset, &value) &&
           value == effect_value;
}

/* Reads OREG[index] through the guest path. */
static int smpc_read_oreg(vs_instance *instance, uint32_t index, uint32_t *out_value)
{
    return smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_OREG0 + 2U * index, out_value);
}

/* Writes the INTBACK parameters and issues the command through the two-tick
 * helper. An invalid parameter set is refused at COMREG acceptance. */
static int smpc_issue_intback(vs_instance *instance, uint32_t ireg0, uint32_t ireg1)
{
    return smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_IREG0, ireg0) &&
           smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_IREG1, ireg1) &&
           smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_IREG2,
                           (uint32_t)VS_SMPC_INTBACK_IREG2_REQUIRED) &&
           smpc_issue_command(instance, VS_SMPC_INTBACK_CODE);
}

/* Captures the master PC/SP and a 16-byte WorkRAM slice so a reset-state toggle
 * can prove no 68000 or slave instruction executed and memory was untouched. */
static int reset_state_snapshot(vs_instance *instance, vs_cpu_state *out_state,
                                uint8_t out_ram[16])
{
    return vs_retail_cpu_state_get(instance, out_state) == VS_OK &&
           vs_retail_read_memory(instance, UINT32_C(0x06000000), out_ram, 16U) == VS_OK;
}

/* Compares the master PC/SP and the WorkRAM slice against a prior snapshot. The
 * authored program is a two-tick BRA loop, so the master returns to the same PC
 * after each even tick pair; any difference means a toggle executed something. */
static int reset_state_unchanged(vs_instance *instance,
                                 const vs_cpu_state *before,
                                 const uint8_t before_ram[16])
{
    vs_cpu_state after;
    uint8_t after_ram[16];

    if (!reset_state_snapshot(instance, &after, after_ram)) return 0;
    return after.pc == before->pc &&
           after.registers[15] == before->registers[15] &&
           memcmp(after_ram, before_ram, sizeof after_ram) == 0;
}

/* Proves the retail SMPC tracer end-to-end through the guest read/write path:
 * the measured first access (a COMREG write with no prior SF or IREG access) is
 * accepted while idle, sets SF busy and completes on the next deterministic
 * tick with SF clear and OREG31 equal to the command code. Busy and unknown
 * codes are typed refusals that change nothing. The register-map matrix proves
 * every access class, the alias and the modelled-offset predicate. */
int smpc_self_test(void)
{
    const char *checks[PROBE_SMPC_CHECKS];
    size_t check_count = 0U;
    vs_instance *instance = probe_authored_instance();
    vs_advance_result result;
    vs_cpu_state before;
    vs_retail_cpu_reset_states states;
    uint8_t before_ram[16];
    uint32_t value = 0U;
    int passed = 1;
    size_t index;
    int ok;

    if (instance == NULL) {
        (void)fprintf(stderr, "virtuasaturn-probe: could not create the authored retail instance\n");
        return 1;
    }

    /* Reset: the readable registers answer 0 through the guest path. The
     * write-only registers have no read, so their reset values are checked on a
     * stack model reset by the same function vs_retail_reset calls. */
    ok = smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SR, &value) && value == 0U &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, &value) && value == 0U &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_OREG0, &value) && value == 0U &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_OREG31, &value) && value == 0U &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_PDR1, &value) && value == 0U;
    {
        vs_smpc model;

        vs_smpc_reset(&model);
        ok = ok && model.ireg[0] == 0U && model.ireg[VS_SMPC_IREG_COUNT - 1U] == 0U &&
             model.ddr1 == 0U && model.exle == 0U && model.busy == 0U && model.due == 0U;
    }
    if (ok)
        checks[check_count++] = "register_map_reset_zero";
    else
        passed = 0;

    /* SR and OREG are read-only: a write refuses and the prior value survives. */
    ok = smpc_write_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_SR, 1U, UINT32_C(0x40),
                            VS_GUEST_FAULT_DATA_RANGE) &&
         smpc_write_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_OREG0, 1U, UINT32_C(0xaa),
                            VS_GUEST_FAULT_DATA_RANGE) &&
         smpc_write_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_OREG31, 1U, UINT32_C(0xbb),
                            VS_GUEST_FAULT_DATA_RANGE) &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SR, &value) && value == 0U &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_OREG0, &value) && value == 0U;
    if (ok)
        checks[check_count++] = "read_only_write_refused";
    else
        passed = 0;

    /* COMREG, IREG and the parallel-I/O control registers are write-only: a
     * read is a typed refusal, never a silent zero. */
    ok = smpc_read_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_COMREG, 1U,
                           VS_GUEST_FAULT_DATA_RANGE) &&
         smpc_read_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_IREG0, 1U,
                           VS_GUEST_FAULT_DATA_RANGE) &&
         smpc_read_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_IREG6, 1U,
                           VS_GUEST_FAULT_DATA_RANGE) &&
         smpc_read_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_DDR1, 1U,
                           VS_GUEST_FAULT_DATA_RANGE) &&
         smpc_read_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_DDR2, 1U,
                           VS_GUEST_FAULT_DATA_RANGE) &&
         smpc_read_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_IOSEL, 1U,
                           VS_GUEST_FAULT_DATA_RANGE) &&
         smpc_read_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_EXLE, 1U,
                           VS_GUEST_FAULT_DATA_RANGE);
    if (ok)
        checks[check_count++] = "write_only_read_refused";
    else
        passed = 0;

    /* Every SMPC register is one byte wide; a word access is a refusal that
     * commits nothing (SF stays clear). */
    ok = smpc_read_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_SR, 2U,
                           VS_GUEST_FAULT_DATA_RANGE) &&
         smpc_write_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_COMREG, 2U,
                            UINT32_C(0x0002), VS_GUEST_FAULT_DATA_RANGE) &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, &value) && value == 0U;
    if (ok)
        checks[check_count++] = "wrong_width_refused";
    else
        passed = 0;

    /* An even address and a gap refuse both a read and a write. */
    ok = smpc_read_refused(instance, UINT32_C(0x20100022), 1U, VS_GUEST_FAULT_DATA_RANGE) &&
         smpc_write_refused(instance, UINT32_C(0x20100022), 1U, UINT32_C(0x01),
                            VS_GUEST_FAULT_DATA_RANGE);
    if (ok)
        checks[check_count++] = "even_address_refused";
    else
        passed = 0;
    ok = smpc_read_refused(instance, UINT32_C(0x20100010), 1U, VS_GUEST_FAULT_DATA_RANGE) &&
         smpc_write_refused(instance, UINT32_C(0x20100010), 1U, UINT32_C(0x01),
                            VS_GUEST_FAULT_DATA_RANGE);
    if (ok)
        checks[check_count++] = "gap_refused";
    else
        passed = 0;

    /* A span that starts in the window but leaves it is an address fault, not a
     * widened read. */
    ok = smpc_read_refused(instance, UINT32_C(0x2010007F), 2U, VS_GUEST_FAULT_DATA_RANGE);
    if (ok)
        checks[check_count++] = "crossing_window_refused";
    else
        passed = 0;

    /* The modelled-offset predicate accepts only the documented byte offsets. */
    ok = vs_smpc_modelled_offset(VS_SMPC_COMREG) &&
         vs_smpc_modelled_offset(VS_SMPC_SR) &&
         vs_smpc_modelled_offset(VS_SMPC_SF) &&
         vs_smpc_modelled_offset(VS_SMPC_IREG0) &&
         vs_smpc_modelled_offset(VS_SMPC_OREG31) &&
         vs_smpc_modelled_offset(VS_SMPC_PDR1) &&
         !vs_smpc_modelled_offset(UINT32_C(0x20)) &&
         !vs_smpc_modelled_offset(UINT32_C(0x22)) &&
         !vs_smpc_modelled_offset(UINT32_C(0x62));
    if (ok)
        checks[check_count++] = "modelled_offset_predicate";
    else
        passed = 0;

    /* MSHON 0x00 is also the reset value of OREG31, so SF busy -> clear is the
     * discriminating assertion for the handshake. */
    ok = smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_COMREG, UINT32_C(0x00)) &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, &value) && value == UINT32_C(1) &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_OREG31, &value) && value == UINT32_C(0);
    if (ok)
        ok = smpc_write_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_COMREG, 1U,
                                UINT32_C(0x02), VS_GUEST_FAULT_DATA_RANGE) &&
             smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, &value) && value == UINT32_C(1);
    if (ok)
        ok = vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK &&
             result.fault_kind == VS_GUEST_FAULT_NONE &&
             smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, &value) && value == UINT32_C(1);
    if (ok)
        ok = vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK &&
             result.fault_kind == VS_GUEST_FAULT_NONE &&
             smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, &value) && value == UINT32_C(0) &&
             smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_OREG31, &value) && value == UINT32_C(0x00);
    if (ok)
        checks[check_count++] = "comreg_issue_completes";
    else
        passed = 0;

    /* SYSRES 0x0D and any other unmodelled code are typed refusals that leave
     * SF, OREG31 and the command state unchanged. */
    ok = smpc_write_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_COMREG, 1U, UINT32_C(0x0d),
                            VS_GUEST_FAULT_DATA_RANGE) &&
         smpc_write_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_COMREG, 1U, UINT32_C(0x7f),
                            VS_GUEST_FAULT_DATA_RANGE) &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, &value) && value == UINT32_C(0) &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_OREG31, &value) && value == UINT32_C(0x00);
    if (ok)
        checks[check_count++] = "unknown_command_refused";
    else
        passed = 0;

    /* The cache-through alias shares one engine: an alias COMREG write is
     * accepted, SF is visible through both addresses and completion writes the
     * shared OREG31. */
    ok = smpc_write_byte(instance, UINT32_C(0x0010001f), UINT32_C(0x02)) &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, &value) && value == UINT32_C(1) &&
         smpc_read_byte(instance, UINT32_C(0x00100063), &value) && value == UINT32_C(1) &&
         vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK &&
         result.fault_kind == VS_GUEST_FAULT_NONE &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, &value) && value == UINT32_C(1) &&
         vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK &&
         result.fault_kind == VS_GUEST_FAULT_NONE &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, &value) && value == UINT32_C(0) &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_OREG31, &value) && value == UINT32_C(0x02) &&
         smpc_read_byte(instance, UINT32_C(0x0010005f), &value) && value == UINT32_C(0x02);
    if (ok)
        checks[check_count++] = "alias_shares_state";
    else
        passed = 0;

    /* SF accepts only 01H and reflects bit 0; PDR1 round-trips. */
    ok = smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, UINT32_C(0x01)) &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, &value) && value == UINT32_C(1) &&
         smpc_write_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, 1U, UINT32_C(0x02),
                            VS_GUEST_FAULT_DATA_RANGE) &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, &value) && value == UINT32_C(1) &&
         smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_PDR1, UINT32_C(0xa5)) &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_PDR1, &value) && value == UINT32_C(0xa5);
    if (ok)
        checks[check_count++] = "sf_pdr_roundtrip";
    else
        passed = 0;

    /* ---- The eleven named commands answer with their documented effects ---- */
    ok = vs_retail_reset(instance) == VS_OK;

    /* MSHON and NMIREQ acknowledge with OREG31 only: neither invents a status
     * or device effect, so OREG0-30 stay at their reset zero. */
    if (ok) {
        for (index = 0U; ok && index < 31U; ++index)
            ok = smpc_read_byte(instance,
                                VS_SMPC_REG_BASE + VS_SMPC_OREG0 + 2U * index, &value) &&
                 value == 0U;
        ok = ok && smpc_command_answers(instance, UINT8_C(0x00), 0U, 0U);
        for (index = 0U; ok && index < 31U; ++index)
            ok = smpc_read_byte(instance,
                                VS_SMPC_REG_BASE + VS_SMPC_OREG0 + 2U * index, &value) &&
                 value == 0U;
        ok = ok && smpc_command_answers(instance, UINT8_C(0x18), 0U, 0U);
        for (index = 0U; ok && index < 31U; ++index)
            ok = smpc_read_byte(instance,
                                VS_SMPC_REG_BASE + VS_SMPC_OREG0 + 2U * index, &value) &&
                 value == 0U;
    }
    if (ok)
        checks[check_count++] = "parameterless_oreg_payload";
    else
        passed = 0;

    ok = smpc_command_answers(instance, UINT8_C(0x00), 0U, 0U);
    if (ok)
        checks[check_count++] = "command_mshon";
    else
        passed = 0;
    ok = smpc_command_answers(instance, UINT8_C(0x02), 0U, 0U);
    if (ok)
        checks[check_count++] = "command_sshon";
    else
        passed = 0;
    ok = smpc_command_answers(instance, UINT8_C(0x03), 0U, 0U);
    if (ok)
        checks[check_count++] = "command_sshoff";
    else
        passed = 0;
    /* OREG10 carries the sound-reset status byte (0x35 is OREG10). */
    ok = smpc_command_answers(instance, UINT8_C(0x06), UINT32_C(0x35), UINT32_C(0x37));
    if (ok)
        checks[check_count++] = "command_sndon";
    else
        passed = 0;
    ok = smpc_command_answers(instance, UINT8_C(0x07), UINT32_C(0x35), UINT32_C(0x36));
    if (ok)
        checks[check_count++] = "command_sndoff";
    else
        passed = 0;
    /* OREG11 carries the CD-reset status byte (0x37 is OREG11). */
    ok = smpc_command_answers(instance, UINT8_C(0x08), UINT32_C(0x37), UINT32_C(0x40));
    if (ok)
        checks[check_count++] = "command_cdon";
    else
        passed = 0;
    ok = smpc_command_answers(instance, UINT8_C(0x09), UINT32_C(0x37), UINT32_C(0x00));
    if (ok)
        checks[check_count++] = "command_cdoff";
    else
        passed = 0;
    /* INTBACK parameters are written here so the same case stays valid once
     * Task 2 validates them; Task 1 asserts the code answer only. */
    ok = smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_IREG0, UINT32_C(0x01)) &&
         smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_IREG1, UINT32_C(0x40)) &&
         smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_IREG2, UINT32_C(0xf0)) &&
         smpc_command_answers(instance, UINT8_C(0x10), 0U, 0U);
    if (ok)
        checks[check_count++] = "command_intback";
    else
        passed = 0;
    ok = smpc_command_answers(instance, UINT8_C(0x18), 0U, 0U);
    if (ok)
        checks[check_count++] = "command_nmireq";
    else
        passed = 0;
    ok = smpc_command_answers(instance, UINT8_C(0x19), 0U, 0U);
    if (ok)
        checks[check_count++] = "command_resenab";
    else
        passed = 0;
    ok = smpc_command_answers(instance, UINT8_C(0x1a), 0U, 0U);
    if (ok)
        checks[check_count++] = "command_resdisa";
    else
        passed = 0;

    /* A second COMREG write while the first command is busy is a typed refusal
     * that changes nothing, and the first command still completes. */
    ok = smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_COMREG, UINT32_C(0x00)) &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, &value) && value == UINT32_C(1) &&
         smpc_write_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_COMREG, 1U, UINT32_C(0x02),
                            VS_GUEST_FAULT_DATA_RANGE) &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, &value) && value == UINT32_C(1) &&
         vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK &&
         result.fault_kind == VS_GUEST_FAULT_NONE &&
         vs_instance_advance(instance, UINT64_C(1), &result) == VS_OK &&
         result.fault_kind == VS_GUEST_FAULT_NONE &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, &value) && value == UINT32_C(0) &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_OREG31, &value) && value == UINT32_C(0x00);
    if (ok)
        checks[check_count++] = "busy_comreg_refused";
    else
        passed = 0;

    /* The four paired commands update their model flag as documented; the flag
     * has no OREG bit of its own, so it is asserted on the pure model. */
    {
        vs_smpc model;

        vs_smpc_reset(&model);
        ok = vs_smpc_write(&model, VS_SMPC_REG_BASE + VS_SMPC_COMREG, 1U, UINT8_C(0x02), UINT64_C(0), NULL) ==
                 VS_GUEST_FAULT_NONE &&
             vs_smpc_tick(&model, UINT64_C(1)) == 0 && model.slave_on == 1U &&
             vs_smpc_write(&model, VS_SMPC_REG_BASE + VS_SMPC_COMREG, 1U, UINT8_C(0x03), UINT64_C(2), NULL) ==
                 VS_GUEST_FAULT_NONE &&
             vs_smpc_tick(&model, UINT64_C(3)) == 0 && model.slave_on == 0U &&
             vs_smpc_write(&model, VS_SMPC_REG_BASE + VS_SMPC_COMREG, 1U, UINT8_C(0x19), UINT64_C(4), NULL) ==
                 VS_GUEST_FAULT_NONE &&
             vs_smpc_tick(&model, UINT64_C(5)) == 0 && model.reset_enable == 1U &&
             vs_smpc_write(&model, VS_SMPC_REG_BASE + VS_SMPC_COMREG, 1U, UINT8_C(0x1a), UINT64_C(6), NULL) ==
                 VS_GUEST_FAULT_NONE &&
             vs_smpc_tick(&model, UINT64_C(7)) == 0 && model.reset_enable == 0U &&
             vs_smpc_write(&model, VS_SMPC_REG_BASE + VS_SMPC_COMREG, 1U, UINT8_C(0x06), UINT64_C(8), NULL) ==
                 VS_GUEST_FAULT_NONE &&
             vs_smpc_tick(&model, UINT64_C(9)) == 0 && model.sndres == 1U &&
             model.oreg[10] == UINT8_C(0x37) &&
             vs_smpc_write(&model, VS_SMPC_REG_BASE + VS_SMPC_COMREG, 1U, UINT8_C(0x07), UINT64_C(10), NULL) ==
                 VS_GUEST_FAULT_NONE &&
             vs_smpc_tick(&model, UINT64_C(11)) == 0 && model.sndres == 0U &&
             model.oreg[10] == UINT8_C(0x36) &&
             vs_smpc_write(&model, VS_SMPC_REG_BASE + VS_SMPC_COMREG, 1U, UINT8_C(0x08), UINT64_C(12), NULL) ==
                 VS_GUEST_FAULT_NONE &&
             vs_smpc_tick(&model, UINT64_C(13)) == 0 && model.cdres == 1U &&
             model.oreg[11] == UINT8_C(0x40) &&
             vs_smpc_write(&model, VS_SMPC_REG_BASE + VS_SMPC_COMREG, 1U, UINT8_C(0x09), UINT64_C(14), NULL) ==
                 VS_GUEST_FAULT_NONE &&
             vs_smpc_tick(&model, UINT64_C(15)) == 0 && model.cdres == 0U &&
             model.oreg[11] == UINT8_C(0x00);
    }
    if (ok)
        checks[check_count++] = "command_state_flags";
    else
        passed = 0;

    /* ---- Typed reset states: derived from the SMPC flags, no execution ---- */
    /* A fresh reset leaves the master running and both the slave SH-2 and the
     * 68000 held. */
    ok = vs_retail_reset(instance) == VS_OK &&
         vs_retail_cpu_reset_states_get(instance, &states) == VS_OK &&
         states.master == VS_RETAIL_CPU_RUNNING &&
         states.slave == VS_RETAIL_CPU_HELD &&
         states.m68k == VS_RETAIL_CPU_HELD;
    if (ok)
        checks[check_count++] = "reset_states_default";
    else
        passed = 0;

    /* SNDOFF keeps the 68000 held and SNDON releases the typed state; both
     * acknowledge OREG31 and OREG10 with SF clear, and neither runs a 68000
     * instruction nor touches WorkRAM. */
    ok = vs_retail_reset(instance) == VS_OK &&
         reset_state_snapshot(instance, &before, before_ram) &&
         vs_retail_cpu_reset_states_get(instance, &states) == VS_OK &&
         states.m68k == VS_RETAIL_CPU_HELD &&
         smpc_command_answers(instance, UINT8_C(0x07), UINT32_C(0x35), UINT32_C(0x36)) &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, &value) && value == 0U &&
         vs_retail_cpu_reset_states_get(instance, &states) == VS_OK &&
         states.m68k == VS_RETAIL_CPU_HELD &&
         smpc_command_answers(instance, UINT8_C(0x06), UINT32_C(0x35), UINT32_C(0x37)) &&
         smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, &value) && value == 0U &&
         vs_retail_cpu_reset_states_get(instance, &states) == VS_OK &&
         states.m68k == VS_RETAIL_CPU_RUNNING &&
         reset_state_unchanged(instance, &before, before_ram);
    if (ok)
        checks[check_count++] = "snd_toggle_reset_state";
    else
        passed = 0;

    /* SSHON releases the slave SH-2 typed state and SSHOFF holds it again; the
     * master PC/SP and WorkRAM are identical, proving the slave did not run. */
    ok = vs_retail_reset(instance) == VS_OK &&
         reset_state_snapshot(instance, &before, before_ram) &&
         vs_retail_cpu_reset_states_get(instance, &states) == VS_OK &&
         states.slave == VS_RETAIL_CPU_HELD &&
         smpc_command_answers(instance, UINT8_C(0x02), 0U, 0U) &&
         vs_retail_cpu_reset_states_get(instance, &states) == VS_OK &&
         states.slave == VS_RETAIL_CPU_RUNNING &&
         smpc_command_answers(instance, UINT8_C(0x03), 0U, 0U) &&
         vs_retail_cpu_reset_states_get(instance, &states) == VS_OK &&
         states.slave == VS_RETAIL_CPU_HELD &&
         reset_state_unchanged(instance, &before, before_ram);
    if (ok)
        checks[check_count++] = "ssh_toggle_reset_state";
    else
        passed = 0;

    /* ---- INTBACK status, area, pad and SR layouts ---- */
    /* A fresh engine, then CDON so the status block reports the released CD
     * reset. PEN=0 (IREG1 0x00) selects the status page. */
    {
        uint32_t oreg[VS_SMPC_OREG_COUNT] = {0};

        ok = vs_retail_reset(instance) == VS_OK &&
             smpc_command_answers(instance, UINT8_C(0x08), UINT32_C(0x37),
                                  UINT32_C(0x40)) &&
             smpc_issue_intback(instance, UINT32_C(0x01), UINT32_C(0x00));
        for (index = 0U; ok && index < VS_SMPC_OREG_COUNT; ++index)
            ok = smpc_read_oreg(instance, (uint32_t)index, &oreg[index]);

        if (ok && oreg[9] == (uint32_t)VS_SMPC_AREA_EUROPE)
            checks[check_count++] = "intback_europe";
        else
            passed = 0;

        ok = ok && oreg[0] == UINT32_C(0x40) && oreg[1] == UINT32_C(0x19) &&
             oreg[2] == UINT32_C(0x95) && oreg[3] == UINT32_C(0x01) &&
             oreg[4] == UINT32_C(0x01) && oreg[5] == UINT32_C(0x00) &&
             oreg[6] == UINT32_C(0x00) && oreg[7] == UINT32_C(0x00) &&
             oreg[8] == UINT32_C(0x00) && oreg[10] == UINT32_C(0x36) &&
             oreg[11] == UINT32_C(0x40) && oreg[12] == UINT32_C(0x00) &&
             oreg[13] == UINT32_C(0x00) && oreg[14] == UINT32_C(0x00) &&
             oreg[15] == UINT32_C(0x00) && oreg[31] == (uint32_t)VS_SMPC_INTBACK_CODE;
        if (ok)
            checks[check_count++] = "intback_status";
        else
            passed = 0;

        ok = ok && smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SR, &value) &&
             value == (uint32_t)VS_SMPC_SR_STATUS;
        if (ok)
            checks[check_count++] = "intback_sr_status";
        else
            passed = 0;
    }

    /* P2MD 1 requests the empty port-2 byte; PEN stays 0. */
    {
        uint32_t oreg[VS_SMPC_OREG_COUNT] = {0};

        ok = smpc_issue_intback(instance, UINT32_C(0x01), UINT32_C(0x40));
        for (index = 0U; ok && index < VS_SMPC_OREG_COUNT; ++index)
            ok = smpc_read_oreg(instance, (uint32_t)index, &oreg[index]);
        ok = ok && oreg[16] == UINT32_C(0xf1) && oreg[17] == UINT32_C(0x02) &&
             oreg[18] == UINT32_C(0xff) && oreg[19] == UINT32_C(0xff) &&
             oreg[20] == UINT32_C(0xf0) && oreg[31] == (uint32_t)VS_SMPC_INTBACK_CODE;
        if (ok)
            checks[check_count++] = "intback_pad";
        else
            passed = 0;
    }

    /* PEN=1 selects the peripheral-control page: IREG1 0xCA yields SR 0xCC. */
    {
        uint32_t sr_value = 0U;

        ok = smpc_issue_intback(instance, UINT32_C(0x01), UINT32_C(0xca)) &&
             smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SR, &sr_value);
        ok = ok && sr_value == UINT32_C(0xcc) &&
             smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_OREG31, &value) &&
             value == (uint32_t)VS_SMPC_INTBACK_CODE;
        if (ok)
            checks[check_count++] = "intback_sr_peripheral";
        else
            passed = 0;
    }

    /* An invalid IREG0 (high bit set) or IREG2 (not 0xF0) refuses at COMREG
     * acceptance and leaves SF, OREG31 and the state unchanged. */
    {
        uint32_t before = 0U;
        uint32_t after = 0U;

        ok = smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_OREG31, &before) &&
             smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_IREG0, UINT32_C(0x02)) &&
             smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_IREG1, UINT32_C(0x00)) &&
             smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_IREG2,
                             (uint32_t)VS_SMPC_INTBACK_IREG2_REQUIRED) &&
             smpc_write_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_COMREG, 1U,
                                (uint32_t)VS_SMPC_INTBACK_CODE, VS_GUEST_FAULT_DATA_RANGE) &&
             smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, &value) &&
             value == UINT32_C(0) &&
             smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_IREG0, UINT32_C(0x00)) &&
             smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_IREG2, UINT32_C(0x00)) &&
             smpc_write_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_COMREG, 1U,
                                (uint32_t)VS_SMPC_INTBACK_CODE, VS_GUEST_FAULT_DATA_RANGE) &&
             smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, &value) &&
             value == UINT32_C(0) &&
             smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_OREG31, &after) &&
             after == before;
        if (ok)
            checks[check_count++] = "intback_bad_ireg_refused";
        else
            passed = 0;
    }

    /* SNDON sets OREG10 bit 0 and CDOFF clears OREG11; INTBACK reports both. */
    {
        uint32_t oreg[VS_SMPC_OREG_COUNT] = {0};

        ok = vs_retail_reset(instance) == VS_OK &&
             smpc_command_answers(instance, UINT8_C(0x06), UINT32_C(0x35),
                                  UINT32_C(0x37)) &&
             smpc_command_answers(instance, UINT8_C(0x09), UINT32_C(0x37),
                                  UINT32_C(0x00)) &&
             smpc_issue_intback(instance, UINT32_C(0x01), UINT32_C(0x00));
        for (index = 0U; ok && index < VS_SMPC_OREG_COUNT; ++index)
            ok = smpc_read_oreg(instance, (uint32_t)index, &oreg[index]);
        ok = ok && (oreg[10] & UINT32_C(1)) == UINT32_C(1) &&
             oreg[11] == UINT32_C(0x00) &&
             oreg[31] == (uint32_t)VS_SMPC_INTBACK_CODE;
        if (ok)
            checks[check_count++] = "intback_after_sndon_cdoff";
        else
            passed = 0;
    }

    /* Status acquisition off (IREG0 bit 0 = 0) returns OREG0-15 all zero. */
    {
        uint32_t oreg[VS_SMPC_OREG_COUNT] = {0};

        ok = smpc_issue_intback(instance, UINT32_C(0x00), UINT32_C(0x00));
        for (index = 0U; ok && index < VS_SMPC_OREG_COUNT; ++index)
            ok = smpc_read_oreg(instance, (uint32_t)index, &oreg[index]);
        ok = ok && oreg[31] == (uint32_t)VS_SMPC_INTBACK_CODE;
        for (index = 0U; ok && index < 16U; ++index) ok = oreg[index] == UINT32_C(0);
        if (ok)
            checks[check_count++] = "intback_status_off";
        else
            passed = 0;
    }

    /* ---- Discovery: the SMPC access list and the command log ---- */
    {
        vs_retail_discovery_entry smpc_entries[VS_RETAIL_DISCOVERY_MAX];
        vs_retail_smpc_command_entry command_entries[VS_RETAIL_DISCOVERY_MAX];
        vs_onchip local;
        size_t smpc_count = 0U;
        size_t command_count = 0U;
        uint32_t cap_index;
        int filled = 1;
        int discovery_ok;

        ok = vs_retail_reset(instance) == VS_OK;
        vs_retail_discovery_enable(instance);

        /* An unmodelled SMPC offset is stubbed (read 0) and recorded. */
        value = PROBE_SCU_SENTINEL;
        discovery_ok = ok &&
            vs_core_read(instance, UINT32_C(0x20100010), 1U, &value) &&
            value == UINT32_C(0) &&
            vs_retail_discovery_get_smpc(instance, smpc_entries,
                                         VS_RETAIL_DISCOVERY_MAX, &smpc_count) &&
            smpc_count == 1U &&
            smpc_entries[0].address == UINT32_C(0x20100010) &&
            smpc_entries[0].width == 1U && smpc_entries[0].write == 0U;
        if (discovery_ok)
            checks[check_count++] = "discovery_unmodelled_smpc_stubbed";
        else
            passed = 0;

        /* A read of write-only COMREG stays a typed refusal and is recorded. */
        discovery_ok =
            smpc_read_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_COMREG, 1U,
                              VS_GUEST_FAULT_DATA_RANGE) &&
            vs_retail_discovery_get_smpc(instance, smpc_entries,
                                         VS_RETAIL_DISCOVERY_MAX, &smpc_count) &&
            smpc_count == 2U;
        if (discovery_ok)
            checks[check_count++] = "discovery_modelled_refusal_recorded";
        else
            passed = 0;

        /* A wrong-width access to a modelled register stays a typed refusal. */
        discovery_ok =
            smpc_read_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_SR, 2U,
                              VS_GUEST_FAULT_DATA_RANGE) &&
            vs_retail_discovery_get_smpc(instance, smpc_entries,
                                         VS_RETAIL_DISCOVERY_MAX, &smpc_count) &&
            smpc_count == 3U;
        if (discovery_ok)
            checks[check_count++] = "discovery_wrong_width_refused";
        else
            passed = 0;

        /* An unknown command is logged while the write still refuses, and the
         * same command/IREG tuple twice appears once. */
        discovery_ok =
            smpc_write_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_COMREG, 1U,
                               UINT32_C(0x7f), VS_GUEST_FAULT_DATA_RANGE) &&
            smpc_write_refused(instance, VS_SMPC_REG_BASE + VS_SMPC_COMREG, 1U,
                               UINT32_C(0x7f), VS_GUEST_FAULT_DATA_RANGE) &&
            vs_retail_discovery_get_smpc_commands(instance, command_entries,
                                                  VS_RETAIL_DISCOVERY_MAX,
                                                  &command_count) &&
            command_count == 1U &&
            command_entries[0].command == UINT8_C(0x7f) &&
            command_entries[0].ireg[0] == UINT8_C(0) &&
            command_entries[0].ireg[VS_SMPC_IREG_COUNT - 1U] == UINT8_C(0);
        if (discovery_ok)
            checks[check_count++] = "discovery_command_log_dedup";
        else
            passed = 0;

        /* A distinct tuple appends; the 256-entry bound returns 1 for a known
         * tuple and 0 for the 257th distinct one. */
        (void)memset(&local, 0, sizeof local);
        for (cap_index = 0U; cap_index < VS_ONCHIP_DISCOVERY_MAX; ++cap_index) {
            uint8_t ireg[7] = {0};
            ireg[0] = (uint8_t)cap_index;
            ireg[1] = (uint8_t)(cap_index >> 8U);
            if (!vs_onchip_discovery_record_smpc_command(&local, UINT8_C(0x10),
                                                         ireg, UINT32_C(0),
                                                         UINT64_C(0))) {
                filled = 0;
                break;
            }
        }
        {
            const uint8_t known[7] = {0};
            const uint8_t fresh[7] = {0, 0, 0, 0, 0, 0, 1};

            discovery_ok = filled &&
                vs_onchip_discovery_record_smpc_command(&local, UINT8_C(0x10),
                                                        known, UINT32_C(0),
                                                        UINT64_C(0)) == 1 &&
                vs_onchip_discovery_record_smpc_command(&local, UINT8_C(0x10),
                                                        fresh, UINT32_C(0),
                                                        UINT64_C(0)) == 0;
        }
        if (discovery_ok)
            checks[check_count++] = "discovery_command_cap_256";
        else
            passed = 0;
    }

    /* ---- SCU internal source 7 delivery ---- */
    /* The authored image clears SR with LDC R0,SR at 0x100 (reset SR 0xF0
     * blocks level 8), NOPs at 0x102, loops at 0x104, and points the vector
     * 0x47 slot (0x11C) at a BRA -2 handler at 0x200. */
    {
        uint8_t *image = calloc(1U, VS_RETAIL_BIOS_CAPACITY);
        vs_advance_result advance = {0};
        vs_cpu_state state = {0};
        int delivery_ok;

        if (image == NULL) {
            (void)fprintf(stderr, "virtuasaturn-probe: out of memory\n");
            passed = 0;
        } else {
            image[2] = UINT8_C(0x01);
            image[4] = UINT8_C(0x06);
            image[6] = UINT8_C(0x20);
            image[0x100U] = UINT8_C(0x40);
            image[0x101U] = UINT8_C(0x0E);
            image[0x102U] = UINT8_C(0x00);
            image[0x103U] = UINT8_C(0x09);
            image[0x104U] = UINT8_C(0xAF);
            image[0x105U] = UINT8_C(0xFE);
            image[0x106U] = UINT8_C(0x00);
            image[0x107U] = UINT8_C(0x09);
            /* Vector 0x47 (0x11C) holds the handler address 0x00000200. */
            image[0x11EU] = UINT8_C(0x02);
            image[0x200U] = UINT8_C(0xAF);
            image[0x201U] = UINT8_C(0xFE);
            image[0x202U] = UINT8_C(0x00);
            image[0x203U] = UINT8_C(0x09);
            if (vs_retail_load_bios(instance, image, VS_RETAIL_BIOS_CAPACITY) != VS_OK ||
                vs_retail_reset(instance) != VS_OK) {
                (void)fprintf(stderr, "virtuasaturn-probe: could not load delivery image\n");
                passed = 0;
            } else {
                /* Unmasked: IMS 0xBF7F leaves bit 7 clear while bit 15 stays
                 * set and every reserved bit stays valid. INTBACK completes at
                 * the top of the second tick; LDC inhibits the next
                 * instruction, so the entry comes on the third tick with 0x104
                 * stacked. */
                delivery_ok =
                    vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_IMS, 4U,
                                  UINT32_C(0x0000BF7F)) &&
                    smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_IREG0, UINT32_C(0x01)) &&
                    smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_IREG1, UINT32_C(0xca)) &&
                    smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_IREG2,
                                    (uint32_t)VS_SMPC_INTBACK_IREG2_REQUIRED) &&
                    smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_COMREG,
                                    (uint32_t)VS_SMPC_INTBACK_CODE) &&
                    vs_instance_advance(instance, 3U, &advance) == VS_OK &&
                    advance.consumed_ticks == 3U &&
                    vs_retail_cpu_state_get(instance, &state) == VS_OK &&
                    state.pc == UINT32_C(0x200) &&
                    (state.sr & UINT32_C(0xF0)) == UINT32_C(0x80) &&
                    vs_core_read(instance, VS_SCU_REG_BASE + VS_SCU_IST, 4U, &value) &&
                    (value & (UINT32_C(1) << 7U)) == 0U &&
                    vs_core_read(instance, UINT32_C(0x06001FF8), 4U, &value) &&
                    value == UINT32_C(0x104);
                if (delivery_ok)
                    checks[check_count++] = "smpc_interrupt_unmasked";
                else
                    passed = 0;

                /* Masked: IMS 0xBFFF sets bit 7. The completion raises IST bit
                 * 7 but the CPU never enters; the third tick executes the loop
                 * BRA at 0x104, so PC rests on its delay slot 0x106 with SR I=0
                 * and the event still pending. */
                delivery_ok =
                    vs_retail_reset(instance) == VS_OK &&
                    vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_IMS, 4U,
                                  UINT32_C(0x0000BFFF)) &&
                    smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_IREG0, UINT32_C(0x01)) &&
                    smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_IREG1, UINT32_C(0xca)) &&
                    smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_IREG2,
                                    (uint32_t)VS_SMPC_INTBACK_IREG2_REQUIRED) &&
                    smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_COMREG,
                                    (uint32_t)VS_SMPC_INTBACK_CODE) &&
                    vs_instance_advance(instance, 3U, &advance) == VS_OK &&
                    advance.consumed_ticks == 3U &&
                    vs_retail_cpu_state_get(instance, &state) == VS_OK &&
                    state.pc == UINT32_C(0x106) &&
                    (state.sr & UINT32_C(0xF0)) == 0U &&
                    vs_core_read(instance, VS_SCU_REG_BASE + VS_SCU_IST, 4U, &value) &&
                    (value & (UINT32_C(1) << 7U)) != 0U;
                if (delivery_ok)
                    checks[check_count++] = "smpc_interrupt_masked";
                else
                    passed = 0;

                /* Unmask-after-completion: a completion that lands while IMS
                 * bit 7 is masked raises IST bit 7; the guest's later unmask
                 * must deliver it, not drop it. Two ticks complete the command
                 * and execute the NOP at 0x102, so the LDC inhibit has expired
                 * and 0x104 is the next instruction. The staged unmask applies
                 * at the third tick, which must enter the handler with 0x104
                 * stacked and clear the pending bit. */
                delivery_ok =
                    vs_retail_reset(instance) == VS_OK &&
                    vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_IMS, 4U,
                                  UINT32_C(0x0000BFFF)) &&
                    smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_IREG0, UINT32_C(0x01)) &&
                    smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_IREG1, UINT32_C(0xca)) &&
                    smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_IREG2,
                                    (uint32_t)VS_SMPC_INTBACK_IREG2_REQUIRED) &&
                    smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_COMREG,
                                    (uint32_t)VS_SMPC_INTBACK_CODE) &&
                    vs_instance_advance(instance, 2U, &advance) == VS_OK &&
                    advance.consumed_ticks == 2U &&
                    vs_core_read(instance, VS_SCU_REG_BASE + VS_SCU_IST, 4U, &value) &&
                    (value & (UINT32_C(1) << 7U)) != 0U &&
                    vs_core_write(instance, VS_SCU_REG_BASE + VS_SCU_IMS, 4U,
                                  UINT32_C(0x0000BF7F)) &&
                    vs_instance_advance(instance, 1U, &advance) == VS_OK &&
                    advance.consumed_ticks == 1U &&
                    vs_retail_cpu_state_get(instance, &state) == VS_OK &&
                    state.pc == UINT32_C(0x200) &&
                    (state.sr & UINT32_C(0xF0)) == UINT32_C(0x80) &&
                    vs_core_read(instance, VS_SCU_REG_BASE + VS_SCU_IST, 4U, &value) &&
                    (value & (UINT32_C(1) << 7U)) == 0U &&
                    vs_core_read(instance, UINT32_C(0x06001FF8), 4U, &value) &&
                    value == UINT32_C(0x104);
                if (delivery_ok)
                    checks[check_count++] = "smpc_interrupt_unmask_after_completion";
                else
                    passed = 0;
            }
            free(image);
        }
    }

    if (vs_scu_source_level(VS_SCU_SOURCE_SMPC) == UINT32_C(8) &&
        vs_scu_source_vector(VS_SCU_SOURCE_SMPC) == UINT32_C(0x47))
        checks[check_count++] = "smpc_interrupt_source7";
    else
        passed = 0;

    /* ---- A waiting retail CPU does not starve the SMPC completion tick ---- */
    /* The authored image's first instruction is SLEEP (0x001B, retail PROFILE6),
     * so cpus[0].waiting_for_interrupt is set and later ticks skip the CPU step.
     * SNDON (0x06) is non-INTBACK: no interrupt, so the only possible stop is the
     * waiting one, due at tick 1. Ignoring smpc.busy would stop at the end of
     * tick 0 with SF set, OREG31 0 and no effect; the guard instead lets tick 1
     * complete the command (SF clear, OREG31 = code, OREG10 = 0x37) before the
     * waiting stop. */
    {
        uint8_t *image = calloc(1U, VS_RETAIL_BIOS_CAPACITY);
        vs_advance_result advance = {0};
        vs_cpu_state state = {0};
        const uint64_t due_tick = UINT64_C(1);
        int waiting_ok;

        if (image == NULL) {
            (void)fprintf(stderr, "virtuasaturn-probe: out of memory\n");
            passed = 0;
        } else {
            /* Reset vector: PC 0x00000100, SP 0x06002000 (big-endian). */
            image[2] = UINT8_C(0x01);
            image[4] = UINT8_C(0x06);
            image[6] = UINT8_C(0x20);
            /* 0x100: SLEEP (0x001B); 0x102: BRA -2 (0xAFFE) plus NOP delay. */
            image[0x100U] = UINT8_C(0x00);
            image[0x101U] = UINT8_C(0x1B);
            image[0x102U] = UINT8_C(0xAF);
            image[0x103U] = UINT8_C(0xFE);
            image[0x104U] = UINT8_C(0x00);
            image[0x105U] = UINT8_C(0x09);
            if (vs_retail_load_bios(instance, image, VS_RETAIL_BIOS_CAPACITY) != VS_OK ||
                vs_retail_reset(instance) != VS_OK) {
                (void)fprintf(stderr, "virtuasaturn-probe: could not load sleep image\n");
                passed = 0;
            } else {
                waiting_ok =
                    smpc_write_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_COMREG,
                                    UINT8_C(0x06)) &&
                    smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, &value) &&
                    value == UINT32_C(1) &&
                    vs_instance_advance(instance, UINT64_C(3), &advance) == VS_OK &&
                    advance.fault_kind == VS_GUEST_FAULT_NONE &&
                    advance.stop_reason == VS_ADVANCE_STOP_WAITING_FOR_INTERRUPT &&
                    advance.total_ticks >= due_tick &&
                    advance.consumed_ticks >= UINT64_C(2) &&
                    vs_retail_cpu_state_get(instance, &state) == VS_OK &&
                    state.pc == UINT32_C(0x102) &&
                    smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_SF, &value) &&
                    value == UINT32_C(0) &&
                    smpc_read_byte(instance, VS_SMPC_REG_BASE + VS_SMPC_OREG31, &value) &&
                    value == UINT32_C(0x06) &&
                    smpc_read_byte(instance, VS_SMPC_REG_BASE + 0x35U, &value) &&
                    value == UINT32_C(0x37);
                if (waiting_ok)
                    checks[check_count++] = "smpc_waiting_cpu_completes";
                else
                    passed = 0;
            }
            free(image);
        }
    }

    (void)printf("{\"status\":\"%s\",\"cases\":[", passed ? "pass" : "fail");
    for (index = 0U; index < check_count; ++index) {
        if (index != 0U) (void)putchar(',');
        (void)printf("\"%s\"", checks[index]);
    }
    (void)printf("]}\n");

    (void)vs_instance_destroy(&instance);
    return passed && fflush(stdout) == 0 && ferror(stdout) == 0 ? 0 : 1;
}

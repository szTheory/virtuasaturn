# Phase 21: Non-control instructions - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in `21-CONTEXT.md` — this log preserves the alternatives considered.

**Date:** 2026-12-04
**Phase:** 21-Non-control instructions
**Areas discussed:** CPU state and status register, compound access and refusal atomicity, division oracle domain, oracle coverage and historical first-failure evidence

---

## CPU state and status register

| Option | Description | Selected |
|--------|-------------|----------|
| Separate T and implicit defaults | Keep T separate from SR and allow new register defaults to follow zeroed allocation without an explicit contract. | |
| Canonical SR and zero profile defaults | Use one SR value, initialize SR/GBR/VBR/MACH/MACL/PR to zero on reset/load, and label those values as software-profile policy. | ✓ |

**Selection:** `[--auto]` recommended default. There was no new owner answer; the existing milestone delegation authorizes reversible defaults.
**Notes:** Keep existing PC and R15 initialization. The defaults do not claim hardware power-on values.

---

## Compound access and refusal atomicity

| Option | Description | Selected |
|--------|-------------|----------|
| Mutate and roll back | Apply register, flag, and address updates as the instruction proceeds, then restore them if a later bus access fails. | |
| Stage then commit | Snapshot operands and commit candidate CPU effects only after all required accesses succeed. | ✓ |

**Selection:** `[--auto]` recommended default. There was no new owner answer; this follows the locked ISA-05 success criterion.
**Notes:** Keep guest access behind the existing core bus. Resolve same-register auto-update cases from the manual and pin them with vectors.

---

## Division oracle domain

| Option | Description | Selected |
|--------|-------------|----------|
| Arbitrary operands | Compare host signed divisions without restricting inputs. | |
| Defined-C vector set | Use fixed nonzero divisors, avoid `INT32_MIN / -1`, and include signed and boundary values. | ✓ |

**Selection:** `[--auto]` recommended default. There was no new owner answer; this makes the required host quotient comparison defined and reviewable.
**Notes:** Use manual-derived expectations for DIV1 step and flag behavior outside the direct quotient comparison.

---

## Oracle coverage and historical first-failure evidence

| Option | Description | Selected |
|--------|-------------|----------|
| Regenerate outcomes | Replace Phase 20's first-failure observations as newly executable forms change kernel outcomes. | |
| Preserve history, clear only outcome pin | Preserve the record and digest checks; set `outcome_pinned` to false in the first executable-form commit. | ✓ |

**Selection:** `[--auto]` recommended default. There was no new owner answer; the Phase 20 builder's documented trigger specifies this transition.
**Notes:** Keep original C kernels and host-sanitized expectations where they apply; use manual-derived vectors for compiler-unemitted forms. Keep new tests explicitly headless. Phase 22 closes the full ORC-03 coverage inventory.

---

## the agent's Discretion

- Internal helper names, case grouping, plan count and order, vector values within the stated division domain, and manual-vector file layout.
- Use defined C17 bit-vector arithmetic and preserve unchanged headless and size/time limits.

## Deferred Ideas

None.

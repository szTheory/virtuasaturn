# SH-2 address-error contract

This record pins the SH-2 address-error contract that Phase 53's oracle,
independent vectors and mutant ladder consume. It is pinned before any oracle
exists. Every claim carries a label: a primary-source fact, project model
policy, or an unobserved question.

## Label key

- **[S]** — explicit in the recorded primary scan, with the printed
  page/section cited. These are CPU manual facts, not observations of Saturn
  hardware.
- **[P]** — project model policy, settled for this project but not pinned by the
  recorded primary source.
- **[U]** — unknown or not observed; the model makes no claim.
- **[S]/[P]** — the rule is explicit in the primary source; the exact modeled
  form is project policy.

Citations are to the Renesas SH-2 hardware manual (HW) and the SH-1/SH-2/SH-DSP
software manual (SW): HW §4.1.3 pp.55-56, §4.3 pp.59-60, §4.5 Table 4.11
pp.62-64, Table 4.10 p.63, §4.8 p.65; SW §4.1.5 p.7, §6.50 p.120. Code anchors
are `src/sh2.c` (`sh2_enter_exception`) and `src/core.c`
(`vs_core_exception_frame`).

## Vectors and computed addresses

The vector table address is `VBR + 4 x vector` [S] (HW §4.1.3 pp.55-56).

| Fact | Value | Label | Citation |
|------|-------|-------|----------|
| Vector 9, CPU address error | `VBR + 4 x vector` computes to `VBR+0x24` | [S] | HW §4.1.3 pp.55-56 |
| Vector 10, DMA address error | `VBR + 4 x vector` computes to `VBR+0x28` | [S] | HW §4.1.3 pp.55-56 |
| Vector 10 delivery | unrouted and unobserved; the model does not deliver it | [U] | — |

## Saved PC

| Fault | Saved PC | Label | Citation |
|-------|----------|-------|----------|
| Faulting data access | the faulting instruction address (the instruction after the last executed one) | [S]/[P] | HW §4.5 Table 4.11 pp.62-64 |
| Faulting fetch | the faulting fetch address | [S]/[P] | HW §4.5 Table 4.11 pp.62-64 |
| Fault in a delay slot | the latched branch target | [S]/[P] | HW §4.5 Table 4.11 pp.62-64; SW §4.1.5 p.7 |

The saved PC is the faulting instruction address for a faulting data access, the
faulting fetch address for a faulting fetch, and the latched branch target for a
delay-slot fault.

## Stack frame

The exception frame stores SR at `SP-4` and PC at `SP-8`; the final SP is
`SP-8`; the modeled write order is SR-then-PC; the handler is read from
`VBR+0x24` for vector 9. Entry validates the vector and both stack writes before
publishing the frame.

| Fact | Value | Label | Citation |
|------|-------|-------|----------|
| Frame layout | SR at SP-4, PC at SP-8, final SP = SP-8 | [S]/[P] | HW §4.5 Table 4.11 pp.62-64 |
| Write order | SR-then-PC | [P] | `src/core.c` `vs_core_exception_frame` |
| Handler read | `VBR+0x24` for vector 9 | [S]/[P] | HW §4.1.3 pp.55-56 |

## Delay-slot rule

No address error is accepted between a delayed branch and its slot [S] (HW
Table 4.10 p.63). A fault in the slot saves the latched branch target.

## Exception-entry SR policy

The S=1 / T=0 policy applies only on address-error entry: entry saves SR as-is,
sets S=1, clears T and leaves IMASK unchanged [P]. The shared entry primitive
does not modify SR. Illegal, slot-illegal and TRAPA leave SR unchanged;
interrupt entry still sets the SR I field to the accepted level, as
`sh2_enter_interrupt_common` does and `docs/api-contract.md` documents. The
address-error S=1 / T=0 transform must not be applied to any of these paths.
IMASK is model policy where the recorded primary source is not pinned.

## Failing-access policy

A faulting access never commits: the destination register and memory are
unchanged, and the handler resumes from the faulting instruction [P].

One synthetic dispatch tick is consumed per attempted instruction [P]. This is a
project accounting unit, not an SH-2 cycle or Saturn timing claim.

## Unobserved

| Question | Label |
|----------|-------|
| DMA address-error delivery (vector 10) | [U] |
| Hardware timing of address-error entry | [U] |
| SH7095 versus SH7604 differences | [U] |
| Slot rule after a not-taken BF/S or BT/S | [U] |

## Profile-10 boundary

Profile 10 is an append-only identity built on profile 9 and inherits profile 9
through the shared predicates. The exact-equality sprite query stays profile 8
and the exact-equality command query stays profile 9; both refuse profile 10.
Profile 10 is admitted to `--frame` and routes vector 9 to `VBR+0x24`; profile
10 stays out of the libretro selector. Vector 10 (DMA address error) stays
recorded and unrouted. Profiles 1-7 keep their recorded preservation digest;
profiles 8-9 keep their exact-field contract assertions; all of profiles 1-9
keep their terminal-fault behavior, as Phase 53 implements.

## Profile-11 boundary

Profile 11 is an append-only identity built on profile 10 and inherits profile
10 through the shared predicates. The exact-equality sprite query stays profile
8 and the exact-equality command query stays profile 9; both refuse profile 11.
Profile 11 is admitted to `--frame` and inherits the profile-10 vector-9
delivery to `VBR+0x24`; profile 11 is selectable through the core option. Profiles 10
and 11 route the four data and fetch alignment and range kinds to the vector-9
handler. Vector 10 (DMA address error) stays recorded and unrouted. Profiles
1-7 keep their recorded preservation digest; profiles 8-10 keep their
exact-field contract assertions; all of profiles 1-9 keep their terminal-fault
behavior.

## Profile-12 boundary

Profile 12 is an append-only identity built on profile 11 and inherits profile
11 through the shared predicates. It inherits the profile-10 vector-9 delivery to
`VBR+0x24`, so profiles 10, 11 and 12 route the four data and fetch alignment and
range kinds to the vector-9 handler. The sprite query now answers profiles 8 and
12 and the command query answers profiles 9 and 12, while profile 11 remains
refused by both. Profile 12 is admitted to `--frame` and is selectable through
the core option as the exact value `12`, with a profile-5 fallback. Profiles 1-7 keep their recorded preservation digest,
profiles 8-11 keep their exact-field contract assertions, and profiles 1-9 keep
their terminal-fault behavior while profiles 10, 11 and 12 route the four data
and fetch alignment and range kinds to the vector-9 handler.


# v1.8 Route E — boundary and strategic alternatives

**Prepared:** 2026-12-10 | **Basis:** repo at `48c2191`, v1.7 archived; read-only; no build, test, app, fetch, source edit or commit. Labels: [S] primary-source fact as recorded in project research, [O] repo observation, [I] inference/recommendation, [U] unknown. Ratings 1-5, risk 5 = highest.

## 1. Carried debt and hygiene

What is genuinely owed before a new route starts — and what is not:

| Item | State [O] | Owed before v1.8? |
|---|---|---|
| Unpushed work | 142 commits ahead of `origin/main`; last owner-approved push `34ae71f` (docs-only). All v1.6/v1.7 source exists only locally. | **Yes — owner decision.** Not a code blocker, but a single-disk risk. Ask once before planning. |
| Doc truth-up | `STATE.md:51` still says 58 tests and "planning v1.7"; `README.md:23` says 57; the v1.7 audit/retrospective and `docs/qualification.md:2628` say 61. `docs/qualification.md` still says `--profile 6\|7` vs the CLI's 5/6/7. | **Yes — cheap.** A new baseline must not inherit false counts. |
| Sanitizer load sensitivity | Pre-existing `original_graphics_game_contract` 10 s child deadline; full headless sanitizer ctest 50.9–53.0 s of the 58 s canonical deadline (~5 s headroom). | **Yes — isolate or record.** Any route adding sanitizer work risks the canonical run. Do not raise the bound. |
| Installed budget | 221,037 of 262,144 B; 41,107 B free; **1,107 B slack** against the 40,000 B guard. The profile-8 fixture (1,612 B) would be 505 B short. | **Yes — plan before any installed fixture.** v1.7 de-scoped that branch; v1.8 must not assume it fits. |
| Builder budget | `build_sh2_tracer.py` 51,459 B against a 65,536 B file cap, but the gate asserts <=55,000 B — **effective slack 3,541 B**. | **Yes — use the kernels builder or a new script** for a new guest fixture. |
| Build tree | `build/` ~2.2 GB. | **Prune at closeout**, not a v1.8 blocker. |
| Accepted residuals | WR-01 (native authority), WARNING-1 (non-UNIX registration), PRISA asymmetry, y>255 clip branch, U-37-01 temp files, G-1 CRAM-half mutant, stale `720cf3c` label. | **No — keep with triggers.** Do not re-litigate. |
| v1.7 security/Nyquist | Per-phase audits ran; audit status is `tech_debt` only for the items above. | **No invented debt.** v1.6 debt was closed in Phase 32. |

[I] The honest hygiene bill is small: one owner push decision, a short doc truth-up, one sanitizer isolation record, and a budget plan. Everything else is accepted with a trigger. Do not let "debt" become a reason to skip a strategic decision.

## 2. Boot/media Tier 0

A lawful, firmware-free slice could be: an authored disc image (project-owned sectors and header), a host-supplied sector source, a minimal boot state machine that reads sector 0, validates an authored area/ID record, selects an area, loads a first-read program, and jumps to it. No Sega bytes ship. [I]

**Could prove:** the machine can go media → boot-shaped transition → guest execution instead of direct RAM injection; area selection is explicit and falsifiable; the existing bounded media request/supply/read path can feed a loader; the public profile can report a boot route other than "unqualified" (`src/core.c:728`; `src/headless.c:128-137`).

**Could not prove:** retail compatibility; firmware/IPL behavior; Sega's security-ring or IP.BIN semantics; the CD-block wire protocol; copy protection; multi-region real behavior; or that any unmodified Saturn disc runs. An HLE boot is our model of a boot, not Sega's boot. [S/I: the Sega bulletin describes system-ID/security/area checks; the project has no firmware oracle (`STACK.md:47`).]

**Rights exposure:** high. IP.BIN carries Sega security/area bytes; even an authored header must not copy them. Area symbols J/T/U/E are documented; the security code is not. An "open HLE boot" is the only lawful direction, and it must be labeled model policy, not compatibility. [S/I]

**Oracle:** weak. No firmware to compare against, no retail disc, and other emulators are non-authoritative cross-checks only. The oracle is the project's own literal expectations for sector reads and boot-state transitions — weaker than the VDP1 manual tables that anchor the graphics routes. [I]

**Cost:** a new CD-shaped device or host sector path, boot state machine, area logic, disc builder, guest, oracle and tests. Compare v1.6 (4 phases/10 plans) and v1.7 (6/15): 4–6 phases, high scope risk, and it touches the most rights-exposed surface. [I]

## 3. LibFuturo adapter spike

**What it would prove:** at a pinned public revision (`c5d5304`, `docs/libfuturo-fit.md:5-9`), the shared contract can express a VirtuaSaturn-shaped core (or vice versa): ownership, refusal, size, lifecycle, build/link, and the four recorded gaps (RGB555, Saturn tick, richer input, multi-span media). On libfuturo's public `synthetic-v1` fixture (generated 2×2 GRAY8, one mask, generated media), it proves the adapter shape with no protected assets. [S/I: `LENS-LIBFUTURO.md:31-36`]

**What it would not prove:** play, hardware timing, BIOS/disc, performance, rights, cross-host behavior, or that a Saturn profile exists. LibFuturo has no Saturn profile; the adapter is a contract probe, not a product route. [S/I]

**Cost:** 1–2 phases, timeboxed, build-local. Source-level dependency; no stable ABI on either side, so both rebuild together; optional cores compile in. Keep it out of `COPY_MANIFEST` and the installed payload, or it consumes the 1,107 B slack. LibFuturo is Apache-2.0 per the pinned source; VirtuaSaturn's own license/publication remains undecided. [S/I]

**Owner decision needed:** integration direction (VirtuaSaturn as a LibFuturo core vs LibFuturo as a backend) and licensing/publication posture. Without that, the spike is busywork. [I]

## 4. Host breadth / performance baseline

**A second host would establish:** the portability claim the project currently only asserts. Observed today: Darwin 25.6.0/arm64, AppleClang 21.0.0.21000101, Unix Makefiles only; Linux/Windows/Ninja/Xcode are explicitly untested (`docs/qualification.md:73-76`). It would also exercise WARNING-1 (non-UNIX test registration) and give a second platform for the two-process determinism replay. [O/I]

**A benchmark would establish:** a named correct-workload baseline for later optimization. The project has check durations and a five-guest throughput parity record, explicitly not benchmarks (`docs/qualification.md:568,721,1083`). [O]

**Cost / premature?** A second host needs owner-provided hardware or hosted CI — an explicit stop and the recorded trigger. Hosted CI is not authorized; a local Linux environment would still be owner-provided. The benchmark is cheaper (~1 phase) but premature: there is no real-time target, no host admission for profiles 6–8, and no optimization on the roadmap. AUTONOMY says measure before optimizing, not before deciding what to build. [I]

## 5. The "cannot run ordinary Saturn software" objection

**At full strength:** after eight milestones and 7,909 lines, the machine cannot boot, cannot read a retail disc, has no 68000, no cycle timing, no firmware and no retail media. Every recent milestone ends in a headless byte array or a PPM; profile 8 is not even host-admitted. The project is a very well-tested model of fragments of a console that no ordinary Saturn program can use. [I]

**Honest assessment:** the objection is substantially true, and v1.8 cannot refute it lawfully. Retail boot, firmware, retail media and hardware are explicit owner stops; the only lawful direction is an authored, firmware-free boot path that still would not run ordinary software. A v1.8 boot slice would reduce the objection's force by demonstrating a boot-shaped path, but it would not answer it. [I]

**Recommendation:** do not claim to answer it. Either take the first honest step (Tier 0 authored boot, explicitly labeled model policy) if the owner wants the boot story, or continue the graphics/observability ladder and state plainly that the objection is answered only by an owner decision on rights/hardware/authority. The worst outcome is another graphics slice that implies compatibility progress without changing the boot story. [I]

## 6. Ranking

| Alternative | Value | Verifiability | Risk | Verdict |
|---|---|---|---|---|
| **None-of-the-above** — another graphics/observability slice (command-list control + 8bpp if pinned, or NBG1 + comparator; the v1.7 deferrals) | 3 | 4 | 3 | **Default.** Best oracle and lowest rights exposure; advances the machine; does not answer the objection. |
| **Host breadth + performance baseline** | 3 | 3 | 3 | Higher merit than LibFuturo, but blocked on an owner-provided host or hosted-CI authority. Defer. |
| **LibFuturo adapter spike** | 2 | 3 | 2 | Cheapest actionable alternative if the owner picks an integration direction; proves contract shape only. Optional sidecar, not a milestone. |
| **Boot/media Tier 0** | 2 | 2 | 4 | Only route that confronts the objection; weakest oracle and highest rights exposure; needs an owner boot/HLE call. Defer unless the owner asks for it. |

[I] No strategic alternative clearly outranks another graphics slice on current evidence. Boot Tier 0 is the only one with a strategic claim, and it loses on verifiability and rights. LibFuturo is cheap but low-value without an owner direction. Host breadth is real but blocked. The default is defensible; the decision that matters is the owner's, not the research's.

## 7. Strongest case against

[I] v1.8 should just be another graphics slice. It is the only route with an independent literal oracle and low rights exposure; the alternatives are weaker on exactly the axis this project exists to protect. Boot Tier 0 would produce "our authored disc boots in our model" — less falsifiable than a priority comparator and more likely to be mistaken for compatibility. The LibFuturo spike proves an adapter shape, not a machine; without an owner integration direction it is busywork that creates a dependency surface and pressures the installed payload. Host breadth is blocked on an owner-provided host, and hosted CI is a stop. The "ordinary software" objection is an authority/rights problem, not an engineering one; a milestone cannot answer it, and pretending otherwise is the same overclaim the project has avoided for eight milestones. The rolling priorities already put command-list control + 8bpp (or NBG1 + comparator) in the near slot at 3/4/3, and v1.7 deliberately cut command-list to v1.8. Do the verified, reversible thing.

## 8. What would have to be true

One of these would make an alternative clearly right:

- **Boot Tier 0:** the owner explicitly wants the boot story, decides the authored area/ID policy, confirms no Sega bytes ship, and accepts "model policy, not retail compatibility"; the slice is bounded to a host sector source + minimal boot state machine, not a full SH-1 CD block; and an independent oracle (literal sector reads, boot-state transitions, a second authored disc) can falsify it.
- **Host breadth:** the owner provides a second host (or authorizes hosted CI), making portability a demonstrable property and closing WARNING-1.
- **LibFuturo:** the owner chooses an integration direction and licensing posture, and the spike stays build-local with no vendoring and no installed payload.
- **None-of-the-above:** the default holds unless one of the above fires; if installed slack recovers above 40,000 B, the full observability/installed route also becomes viable.
- **Any route:** the push decision, doc truth-up, sanitizer isolation and budget plan in §1 are settled first.

## Provenance

Read-only at `48c2191`: `.planning/{PROJECT.md,AUTONOMY.md,STATE.md,ROADMAP.md,RETROSPECTIVE.md}`, `.planning/milestones/v1.7-MILESTONE-AUDIT.md`, `.planning/wiki/{rolling-priorities,emulator-lessons-2026-12}.md`, `.planning/research/v1.7-scope/{SUMMARY,ROUTE-E-DEFERRED}.md` and `advice/LENS-LIBFUTURO.md`, `.planning/research/v1.6-scope/{ROUTE-COMPARISON,ROADMAP-HORIZONS}.md`, `.planning/research/STACK.md`, `.planning/bootstrap/EMULATOR-DNA.md`, `docs/{qualification,api-contract,libfuturo-fit}.md`, `src/{core.c,headless.c}`, `scripts/check.py`, `include/virtuasaturn/core.h`, `git log/status`. No build, test, app, hardware, protected asset or external fetch ran. Confidence HIGH for repo observations; MEDIUM for route judgments.

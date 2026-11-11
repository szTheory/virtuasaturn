---
phase: 14-installed-and-background-host-qualification
fixed_at: 2026-11-11T07:38:32Z
review_path: .planning/phases/14-installed-and-background-host-qualification/14-REVIEW.md
iteration: 1
findings_in_scope: 2
fixed: 2
skipped: 0
status: awaiting_rereview
---

# Phase 14: Code Review Fix Report

**Summary:** PNG validation is implemented and verified offline. The obsolete
canonical pair is marked historical; final current-source qualification remains
pending. No native application, installed setup or canonical command ran here.

## Fixed Issues

### WR-01: Capture validation accepts non-PNG bytes as PNG evidence

**Status:** fixed: requires human verification (validator logic; independent
focused review remains).
**Files modified:** `tests/installed_consumer.py`, `tests/qualification_evidence_contract.py`
**Commit:** `2dc1191`
**Applied fix:** Validate signature, bounded chunk lengths, names/reserved bit,
CRCs, first/unique IHDR, supported RGB/RGBA8 noninterlaced format, palette/data
ordering, consecutive IDAT, exact zlib end/output and scanline filter bytes,
and final empty IEND with no trailing bytes. Unknown critical chunks fail.
Decoded output is processed in at most 65536-byte blocks; no complete decoded
bitmap is allocated. Existing 2 MiB encoded-file and 1600×1120 image bounds stay
unchanged. Captures bind to native observations initial=0, win=7, replay=9,
fault=10, legacy-initial=11, after the existing byte-count/digest checks.

The baseline now contains valid synthetic PNGs explicitly limited to validator
controls. Corruptions update both capture/report digests so the intended PNG or
dimension predicate must reject. Controls cover truncated chunks/zlib, bad CRC,
wrong dimensions, missing IEND, trailing data, excess/short decoded output,
invalid filter, oversized header, unknown critical chunk, duplicate IHDR,
missing/discontinuous IDAT, appended zlib stream, each checkpoint's dimension
binding, and valid recovery. No synthetic record qualifies native execution.

## Skipped / Prepared Issues

### CR-01: Phase 14 report claims an obsolete canonical pair is current

**File:** `docs/qualification.md:653`
**Status:** prepared; pending final canonical pair, not resolved.
**Interim commit:** `8b8e547`
**Original issue:** The old native/sanitizer pair was described as current after
the schema-3 ready-status/shell source change.
**Applied preparation:** Marked identities, counts, timings and runtime claims
historical through `789ec1d`, identified the later `2db32b2` source delta, and
stated final current-source native/sanitizer qualification is pending. Retained
the historical measurements and distinguished the schema-3 prerequisite smoke.
**Remaining action:** Root renews the changed validator/preflight source bindings,
then the next approved executor task runs the final pair within existing limits,
updates final evidence/docs and requests focused rereview. This task does not
authorize or perform that pair.

## Verification

All checks ran in the **main checkout**, using the existing
`build/graphics-headless` configuration (`VS_ENABLE_APPKIT=OFF`);
`workflow.use_worktrees=false`, so no worktree or recovery sentinel was created.

- Reread both modified Python sections and qualification delta; Python AST parse
  and `git diff --check` passed.
- Inspected `ctest --test-dir build/graphics-headless --fixture-exclude-any '.*'
  -R '^qualification_evidence_contract$' -N -V`: exactly the offline validator,
  zero inserted fixtures. The same selection with `--output-on-failure` passed
  in 0.78 seconds (nine offline methods, including all PNG controls).
- Read-only structural/dimension validation accepted all five retained schema-3
  smoke PNGs. This checks existing artifacts only; no renewed runtime acceptance.
- Inventory remains 194458 bytes, largest copied file 49491, under unchanged
  196608/65536 caps. The changed parent validator is not copied; its source is
  56389 bytes. No dependency, deadline, copied payload or native source changed.
- Native smoke, wrapper and installed validator still require schema 3.
  Owner/invocation/source/package identity predicates were left intact.

The first offline run failed early at an existing `copy_changed` guard. A traced
single-method diagnostic reproduced the cause **before leaf reads**: an ancestor
was the shared system temporary directory, not the reported admission file.
Pre/open device=16777229, inode=423009 and mode=16832 were identical; size changed
3268416→3268448 and mtime/ctime changed
1794382627158314376→1794382627158633000 ns. Open and rejection-time descriptor/path
stats matched the latter values; zero leaf bytes had been read. A separate stat
identified that inode as the shared temporary root. Offline test trees now use
the build directory as their owned temporary parent; the protected reader and
all metadata comparisons remain unchanged. The bounded offline retry passed.

Two commits exist: one interim documentation correction and one completed
validator fix. This report is intentionally uncommitted for the orchestrator;
the pre-existing UI review was untouched.

## Final root verification

Both review findings are now addressed in current source/evidence. Current native/sanitizer canonical runs passed 25.302024/55.041404 seconds, with 31 tests/no failures/skips each; stored owner/invocation/source/package/capture revalidation passed. Qualification now distinguishes the historical pair and binds the final schema 3 source and actual reports. No runtime was repeated for prose edits. Independent focused re-review remains, rather than human verification.

## Final integration clarification and retained evidence

Integration review found no broken connection and all five flows complete. Its narrow SMPC comments now explicitly name profiles 3/4; removing comments leaves C tokens unchanged. Final native/sanitizer qualification rebinds the public header and current source at 37.726056/50.373188 seconds, all 31 tests/no failures/skips per mode; installed 15.532012/20.782804. The first rebuilt sanitizer attempt timed out without a recorded test failure; diagnosis and one same-source bounded retest are retained in qualification.md. Current exact source/package/ownership/schema 3/PNG validation passed. [Portable observations](../../milestones/v1.2-evidence/README.md) retain normalized records and exact project-only captures. Earlier numeric acceptance rows are historical observations; the final schema 3 qualification table is authoritative. No software change follows this clarification.

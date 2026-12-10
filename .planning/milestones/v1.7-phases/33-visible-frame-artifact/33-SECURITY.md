---
phase: 33-visible-frame-artifact
status: secured
asvs_level: 1
block_on: high
threats_total: 5
threats_open: 0
audited: 2026-12-10
---

# Phase 33 — Security audit

ASVS L1 verification of every declared threat in 33-01/02-PLAN.md. No implementation file was modified by the audit.

## Threat table

| Threat | Category | Severity | Disposition | Status | Evidence |
|---|---|---|---|---|---|
| T-33-01 | Tampering (RGB555→PPM/sidecar) | medium | mitigate | closed | `tests/frame_artifact_contract.c:155-183` independently decodes the actual copied bytes and compares all 215,040 payload bytes; sidecar rule at `src/headless.c:1861-1871`; harness keys at `tests/headless_frame_record.py:109-124,177-182` |
| T-33-02 | Denial of service (paths/writes) | low | mitigate | closed | `+1` image buffer (`src/headless.c:1463,1647`, reader `:316-347`); tick caps `:1592-1600`; exact PPM/sidecar/WAV writers `:1188-1352`; cleanup unlinks only written artifacts `:1499-1503,1919-1939`; harness confinement `tests/headless_frame_record.py:92-99,222-287` |
| T-33-03 | Tampering (contract controls) | high | mitigate | closed | `tests/frame_artifact_contract.c:266-275` missing-frame `VS_NOT_READY`; `:319-334` truncated-frame `VS_LIMIT_EXCEEDED`; `:335-347` wrong-pixel; harness typed details `tests/headless_frame_record.py:184-193` |
| T-33-04 | Repudiation (claim/distribution) | medium | mitigate | closed | sidecar `presentation_only:true`,`release_claim:false` (`src/headless.c:1867`); `33-PRESENTATION.md`; `docs/qualification.md:2413-2450`; harness git-ignore/untracked checks `tests/headless_frame_record.py:92-99,289-290`; only `virtuasaturn` is installed |
| T-33-SC | Tampering (supply chain) | high | mitigate | closed | CMake diff adds only `add_executable`/`target_link_libraries(... virtuasaturn)`/`add_test`; no `find_package`/`FetchContent`/`ExternalProject`/`add_subdirectory`/`pkg_check`/new `install(` |

## Review-fix presence

- CR-01: `src/headless.c:1463` allocates `VS_DIRECT_LOAD_IMAGE_CAPACITY + 1U`; both reader callers match the `capacity + 1` contract.
- CR-02: cleanup at `src/headless.c:1919-1939` unlinks only flagged artifacts; writers self-unlink partial files.
- WR-03/IN-04: `frame_paths_equal` (`src/headless.c:1430-1456`) compares resolved `(st_dev, st_ino)` for existing names and parent-dir identity plus final component otherwise; the guard runs before any read/open (`:1630-1645`).

## Scope checks

- **CLI input/path safety:** no shell/exec surfaces; parser bounds `frame_parse_buttons` (`src/headless.c:1240-1266`); WAV data capped at 65,536 bytes; PPM payload fixed 215,040.
- **Harness:** all children via `bounded_process.collect` with `start_new_session`, killpg reap, stream cap and explicit `deadline=20`; no `shell=True`.
- **CMake/lock groups:** `headless_frame_artifact` registered above the sanitizer `FAIL_REGULAR_EXPRESSION` block with `TIMEOUT 30` and `RESOURCE_LOCK vs_build_tree` (`CMakeLists.txt:925-933`); `LOCK_GROUPS` membership and `len(HEADLESS)==57`; no native/AppKit registration, no bound raise, no dependency.
- **Docs:** no private paths, secrets, credentials or protected assets; README count 57; claims bounded to presentation-not-correctness/non-canonical.

## Unregistered flags

None. The new path-resolution helpers fall under T-33-02's image/output-path boundary.

## Residual risk (documented, non-blocking)

- CLI build-tree confinement is enforced only by the harness; the CLI accepts arbitrary `--out`/`--wav` paths. Stated in `docs/qualification.md:2446-2448` and `33-PRESENTATION.md:50-55`.
- A TOCTOU between the alias guard and `fopen(...,"wb")` remains for a concurrent local actor (developer-local paths, not a remote boundary). Low, below the high block threshold.
- `frame_main` uses ~437 KB of stack (image + RGB555 + PPM payload buffers). Desktop-host acceptable; not a modeled threat.

## Verdict

SECURED — all five declared threats are closed at ASVS L1; `threats_open: 0`.

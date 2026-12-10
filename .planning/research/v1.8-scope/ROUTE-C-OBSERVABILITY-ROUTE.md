# v1.8 Route C — full headless observability and developer route

**Prepared:** 2026-12-10 | **Status:** read-only scoping; no build, test, source edit or owner question. **Basis:** repo HEAD `48c2191`, clean tree, v1.7 archived. Labels: [S] source fact (repo contract, primary spec), [I] inference/recommendation, [U] unknown.

**Route:** installed CLI run mode, PNG and terminal preview, an `examples/` consumer, and the outstanding profile-7/8 public-contract fixes.

## 1. Capability delta

**Machine capability: none.** [S] No new profile, instruction, device behavior, or Saturn software path. The emulated machine is byte-identical after this route; profiles 1–8 and their digests do not change. This route's product is developer/adopter usability.

**Developer/adopter usability: real but narrow.** [S]/[I]

| Today | After |
|---|---|
| `--frame` exists in `src/headless.c` but is documented only inside `docs/qualification.md` (2,717 lines); README/api-contract never name it. [S] | A documented run surface with a JSON record and an exit-code table. |
| `--frame` admits profiles 5/6/7 only; profile 8, the newest, has no CLI path. [S] | One run mode covering the frame-bearing profiles, including 8. |
| Output is P6 PPM (215,055 B) + sidecar + optional WAV; no PNG, no terminal view. [S] | Optional PNG and a TTY preview; PPM remains canonical. |
| No `examples/` directory; a consumer must be reverse-engineered from `tests/installed/consumer.c`. [S] | A ~100-line example built against the installed header/archive + a quickstart. |
| The installed header still says `load_direct` covers "profiles 3, 4, 5 and provisional profile 6" and `copy_video_frame` copies "the latest completed profile-3, 4 or 5 frame". [S] `include/virtuasaturn/core.h:571,623` | Header comments name profiles 7/8 correctly (no behavior change). |
| `virtuasaturn-headless` is built but not installed; install = library + header + CMake package. [S] | Explicit, opt-in developer tool install (or build-tree-only). |

[I] The headline is smaller than it sounds: `--frame` already loads an image, advances a budget, copies the frame, writes PPM/sidecar/WAV and prints JSON with typed failures. The genuine deltas are discoverability, packaging, PNG, a terminal renderer, one example, and ~4 lines of contract truth.

## 2. Contract and design facts to pin

- **CLI surface and exit codes.** [S] Existing ladder: `0` success, `1` typed runtime failure (JSON `{"status":"fail","detail":...}`), `2` usage/argument refusal. POSIX mandates only zero vs nonzero and portable callers must not depend on specific error values [S]; BSD `sysexits` (64/65/…) is explicitly non-portable. [I] Keep and document the existing 0/1/2 ladder; do not adopt `sysexits`.
- **Output formats and bounds.** [S] PPM total 215,055 B (15-byte header + 215,040 payload); sidecar ≤4,096 B; WAV data ≤65,536 B; frame tick budget 2,097,152; WAV budget 8,388,608. [I] A PNG is a new named bound, never a raise of an existing one.
- **Install/package story.** [S] Today's install rules cover only the static library, `core.h`, and the CMake package. [I] Default to build-tree-only; if installed, gate behind a CMake option (e.g. `VS_INSTALL_TOOLS` OFF) so no release is implied. The route must not touch `appkit_host.m`, native test registration, or the 58 s canonical deadline.
- **Where artifacts live.** [S] Under `build/`, git-ignored and untracked; the harness enforces this and the sidecar records `presentation_only=true`, `release_claim=false`. [I] Keep that rule; never commit a frame or a fixture-derived image (redistribution status is undecided).
- **PNG vs PPM.** [S] PPM P6 already works, has no dependency, and opens in Preview/browsers/ImageMagick. [S] PNG requires a zlib datastream (RFC 1950) in `IDAT`; stored (uncompressed) deflate blocks are valid, so a self-contained encoder needs only CRC-32, Adler-32 and chunk framing. [I] That is ~150–250 lines of C with no new dependency, but a stored-deflate PNG is ~the same size as the PPM (~220 KB) — PNG buys compatibility, not compression. [S] libpng is a permissive `libpng-2.0` dependency plus zlib; `stb_image_write.h` is a ~1.7k-line single header dual-licensed public-domain/MIT, and vendoring it triggers the project's copied-code provenance review. [I] **Decision: PPM is canonical; PNG only if hand-rolled with stored deflate. Do not add libpng/zlib or vendor `stb` in a milestone with zero capability gain.**
- **Terminal preview rules.** [S] No `isatty`, `TERM`, or `NO_COLOR` handling exists in `src/`. [I] Preview only on an explicit flag or a real TTY; refuse for `TERM=dumb`, honor `NO_COLOR`, pin a fixed glyph grid and colour map, and never emit escape codes in CI or into a redirected stream. Width detection needs `TIOCGWINSZ` (POSIX only) — gate on UNIX and fail closed elsewhere. [U] Whether a half-block truecolor preview is legible enough to justify the maintenance surface.

## 3. Payoff

[I] Who benefits: a developer evaluating the project, and the project's own future graphics phases. A runnable, documented frame path makes priority, scroll and clipping differences *visible diffs* (frame A vs frame B) instead of two hashes, and gives every later graphics phase an artifact acceptance surface. The example proves the installed package is a usable public target, not a test-only enum.

[I] Be honest: this adds no emulated Saturn capability and stays headless. It does not boot firmware, play retail software, qualify hardware timing, or admit profile 6/7/8 to the AppKit host. A PNG proves presentation, not correctness.

## 4. Cost and risk

- **Code surface.** [S] `src/headless.c` is 1,961 lines; `src/` is 7,909. [I] Estimate +250–400 lines for PNG + preview + argument plumbing, ~60–120 for the example, and ~100–200 lines of docs. Core (`src/core.c`) should not change.
- **Installed-payload pressure.** [S] Copied installed payload is 221,037 B of 262,144 B; the guard requires ≥40,000 B free, so only **1,107 B** of slack remains. Any new `COPY_MANIFEST` source over ~1.1 KB breaks the guard. [I] Expect a measured de-scope of the installed example (as in v1.6/v1.7) or a compaction; do not raise the guard. Note the guard counts *copied sources*, not installed binaries, so an installed CLI alone does not press it.
- **Dependency risk.** [I] Zero if PPM-only or hand-rolled PNG. libpng/zlib adds a build dependency, license/notice obligations, and supply-chain review for a presentation feature.
- **Docs churn.** [S] README says "57 tests" against a 61-test gate and still describes profile-6 interrupts as unavailable; `docs/qualification.md` says `--profile 6|7` against the CLI's 5/6/7; `include/virtuasaturn/core.h:571,623` omits profiles 7/8. [I] All are cheap, but they must be fixed together or the route ships new drift.
- **Untested-surface risk.** [S] The one-shot PPM converter already has no registered test (v1.7 audit). [I] Every new presentation path needs a golden plus wrong-pixel/truncated/missing controls, or the route grows the untested area it was meant to make trustworthy.
- **Estimated phase count: 4** (3–5), plus a small contract-truth fold.

## 5. Strongest case against

[I] **It polishes the observability of a machine that still cannot run ordinary Saturn software.** After this milestone the emulator still cannot boot firmware, play a retail disc, or qualify hardware timing; the "demo" is an original guest's flat-colour scene, and a reviewer can fairly call it a nicer dump tool for a toy. The route's own deliverables are largely already present in build-tree form (`--frame` runs, writes PPM/sidecar/WAV, prints JSON), so the milestone is mostly packaging, naming, and presentation code — thin for a milestone slot that could instead land command-list control or a second NBG plane. It also creates a new CLI/exit-code/artifact contract with no stable-ABI promise and no external consumer, and the installed-example payoff is weakest exactly where adopters would need it: 1,107 B of slack forces another de-scope. The only part with a correctness claim — the profile-7/8 header comments — is ~4 lines and can be folded into any other route. v1.7's own synthesis said the slot should advance the machine and called C "the honest alternative" only if the owner values visibility over coverage.

**Counter [I]:** the route is low-risk and high-verifiability, needs no native authority, and turns every later graphics claim into something a person can see. If the owner's goal for v1.8 is usability rather than coverage, the case against evaporates.

## 6. Ratings

| Axis | Score | Basis |
|---|---|---|
| Value | **3/5** | 4 if visibility is the stated goal; 2 if Saturn coverage is. Prior scoping put this route at 3–4. |
| Verifiability | **5/5** | Artifact bytes are a pure projection of already-asserted frame bytes; golden hash + wrong-pixel/truncated/missing controls; deterministic. |
| Risk | **2/5** (low) | No core change, no source-reading gate, no protected asset; risks are presentation scope creep, payload pressure, and a new CLI surface. |

## 7. What would have to be true

1. The owner states v1.8's goal is adopter/developer usability, not Saturn coverage. [I]
2. The near-term graphics alternatives are blocked or unattractive: command-list needs a source gate, NBG1 needs a two-plane tuple, 8bpp mapping is unpinned. [I]
3. PNG stays hand-rolled or absent; no libpng/zlib and no vendored `stb`. [I]
4. The installed example may de-scope to a build-tree example, or a ≤1,107 B compaction is found; the 40,000 B guard is not raised. [I]
5. The CLI is explicitly a non-ABI developer tool, build-tree default, install opt-in. [I]
6. The profile-7/8 header comments are fixed as a no-behavior-change correctness item. [S]/[I]

## 8. Sketch phase shape (4–5 phases)

1. **Contract truth** — fix `core.h:571,623`, README count/profile-6 wording and the qualification `--profile` list; no behavior change, no test added. [S]
2. **Run mode** — promote `--frame` to a documented run surface (profiles 5/6/7 plus 8), stable JSON record, exit-code table, build-tree default, opt-in install. [S]/[I]
3. **Preview** — hand-rolled stored-deflate PNG and a TTY-gated ANSI preview with pinned grid/colour map; golden + wrong-pixel/truncated/missing controls. [I]
4. **Example** — `examples/run-frame.c` + CMake against the installed package, quickstart, and a measured fit-or-de-scope against the 1,107 B slack. [I]
5. **Closure** — headless/sanitizer gates, docs, qualification delta, preservation digests, no bound raised. [S]

**Provenance:** `.planning/PROJECT.md`, `wiki/rolling-priorities.md`, `AUTONOMY.md`, `docs/api-contract.md`, `docs/qualification.md`, `docs/graphics-profile.md`, `include/virtuasaturn/core.h`, `src/headless.c`, `CMakeLists.txt`, `tests/installed/consumer.c`, `tests/installed_consumer.py`, `scripts/indexed_frame_ppm.py`, `tests/headless_frame_record.py`, `tests/qualification_evidence_contract.py`, `.planning/research/v1.7-scope/{SUMMARY,ROUTE-C-HOST-ADMISSION}.md`, `.planning/milestones/v1.7-MILESTONE-AUDIT.md`. External: W3C PNG 3rd Edition (2025-06-24) for the IDAT/zlib requirement; libpng `libpng-2.0` and `stb_image_write` license terms; POSIX utility exit-status conventions and BSD `sysexits` non-portability. No build, test or app ran. Confidence HIGH for repo observations; MEDIUM for cost and route judgement.

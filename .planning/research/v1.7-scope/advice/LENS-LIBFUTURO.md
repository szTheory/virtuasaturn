# Lens — LibFuturo fit

**Prepared:** 2026-12-09. Labels: [S] source fact, [O] repo observation, [I] inference. Evidence: VirtuaSaturn HEAD `34ae71f`; current sibling libfuturo checkout at commit `c5d5304` (2026-12-09), public header/docs/source read only. No private path recorded.

## 1. What docs/libfuturo-fit.md claims — and does not

- [O] Claims (`docs/libfuturo-fit.md:5-20`): current libfuturo source/revision "not verified from this project checkout"; no public URL/revision in project materials; no capability claim without inspected source + pinned revision; historical internal observations excluded; consequence is "adoption blocker only"; the native VS library/exe has no dependency; no extension or shared change proposed.
- [O] Field table (`:22-32`): Currentness, Time, Sector delivery, Media swap, Input, Video, Audio, Backup, Snapshots — every status "Unknown", every consequence "adoption remains blocked".
- [O] It also records native VS evidence (`:38-57`): lifecycle handles, copied diagnostic images, finite direct/shared dispatch, guest memory, copied input, one SCU transfer, authored media, typed backup/snapshot refusals, installed consumer; proves the tested native path only.
- [O] It does NOT claim any libfuturo capability or incompatibility; does NOT map Saturn semantics; does NOT propose an extension; does not treat qualification as proof of play (`:52-57`).
- [S] Verdict: STALE. The current sibling checkout answers most rows definitively. The caution ("inspect pinned source before adoption") remains valid and is now partly satisfied.

## 2. Field-by-field classification

- Frame-granular + one mask at frame start — ADAPT. [S] `lf_input_sampling` has only `LF_INPUT_AT_ADVANCE_START` and `lf_input` is one `uint32_t buttons`. But time units are not only frames: `LF_TIME_SYNTHETIC_STEP`, `LF_TIME_FRAME`, `LF_TIME_NES_HALF_MASTER_TICK`; synthetic uses step, real cores use frame. True for the three real cores, false as a universal property.
- Video GRAY8/RGB24/INDEX8 — ALREADY SATISFIED as description. [S] enum exactly that; profile outputs include GRAY8, RGB24 and INDEX8. [O] VS exposes only RGB555_BE at 320x224 (`core.h:196-198`; `api-contract.md:29`), so conversion is required.
- S16 audio — ALREADY SATISFIED. [S] `LF_AUDIO_S16_NATIVE` + interleaved; scalar channel counts, complete channel groups. [O] VS is S16 stereo but with a 512/1 synthetic tick cadence, not libfuturo's rational frame cadence (`api-contract.md:31`).
- One content span — ALREADY SATISFIED. [S] `lf_load_request` has one `content_data`/size; copy/import one exact media span. Gap for Saturn BIOS+ROM/disc.
- Opaque same-instance snapshots — ADAPT (advice understates). [S] size/capture/restore declared; ordinary validity is same live instance/profile/build/session, with narrow qualified fresh-process exceptions. Snapshots are NOT missing.
- Compiled-in profiles — ALREADY SATISFIED. [S] static profile IDs and `#if`-selected cores. VS uses a compiled enum/static profile table (`core.h:160-182`).
- No stable ABI — ALREADY SATISFIED/AGREE. [S] libfuturo contract is "not a stable binary ABI"; VS says "no stable binary ABI" (`core.h:72`; `api-contract.md:44`). Both are source-level and require rebuild.

Recurring core-side gaps:

- Richer input — ADOPT. [S] one uint32 mask, advance-start sampling; no event timestamps or ports/analog topology. VS already has timestamped `vs_input_event` + `schedule_input` (`core.h:279-281,479-480`), so an adapter loses timing.
- Other pixel formats (RGB555/RGBA/YUYV/colour codes) — ADOPT for RGB555/RGBA/YUYV; DISAGREE on "colour codes". [S] INDEX8 is explicitly raw colour-number bytes. RGB555 is not a public libfuturo enum value.
- BIOS+ROM/disc media — ADOPT. [S] one content span; no multi-span, track or sector request/supply API. VS has tracks/sectors (`core.h:18-19,392-431`) but neither side boots BIOS/disc (`api-contract.md:83,449,457`).
- Non-frame time units — ADAPT/DISAGREE as stated. [S] two non-frame units already exist; only the real profiles are frame-granular. What is missing is a Saturn tick/clock unit, not non-frame units generally.
- Missing snapshots — DISAGREE for libfuturo (present, above). True only for VirtuaSaturn, whose four persistence calls return `VS_UNSUPPORTED` (`core.h:435-441`; `api-contract.md:544-545`).

## 3. Thin adapter prototype on a public fixture

- [I] Cheapest honest fixture: libfuturo `synthetic-v1` (generated 2x2 GRAY8, one mask, generated media) — fully public, no protected assets; a generated NROM session is a stronger second step.
- [I] Proves: the shared contract can express a VS-shaped core (or vice versa), ownership/refusal/size/lifecycle mapping, build/link at a pinned revision, and surfaces gaps early. Does NOT prove game play, hardware timing, BIOS/disc, performance, rights, or cross-host behaviour.
- [O] Cost: source-level dependency; no stable ABI on either side, so both must be rebuilt together; optional cores compiled in; Apache-2.0 on both sides, but VS NOTICE excludes firmware/ROM/disc and `api-contract.md:533` leaves redistribution/publication undecided.
- [I] Needs an owner decision: integration direction (VS as a libfuturo core vs libfuturo as a VS backend), publication/licensing posture, and v1.7 budget. Recommend NOT spending v1.7 on the adapter; timebox a spike after.

## 4. Exact extension requests (proposed, not adopted)

1. RGB555 video: add `LF_VIDEO_RGB555_BE` with documented bit layout (Saturn B[14:10] G[9:5] R[4:0], bit 15 clear), bpp, stride and extent; optionally RGBA8888 and YUYV. Evidence: libfuturo video enum; VS `core.h:196-198`.
2. Non-frame time: add a Saturn tick (or generic source-tick) unit with declared rate/ratio, per-call budget, exact consumed/overshoot and same-tick ordering. Evidence: libfuturo time enum; VS advance contract (`api-contract.md:26`).
3. Input topology: extend `lf_input` or add timestamped `lf_input_event` with device/port id, buttons and analog axes; declare sampling boundary, multi-device ordering and refusal postconditions. Evidence: libfuturo input; VS `core.h:279-281,479-480`.
4. Media/disc: add multi-span load (BIOS + ROM + disc), track layout, bounded sector request/supply/read with identity and guest-visible errors, and atomic insert/eject/replace. Evidence: libfuturo load/copy media; VS `core.h:18-19,392-431`.
5. Snapshots: raise no new libfuturo format request (it has size/capture/restore and same-instance identity). Instead (a) ask libfuturo to state whether qualification can extend beyond exact fixtures for a real consumer, and (b) ask VirtuaSaturn to implement positive capture/restore using that model. Evidence: libfuturo snapshot API; VS `core.h:435-441`.

## 5. Smallest bounded libfuturo work for the next milestone

- [I] Recommended: zero libfuturo code in v1.7. Smallest useful work is docs-only: replace the Unknown table in `docs/libfuturo-fit.md` with current pinned-header evidence and keep the adoption gate.
- [I] If one code item is forced: add only `LF_VIDEO_RGB555_BE` plus profile declaration and a synthetic-fixture conversion test; change no existing profile behaviour.
- [I] Harmful if: adding a Saturn profile, broad input/media API or snapshot format before a real consumer; making v1.7 depend on a cross-project API; vendoring libfuturo and expanding the ABI/installed payload; or claiming qualification proves a game plays. Avoid protected assets and any bound increase.

## Classification summary

ALREADY SATISFIED: video enum, S16 audio, one content span, compiled-in profiles, no stable ABI.
ADOPT: richer input; RGB555/RGBA/YUYV; BIOS+ROM/disc; the fit doc's "inspect pinned source" gate.
ADAPT: frame-granular/one-mask (real cores only); opaque same-instance snapshots (exceptions exist); non-frame time (units exist, Saturn unit absent).
DISAGREE: "colour codes" missing (INDEX8 is colour codes); "missing snapshots" (libfuturo has them; VS does not).
NOT APPLICABLE: none of the five gap claims is wholly inapplicable; the snapshot gap applies to VS, not libfuturo.

## Provenance

Read-only at HEAD `34ae71f`: `docs/libfuturo-fit.md`, `docs/api-contract.md`, `include/virtuasaturn/core.h`, `.planning/research/v1.7-scope/SUMMARY.md`; sibling libfuturo public header/contract/source at `c5d5304` (path omitted). No build, test, app, edit or fetch ran.

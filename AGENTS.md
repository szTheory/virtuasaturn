# VirtuaSaturn project instructions

## Start here

Before GSD initialization, read .planning/bootstrap/START-HERE.md,
PROJECT-SEED.md, EMULATOR-DNA.md, .planning/AUTONOMY.md, and the current
.planning/config.json. The bootstrap documents are dated research inputs.
Let the installed GSD workflow create .planning/PROJECT.md, REQUIREMENTS.md,
ROADMAP.md, and STATE.md; do not prewrite or treat the seed as a frozen
hardware specification.

The owner selected **VirtuaSaturn** as the working name for a Sega Saturn
emulator. Keep this spelling. It is not trademark clearance.

## Product and engineering direction

- Aim for a useful, accurate and performant Sega Saturn emulator. Preserve the
  ambitious system goal while making the first profile small enough to verify.
- Identify VirtuaSaturn's concrete value beside established Saturn emulators.
  Clean core boundaries, strong evidence and deliberate LibFuturo fit are
  candidates to evaluate, not a claim that the project already fills a market
  gap.
- Treat LibFuturo as an architectural consideration from initial requirements
  and API design. It is currently an experimental source API with no Saturn
  profile; do not assume adoption, stable ABI, security isolation, or make it a
  required dependency before a real consumer demonstrates fit.
- Keep one canonical deterministic machine separate from host clocks, files,
  physical input mapping, presentation devices, and durable storage. Define
  instance, system/profile, disc/media, input sampling, bounded guest time,
  raw outputs, reset/eject/replace, errors, and refused-operation postconditions
  before freezing a public interface.
- Saturn regions and firmware/area-code behavior are not the same thing as
  NTSC/PAL video timing. Represent choices explicitly and tie support claims to
  named machine, firmware, media, peripheral, build, and evidence profiles.
- Keep disc parsing and host file access outside deterministic machine behavior
  where practical. Test malformed and adversarial metadata, track layouts,
  sector requests, and unsupported media with bounded resource use.
- Prefer portable C for the emulator/core. The owner values broad architecture
  portability; choose the C edition and toolchain from evidence, and revisit
  Rust or C++ only if a concrete project requirement shows C is inadequate.
- Prefer a small dependency tree. Justify each dependency by capability,
  maintenance, portability, security, and license cost. Track provenance for
  copied code.
- Treat firmware/boot ROMs, retail discs and tracks, cartridge ROMs, saves,
  test binaries, and archived SDK material as rights-bearing or untrusted.
  Do not commit or redistribute protected content or use it in public CI
  without documented permission.

## Planning repository

Planning artifacts live in a separate private git repository mounted at
`.planning/`; the public repository ignores it and tracks only code, tests,
build recipes and deliberately published evidence. `gsd-core/bin/gsd-tools.cjs`
routes planning commits to the private repository and code commits to the
public one. Do not add `.planning/` content, owner library details, private
paths, logs or test results to tracked public files. See
[docs/planning-repo.md](docs/planning-repo.md) for setup, the hooks and the
trade-offs.

## Autonomous GSD workflow

Before milestone execution, phase discussion, verification, CI or release work,
read .planning/AUTONOMY.md for research, automation and authority policy. Use
decision-focused research fan-out, synthesize evidence, and include an
adversarial review at material choices. Routine reversible work, verification,
and roadmap maintenance proceed autonomously; preserve the explicit stops in
that policy.

Keep source facts, project observations, historical reports, measurements,
inference, recommendations, owner decisions, and unknowns separate. A passing
test or matching digest establishes only what that check observes. An emulator
comparison is not independent hardware truth.

## Headless verification boundary

Until native automation is background-safe, configure `VS_ENABLE_APPKIT=OFF`,
exclude automatic CTest fixture setup with `--fixture-exclude-any '.*'`, and
omit installed validators such as `original_game_contract` from headless-only
selections. Inspect `ctest -N` for the exact selection before running it.
`graphics_legacy_game` is the direct headless old-game observation. AppKit OFF
alone does not prevent CTest from inserting an installed fixture whose copied
consumer can launch native tests; on macOS the installed route now refuses
without `--native`, which CMake passes only with native tests enabled, and the
exclusion rule still applies. Native tests register, and `--native` is passed,
only when AppKit is ON and `VS_ENABLE_NATIVE_TESTS` (default OFF, cached per
build tree) is ON; `check.py --native` sets it, and nobody enables it without
current native authority. A fixture-selection mistake is not permission to
retry native work or renew a historical allowance.

The developer and automatic check is `scripts/check.sh --headless`, with
`--sanitize` for the sanitizer variant. Its record is non-canonical and lists
native tests as not run. On macOS a command with neither mode flag is refused.
The full check is `scripts/check.sh --native` (with `--sanitize`); it launches
native tests and requires current native authority, of which there is none. Do
not pass `--native` to the check or to `tests/installed_consumer.py`, do not run
an appkit runner outside its `--self-test` form, and do not run `ctest` on an
AppKit-ON tree. A selection mistake is not permission to retry. The
`workflow.test_command` value in `.planning/config.json` is the headless check.

The separate headless installed command is `python3 -B tests/installed_consumer.py
... --no-native` (add `--sanitize` for the sanitizer tree), run against an
AppKit-OFF headless build tree. It installs, relocates and exercises only the
headless consumers, builds no AppKit or AVFAudio target, and writes
`installed-headless.json` (mode headless or headless-sanitize, canonical false).
Its evidence is non-canonical and never substitutes for `installed-consumer.json`.
It is not registered in CTest because the sanitize run does not fit the
canonical deadline, and `--native` remains unauthorized.

## Privacy and public-project boundary

Keep this project self-contained. Do not copy private-workspace paths, private
IDs, business plans, credentials, personal names, user disc inventories,
firmware, games, or saves into project files or public artifacts. Public docs
must cite public sources directly and work without private context.

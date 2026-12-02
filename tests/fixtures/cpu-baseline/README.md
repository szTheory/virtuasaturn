# CPU baseline records (Phase 20)

Small committed evidence captured from the unmoved tree (no `src/sh2*.c`, `src/core.c` and
`src/scsp.c` as recorded in each file). Later CPU plans compare against these records. They hold
digests, counts and measurements only: no firmware, game data, home-directory paths or personal
names.

- `classification.json`: for profiles 1 to 5, the SHA-256 of the canonical text of the
  every-word classification (all 65,536 instruction words, image `[w, NOP, NOP, SLEEP]`,
  advance budget 4), the line count, the class histogram and `prefix_1024_sha256` (digest of the
  first 1,024 lines, a seconds-long check). Profile 2 is master-only: the slave entry is parked on
  the NOP padding and only the master word varies.
- `qual01-baseline.json`: QUAL-01 before-records for the original guests: output digests, total
  ticks and instructions, and wall time (median of 5 runs). Measurement only, no speed claim.

## Regenerate

From a clean tree at the recorded `source_commit` (a clean `build/` means the full texts under
`build/phase20-baseline/pre-change/` are regenerated, they are not committed):

```
python3 -B scripts/capture_cpu_baseline.py classify-public --all-profiles
python3 -B scripts/capture_cpu_baseline.py classify-whitebox --all-profiles --equal-to-public
python3 -B scripts/capture_cpu_baseline.py record-classification
```

Compare a later tree without rewriting the record:

```
python3 -B scripts/capture_cpu_baseline.py classify-public --all-profiles --compare tests/fixtures/cpu-baseline/classification.json
python3 -B scripts/capture_cpu_baseline.py classify-whitebox --all-profiles --compare tests/fixtures/cpu-baseline/classification.json
python3 -B scripts/capture_cpu_baseline.py classify-public --profile 3 --count 1024 --compare tests/fixtures/cpu-baseline/classification.json
```

Run `python3 -B tests/launch_guard_scan.py` on the script and drivers before running them.
These tools are standalone one-offs and are not registered with the project gate.

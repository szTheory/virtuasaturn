# Phase 20 CPU baseline (plan 20-02)

Captured from the unmoved tree (no `src/sh2.c`, `src/sh2_decode.c`). Records are in
`tests/fixtures/cpu-baseline/`. All figures are measurements on a shared development host, not
claims about hardware or speed.

## Probe (1,024 words, profile 3)

`probe profile=3 words=1024 elapsed_s=0.034 sha256=3ccf9140f14172a22cb0b9fda0d7151aa5f8ef74d811ce72651042125ed8d963 full_sweep_estimate_s=2.2 load1=11.10 cpus=18`

Second run: elapsed_s=0.035, identical SHA-256 (deterministic), load1=11.10 cpus=18.

Deadline rule: 3 times the estimate E is about 6.6 s; 5 times E is about 11 s, under 8 minutes, so
the sweeps ran in the foreground. The stated one-off deadline used was `--deadline-s 1800` per
profile (far above 3E, never a CTest TIMEOUT, never read by check.py).

## Sweep timings (65,536 words per profile)

All three columns passed with load1 below cpus (no "loaded" relabel, no repeat needed).

| Profile | Public sweep (s) | White-box sweep (s) | White-box sanitized (s) |
| ------- | ---------------- | ------------------- | ----------------------- |
| 1 | 1.778 (load1=10.70 cpus=18) | 0.038 (load1=10.25 cpus=18) | 0.165 (load1=9.91 cpus=18) |
| 2 | 1.830 (load1=10.89 cpus=18) | 0.037 (load1=10.25 cpus=18) | 0.159 (load1=9.91 cpus=18) |
| 3 | 2.085 (load1=10.89 cpus=18) | 0.037 (load1=10.25 cpus=18) | 0.161 (load1=9.91 cpus=18) |
| 4 | 2.039 (load1=10.74 cpus=18) | 0.043 (load1=10.25 cpus=18) | 0.164 (load1=9.91 cpus=18) |
| 5 | 2.400 (load1=10.74 cpus=18) | 0.041 (load1=10.25 cpus=18) | 0.161 (load1=9.91 cpus=18) |

The timing lines as printed:
- public profile=1 elapsed_s=1.778 load1=10.70 cpus=18
- public profile=2 elapsed_s=1.830 load1=10.89 cpus=18
- public profile=3 elapsed_s=2.085 load1=10.89 cpus=18
- public profile=4 elapsed_s=2.039 load1=10.74 cpus=18
- public profile=5 elapsed_s=2.400 load1=10.74 cpus=18
- whitebox profile=1 elapsed_s=0.038 load1=10.25 cpus=18
- whitebox profile=2 elapsed_s=0.037 load1=10.25 cpus=18
- whitebox profile=3 elapsed_s=0.037 load1=10.25 cpus=18
- whitebox profile=4 elapsed_s=0.043 load1=10.25 cpus=18
- whitebox profile=5 elapsed_s=0.041 load1=10.25 cpus=18
- whitebox-san profile=1 elapsed_s=0.165 load1=9.91 cpus=18
- whitebox-san profile=2 elapsed_s=0.159 load1=9.91 cpus=18
- whitebox-san profile=3 elapsed_s=0.161 load1=9.91 cpus=18
- whitebox-san profile=4 elapsed_s=0.164 load1=9.91 cpus=18
- whitebox-san profile=5 elapsed_s=0.161 load1=9.91 cpus=18

Plan 20-07 inputs for the registered cpu_classification_sweep TIMEOUT: the slowest measured full
public sweep is 2.4 s and the slowest sanitized white-box sweep is 0.165 s on this host. The cost
is small enough that the public sweep itself is a candidate for the gated oracle; the white-box
proxy is still proven equal below, as the plan requires.

## Equality (white-box proxy vs public sweep)

For every profile 1 to 5 the white-box text is byte-identical to the public text over all 65,536
words (SHA-256 equal; the sanitized white-box digest equals it too). The white-box driver restores
every byte outside the large arrays, plus the image word and the top 4 KiB of direct RAM, and
compares the whole instance against a pristine copy every 4,096 words and after the last word; no
leak was reported.

| Profile | Digest (public = white-box) |
| ------- | --------------------------- |
| 1 | 0d58ee2004dce1a3d172faeeacb8114107f87afa8c20ab7351e104352604395c |
| 2 | be03c4236a6f4bd5f98269dd4131af4463f1fffed3392565d7a5def2e80e47e8 |
| 3 | 220ac6406cf0e690bae1ff6fbbf346cd2957b7ef49fa1c02f5fc503bf74cf76d |
| 4 | a721588e846f5c6abbd4fca66cd8838acf383136ab5dc762a67fe6ab44b5f0ff |
| 5 | 0352a542217f2abb6569f713c4f730abd841dd0205c4a7e2a88415527ee8060e |

## Limits

- Profile 2 is master-only: the slave entry (64) is parked on a NOP-filled image and only the
  master word varies (RESEARCH open question 2).
- Classification uses the four-word image `[w, NOP, NOP, SLEEP]` and a 4-tick budget; it does not
  cover multi-instruction behavior (the oracles in later plans do).
- No canonical or native timing is claimed.

## Regeneration

See `tests/fixtures/cpu-baseline/README.md`. The full texts under
`build/phase20-baseline/pre-change/` are local and uncommitted.

## QUAL-01 before-records (idle runs, measurement only, no speed claim)

Record: `tests/fixtures/cpu-baseline/qual01-baseline.json`. Guests are the existing original
guests built into an AppKit-OFF tree (`build/phase20-baseline-tree`, both AppKit and native tests
confirmed OFF in its CMakeCache.txt). Each guest was run 5 times through the public API
(`vs_instance_load_direct`, 4,096-tick chunks, no input scheduled); output digests (final video
frame, drained PCM for profile 5, work-RAM-H 0x06020000 length 0x1000) were identical across the 5
runs. The scripted inputs of the existing contracts are not replayed, a deliberate limit; Phase 23
repeats the same driver. Wall time is the time spent inside `vs_instance_advance` (load and clear
excluded), median of 5, on a shared development host; it is not canonical or native timing.

Tick budgets came from one calibration run each (start 1,000,000, x4 under 0.5 s, /4 over 5 s,
stop when the guest ends).

| Guest | Profile | Ticks budget | Stop | Total instructions | wall_ns_median |
| ----- | ------- | ------------ | ---- | ------------------ | -------------- |
| sh2-tracer | 3 | 1,000,000 | waiting_for_interrupt after 94 ticks | 94 | 2,000 |
| vdp2-frame | 3 | 64,000,000 | budget_exhausted | 64,000,000 | 653,829,000 |
| original-game | 3 | 64,000,000 | budget_exhausted | 64,000,000 | 610,594,000 |
| original-four-cell-graphics | 4 | 256,000,000 | budget_exhausted | 256,000,000 | 1,818,467,000 |
| audio-four-cell-game | 5 | 256,000,000 | budget_exhausted | 256,000,000 | 2,189,559,000 |

The sh2-tracer guest ends after 94 ticks, so its wall time is clock-resolution noise and carries no
information.

Timing lines as printed (every run had load1 below cpus, none labelled loaded):
- qual01 guest=sh2-tracer runs=5 wall_ns_median=2000 load1=12.80 cpus=18
- qual01 guest=vdp2-frame runs=5 wall_ns_median=653829000 load1=12.80 cpus=18
- qual01 guest=original-game runs=5 wall_ns_median=610594000 load1=12.81 cpus=18
- qual01 guest=original-four-cell-graphics runs=5 wall_ns_median=1818467000 load1=12.99 cpus=18
- qual01 guest=audio-four-cell-game runs=5 wall_ns_median=2189559000 load1=12.08 cpus=18

The compare run (`qual01 --compare`, digests only, one run per guest) reported match for all five
guests; its single-run wall figures (3,000 / 672,711,000 / 633,984,000 / 1,887,960,000 /
2,008,632,000 ns at load1=12.71 cpus=18) are not recorded and are never compared.

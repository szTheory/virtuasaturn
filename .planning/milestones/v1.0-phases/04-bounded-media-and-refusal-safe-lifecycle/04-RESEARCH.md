# Phase4 Research Synthesis

Read04-MEDIA-RESEARCH and04-LIFECYCLE-RESEARCH for independent boundary and lifecycle findings. Apply copied bounded native metadata/data with one pending ticket/result buffer; exact identity/generation/range/request matching; monotonic tickets across reset/load/eject/replace; reset/load retain mount but clear pending/ready work; atomic replacement/eject; distinct unsupported backup/snapshot operations. The channel is host-native and has no fabricated guest CD behavior or CPU stall.

Bounds selected as reversible policy:4tracks,total256sectors,2048-byte authored blocks,max4blocks/request,16-byte opaqueID,one pending response. No external format/rights/hardware claim follows. Track grammar/status spelling remain planner choices, not a research blocker. No dependency is needed.

## Validation Architecture
Public C tests must copy arbitrary original bytes through request/supply/read (including caller-buffer mutation after supply), prove descriptor copy/instance isolation, exact ticket/range matching, missing/short/stale/duplicate/unsupported/out-of-range/overflow refusals, lifecycle identity and ready/pending invalidation, and mutation-free backup/snapshot refusals. Matched peer continuation detects hidden input/SCU/CPU changes. Private counter-limit helper coverage is explicitly distinct from public behavior; preserve documented modulo reset_generation. Native/sanitizer canonical commands retain all existing tests and no human UAT is essential. Source/fixture rights and expected-result rationale are semantic review, not a test proving permission or physical behavior.

## Adversarial outcome and stop rule
Source IDs/tickets correlate operations, never authenticate bytes or grant rights. Full layout/response preflight precedes commit. Reject partial copy and stale data after every lifecycle route. No more hardware research or speculative guest bridge is needed; these facts/defaults suffice to plan actual native behavior and installed-consumer proof.

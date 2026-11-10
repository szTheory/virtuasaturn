# Phase4 Native Media Boundary Research

Independent typed researcher returned compact findings after bounded recovery; persisted by orchestrator. Current public header has no media operations; future contract requires bounded identity/request/result and atomic replacement/refusal. No external hardware fact is needed for a clearly project-defined native authored-data channel.

## Recommendation
Use typed native request/supply/read. Copy bounded track metadata on admission; issue an instance-scoped correlation ticket; accept exact response bytes only for matching active identity/generation/request; copy bytes into core-owned storage and make them readable through the public result seam. Host owns files/storage/parsing; core invokes no callback, clock or file. Do not pretend the channel is guest-visible or stall CPUs without an actual guest CD device.

## Research proposals and synthesis choice
Research proposed4tracks/256sectors/16bytes per logical sector/max4sectors per request/one outstanding ticket and16-byte opaque mediaID. Synthesis keeps counts/ID but selects2048-byte authored logical blocks (max8192 response bytes), which exercises useful block-sized copy/bounds without a new dependency or large allocation. This remains diagnostic policy, not a Saturn raw/cooked sector-format or CD protocol claim. Revisit sizes/formats for a real playable consumer.

Core-owned monotonic uint64 request IDs never rewind across reset/load/eject/replacement. Match identity plus mount generation plus request and range before reading response payload. Reject malformed layouts, overflow, out-of-range/missing/short/unsupported/stale/duplicate data atomically, retaining active medium, pending state, CPU/input/SCU state and caller outputs. Existing generic statuses may cover malformed/stale requests if exact recovery/postconditions documented; add a typed missing/not-ready status only when the public native flow needs it, not a proliferation of guessed cases.

## Alternatives / adversarial pass
A fake guest CD port adds synthetic protocol/memory-map behavior without improving the reusable installed-consumer seam; defer it. No ISO/BIN/CUE/TOC/MSF/audio/ECC or retail boot support is implied. Tickets are correlation, not authentication, content provenance or permission. Numeric IDs are instance-scoped and deterministic, never a global mutable allocator or host-clock nonce.

Retain public native tests for descriptor copy, original arbitrary data copy, exact response identity/size, malformed/overflow/range/unsupported/missing/stale failures and output/state preservation. Compare continuation against untouched peers to detect hidden queue mutation. All behavior is local and automatable; no protected asset or human UAT is needed. No new package or copied code is proposed.

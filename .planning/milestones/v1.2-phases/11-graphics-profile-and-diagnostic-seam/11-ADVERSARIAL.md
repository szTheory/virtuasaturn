# Phase 11 Adversarial Review

**Disposition: proceed with explicit profile and lifecycle rules.** This review
checks the approved scope against current contracts, not hardware qualification.

## Findings and resolutions

1. **CPU budget does not bound device work.** The current API caps each advance
   at 4096 synthetic ticks; profile 3 attempts one CPU instruction per tick and
   publishes VDP2 output every 1024 attempted dispatches. A synchronous command
   walk, erase, raster pass, or composition can therefore hide unbounded work
   inside one tick. Give the new profile a public CPU/tick limit and a separate
   finite device-work envelope. Define a work unit and count command fetches,
   pattern reads, pixel writes, erase, and composition consistently; carry a
   cursor across advances. Zero-tick advances must do zero work. Advertise these
   limits as typed metadata/constants for GPROF-01, not prose alone.

2. **Sleeping CPU must not strand an active device job.** In the current core,
   terminal sleep stops later advances before the loop; no independent device
   progress exists. Model the new profile's synthetic timestamp so VDP1 can
   continue bounded work while its CPU sleeps. Report WAITING only after the
   CPU is parked and no device work or scheduled event remains; device progress
   and CPU attempts need distinct accounting. If the chosen model instead stops
   device work on sleep, a guest that sleeps after starting a draw can never
   complete it. This scheduling is emulator policy, not Saturn timing.

3. **A frame needs transactional publication.** `video_frame` is currently the
   sole profile-3 output buffer. Do not compose or rasterize a candidate into
   it incrementally: a late bad command, unsupported active configuration, or
   exhausted limit could damage the last valid copy. Build into private staging
   storage and replace frame bytes and `frame_id` together only after the
   admitted draw/swap/composition completes. Faults leave the previous frame
   copyable with its old identity; before the first success, copying remains
   not-ready. Reset/reload clear staged work and output.

4. **Mid-job guest writes need a defined observation order.** CPU and VDP1 may
   touch the same VRAM while a resumable job is active. Specify per timestamp
   whether device work runs before or after CPU dispatch and when command words,
   pattern words, and destination pixels are sampled/committed. Make each device
   micro-operation atomic and deterministic; test a guest that changes a
   not-yet-consumed command or pattern during a draw. Do not leave results
   dependent on host call partitioning.

5. **Register widths and transitions are part of the admission contract.** The
   current direct-load bus permits aligned 16/32-bit device accesses, with a
   32-bit write spanning two registers and validation before either half commits.
   For each admitted VDP1 register, define address, width/alignment, readable and
   writable bits, side effects, and invalid-write fault behavior. Define the
   legal idle/start/erase/swap transitions and initialization; a longword must
   not accidentally trigger an adjacent register. Sega documents separate
   drawing/display buffers and start/erase/switch controls, but the exact
   synthetic sequence and progress timing remain project choices.

6. **Keep profile 3 and the oracle independent.** Retain IDs 1–3 and their
   behavior exactly: load/CPU/input policy, VDP2 frame cadence and pixels,
   refusals, and output identity. Use a new named profile if accounting or
   lifecycle changes; append enum values without renumbering existing ones.
   Preserve the v1.1 fixture and qualification as regression evidence. The new
   source-built command diagnostic must use public load/advance/read/copy calls,
   have separately authored literal lifecycle/pixel expectations and provenance,
   and include a wrong-expectation control. Do not derive its oracle from the
   renderer, fixture generator, or fixture recognition in core code.

## Evidence boundary

**Observed:** tick, sleep, bus, and frame facts are in [`core.h`](../../../../include/virtuasaturn/core.h),
[`core.c`](../../../../src/core.c), and the [API contract](../../../../docs/api-contract.md).
**Source:** documented VDP1 controls are summarized in the [approved scope](../../../research/v1.2-scope/SUMMARY.md).
**Model choices:** separate device budget, sleep-time progress, staged publication, and VRAM sampling order.
**Unknown:** register tuple/widths, transitions, work quota, completion boundary, and composition tuple; resolve before Phase 12 without treating synthetic timing as hardware timing.

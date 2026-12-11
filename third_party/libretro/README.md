# Vendored libretro API header

`libretro.h` is an unmodified copy of the libretro API header. It is included
as a system header by the optional `VS_ENABLE_LIBRETRO` build target and is
not part of the deterministic machine.

- Source URL: <https://github.com/libretro/libretro-common/blob/ae22debd425c33fe355ac2e51d9a140d7e8b3fa6/include/libretro.h>
- Upstream repository: <https://github.com/libretro/libretro-common>
- Resolved commit: `ae22debd425c33fe355ac2e51d9a140d7e8b3fa6`
- Retrieved: 2026-12-10
- File: `libretro.h`
- SHA-256: `469b0fbe2919ca9f5372b48a94ff8af51f70ee00c364798ec70670ecf6b7f9da`
- License: MIT; Copyright (C) 2010-2024 The RetroArch team (see `LICENSE` in
  this directory).

The header declares `RETRO_API_VERSION` 1. The project's root `NOTICE` records
the MIT notice for this vendored header; the project itself remains
Apache-2.0.

## Docker base image

- Image: `debian:bookworm-slim@sha256:e67eeead736ff7bbe258ef088bff683635c561b1fcfefad0806c1df4ab49ce0e`
- Retrieved: 2026-12-10
- Artifact verification: 2026-12-11 (pinned `linux/amd64` Docker build;
  `scripts/verify_libretro_artifact.sh` checks the ELF class, SONAME, the 25
  `retro_*` exports, the absence of `vs_*` exports and the libc-only
  dependency set; the two clean builds are compared byte for byte).
- Apt packages (`build-essential`, `cmake`, `ca-certificates`, `python3`,
  `file`) are not version-pinned; they resolve from the live bookworm
  repositories. Cross-time reproducibility is therefore not guaranteed — the
  byte-for-byte comparison proves reproducibility within a single image build.

#!/bin/sh
# Run the pinned-image libretro smoke, optionally bind-mounting host-built
# fixtures for profiles 6-8 and the optional profile-9, profile-11 and
# profile-12 demos.
#
# The pinned image has no sh-elf toolchain and .dockerignore excludes build*/,
# so per-profile fixtures are built on the host and mounted read-only. This
# script never writes into the repository.
#
# Usage: scripts/libretro_smoke_docker.sh --image <tag> [--build]
#            [--fixture <6|7|8> <host-path>]... [--demo9 <host-path>]
#            [--demo11 <host-path>] [--demo12 <host-path>]
set -eu
# Disable pathname expansion: the intentional unquoted $mounts/$extra
# expansions must word-split without glob-expanding a fixture or demo path
# that contains * ? or [ into unrelated filenames.
set -f

# Resolve the repository root from this script's own location so --build works
# from any working directory: the Dockerfile and build context belong to the
# project, not the caller's cwd.
SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
PROJECT_ROOT=$(CDPATH= cd -- "$SCRIPT_DIR/.." && pwd)

usage() {
    printf '%s\n' \
        "usage: $0 --image <tag> [--build] [--fixture <6|7|8> <host-path>]... [--demo9 <host-path>] [--demo11 <host-path>] [--demo12 <host-path>]" \
        >&2
    exit 2
}

image=""
do_build=0
demo9_supplied=0
demo11_supplied=0
demo12_supplied=0
mounts=""
extra=""

require_no_whitespace() {
    case "$1" in
        *[[:space:]]*)
            printf '%s\n' "$0: paths containing whitespace are not supported: $1" >&2
            exit 2
            ;;
    esac
}

add_fixture() {
    profile=$1
    host_path=$2

    require_no_whitespace "$host_path"
    if [ ! -f "$host_path" ]; then
        printf '%s\n' "$0: fixture path does not exist: $host_path" >&2
        exit 1
    fi
    # docker run -v rejects a relative source, so resolve the parent directory.
    host_dir=$(CDPATH= cd -- "$(dirname -- "$host_path")" && pwd)
    base=$(basename -- "$host_path")
    mounts="$mounts -v $host_dir:/fixtures/$profile:ro"
    extra="$extra --fixture $profile /fixtures/$profile/$base"
}

add_demo9() {
    host_path=$1

    require_no_whitespace "$host_path"
    if [ ! -f "$host_path" ]; then
        printf '%s\n' "$0: demo9 path does not exist: $host_path" >&2
        exit 1
    fi
    host_dir=$(CDPATH= cd -- "$(dirname -- "$host_path")" && pwd)
    base=$(basename -- "$host_path")
    mounts="$mounts -v $host_dir:/demo9:ro"
    extra="$extra --demo9 /demo9/$base"
    demo9_supplied=1
}

add_demo11() {
    host_path=$1

    require_no_whitespace "$host_path"
    if [ ! -f "$host_path" ]; then
        printf '%s\n' "$0: demo11 path does not exist: $host_path" >&2
        exit 1
    fi
    host_dir=$(CDPATH= cd -- "$(dirname -- "$host_path")" && pwd)
    base=$(basename -- "$host_path")
    mounts="$mounts -v $host_dir:/demo11:ro"
    extra="$extra --demo11 /demo11/$base"
    demo11_supplied=1
}

add_demo12() {
    host_path=$1

    require_no_whitespace "$host_path"
    if [ ! -f "$host_path" ]; then
        printf '%s\n' "$0: demo12 path does not exist: $host_path" >&2
        exit 1
    fi
    host_dir=$(CDPATH= cd -- "$(dirname -- "$host_path")" && pwd)
    base=$(basename -- "$host_path")
    mounts="$mounts -v $host_dir:/demo12:ro"
    extra="$extra --demo12 /demo12/$base"
    demo12_supplied=1
}

while [ $# -gt 0 ]; do
    case "$1" in
        --image)
            [ $# -ge 2 ] || usage
            image=$2
            shift 2
            ;;
        --build)
            do_build=1
            shift
            ;;
        --fixture)
            [ $# -ge 3 ] || usage
            case "$2" in
                6|7|8) ;;
                *) usage ;;
            esac
            add_fixture "$2" "$3"
            shift 3
            ;;
        --demo9)
            [ $# -ge 2 ] || usage
            add_demo9 "$2"
            shift 2
            ;;
        --demo11)
            [ $# -ge 2 ] || usage
            add_demo11 "$2"
            shift 2
            ;;
        --demo12)
            [ $# -ge 2 ] || usage
            add_demo12 "$2"
            shift 2
            ;;
        *)
            usage
            ;;
    esac
done

if [ -z "$image" ]; then
    usage
fi

if [ "$do_build" -eq 1 ]; then
    # --load is required so the image lands in the local daemon the following
    # docker run uses; a docker-container or remote builder otherwise leaves it
    # out.
    docker buildx build --platform linux/amd64 --load \
        -f "$PROJECT_ROOT/Dockerfile.libretro" -t "$image" "$PROJECT_ROOT"
else
    if ! docker image inspect "$image" >/dev/null 2>&1; then
        printf '%s\n' "$0: image $image not found; pass --build" >&2
        exit 1
    fi
fi

# Exercise the committed profile-9 demo by default: the image already carries
# it, so the only missing input was a host path. An explicit --demo9 overrides
# this. The probe runs the image's own `test`, so the pinned image decides.
if [ "$demo9_supplied" -eq 0 ]; then
    image_demo9=/src/tests/fixtures/command-demo/command-demo.vsimg
    if docker run --rm "$image" test -f "$image_demo9" >/dev/null 2>&1; then
        extra="$extra --demo9 $image_demo9"
    fi
fi

# Exercise the committed profile-11 dual-plane demo by default, mirroring the
# profile-9 demo probe. An explicit --demo11 overrides this.
if [ "$demo11_supplied" -eq 0 ]; then
    image_demo11=/src/tests/fixtures/dual-plane-demo/dual-plane-demo.vsimg
    if docker run --rm "$image" test -f "$image_demo11" >/dev/null 2>&1; then
        extra="$extra --demo11 $image_demo11"
    fi
fi

# Exercise the committed profile-12 VDP1 breadth demo by default, mirroring the
# profile-9 and profile-11 demo probes. An explicit --demo12 overrides this.
if [ "$demo12_supplied" -eq 0 ]; then
    image_demo12=/src/tests/fixtures/vdp1-breadth-demo/vdp1-breadth-demo.vsimg
    if docker run --rm "$image" test -f "$image_demo12" >/dev/null 2>&1; then
        extra="$extra --demo12 $image_demo12"
    fi
fi

# Unquoted $mounts/$extra are intentional word splits; whitespace paths are
# rejected above.
# shellcheck disable=SC2086
docker run --rm $mounts "$image" \
    /src/build-libretro/libretro_smoke \
    /src/build-libretro/virtuasaturn_libretro.so \
    /src/tests/fixtures/audio-four-cell-game/demo.vsimg \
    /src/tests/fixtures/audio-four-cell-game/reference-16-frame.wav \
    /src/virtuasaturn_libretro.info \
    $extra

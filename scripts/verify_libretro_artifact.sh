#!/bin/sh
# Assert the ABI and dependency shape of the built libretro core.
#
# Usage: scripts/verify_libretro_artifact.sh <virtuasaturn_libretro.so>
#
# Fails unless the file is an ELF 64-bit x86-64 shared object, its SONAME is
# the unversioned virtuasaturn_libretro.so, its dynamic symbol table defines
# exactly the 25 libretro retro_* exports and no vs_* internals, and it
# depends only on libc and the dynamic loader.
set -eu

if [ "$#" -ne 1 ]; then
    echo "usage: $0 <virtuasaturn_libretro.so>" >&2
    exit 2
fi

core=$1
if [ ! -f "$core" ]; then
    echo "artifact: not a file: $core" >&2
    exit 1
fi

fail() {
    echo "artifact: $*" >&2
    exit 1
}

file_output=$(file -b "$core")
case "$file_output" in
    *"ELF 64-bit"*) ;;
    *) fail "not an ELF 64-bit object: $file_output" ;;
esac
case "$file_output" in
    *"x86-64"*) ;;
    *) fail "not an x86-64 object: $file_output" ;;
esac
case "$file_output" in
    *"shared object"*) ;;
    *) fail "not a shared object: $file_output" ;;
esac

if ! readelf -d "$core" | grep -Fq 'Library soname: [virtuasaturn_libretro.so]'; then
    fail "SONAME is not the unversioned virtuasaturn_libretro.so"
fi

expected=$(cat <<'EOF'
retro_api_version
retro_cheat_reset
retro_cheat_set
retro_deinit
retro_get_memory_data
retro_get_memory_size
retro_get_region
retro_get_system_av_info
retro_get_system_info
retro_init
retro_load_game
retro_load_game_special
retro_reset
retro_run
retro_serialize
retro_serialize_size
retro_set_audio_sample
retro_set_audio_sample_batch
retro_set_controller_port_device
retro_set_environment
retro_set_input_poll
retro_set_input_state
retro_set_video_refresh
retro_unload_game
retro_unserialize
EOF
)
actual=$(nm -D --defined-only "$core" | awk '{print $NF}' | LC_ALL=C sort)
if [ "$actual" != "$expected" ]; then
    fail "defined dynamic symbols differ from the 25 retro_* exports:
expected:
$expected
actual:
$actual"
fi

if nm -D --defined-only "$core" | grep -Eq '[[:space:]]vs_'; then
    fail "the artifact leaks a vs_* symbol"
fi

ldd_output=$(ldd "$core")
dependencies=$(printf '%s\n' "$ldd_output" | awk '{print $1}')
for dependency in $dependencies; do
    case "$dependency" in
        linux-vdso.so.1|libc.so.6|/lib64/ld-linux-x86-64.so.2|/lib/ld-linux-x86-64.so.2) ;;
        *) fail "unexpected shared-library dependency: $dependency" ;;
    esac
done
printf '%s\n' "$dependencies" | grep -qx 'libc.so.6' || fail "libc.so.6 is not a dependency"
printf '%s\n' "$dependencies" | grep -Eq '^/(lib64/|lib/)ld-linux-x86-64\.so\.2$' \
    || fail "the x86-64 dynamic loader is not a dependency"

echo "artifact: PASS ($core)"

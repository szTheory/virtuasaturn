#!/bin/sh
set -eu

SCRIPT_DIR=$(CDPATH= cd "$(dirname "$0")" && pwd)
PROJECT_ROOT=$(CDPATH= cd "$SCRIPT_DIR/.." && pwd)

if [ "$#" -gt 1 ]; then
    printf '%s\n' "usage: $0 [--sanitize]" >&2
    exit 2
fi

BUILD_DIR="$PROJECT_ROOT/build/native"
SANITIZERS=OFF
if [ "${1-}" = "--sanitize" ]; then
    BUILD_DIR="$PROJECT_ROOT/build/sanitize"
    SANITIZERS=ON
elif [ "$#" -ne 0 ]; then
    printf '%s\n' "usage: $0 [--sanitize]" >&2
    exit 2
fi

cmake -S "$PROJECT_ROOT" -B "$BUILD_DIR" \
    -DCMAKE_BUILD_TYPE=Debug \
    -DBUILD_TESTING=ON \
    -DVS_ENABLE_SANITIZERS="$SANITIZERS"
cmake --build "$BUILD_DIR"
ctest --test-dir "$BUILD_DIR" --output-on-failure --no-tests=error

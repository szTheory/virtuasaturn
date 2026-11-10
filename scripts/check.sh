#!/bin/sh
set -eu

SCRIPT_DIR=$(CDPATH= cd "$(dirname "$0")" && pwd)
PROJECT_ROOT=$(CDPATH= cd "$SCRIPT_DIR/.." && pwd)

if [ "$#" -gt 1 ] || { [ "$#" -eq 1 ] && [ "$1" != "--sanitize" ]; }; then
    printf '%s\n' "usage: $0 [--sanitize]" >&2
    exit 2
fi
exec python3 "$PROJECT_ROOT/scripts/check.py" "$@"

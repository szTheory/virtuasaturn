#!/bin/sh
set -eu

SCRIPT_DIR=$(CDPATH= cd "$(dirname "$0")" && pwd)
PROJECT_ROOT=$(CDPATH= cd "$SCRIPT_DIR/.." && pwd)

for argument in "$@"; do
    case "$argument" in
        --headless|--native|--sanitize) ;;
        *)
            printf '%s\n' "usage: $0 [--headless|--native] [--sanitize]" >&2
            exit 2
            ;;
    esac
done
exec python3 "$PROJECT_ROOT/scripts/check.py" "$@"

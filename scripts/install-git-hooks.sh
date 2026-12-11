#!/bin/sh
# Install the repository's tracked git hooks.
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
chmod +x "$ROOT/.githooks/post-commit" "$ROOT/.githooks/pre-push" "$ROOT/scripts/planning.sh" 2>/dev/null || true
git -C "$ROOT" config core.hooksPath .githooks
echo "installed: core.hooksPath=.githooks"

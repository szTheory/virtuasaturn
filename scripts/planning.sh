#!/bin/sh
# Private planning-repository helper.
#
# The planning tree lives in its own private git repository at `.planning/`,
# ignored by the public repository. OpenGSD reads and writes it normally; its
# commits are routed there by gsd-core/bin/gsd-tools.cjs. This script covers
# the operations the shim does not: sync, push, pull and setup.
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
PLANNING="$ROOT/.planning"

usage() {
  cat <<'EOF'
Usage: scripts/planning.sh <command> [args]

  status            Show the private planning repository status.
  commit [message]  Commit all planning changes (default message: planning sync).
  push              Commit any pending changes, then push to the private remote.
  pull              Fast-forward pull from the private remote.
  setup <url>       Clone the private planning repository into .planning.
  doctor            Report repository, remote and sync state.
EOF
}

require_repo() {
  if [ ! -d "$PLANNING/.git" ]; then
    echo "planning repo not found at $PLANNING" >&2
    echo "run: scripts/planning.sh setup <private-repo-url>" >&2
    exit 1
  fi
}

command=${1:-}
[ -n "$command" ] || { usage; exit 2; }
shift || true

case "$command" in
  status)
    require_repo
    git -C "$PLANNING" status --short
    ;;
  commit)
    require_repo
    message=${1:-"planning sync $(date -u +%Y-%m-%dT%H:%M:%SZ)"}
    git -C "$PLANNING" add -A
    if git -C "$PLANNING" diff --cached --quiet; then
      echo "planning: nothing to commit"
    else
      git -C "$PLANNING" commit -m "$message"
    fi
    ;;
  push)
    require_repo
    "$0" commit "${1:-planning sync}"
    if git -C "$PLANNING" rev-parse --abbrev-ref '@{u}' >/dev/null 2>&1; then
      git -C "$PLANNING" push
    else
      git -C "$PLANNING" push -u origin main
    fi
    ;;
  pull)
    require_repo
    git -C "$PLANNING" pull --ff-only
    ;;
  setup)
    url=${1:-}
    [ -n "$url" ] || { echo "usage: scripts/planning.sh setup <private-repo-url>" >&2; exit 2; }
    if [ -d "$PLANNING/.git" ]; then
      echo "planning repo already present at $PLANNING" >&2
      exit 1
    fi
    if [ -e "$PLANNING" ] && [ -n "$(ls -A "$PLANNING" 2>/dev/null)" ]; then
      echo "$PLANNING exists and is not empty; move it aside first" >&2
      exit 1
    fi
    git clone "$url" "$PLANNING"
    ;;
  doctor)
    if [ ! -d "$PLANNING/.git" ]; then
      echo "planning repo: absent"
      exit 0
    fi
    echo "planning repo: present"
    echo "remote: $(git -C "$PLANNING" remote get-url origin 2>/dev/null || echo none)"
    dirty=$(git -C "$PLANNING" status --porcelain | wc -l | tr -d ' ')
    echo "uncommitted: $dirty"
    if git -C "$PLANNING" rev-parse --abbrev-ref '@{u}' >/dev/null 2>&1; then
      ahead=$(git -C "$PLANNING" rev-list --count '@{u}..HEAD')
      echo "unpushed: $ahead"
    else
      echo "unpushed: no upstream"
    fi
    ;;
  *)
    usage
    exit 2
    ;;
esac

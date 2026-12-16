#!/usr/bin/env bash
# One-command owner-run publication for VirtuaSaturn.
#
# Sequence: preflight -> planning push -> publish dry-run -> publish.
# Stops at the first failure and writes build/release/publish-result.txt.
#
# The tag is derived from the manifest version (`v<version>`), so the same
# wrapper serves every release. The manifest version and milestone are exported
# so scripts/release.sh uses the recorded identity, not its compiled defaults.
#
# Usage:
#   bash scripts/publish_release.sh               # publish the prepared artifact
#   bash scripts/publish_release.sh --verify-only # preflight + dry-run only (no push, no publish)
#
# This wrapper never rebuilds and never edits the manifest, audit, or notes.
set -uo pipefail

ROOT=$(git rev-parse --show-toplevel 2>/dev/null) || {
  printf 'RESULT: FAILED at preflight — not inside a git repository\n' >&2
  exit 1
}
cd "$ROOT" || exit 1

MODE=publish
case "${1:-}" in
  "") ;;
  --verify-only) MODE=verify ;;
  *) printf 'usage: %s [--verify-only]\n' "$0" >&2; exit 2 ;;
esac

MANIFEST=build/release/release-manifest.txt
RECORD=build/release/owner-deck-record.txt
RESULT_FILE=build/release/publish-result.txt
STEP=preflight

fail() {
  printf 'FAIL[%s]: %s\n' "$STEP" "$1" >&2
  # IN-05: the first failure can precede any directory creation; make the
  # result directory before `tee` so the failure record is always written.
  mkdir -p "$(dirname "$RESULT_FILE")"
  printf 'RESULT: FAILED at %s — %s\n' "$STEP" "$1" | tee "$RESULT_FILE" >&2
  exit 1
}

sha256_of() {
  if command -v shasum >/dev/null 2>&1; then
    shasum -a 256 "$1" | awk '{print $1}'
  else
    sha256sum "$1" | awk '{print $1}'
  fi
}

field() {
  python3 -I scripts/release_gate.py --manifest-field "$MANIFEST" "$1" | head -1
}

# --- Preflight: prove the prepared artifact is the one we will publish ---------
[ -f "$MANIFEST" ] || fail "missing $MANIFEST; run scripts/release.sh --check first"
[ -f "$RECORD" ] || fail "missing $RECORD; the owner Deck record is required"
[ -z "$(git status --porcelain)" ] || fail "public working tree is not clean"

MANIFEST_COMMIT=$(field commit)
MANIFEST_SHA=$(field sha256)
TARBALL=$(field tarball)
VERSION=$(field version)
MILESTONE=$(field milestone)
[ -n "$MANIFEST_COMMIT" ] || fail "could not read the manifest commit"
[ -n "$MANIFEST_SHA" ] || fail "could not read the manifest digest"
[ -n "$TARBALL" ] || fail "could not read the manifest tarball name"
[ -n "$VERSION" ] || fail "could not read the manifest version"
[ -n "$MILESTONE" ] || fail "could not read the manifest milestone"
TAG="v$VERSION"
# IN-02: release.sh falls back to compiled defaults unless these are exported,
# so a future release would silently test and publish the wrong identity.
export VERSION MILESTONE

HEAD_SHA=$(git rev-parse HEAD)
[ "$MANIFEST_COMMIT" = "$HEAD_SHA" ] || \
  fail "HEAD $HEAD_SHA does not equal the manifest commit $MANIFEST_COMMIT; re-run --check and the owner pass"

TARBALL_PATH="build/release/$TARBALL"
[ -f "$TARBALL_PATH" ] || fail "missing $TARBALL_PATH"
ACTUAL_SHA=$(sha256_of "$TARBALL_PATH")
[ "$MANIFEST_SHA" = "$ACTUAL_SHA" ] || \
  fail "tarball digest $ACTUAL_SHA does not equal the manifest digest $MANIFEST_SHA"
grep -q "$MANIFEST_SHA" "$RECORD" || \
  fail "the owner Deck record does not carry the manifest digest"

if git rev-parse -q --verify "refs/tags/$TAG" >/dev/null 2>&1; then
  TAG_SHA=$(git rev-parse "refs/tags/$TAG^{commit}")
  [ "$TAG_SHA" = "$MANIFEST_COMMIT" ] || \
    fail "existing $TAG tag points at $TAG_SHA, not the manifest commit $MANIFEST_COMMIT"
fi

printf 'PASS[preflight]: %s at commit %s, digest %s, owner record present\n' \
  "$TAG" "$MANIFEST_COMMIT" "$MANIFEST_SHA"

if [ "$MODE" = verify ]; then
  STEP=dry-run
  printf '== dry-run: scripts/release.sh --publish --dry-run\n'
  OUT=$(scripts/release.sh --publish --dry-run 2>&1); RC=$?
  printf '%s\n' "$OUT"
  [ "$RC" -eq 0 ] || fail "publish dry-run exited $RC"
  printf '%s\n' "$OUT" | grep -q 'release: PASS (publish dry-run)' || \
    fail "publish dry-run did not print 'release: PASS (publish dry-run)'"
  printf 'RESULT: VERIFY-ONLY PASSED %s — preflight and publish dry-run passed; nothing was pushed or published\n' \
    "$TAG" | tee "$RESULT_FILE"
  exit 0
fi

# --- Planning push: clear the pre-push block before the public push -----------
STEP=planning-push
printf '== planning-push: scripts/planning.sh push\n'
OUT=$(scripts/planning.sh push 2>&1); RC=$?
printf '%s\n' "$OUT"
[ "$RC" -eq 0 ] || fail "planning push exited $RC"
[ -z "$(git -C .planning status --porcelain)" ] || fail "planning tree still has uncommitted changes"
UNPUSHED=$(git -C .planning rev-list --count '@{u}..HEAD' 2>/dev/null || printf 'unknown')
[ "$UNPUSHED" = 0 ] || fail "planning repo still has $UNPUSHED unpushed commit(s)"

# --- Dry run: require the explicit PASS before any publish --------------------
STEP=dry-run
printf '== dry-run: scripts/release.sh --publish --dry-run\n'
OUT=$(scripts/release.sh --publish --dry-run 2>&1); RC=$?
printf '%s\n' "$OUT"
[ "$RC" -eq 0 ] || fail "publish dry-run exited $RC"
printf '%s\n' "$OUT" | grep -q 'release: PASS (publish dry-run)' || \
  fail "publish dry-run did not print 'release: PASS (publish dry-run)'"

# --- Publish: the exact manifest digest, no rebuild ---------------------------
STEP=publish
printf '== publish: scripts/release.sh --publish\n'
OUT=$(scripts/release.sh --publish 2>&1); RC=$?
printf '%s\n' "$OUT"
[ "$RC" -eq 0 ] || fail "publish exited $RC"
printf '%s\n' "$OUT" | grep -q 'release: PASS (publish)' || \
  fail "publish did not print 'release: PASS (publish)'"

printf 'RESULT: PUBLISHED %s at %s, digest %s, tarball %s\n' \
  "$TAG" "$MANIFEST_COMMIT" "$MANIFEST_SHA" "$TARBALL" | tee "$RESULT_FILE"

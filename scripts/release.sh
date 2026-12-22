#!/bin/sh
# Two-stage release driver for the VirtuaSaturn libretro core.
#
# Usage: scripts/release.sh --check [--dry-run]
#        scripts/release.sh --publish [--dry-run]
#
# --check builds the pinned linux/amd64 core, extracts the exact stripped
# artifact, assembles and verifies the release tarball, writes the inner
# SHA256SUMS, the outer .sha256, the generated notes and the release manifest
# (tarball digest, version, milestone, commit and source epoch), runs the docs
# and install-layout gates, the REL-06 public-artifact token guard and the
# read-only public-history audit. It never pushes, tags or creates a GitHub
# release.
#
# --publish runs the same gates, verifies the manifest written by --check so it
# ships that exact artifact without rebuilding, requires an accepted milestone
# audit (passed or non-blocking tech_debt) and a clean tree, creates the
# explicit annotated v<version> tag, proves it with the verifier, then pushes
# main, pushes the tag and creates the GitHub release.
# --dry-run runs the publish gates and prints those commands without executing
# them. The milestone audit is the orchestrator's post-phase step, not phase
# execution.
set -eu

SCRIPT_DIR=$(CDPATH= cd "$(dirname "$0")" && pwd)
PROJECT_ROOT=$(CDPATH= cd "$SCRIPT_DIR/.." && pwd)

VERSION=${VERSION:-0.3.7} # x-release-please-version
MILESTONE=${MILESTONE:-v1.15}
TARBALL="virtuasaturn-v${VERSION}-linux-x86_64.tar.gz"
OUT="$PROJECT_ROOT/build/release"
MILESTONE_AUDIT_OVERRIDE=${MILESTONE_AUDIT:-}
MILESTONE_AUDIT=${MILESTONE_AUDIT:-$PROJECT_ROOT/.planning/milestones/${MILESTONE}-MILESTONE-AUDIT.md}
CHECK_SCRIPT=${CHECK_SCRIPT:-$SCRIPT_DIR/check.sh}
AUDIT_SCRIPT=${AUDIT_SCRIPT:-$SCRIPT_DIR/audit_public_history.py}
GATE_SCRIPT=${GATE_SCRIPT:-$SCRIPT_DIR/release_gate.py}
BASE_IMAGE="debian:bookworm-slim@sha256:e67eeead736ff7bbe258ef088bff683635c561b1fcfefad0806c1df4ab49ce0e"
BUILD_IMAGE="virtuasaturn-libretro:${VERSION}"
NOTES_SOURCE="$PROJECT_ROOT/docs/release-notes-v${VERSION}.md"

MODE=
DRY_RUN=false
CI_MODE=false
for argument in "$@"; do
    case "$argument" in
        --check|--publish)
            if [ -n "$MODE" ]; then
                printf '%s\n' "usage: $0 --check|--publish [--dry-run] [--ci]" >&2
                exit 2
            fi
            MODE=$argument
            ;;
        --dry-run)
            DRY_RUN=true
            ;;
        --ci)
            # CI has Docker but not the local test-only sh-elf toolchain, so the
            # builder self-test is skipped; the committed .vsimg is already
            # digest-pinned by CMake at configure time.
            CI_MODE=true
            ;;
        *)
            printf '%s\n' "usage: $0 --check|--publish [--dry-run]" >&2
            exit 2
            ;;
    esac
done
if [ -z "$MODE" ]; then
    printf '%s\n' "usage: $0 --check|--publish [--dry-run]" >&2
    exit 2
fi
if [ "$DRY_RUN" = true ] && [ "$MODE" = --check ]; then
    printf '%s\n' "usage: $0 --check|--publish [--dry-run]" >&2
    exit 2
fi

fail() {
    printf '%s\n' "release: $*" >&2
    exit 1
}

sha256_of() {
    # WR-06: no `sha256sum | awk` pipe, so `set -e` sees the hash tool's
    # status; the result must be one non-empty 64-character lowercase hex
    # digest. IN-03: prefer sha256sum, fall back to macOS `shasum -a 256`.
    if command -v sha256sum >/dev/null 2>&1; then
        digest=$(sha256sum "$1") || fail "sha256sum failed for $1"
    elif command -v shasum >/dev/null 2>&1; then
        digest=$(shasum -a 256 "$1") || fail "shasum failed for $1"
    else
        fail "neither sha256sum nor shasum is available"
    fi
    digest=${digest%% *}
    case "$digest" in
        ""|*[!0-9a-f]*) fail "sha256sum produced a malformed digest for $1" ;;
    esac
    [ "${#digest}" -eq 64 ] || fail "sha256sum produced a malformed digest for $1"
    printf '%s\n' "$digest"
}

sha256_files() {
    # IN-03: write a `sha256sum -c`-compatible SHA256SUMS with either tool.
    # `shasum -a 256` emits the same `hash  name` layout.
    output=$1
    shift
    if command -v sha256sum >/dev/null 2>&1; then
        sha256sum "$@" > "$output" || fail "sha256sum failed for $output"
    elif command -v shasum >/dev/null 2>&1; then
        shasum -a 256 "$@" > "$output" || fail "shasum failed for $output"
    else
        fail "neither sha256sum nor shasum is available"
    fi
}

require_clean_tree() {
    if [ -n "$(git -C "$PROJECT_ROOT" status --porcelain)" ]; then
        fail "dirty tree; commit the release changes before releasing"
    fi
}

require_tag_absent() {
    if git -C "$PROJECT_ROOT" rev-parse --verify --quiet "refs/tags/v${VERSION}" \
            >/dev/null 2>&1; then
        fail "tag v${VERSION} already exists"
    fi
}

require_tag_state() {
    # 46 IN-11: a failed publish may leave the tag behind. Accept an existing
    # tag only when it points at the manifest commit, so a re-run resumes
    # instead of refusing; a foreign tag still fails loudly.
    manifest_commit=$(python3 -I "$GATE_SCRIPT" --manifest-field \
        "$OUT/release-manifest.txt" commit)
    if git -C "$PROJECT_ROOT" rev-parse --verify --quiet "refs/tags/v${VERSION}" \
            >/dev/null 2>&1; then
        tag_commit=$(git -C "$PROJECT_ROOT" rev-parse "refs/tags/v${VERSION}^{commit}")
        [ "$tag_commit" = "$manifest_commit" ] \
            || fail "tag v${VERSION} points at $tag_commit, not the manifest commit $manifest_commit"
    fi
}

require_publish_branch() {
    current_branch=$(git -C "$PROJECT_ROOT" symbolic-ref --short HEAD 2>/dev/null || true)
    [ "$current_branch" = main ] \
        || fail "publish must run from main (current: ${current_branch:-detached HEAD})"
    [ "$(git -C "$PROJECT_ROOT" rev-parse HEAD)" \
        = "$(git -C "$PROJECT_ROOT" rev-parse refs/heads/main)" ] \
        || fail "HEAD does not match refs/heads/main"
}

require_owner_record() {
    # The owner record is produced after --check, so it stays untracked; a
    # tracked commit would break the manifest commit/clean-tree gate. The gate
    # binds the record to the exact manifest digest as a whole token.
    [ -s "$OUT/owner-deck-record.txt" ] \
        || fail "owner Deck record missing or empty: $OUT/owner-deck-record.txt"
    python3 -I "$GATE_SCRIPT" --owner-record "$OUT/owner-deck-record.txt" \
        --manifest "$OUT/release-manifest.txt" \
        || fail "owner Deck record does not bind the manifest digest: $OUT/owner-deck-record.txt"
}

require_milestone_audit() {
    # The audit lives beside the roadmap while the milestone is open and moves
    # into milestones/ when it is archived, so resolve either location before
    # giving up. MILESTONE_AUDIT overrides both.
    if [ ! -f "$MILESTONE_AUDIT" ] && [ -z "${MILESTONE_AUDIT_OVERRIDE:-}" ]; then
        if [ -f "$PROJECT_ROOT/.planning/${MILESTONE}-MILESTONE-AUDIT.md" ]; then
            MILESTONE_AUDIT="$PROJECT_ROOT/.planning/${MILESTONE}-MILESTONE-AUDIT.md"
        fi
    fi
    [ -f "$MILESTONE_AUDIT" ] || fail "milestone audit missing: $MILESTONE_AUDIT"
    mkdir -p "$OUT"
    python3 -I "$GATE_SCRIPT" --audit "$MILESTONE_AUDIT" \
        --milestone "$MILESTONE" \
        --debt-out "$OUT/accepted-debt.txt" \
        || fail "milestone audit refused: $MILESTONE_AUDIT"
}

require_inputs() {
    for input in \
        "$PROJECT_ROOT/virtuasaturn_libretro.info" \
        "$PROJECT_ROOT/LICENSE" \
        "$PROJECT_ROOT/NOTICE" \
        "$PROJECT_ROOT/third_party/libretro/LICENSE" \
        "$PROJECT_ROOT/tests/fixtures/audio-four-cell-game/demo.vsimg" \
        "$PROJECT_ROOT/tests/fixtures/command-demo/command-demo.vsimg" \
        "$PROJECT_ROOT/tests/fixtures/dual-plane-demo/dual-plane-demo.vsimg" \
        "$PROJECT_ROOT/tests/fixtures/vdp1-breadth-demo/vdp1-breadth-demo.vsimg" \
        "$PROJECT_ROOT/INSTALL.md" \
        "$PROJECT_ROOT/docs/es-de-route.md"; do
        [ -f "$input" ] || fail "release input missing: $input"
    done
}

run_audit_gate() {
    # --base HEAD classifies every blob and message reachable from the release
    # commit as public, so any finding in the history about to be pushed is
    # blocking. Local-only objects on other refs stay classified local.
    python3 -I "$AUDIT_SCRIPT" --repo "$PROJECT_ROOT" \
        --base "$(git -C "$PROJECT_ROOT" rev-parse HEAD)" \
        --report "$OUT/audit.txt"
    if grep -Eq 'public=[1-9]' "$OUT/audit.txt"; then
        fail "public-history audit reports public findings"
    fi
}

run_check() {
    SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH:-$(git -C "$PROJECT_ROOT" log -1 --format=%ct)}
    mkdir -p "$OUT"
    require_inputs
    # WR-09: execute both gate self-tests before the long Docker build, so a
    # regression in the parser, the debt rule or the verifier blocks early.
    python3 -I "$GATE_SCRIPT" --self-test
    python3 -I "$PROJECT_ROOT/scripts/verify_release.py" --self-test
    # WR-03: the dual-plane and vdp1-breadth demos' admission controls and their
    # two-build reproducibility runs only run through the builder's self-test,
    # and no CTest invokes them. Run both on the host before Docker so manifest
    # recipe, layout, run-count or toolchain drift blocks early. Output stays
    # under the gitignored build/, so the clean-tree gate is unaffected.
    if [ "$CI_MODE" != "true" ]; then
        python3 -I "$PROJECT_ROOT/scripts/build_sh2_tracer.py" \
            --fixture dual-plane-demo \
            --output-dir "$PROJECT_ROOT/build/dual-plane-demo" \
            --verify --self-test
        python3 -I "$PROJECT_ROOT/scripts/build_sh2_tracer.py" \
            --fixture vdp1-breadth-demo \
            --output-dir "$PROJECT_ROOT/build/vdp1-breadth-demo" \
            --verify --self-test
    fi

    printf '%s\n' "release: building the pinned linux/amd64 core"
    docker buildx build --platform linux/amd64 --load \
        --build-arg SOURCE_DATE_EPOCH="$SOURCE_DATE_EPOCH" \
        -f "$PROJECT_ROOT/Dockerfile.libretro" \
        -t "$BUILD_IMAGE" "$PROJECT_ROOT"

    CONTAINER=$(docker create "$BUILD_IMAGE")
    cleanup_container() {
        docker rm -f "$CONTAINER" >/dev/null 2>&1 || true
    }
    trap cleanup_container EXIT INT TERM
    docker cp "$CONTAINER:/src/build-libretro/virtuasaturn_libretro.so" \
        "$OUT/virtuasaturn_libretro.so"
    # Copy the real `cmake --install` tree out of the image before the container
    # is removed; the verifier asserts it at the exact two libretro paths.
    rm -rf "$OUT/install"
    mkdir -p "$OUT/install"
    docker cp "$CONTAINER:/tmp/vs-install/." "$OUT/install"
    cleanup_container
    trap - EXIT INT TERM

    STAGE="$OUT/stage"
    rm -rf "$STAGE"
    mkdir -p "$STAGE"
    cp "$OUT/virtuasaturn_libretro.so" "$STAGE/virtuasaturn_libretro.so"
    cp "$PROJECT_ROOT/virtuasaturn_libretro.info" \
        "$STAGE/virtuasaturn_libretro.info"
    cp "$PROJECT_ROOT/LICENSE" "$STAGE/LICENSE"
    cp "$PROJECT_ROOT/NOTICE" "$STAGE/NOTICE"
    cp "$PROJECT_ROOT/third_party/libretro/LICENSE" "$STAGE/LICENSE-libretro"
    cp "$PROJECT_ROOT/tests/fixtures/audio-four-cell-game/demo.vsimg" \
        "$STAGE/demo.vsimg"
    cp "$PROJECT_ROOT/tests/fixtures/command-demo/command-demo.vsimg" \
        "$STAGE/command-demo.vsimg"
    cp "$PROJECT_ROOT/tests/fixtures/dual-plane-demo/dual-plane-demo.vsimg" \
        "$STAGE/dual-plane-demo.vsimg"
    cp "$PROJECT_ROOT/tests/fixtures/vdp1-breadth-demo/vdp1-breadth-demo.vsimg" \
        "$STAGE/vdp1-breadth-demo.vsimg"
    cp "$PROJECT_ROOT/INSTALL.md" "$STAGE/INSTALL.md"
    mkdir -p "$STAGE/docs"
    cp "$PROJECT_ROOT/docs/es-de-route.md" "$STAGE/docs/es-de-route.md"
    (
        cd "$STAGE"
        sha256_files SHA256SUMS virtuasaturn_libretro.so virtuasaturn_libretro.info \
            LICENSE NOTICE LICENSE-libretro demo.vsimg command-demo.vsimg \
            dual-plane-demo.vsimg vdp1-breadth-demo.vsimg INSTALL.md \
            docs/es-de-route.md
    )

    docker run --rm \
        -e SOURCE_DATE_EPOCH="$SOURCE_DATE_EPOCH" \
        -e TARBALL="$TARBALL" \
        -v "$STAGE:/stage:ro" \
        -v "$OUT:/out" \
        "$BASE_IMAGE" \
        sh -c 'set -eu; cd /stage && tar --sort=name --mtime="@${SOURCE_DATE_EPOCH}" \
            --owner=0 --group=0 --numeric-owner -cf "/out/${TARBALL%.tar.gz}.tar" \
            virtuasaturn_libretro.so virtuasaturn_libretro.info LICENSE NOTICE \
            LICENSE-libretro demo.vsimg command-demo.vsimg dual-plane-demo.vsimg \
            vdp1-breadth-demo.vsimg INSTALL.md docs/es-de-route.md SHA256SUMS \
            && gzip -n -f "/out/${TARBALL%.tar.gz}.tar"'

    TARBALL_DIGEST=$(sha256_of "$OUT/$TARBALL")
    printf '%s  %s\n' "$TARBALL_DIGEST" "$TARBALL" > "$OUT/$TARBALL.sha256"

    # The release body is release-please's CHANGELOG in the automated flow; a
    # hand-named notes source is optional and, when present, is also written as
    # a release asset.
    if [ -f "$NOTES_SOURCE" ]; then
        sed "s/{{TARBALL_SHA256}}/$TARBALL_DIGEST/g" "$NOTES_SOURCE" \
            > "$OUT/RELEASE-NOTES-v${VERSION}.md"
    else
        # No hand-authored notes for this version: render the standard shape so
        # a patch release never blocks on authoring toil.
        python3 -I "$PROJECT_ROOT/scripts/render_release_notes.py" \
            --version "$VERSION" --output "$OUT/RELEASE-NOTES-v${VERSION}.md" --force
        sed -i.bak "s/{{TARBALL_SHA256}}/$TARBALL_DIGEST/g" \
            "$OUT/RELEASE-NOTES-v${VERSION}.md" && rm -f "$OUT/RELEASE-NOTES-v${VERSION}.md.bak"
    fi

    # The verifier asserts the real `cmake --install` tree copied from the image
    # at the exact two libretro paths; a drifted CMake destination fails here.
    python3 -I "$PROJECT_ROOT/scripts/verify_release.py" \
        --tarball "$OUT/$TARBALL" \
        --build-so "$OUT/virtuasaturn_libretro.so" \
        --version "$VERSION" \
        --tag-format "v${VERSION}" \
        --docs-root "$PROJECT_ROOT" \
        --docs-only \
        --notes "$OUT/RELEASE-NOTES-v${VERSION}.md" \
        --install-layout "$OUT/install"

    run_audit_gate
    # REL-06/W2: run the public-artifact guards in --check too, so an internal
    # phase token or a private path in a shipped public file blocks before
    # --publish.
    python3 -B -m unittest discover -s "$PROJECT_ROOT/tests" \
        -p 'qualification_evidence_contract.py' \
        -k PublicArtifactPhaseNumbers -k PublicArtifactPrivatePaths \
        || fail "public-artifact guards failed"
    # Record the exact artifact --publish must ship: digest, version, milestone,
    # commit and source epoch. build/ is gitignored, so this never dirties the
    # tree the publish gate checks.
    python3 -I "$GATE_SCRIPT" --write-manifest "$OUT/release-manifest.txt" \
        --tarball "$OUT/$TARBALL" \
        --version "$VERSION" \
        --milestone "$MILESTONE" \
        --commit "$(git -C "$PROJECT_ROOT" rev-parse HEAD)" \
        --source-epoch "$SOURCE_DATE_EPOCH"
    printf '%s\n' "release: PASS (check)"
}

run_publish_gates() {
    require_clean_tree
    require_publish_branch
    mkdir -p "$OUT"
    # Ship the exact --check artifact: the manifest digest, commit and clean
    # tree must match before any tag or push.
    python3 -I "$GATE_SCRIPT" --verify-manifest "$OUT/release-manifest.txt" \
        --tarball "$OUT/$TARBALL" \
        --repo "$PROJECT_ROOT" \
        --milestone "$MILESTONE" \
        --version "$VERSION"
    require_tag_state
    require_milestone_audit
    "$CHECK_SCRIPT" --headless
    run_audit_gate
}

generate_notes() {
    # Regenerate the notes from the manifest digest so --publish ships the exact
    # --check artifact, then append the accepted debt verbatim. --check keeps
    # its own measured-digest notes and never requires the audit.
    # Each manifest-field capture is one line: the gate prints only the value,
    # never a PASS banner.
    MANIFEST_DIGEST=$(python3 -I "$GATE_SCRIPT" --manifest-field \
        "$OUT/release-manifest.txt" sha256)
    if [ -f "$NOTES_SOURCE" ]; then
        sed "s/{{TARBALL_SHA256}}/$MANIFEST_DIGEST/g" "$NOTES_SOURCE" \
            > "$OUT/RELEASE-NOTES-v${VERSION}.md"
    else
        python3 -I "$PROJECT_ROOT/scripts/render_release_notes.py" \
            --version "$VERSION" --output "$OUT/RELEASE-NOTES-v${VERSION}.md" --force
        sed -i.bak "s/{{TARBALL_SHA256}}/$MANIFEST_DIGEST/g" \
            "$OUT/RELEASE-NOTES-v${VERSION}.md" && rm -f "$OUT/RELEASE-NOTES-v${VERSION}.md.bak"
    fi
    if [ -s "$OUT/accepted-debt.txt" ]; then
        printf '\n' >> "$OUT/RELEASE-NOTES-v${VERSION}.md"
        cat "$OUT/accepted-debt.txt" >> "$OUT/RELEASE-NOTES-v${VERSION}.md"
    fi
    # The owner record is untracked and produced after --check; append it once.
    require_owner_record
    printf '\n' >> "$OUT/RELEASE-NOTES-v${VERSION}.md"
    cat "$OUT/owner-deck-record.txt" >> "$OUT/RELEASE-NOTES-v${VERSION}.md"
    # WR-03/REL-06: the contract guard runs over the template before this
    # append, so scan the assembled notes for an internal phase token or a
    # private path after the accepted debt and owner record are added.
    python3 -I "$GATE_SCRIPT" --check-public-file "$OUT/RELEASE-NOTES-v${VERSION}.md" \
        || fail "generated release notes name an internal phase or a private path"
}

run_publish() {
    run_publish_gates
    require_owner_record
    generate_notes
    # WR-04: the generated notes must name the bytes that will be uploaded.
    python3 -I "$PROJECT_ROOT/scripts/verify_release.py" \
        --tarball "$OUT/$TARBALL" \
        --notes "$OUT/RELEASE-NOTES-v${VERSION}.md"
    # 46 IN-11: resume instead of refusing when an earlier publish stopped after
    # tagging. require_tag_state has already proved any existing tag is ours.
    if ! git -C "$PROJECT_ROOT" rev-parse --verify --quiet "refs/tags/v${VERSION}" \
            >/dev/null 2>&1; then
        git -C "$PROJECT_ROOT" tag -a "v${VERSION}" \
            -m "VirtuaSaturn v${VERSION} (milestone ${MILESTONE})"
    fi
    python3 -I "$PROJECT_ROOT/scripts/verify_release.py" \
        --tarball "$OUT/$TARBALL" \
        --build-so "$OUT/virtuasaturn_libretro.so" \
        --version "$VERSION" \
        --require-tag \
        --repo "$PROJECT_ROOT"
    gh auth status >/dev/null 2>&1 \
        || fail "gh is not authenticated; run gh auth login before publishing"
    git -C "$PROJECT_ROOT" push origin main
    git -C "$PROJECT_ROOT" push origin "v${VERSION}"
    # WR-04: the gates above ran for minutes; re-prove the exact artifact, the
    # manifest identity and the clean tree immediately before upload so a
    # concurrent writer cannot ship unverified bytes.
    python3 -I "$GATE_SCRIPT" --verify-manifest "$OUT/release-manifest.txt" \
        --tarball "$OUT/$TARBALL" \
        --repo "$PROJECT_ROOT" \
        --milestone "$MILESTONE" \
        --version "$VERSION"
    # 46 IN-11: reuse an existing release only when its assets are exactly the
    # tarball and its .sha256; a partial or foreign release fails loudly.
    if (cd "$PROJECT_ROOT" && gh release view "v${VERSION}" >/dev/null 2>&1); then
        release_assets=$(cd "$PROJECT_ROOT" && gh release view "v${VERSION}" \
            --json assets --jq '.assets[].name')
        expected_assets=$(printf '%s\n%s\n' "$TARBALL" "$TARBALL.sha256" | sort)
        actual_assets=$(printf '%s\n' "$release_assets" | sort)
        [ "$actual_assets" = "$expected_assets" ] \
            || fail "release v${VERSION} assets are not exactly $TARBALL and $TARBALL.sha256"
        # WR-05: matching names are not enough. The published bytes must match
        # the manifest artifact before an existing release is reused.
        MANIFEST_DIGEST=$(python3 -I "$GATE_SCRIPT" --manifest-field \
            "$OUT/release-manifest.txt" sha256)
        RESUME_DIR="$OUT/resume-verify"
        rm -rf "$RESUME_DIR"
        mkdir -p "$RESUME_DIR"
        (cd "$PROJECT_ROOT" && gh release download "v${VERSION}" \
            --dir "$RESUME_DIR") \
            || fail "could not download the existing release assets to verify them"
        RESUME_DIGEST=$(sha256_of "$RESUME_DIR/$TARBALL")
        [ "$RESUME_DIGEST" = "$MANIFEST_DIGEST" ] \
            || fail "existing release $TARBALL does not match the manifest digest; delete the release or publish a new version"
        RESUME_OUTER=$(awk '{print $1; exit}' "$RESUME_DIR/$TARBALL.sha256") \
            || fail "existing release $TARBALL.sha256 is unreadable"
        [ "$RESUME_OUTER" = "$MANIFEST_DIGEST" ] \
            || fail "existing release $TARBALL.sha256 does not match the manifest digest; delete the release or publish a new version"
        rm -rf "$RESUME_DIR"
    else
        (
            cd "$PROJECT_ROOT"
            gh release create "v${VERSION}" \
                "$OUT/$TARBALL" "$OUT/$TARBALL.sha256" \
                --title "VirtuaSaturn v${VERSION}" \
                --notes-file "$OUT/RELEASE-NOTES-v${VERSION}.md" \
                --verify-tag --latest
        )
    fi
    printf '%s\n' "release: PASS (publish)"
}

run_publish_dry_run() {
    run_publish_gates
    MANIFEST_DIGEST=$(python3 -I "$GATE_SCRIPT" --manifest-field \
        "$OUT/release-manifest.txt" sha256)
    DEBT_COUNT=0
    if [ -s "$OUT/accepted-debt.txt" ]; then
        DEBT_COUNT=$(grep -c '^- ' "$OUT/accepted-debt.txt" || true)
    fi
    if [ -s "$OUT/owner-deck-record.txt" ]; then
        OWNER_RECORD_STATE="present at $OUT/owner-deck-record.txt"
    else
        OWNER_RECORD_STATE="absent at $OUT/owner-deck-record.txt; a real publish will refuse without it"
    fi
    printf '%s\n' "release: publish dry-run; would run:"
    printf '%s\n' "  manifest: $OUT/release-manifest.txt"
    printf '%s\n' "  digest source: $OUT/$TARBALL sha256 = $MANIFEST_DIGEST"
    printf '%s\n' "  accepted debt: $DEBT_COUNT item(s) in $OUT/accepted-debt.txt"
    printf '%s\n' "  owner Deck record: $OWNER_RECORD_STATE"
    printf '%s\n' "  generate notes: $OUT/RELEASE-NOTES-v${VERSION}.md from $NOTES_SOURCE plus accepted debt and the owner record"
    printf '%s\n' "  tag state: create v${VERSION} only when absent; an existing tag must point at the manifest commit"
    printf '%s\n' "  git tag -a v${VERSION} -m \"VirtuaSaturn v${VERSION} (milestone ${MILESTONE})\" (only when the tag is absent)"
    printf '%s\n' "  gh auth status"
    printf '%s\n' "  release state: reuse v${VERSION} only when its assets are exactly $TARBALL and $TARBALL.sha256 and both match the manifest digest"
    printf '%s\n' "  git push origin main"
    printf '%s\n' "  git push origin v${VERSION}"
    printf '%s\n' "  gh release create v${VERSION} \"$OUT/$TARBALL\" \"$OUT/$TARBALL.sha256\" --title \"VirtuaSaturn v${VERSION}\" --notes-file \"$OUT/RELEASE-NOTES-v${VERSION}.md\" --verify-tag --latest (only when the release is absent)"
    printf '%s\n' "release: PASS (publish dry-run)"
}

validate_identity() {
    # Fail before Docker or git when the caller supplies an unsafe identity.
    printf '%s\n' "$VERSION" | grep -Eq '^[0-9]+\.[0-9]+\.[0-9]+$' \
        || fail "invalid VERSION: $VERSION"
    printf '%s\n' "$MILESTONE" | grep -Eq '^v[0-9]+\.[0-9]+$' \
        || fail "invalid MILESTONE: $MILESTONE"
    # WR-06: a caller-supplied SOURCE_DATE_EPOCH must be a positive integer so a
    # malformed, zero or negative value fails here, not after the multi-minute
    # Docker build. An unset value keeps the pinned-epoch fallback in run_check.
    if [ -n "${SOURCE_DATE_EPOCH:-}" ]; then
        printf '%s\n' "$SOURCE_DATE_EPOCH" | grep -Eq '^[1-9][0-9]*$' \
            || fail "invalid SOURCE_DATE_EPOCH: $SOURCE_DATE_EPOCH"
    fi
}

validate_identity

case "$MODE" in
    --check)
        require_clean_tree
        # In the automated flow release-please creates the tag before the
        # publish job runs --check, so an existing tag is expected there.
        if [ "$CI_MODE" != "true" ]; then
            require_tag_absent
        fi
        run_check
        ;;
    --publish)
        if [ "$DRY_RUN" = true ]; then
            run_publish_dry_run
        else
            run_publish
        fi
        ;;
esac

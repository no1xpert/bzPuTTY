#!/usr/bin/env bash
# Build a release tarball from the current commit.
#
#   bzputty-<ver>.tar.gz          source tree of HEAD, plus:
#                                   COMMIT     the git commit it was built from
#                                   SHA256SUMS SHA-256 of every file inside
#   bzputty-<ver>.tar.gz.sha256   SHA-256 of the tarball itself (upload it
#                                 next to the tarball on the GitHub release)
#
# Usage: scripts/make-release.sh <version> [output-dir]
set -euo pipefail

ver="${1:?usage: scripts/make-release.sh <version> [output-dir]}"
out="${2:-.}"
name="bzputty-${ver}"

cd "$(git rev-parse --show-toplevel)"
if [ -n "$(git status --porcelain)" ]; then
    echo "error: working tree has uncommitted changes; commit first" >&2
    exit 1
fi
mkdir -p "$out"
out="$(cd "$out" && pwd)"

work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
mkdir "$work/$name"
git archive --format=tar HEAD | tar -x -C "$work/$name"
git rev-parse HEAD > "$work/$name/COMMIT"

( cd "$work/$name" &&
  find . -type f ! -name SHA256SUMS -print0 | LC_ALL=C sort -z | xargs -0 sha256sum > SHA256SUMS )

tar --owner=0 --group=0 --numeric-owner --sort=name -C "$work" -czf "$out/$name.tar.gz" "$name"
( cd "$out" && sha256sum "$name.tar.gz" > "$name.tar.gz.sha256" )

echo "commit : $(cat "$work/$name/COMMIT")"
echo "created: $out/$name.tar.gz"
echo "created: $out/$name.tar.gz.sha256"
cat "$out/$name.tar.gz.sha256"

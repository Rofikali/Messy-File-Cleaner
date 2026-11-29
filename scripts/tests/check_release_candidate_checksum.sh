#!/usr/bin/env bash
# RELEASE-PIPELINE-01: locally generated candidate only, no distribution.
set -euo pipefail
umask 077
export LC_ALL=C
test "$#" -eq 1
artifact=$1
test -f "$artifact" && test ! -L "$artifact" && test -s "$artifact"
name=$(basename -- "$artifact")
case "$name" in
  file-cleaner-preview-local.tar.gz|file-cleaner-preview-local.deb) ;;
  *) echo "Unexpected candidate name" >&2; exit 1 ;;
esac
root=$(mktemp -d)
trap 'rm -rf -- "$root"' EXIT
cp -- "$artifact" "$root/$name"
(
  cd "$root"
  sha256sum -- "$name" > SHA256SUMS
  test "$(wc -l < SHA256SUMS)" -eq 1
  awk -v name="$name" 'NF!=2 || length($1)!=64 || $1 !~ /^[0-9a-f]+$/ || $2!=name {exit 1}' SHA256SUMS
  sha256sum --check --strict SHA256SUMS
  # Negative control changes only a private copy; the original is untouched.
  printf 'tamper-control\n' >> "$name"
  if sha256sum --check --strict SHA256SUMS > tamper.log 2>&1; then
    echo 'Checksum verification accepted modified artifact' >&2
    exit 1
  fi
  grep -Fxq "$name: FAILED" tamper.log
  rm -- "$name"
  if sha256sum --check --strict SHA256SUMS > missing.log 2>&1; then
    echo 'Checksum verification accepted missing artifact' >&2
    exit 1
  fi
)
# Verify original candidate bytes against the exact generated manifest.
(
  cd "$(dirname -- "$artifact")"
  sha256sum --check --strict "$root/SHA256SUMS"
)
echo "release_checksum_candidate=$name verified=PASS tamper_rejected=PASS missing_rejected=PASS"

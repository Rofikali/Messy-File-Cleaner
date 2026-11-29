#!/usr/bin/env bash
# REL-01: local non-executing candidate verification, no trust bootstrap.
set -euo pipefail
umask 077
export LC_ALL=C
test "$#" -eq 3 || { echo 'Usage: bash scripts/verify_native_preview.sh CANDIDATE EXPECTED_COMMIT EXPECTED_MANIFEST_SHA256' >&2; exit 1; }
revision=$2; expected_manifest=$3
[[ $revision =~ ^[0-9a-f]{40}$ && $expected_manifest =~ ^[0-9a-f]{64}$ ]] || exit 1
test "$(id -u)" -ne 0 && test "$(uname -s)" = Linux && test "$(uname -m)" = x86_64
test -d "$1" && test ! -L "$1"
candidate=$(realpath -- "$1")
test "$(stat -c '%u:%a' "$candidate")" = "$(id -u):700"
root=$(mktemp -d)
trap 'rm -rf -- "$root"' EXIT
trap 'exit 1' HUP INT TERM
name=file-cleaner-v0.1.0-alpha.1-linux-amd64.tar.gz
files=("$name" candidate.txt version.txt build-identity.txt native-elf.txt preview-safety.txt)
printf '%s\n' "${files[@]}" SHA256SUMS | sort > "$root/expected-tree"
find "$candidate" -mindepth 1 -maxdepth 1 -printf '%f\n' | sort > "$root/observed-tree"
cmp "$root/expected-tree" "$root/observed-tree"
mkdir "$root/bundle"
for file in "${files[@]}" SHA256SUMS; do
  test -f "$candidate/$file" && test ! -L "$candidate/$file"
  cp -- "$candidate/$file" "$root/bundle/$file"
done
cd "$root/bundle"
test "$(sha256sum SHA256SUMS | cut -d ' ' -f 1)" = "$expected_manifest"
test "$(wc -l < SHA256SUMS)" -eq "${#files[@]}"
for i in "${!files[@]}"; do
  line=$(sed -n "$((i+1))p" SHA256SUMS)
  hash=${line:0:64}
  [[ $hash =~ ^[0-9a-f]{64}$ ]] || exit 1
  test "$line" = "$hash  ${files[$i]}"
done
sha256sum --check --strict SHA256SUMS
printf '%s\n' 'numeric_version=0.1.0' 'prerelease=alpha.1' 'candidate_label=v0.1.0-alpha.1' > "$root/expected-version"
cmp "$root/expected-version" version.txt
printf '%s\n' 'real_move_benchmark=NOT_RUN_DISABLED' 'preview_refusal=PASS' 'fixture_preservation=PASS' > "$root/expected-safety"
cmp "$root/expected-safety" preview-safety.txt
field() {
  local key=$1
  test "$(grep -c "^$key=" candidate.txt)" -eq 1
  sed -n "s/^$key=//p" candidate.txt
}
test "$(field source_revision)" = "$revision"
test "$(field candidate_label)" = v0.1.0-alpha.1
test "$(field source_method)" = git_archive
test "$(field platform)" = linux-amd64
test "$(field publication)" = BLOCKED
test "$(field trust)" = UNSIGNED_LOCAL_EVIDENCE
test "$(field archive_sha256)" = "$(sha256sum "$name" | cut -d ' ' -f 1)"
printf '%s\n' bin/file-cleaner share/file-cleaner/default.conf > "$root/expected-members"
tar --quoting-style=escape -tzf "$name" > "$root/members"
cmp "$root/expected-members" "$root/members"
tar --quoting-style=escape -tvzf "$name" > "$root/types"
awk 'substr($0,1,1)!="-" {exit 1} END {if(NR!=2)exit 1}' "$root/types"
# Stream only exact expected members to fixed paths; never extract arbitrary paths.
tar -xOzf "$name" -- bin/file-cleaner > "$root/file-cleaner"
tar -xOzf "$name" -- share/file-cleaner/default.conf > "$root/default.conf"
test "$(field binary_sha256)" = "$(sha256sum "$root/file-cleaner" | cut -d ' ' -f 1)"
test "$(field config_sha256)" = "$(sha256sum "$root/default.conf" | cut -d ' ' -f 1)"
readelf -h -l -d "$root/file-cleaner" > "$root/elf"
cmp native-elf.txt "$root/elf"
grep -Eq 'Machine:.*Advanced Micro Devices X86-64' "$root/elf"
if grep -Eq '\((RPATH|RUNPATH)\)' "$root/elf"; then exit 1; fi
readelf -d --version-info "$root/file-cleaner"
echo 'native_preview_verifier=PASS execution=NOT_RUN trust=EXTERNAL_DIGEST_REQUIRED publication=BLOCKED'

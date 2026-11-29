#!/usr/bin/env bash
# REL-01: local-only native candidate. No network, upload, tag or install.
set -euo pipefail
umask 077
export LC_ALL=C
test "$#" -eq 2 || { echo 'Usage: bash scripts/prepare_native_preview.sh EXACT_HEAD PRIVATE_PARENT' >&2; exit 1; }
revision=$1
[[ $revision =~ ^[0-9a-f]{40}$ ]] || exit 1
test "$(id -u)" -ne 0
test "$(uname -s)" = Linux && test "$(uname -m)" = x86_64
source_dir=$(cd "$(dirname -- "$0")/.." && pwd -P)
test "$(git -C "$source_dir" rev-parse --verify HEAD)" = "$revision"
git -C "$source_dir" diff --quiet HEAD --
test -d "$2" && test ! -L "$2"
parent=$(realpath -- "$2")
test "$(stat -c '%u:%a' "$parent")" = "$(id -u):700"
case "$parent/" in "$source_dir/"*) echo 'Output parent must be outside the checkout' >&2; exit 1;; esac
candidate=$(mktemp -d "$parent/native-preview.XXXXXXXX")
keep=0
trap 'if test "$keep" -eq 0; then rm -rf -- "$candidate"; fi' EXIT
trap 'exit 1' HUP INT TERM
scratch="$candidate/work"
mkdir -m 700 "$scratch" "$scratch/source" "$scratch/stage" "$scratch/extract" "$scratch/negative"
git -C "$source_dir" archive --format=tar "$revision" | tar -xf - --no-same-owner --no-same-permissions -C "$scratch/source"
src="$scratch/source"; build="$scratch/build"
cmake -S "$src" -B "$build" -DCMAKE_BUILD_TYPE=Release -DFC_C_STANDARD=17 -DBUILD_TESTING=ON -DCMAKE_C_COMPILER=gcc
cmake --build "$build" --target file-cleaner --parallel 2
ctest --test-dir "$build" --no-tests=error --output-on-failure -R '^(rel01_private_preview_version|fs01b_preview_binary_boundary)$'
binary="$build/file-cleaner"; config="$src/configs/default.conf"
test -f "$binary" && test ! -L "$binary" && test -x "$binary"
test -f "$config" && test ! -L "$config"
mkdir -p "$scratch/stage/bin" "$scratch/stage/share/file-cleaner"
install -m 0755 "$binary" "$scratch/stage/bin/file-cleaner"
install -m 0644 "$config" "$scratch/stage/share/file-cleaner/default.conf"
name=file-cleaner-v0.1.0-alpha.1-linux-amd64.tar.gz
archive="$candidate/$name"
tar -czf "$archive" -C "$scratch/stage" bin/file-cleaner share/file-cleaner/default.conf
printf '%s\n' bin/file-cleaner share/file-cleaner/default.conf > "$scratch/expected-members"
tar -tzf "$archive" > "$scratch/members"
cmp "$scratch/expected-members" "$scratch/members"
tar -tvzf "$archive" > "$scratch/types"
awk 'substr($0,1,1)!="-" {exit 1} END {if(NR!=2)exit 1}' "$scratch/types"
tar -xzf "$archive" --no-same-owner --no-same-permissions -C "$scratch/extract"
extracted="$scratch/extract/bin/file-cleaner"
extracted_config="$scratch/extract/share/file-cleaner/default.conf"
test -f "$extracted" && test ! -L "$extracted" && test -x "$extracted" && test ! -u "$extracted" && test ! -g "$extracted"
test -f "$extracted_config" && test ! -L "$extracted_config"
cmp "$binary" "$extracted"; cmp "$config" "$extracted_config"
bash "$src/scripts/tests/check_preview_benchmark_refusal.sh" "$extracted" "$extracted_config" "$candidate/preview-safety.txt"
readelf -h -l -d "$extracted" > "$candidate/native-elf.txt"
grep -Eq 'Machine:.*Advanced Micro Devices X86-64' "$candidate/native-elf.txt"
if grep -Eq '\((RPATH|RUNPATH)\)' "$candidate/native-elf.txt"; then echo 'Unexpected runtime search path' >&2; exit 1; fi
cp "$build/private-preview-version.txt" "$candidate/version.txt"
cp "$build/private-build-identity-Release.txt" "$candidate/build-identity.txt"
{
  printf 'candidate_label=v0.1.0-alpha.1\nsource_revision=%s\nsource_method=git_archive\nplatform=linux-amd64\npublication=BLOCKED\ntrust=UNSIGNED_LOCAL_EVIDENCE\n' "$revision"
  printf 'binary_sha256='; sha256sum "$extracted" | cut -d ' ' -f 1
  printf 'config_sha256='; sha256sum "$extracted_config" | cut -d ' ' -f 1
  printf 'archive_sha256='; sha256sum "$archive" | cut -d ' ' -f 1
  printf 'kernel='; uname -sr
  printf 'compiler='; gcc -dumpfullversion -dumpversion
  printf 'glibc='; getconf GNU_LIBC_VERSION
} > "$candidate/candidate.txt"
(
  cd "$candidate"
  sha256sum "$name" candidate.txt version.txt build-identity.txt native-elf.txt preview-safety.txt > SHA256SUMS
  sha256sum --check --strict SHA256SUMS
)
cp "$archive" "$candidate/"{candidate.txt,version.txt,build-identity.txt,native-elf.txt,preview-safety.txt,SHA256SUMS} "$scratch/negative/"
(
  cd "$scratch/negative"
  printf 'tamper-control\n' >> "$name"
  if sha256sum --check --strict SHA256SUMS > tamper.log 2>&1; then exit 1; fi
  grep -Fxq "$name: FAILED" tamper.log
  rm -- "$name"
  if sha256sum --check --strict SHA256SUMS > missing.log 2>&1; then exit 1; fi
)
(cd "$candidate" && sha256sum --check --strict SHA256SUMS)
rm -rf -- "$scratch"
keep=1
echo 'native_preview_archive=PASS tamper_rejected=PASS missing_rejected=PASS publication=BLOCKED'
printf 'private_candidate=%s\n' "$candidate"

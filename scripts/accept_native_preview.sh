#!/usr/bin/env bash
# REL-01: exact retained native preview, disposable fixtures only.
set -euo pipefail
umask 077
export LC_ALL=C
test "$#" -eq 4 || { echo 'Usage: bash scripts/accept_native_preview.sh CANDIDATE COMMIT MANIFEST_SHA256 ci-rehearsal|operator-observed' >&2; exit 1; }
revision=$2; manifest=$3; mode=$4
[[ $revision =~ ^[0-9a-f]{40}$ && $manifest =~ ^[0-9a-f]{64}$ ]] || exit 1
case "$mode" in ci-rehearsal|operator-observed) ;; *) exit 1;; esac
test "$(id -u)" -ne 0 && test "$(uname -s)" = Linux && test "$(uname -m)" = x86_64
grep -Fxq 'ID=ubuntu' /etc/os-release
grep -Fxq 'VERSION_ID="24.04"' /etc/os-release
source_dir=$(cd "$(dirname -- "$0")/.." && pwd -P)
test "$(git -C "$source_dir" rev-parse --verify HEAD)" = "$revision"
git -C "$source_dir" diff --quiet HEAD --
test -d "$1" && test ! -L "$1"
candidate=$(realpath -- "$1")
test "$(stat -c '%u:%a' "$candidate")" = "$(id -u):700"
root=$(mktemp -d)
trap 'rm -rf -- "$root"' EXIT
trap 'exit 1' HUP INT TERM
name=file-cleaner-v0.1.0-alpha.1-linux-amd64.tar.gz
files=("$name" candidate.txt version.txt build-identity.txt native-elf.txt preview-safety.txt SHA256SUMS)
printf '%s\n' "${files[@]}" | sort > "$root/expected-tree"
find "$candidate" -mindepth 1 -maxdepth 1 -printf '%f\n' | sort > "$root/observed-tree"
cmp "$root/expected-tree" "$root/observed-tree"
mkdir -m 700 "$root/bundle"
for file in "${files[@]}"; do
  test -f "$candidate/$file" && test ! -L "$candidate/$file"
  cp -- "$candidate/$file" "$root/bundle/$file"
done
bash "$source_dir/scripts/verify_native_preview.sh" "$root/bundle" "$revision" "$manifest"
# The authenticated local snapshot is the only execution source.
archive="$root/bundle/$name"; binary="$root/file-cleaner"; config="$root/default.conf"
tar -xOzf "$archive" -- bin/file-cleaner > "$binary"
tar -xOzf "$archive" -- share/file-cleaner/default.conf > "$config"
chmod 700 "$binary"
mkdir -p "$root/fixtures/input/nested" "$root/fixtures/work/Jpeg" "$root/fixtures/work/journal"
printf 'jpeg fixture\n' > "$root/fixtures/input/example.jpg"
printf 'png fixture\n' > "$root/fixtures/input/nested/example.png"
printf 'existing destination\n' > "$root/fixtures/work/Jpeg/example.jpg"
printf 'existing journal sentinel\n' > "$root/fixtures/work/journal/sentinel"
snapshot() {
  (cd "$root/fixtures"; find . -printf '%P\t%y\t%D\t%i\t%m\t%s\n' | sort; find . -type f -print0 | sort -z | xargs -0 sha256sum)
}
snapshot > "$root/before"
(
  cd "$root/fixtures/work"
  timeout 30s "$binary" "$root/fixtures/input" --config "$config" --dry-run --once > "$root/preview.out" 2> "$root/preview.err"
  grep -Fxq 'dry_run_moves=2' "$root/preview.err"
)
snapshot > "$root/after"; cmp "$root/before" "$root/after"
for flag in ordinary force; do
  (
    cd "$root/fixtures/work"
    args=("$root/fixtures/input" --config "$config" --once)
    if test "$flag" = force; then args+=(--force); fi
    rc=0; timeout 30s "$binary" "${args[@]}" > "$root/refuse.out" 2> "$root/refuse.err" || rc=$?
    test "$rc" -eq 1
    grep -Fxq 'FS-01B: destructive operations disabled; use --dry-run.' "$root/refuse.err"
  )
  snapshot > "$root/after"; cmp "$root/before" "$root/after"
done
(cd "$root/bundle" && sha256sum --check --strict SHA256SUMS)
printf 'source_revision=%s\nmanifest_sha256=%s\nacceptance_mode=%s\n' "$revision" "$manifest" "$mode"
printf 'archive_sha256='; sha256sum "$archive" | cut -d ' ' -f 1
printf 'kernel='; uname -sr
printf 'os=Ubuntu 24.04\narchitecture=amd64\nfilesystem='; stat -f -c '%T' "$root/fixtures"
printf 'glibc='; getconf GNU_LIBC_VERSION
printf 'runtime_package='; dpkg-query -W -f='${Package} ${Version}\n' libc6
echo 'preview=PASS refusal=PASS force_refusal=PASS fixture_bytes_names_modes_inodes=PASS'
if test "$mode" = ci-rehearsal; then echo 'independent_acceptance=NOT_RUN'; else echo 'independent_acceptance=OPERATOR_OBSERVED_REVIEW_REQUIRED'; fi
echo 'native_host_acceptance=PASS publication=BLOCKED'

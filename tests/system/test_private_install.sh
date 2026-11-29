#!/usr/bin/env bash
# PACKAGING-01: isolated install staging, not a distributable package.
set -euo pipefail
umask 077
cmake_bin=$1
build_dir=$2
built_binary=$3
config_file=$4
build_config=$5
root=$(mktemp -d)
trap 'rm -rf -- "$root"' EXIT
prefix="$root/stage"
mkdir "$prefix" "$root/input" "$root/work"
# Override any inherited DESTDIR; do not write to a system install prefix.
DESTDIR= "$cmake_bin" --install "$build_dir" --prefix "$prefix" --config "$build_config"
installed="$prefix/bin/file-cleaner"
test -f "$installed"
test ! -L "$installed"
test -x "$installed"
test ! -u "$installed"
test ! -g "$installed"
cmp "$built_binary" "$installed"
# Exact staging contents, no research binaries, journal or test data.
printf '%s\n' bin bin/file-cleaner > "$root/expected-tree"
find "$prefix" -mindepth 1 -printf '%P\n' | LC_ALL=C sort > "$root/actual-tree"
cmp "$root/expected-tree" "$root/actual-tree"
printf 'disposable preview fixture\n' > "$root/input/example.jpg"
cp "$root/input/example.jpg" "$root/expected-source"
(
  cd "$root/work"
  "$installed" --help > "$root/help.out" 2> "$root/help.err"
  "$installed" "$root/input" --config "$config_file" --dry-run --once > "$root/preview.out" 2> "$root/preview.err"
  grep -q 'dry_run_moves=1' "$root/preview.err"
  rc=0
  "$installed" "$root/input" --config "$config_file" --once > "$root/refuse.out" 2> "$root/refuse.err" || rc=$?
  test "$rc" -eq 1
  grep -Fxq 'FS-01B: destructive operations disabled; use --dry-run.' "$root/refuse.err"
)
cmp "$root/input/example.jpg" "$root/expected-source"
test "$(find "$root/input" -mindepth 1 | wc -l)" -eq 1
test -z "$(find "$root/work" -mindepth 1 -print -quit)"
printf 'private_install_sha256='
sha256sum "$installed" | cut -d ' ' -f 1
echo 'private_install=PASS exact_tree=PASS preview=PASS destructive_refusal=PASS'

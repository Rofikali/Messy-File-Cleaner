#!/usr/bin/env bash
# REL-01: preview-only acceptance, not a destructive benchmark.
set -euo pipefail
umask 077
test "$#" -eq 3
binary=$(realpath -- "$1")
config=$(realpath -- "$2")
report=$3
test -x "$binary" && test -f "$config"
root=$(mktemp -d)
trap 'rm -rf -- "$root"' EXIT
mkdir "$root/input" "$root/work"
printf 'preview benchmark refusal fixture\n' > "$root/input/example.jpg"
cp "$root/input/example.jpg" "$root/expected"
identity_before=$(stat -c '%d:%i:%s:%f' "$root/input/example.jpg")
(
  cd "$root/work"
  "$binary" "$root/input" --config "$config" --dry-run --once > "$root/preview.out" 2> "$root/preview.err"
  grep -Fxq 'dry_run_moves=1' "$root/preview.err"
  rc=0
  "$binary" "$root/input" --config "$config" --once > "$root/refuse.out" 2> "$root/refuse.err" || rc=$?
  test "$rc" -eq 1
  grep -Fxq 'FS-01B: destructive operations disabled; use --dry-run.' "$root/refuse.err"
)
cmp "$root/expected" "$root/input/example.jpg"
test "$identity_before" = "$(stat -c '%d:%i:%s:%f' "$root/input/example.jpg")"
test "$(find "$root/input" -mindepth 1 -printf '%P\n')" = "example.jpg"
test -z "$(find "$root/work" -mindepth 1 -print -quit)"
printf '%s\n' 'real_move_benchmark=NOT_RUN_DISABLED' 'preview_refusal=PASS' 'fixture_preservation=PASS' > "$report"
cat "$report"

#!/usr/bin/env bash
# Disposable Linux/Codespaces integration fixture. No caller-owned output path.
set -euo pipefail
export LC_ALL=C
umask 077

if [[ $# -ne 4 || ! "$4" =~ ^[1-9][0-9]{0,4}$ ]] || (( 10#$4 > 10000 )); then
  echo 'Usage: bash test_generated_tree_preview.sh GENERATOR CLEANER DEFAULT_CONFIG FILES_PER_DIR(1..10000)' >&2
  exit 2
fi
generator="$(realpath -e -- "$1")"
cleaner="$(realpath -e -- "$2")"
config="$(realpath -e -- "$3")"
count="$4"
[[ -f "$generator" && -x "$generator" && -f "$cleaner" && -x "$cleaner" && -f "$config" ]]
work="$(mktemp -d /tmp/mfc-generated-preview.XXXXXXXX)"
cleanup() {
  status=$?
  if (( status != 0 )); then
    echo "Generated-tree fixture failed (status=$status)" >&2
    for log in "$work"/*.stdout "$work"/*.stderr; do
      if [[ -f "$log" ]]; then
        printf '%s\n' "--- $log (last 30 lines) ---" >&2
        tail -n 30 -- "$log" >&2 || :
      fi
    done
  fi
  # Only remove this invocation's freshly created private workspace.
  rm -rf -- "$work"
}
trap cleanup EXIT
trap 'exit 130' INT
trap 'exit 143' TERM
work="$(realpath -e -- "$work")"
cd -- "$work"
input="$work/input"
"$generator" --output "$input" --files "$count" --threads 2 --seed 1
"$generator" --output "$input/nested" --files "$count" --threads 2 --seed 2
"$generator" --output "$input/nested/deeper" --files "$count" --threads 2 --seed 3
printf 'preserve content\n' >"$input/note.txt"
printf 'no suffix\n' >"$input/nested/README"
printf 'case-sensitive extension\n' >"$input/nested/deeper/uppercase.JPG"
mkdir "$work/outside"
printf 'outside sentinel\n' >"$work/outside/keep.jpg"
ln -s -- "$work/outside" "$input/linked-directory"
ln -s -- "$work/outside/keep.jpg" "$input/linked-file.jpg"
total=$((3 * count + 3))

snapshot() {
  local output="$1"
  find "$input" "$work/outside" -printf '%y\t%p\t%m\t%D\t%i\t%s\t%l\n' | sort >"$output.tree"
  find "$input" "$work/outside" -type f -print0 | sort -z | xargs -0 sha256sum >"$output.hash"
}

snapshot "$work/before"
find "$input" -type f -print0 | sort -z |
while IFS= read -r -d '' path; do
  case "$path" in
    *.jpg|*.jpeg) route='Jpeg/' ;;
    *.png) route='Png/' ;;
    *.html) route='Html/' ;;
    *) route='Others/' ;;
  esac
  printf 'Would move: %s -> %s\n' "$path" "$route"
done | sort >expected.routes
test "$(wc -l <expected.routes)" -eq "$total"

for workers in 1 4; do
  timeout 60s "$cleaner" "$input" --config "$config" --dry-run --once \
    --workers "$workers" --report-json >"w$workers.stdout" 2>"w$workers.stderr"
  expected_json="$(printf '{"schema_version":1,"kind":"dry_run_summary","complete":true,"events_seen":%s,"events_enqueued":%s,"previewed_moves":%s,"move_failures":0}' "$total" "$total" "$total")"
  grep -Fxq -- "$expected_json" "w$workers.stdout"
  grep -Fxq 'Batch complete (preview only)' "w$workers.stdout"
  grep '^Would move: ' "w$workers.stderr" | sort >"w$workers.routes"
  cmp expected.routes "w$workers.routes"
  grep -Fxq 'files_moved=0' "w$workers.stderr"
  snapshot "$work/after"
  cmp before.tree after.tree
  cmp before.hash after.hash
  for output in Jpeg Png Html Others journal; do
    [[ ! -e "$work/$output" && ! -L "$work/$output" ]]
  done
  timeout 60s "$cleaner" "$input" --config "$config" --dry-run --once \
    --workers "$workers" --report-json --quiet-preview >"q$workers.stdout" 2>"q$workers.stderr"
  grep -Fxq -- "$expected_json" "q$workers.stdout"
  grep -Fxq 'Batch complete (preview only)' "q$workers.stdout"
  grep -Fxq 'files_moved=0' "q$workers.stderr"
  grep -Fxq "dry_run_moves=$total" "q$workers.stderr"
  grep -Fxq 'move_failures=0' "q$workers.stderr"
  if grep -q '^Would move: ' "q$workers.stderr"; then
    echo 'Quiet preview unexpectedly logged a per-file record' >&2
    exit 1
  fi
  snapshot "$work/after"
  cmp before.tree after.tree
  cmp before.hash after.hash
  for output in Jpeg Png Html Others journal; do
    [[ ! -e "$work/$output" && ! -L "$work/$output" ]]
  done
  printf 'workers=%s %s\n' "$workers" "$expected_json"
done
printf 'generated_tree_preview=PASS files=%s directories=3 worker_counts=1,4 symlinks_skipped=2 exact_routes=1 preserved=1\n' "$total"

# All disallowed combinations must refuse before touching a nonexistent root/config.
for args in missing-dry missing-batch missing-report watch; do
  case "$args" in
    missing-dry) flags=(--once --report-json) ;;
    missing-batch) flags=(--dry-run --report-json) ;;
    missing-report) flags=(--dry-run --once) ;;
    watch) flags=(--dry-run --watch --report-json) ;;
  esac
  rc=0
  timeout 5s "$cleaner" "$work/missing" --config "$work/no-config" \
    --quiet-preview "${flags[@]}" >"invalid-$args.stdout" 2>"invalid-$args.stderr" || rc=$?
  test "$rc" -eq 1
  grep -Fq 'Usage:' "invalid-$args.stderr"
  test ! -s "invalid-$args.stdout"
done
echo 'quiet_preview=PASS workers=1,4 preserved=1 refused_invalid_modes=4'

#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C
fixture="$1"
production="$2"
config="$3"
nm="$4"
work="$(mktemp -d)"
cleanup() {
  status=$?
  if [[ "$status" -ne 0 ]]; then
    for log in "$work"/*.stderr "$work"/*.stdout; do
      [[ ! -f "$log" ]] || { printf '%s\n' "--- $log ---" >&2; cat "$log" >&2; }
    done
  fi
  rm -rf -- "$work"
}
trap cleanup EXIT
mkdir "$work/input"
cd "$work"
printf 'untouched\n' > expected
cp expected input/fixture.jpg

# Positive control: the same linked CLI completes and calls normal cleanup.
FC_CLI_JOIN_FIXTURE=control "$fixture" "$work/input" --config "$config" \
  --workers 2 --dry-run --once --report-json >control.stdout 2>control.stderr
grep -Fxq 'fixture: free_config' control.stderr
grep -Fq '"complete":true' control.stdout
grep -Fq 'Batch complete (preview only)' control.stdout

for scenario in startup batch watcher daemon-worker; do
  args=(--once --report-json)
  diagnostic='Worker shutdown failed:'
  if [[ "$scenario" == startup ]]; then
    diagnostic='Failed to start worker pool:'
  elif [[ "$scenario" == watcher ]]; then
    args=(--watch)
    diagnostic='Failed to join watcher thread:'
  elif [[ "$scenario" == daemon-worker ]]; then
    args=(--watch)
  fi
  rc=0
  FC_CLI_JOIN_FIXTURE="$scenario" "$fixture" "$work/input" --config "$config" \
    --workers 2 --dry-run "${args[@]}" >"$scenario.stdout" 2>"$scenario.stderr" || rc=$?
  test "$rc" -eq 1
  test "$(grep -Fxc 'fixture: join EINVAL' "$scenario.stderr")" -eq 1
  grep -Fq "$diagnostic" "$scenario.stderr"
  if [[ "$scenario" == startup ]]; then
    grep -Fxq 'fixture: create EAGAIN' "$scenario.stderr"
  elif [[ "$scenario" == daemon-worker ]]; then
    # Confirm producer join before the simulated worker join failure.
    markers="$(grep -Ex 'fixture: (watcher joined|join EINVAL)' "$scenario.stderr")"
    test "$markers" = "$(printf '%s\n%s' 'fixture: watcher joined' 'fixture: join EINVAL')"
    if grep -Fq 'Failed to join watcher thread:' "$scenario.stderr"; then
      echo 'Unexpected watcher join failure' >&2
      exit 1
    fi
  fi
  if grep -Fq 'fixture: free_config' "$scenario.stderr"; then
    echo "Unsafe configuration cleanup: $scenario" >&2
    exit 1
  fi
  if grep -Eq 'Batch complete|dry_run_summary' "$scenario.stdout"; then
    echo "Unexpected completion/report: $scenario" >&2
    exit 1
  fi
  cmp expected input/fixture.jpg
  test "$(find input -mindepth 1 | wc -l)" -eq 1
  test ! -e Jpeg
  test ! -e journal
done

# Real batch scanner race: both source files have mapped extensions, so
# readdir order is immaterial. The first classification receives a malformed
# private map view, while the second actual callback is held in lf_enqueue.
mkdir "$work/scanner"
cp expected scanner/one.jpg
cp expected scanner/two.png
stat -c '%d:%i:%a:%s' scanner/one.jpg scanner/two.png >scanner.before
rc=0
FC_CLI_JOIN_FIXTURE=scanner-late "$fixture" "$work/scanner" --config "$config" \
  --workers 1 --dry-run --once --report-json >scanner.stdout 2>scanner.stderr || rc=$?
test "$rc" -eq 1
markers="$(grep -Ex 'fixture: scanner (second admission entered|route rejected|consumer waiting|late event published|ownership verified)' scanner.stderr)"
test "$markers" = "$(printf '%s\n' 'fixture: scanner second admission entered' 'fixture: scanner route rejected' 'fixture: scanner consumer waiting' 'fixture: scanner late event published' 'fixture: scanner ownership verified')"
grep -Fq '"complete":false,"events_seen":2,"events_enqueued":2,"previewed_moves":1,"move_failures":1' scanner.stdout
grep -Fxq 'fixture: free_config' scanner.stderr
test "$(grep -Fxc 'Worker rejected invalid event or classification' scanner.stderr)" -eq 1
test "$(grep -c '^Would move: ' scanner.stderr)" -eq 1
grep -Fq 'Worker shutdown failed:' scanner.stderr
if grep -Fq 'Batch complete' scanner.stdout; then
  echo 'Unexpected successful scanner report' >&2
  exit 1
fi
cmp expected scanner/one.jpg
cmp expected scanner/two.png
stat -c '%d:%i:%a:%s' scanner/one.jpg scanner/two.png >scanner.after
cmp scanner.before scanner.after
test "$(find scanner -mindepth 1 | wc -l)" -eq 2
test ! -e Jpeg
test ! -e Png
test ! -e journal
echo 'cli_scanner_late_admission=PASS admitted=2 rejected=1 previewed=1'

# Quiet output must not change real classification failure or late drain semantics.
rc=0
FC_CLI_JOIN_FIXTURE=scanner-late "$fixture" "$work/scanner" --config "$config" \
  --workers 1 --dry-run --once --report-json --quiet-preview >quiet.stdout 2>quiet.stderr || rc=$?
test "$rc" -eq 1
grep -Fq '"complete":false,"events_seen":2,"events_enqueued":2,"previewed_moves":1,"move_failures":1' quiet.stdout
test "$(grep -Fxc 'Worker rejected invalid event or classification' quiet.stderr)" -eq 1
grep -Fq 'Worker shutdown failed:' quiet.stderr
grep -Fxq 'fixture: free_config' quiet.stderr
if grep -Eq '^Would move: ' quiet.stderr || grep -Fq 'Batch complete' quiet.stdout; then
  echo 'Unexpected quiet preview log or success' >&2
  exit 1
fi
cmp expected scanner/one.jpg
cmp expected scanner/two.png
stat -c '%d:%i:%a:%s' scanner/one.jpg scanner/two.png >scanner.after
cmp scanner.before scanner.after
test "$(find scanner -mindepth 1 | wc -l)" -eq 2
test ! -e Jpeg
test ! -e Png
test ! -e journal
echo 'quiet_preview_failure=PASS admitted=2 rejected=1 previewed=1'

# Real scanner saturation: hold the first worker classification until
# the 1025th callback makes an actual failed enqueue into the full ring.
mkdir "$work/saturated"
for ((i=0; i<1025; ++i)); do
  printf 'untouched\n' >"saturated/item-$i.jpg"
done
sha256sum saturated/*.jpg >saturated.hash.before
stat -c '%d:%i:%a:%s' saturated/*.jpg >saturated.stat.before
rc=0
FC_CLI_JOIN_FIXTURE=scanner-saturated "$fixture" "$work/saturated" --config "$config" \
  --workers 1 --dry-run --once --report-json >saturated.stdout 2>saturated.stderr || rc=$?
test "$rc" -eq 1
markers="$(grep -Ex 'fixture: scanner (full ring observed|route rejected|consumer waiting|full admission abandoned|ownership verified)' saturated.stderr)"
test "$markers" = "$(printf '%s\n' 'fixture: scanner full ring observed' 'fixture: scanner route rejected' 'fixture: scanner consumer waiting' 'fixture: scanner full admission abandoned' 'fixture: scanner ownership verified')"
grep -Fq '"complete":false,"events_seen":1025,"events_enqueued":1024,"previewed_moves":1023,"move_failures":1' saturated.stdout
grep -Fxq 'fixture: free_config' saturated.stderr
test "$(grep -Fxc 'Worker rejected invalid event or classification' saturated.stderr)" -eq 1
test "$(grep -c '^fixture: scanner admitted: ' saturated.stderr)" -eq 1024
test "$(grep -c '^Would move: ' saturated.stderr)" -eq 1023
grep -Fq 'Directory scan failed:' saturated.stderr
grep -Fq 'Worker shutdown failed:' saturated.stderr
# Exact FIFO: skip the first rejected event and compare every admitted path
# to the actual preview diagnostics. No path from the failed enqueue is logged.
sed -n 's/^fixture: scanner admitted: //p' saturated.stderr | tail -n +2 >saturated.expected
sed -n 's/^Would move: \(.*\) -> Jpeg\/$/\1/p' saturated.stderr >saturated.actual
cmp saturated.expected saturated.actual
if grep -Fq 'Batch complete' saturated.stdout; then
  echo 'Unexpected successful saturated scanner report' >&2
  exit 1
fi
sha256sum saturated/*.jpg >saturated.hash.after
stat -c '%d:%i:%a:%s' saturated/*.jpg >saturated.stat.after
cmp saturated.hash.before saturated.hash.after
cmp saturated.stat.before saturated.stat.after
test "$(find saturated -mindepth 1 | wc -l)" -eq 1025
test ! -e Jpeg
test ! -e journal
echo 'cli_scanner_saturation=PASS seen=1025 admitted=1024 rejected=1 previewed=1023 abandoned=1 exact_fifo=1'

# The installed-candidate target must not contain the fixture wrappers.
"$nm" --defined-only "$production" >production.symbols
grep -Eq '[[:space:]]main$' production.symbols
if grep -Eq '[[:space:]]__wrap_(pthread_create|pthread_join|free_config|lf_enqueue|classify_checked|poll)$' production.symbols; then
  echo 'Fixture wrapper leaked into production target' >&2
  exit 1
fi
echo 'cli_terminal_join=PASS startup=1 batch=1 watcher=1 daemon_worker=1 positive_control=1'

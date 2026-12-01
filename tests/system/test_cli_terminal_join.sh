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
    grep -Fxq 'fixture: watcher joined' "$scenario.stderr"
    # Ensure confirmed producer join precedes injected worker failure.
    test "$(grep -E '^fixture: (watcher joined|join EINVAL)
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

# The installed-candidate target must not contain the fixture wrappers.
"$nm" --defined-only "$production" >production.symbols
grep -Eq '[[:space:]]main$' production.symbols
if grep -Eq '[[:space:]]__wrap_(pthread_create|pthread_join|free_config)$' production.symbols; then
  echo 'Fixture wrapper leaked into production target' >&2
  exit 1
fi
echo 'cli_terminal_join=PASS startup=1 batch=1 watcher=1 daemon_worker=1 positive_control=1'
 "$scenario.stderr")" = 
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

# The installed-candidate target must not contain the fixture wrappers.
"$nm" --defined-only "$production" >production.symbols
grep -Eq '[[:space:]]main$' production.symbols
if grep -Eq '[[:space:]]__wrap_(pthread_create|pthread_join|free_config)$' production.symbols; then
  echo 'Fixture wrapper leaked into production target' >&2
  exit 1
fi
echo 'cli_terminal_join=PASS startup=1 batch=1 watcher=1 positive_control=1'
fixture: watcher joined\nfixture: join EINVAL'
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

# The installed-candidate target must not contain the fixture wrappers.
"$nm" --defined-only "$production" >production.symbols
grep -Eq '[[:space:]]main$' production.symbols
if grep -Eq '[[:space:]]__wrap_(pthread_create|pthread_join|free_config)$' production.symbols; then
  echo 'Fixture wrapper leaked into production target' >&2
  exit 1
fi
echo 'cli_terminal_join=PASS startup=1 batch=1 watcher=1 positive_control=1'

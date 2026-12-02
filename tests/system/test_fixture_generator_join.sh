#!/usr/bin/env bash
# All failures are simulated inside disposable child processes.
set -euo pipefail
export LC_ALL=C
fixture="$(realpath -e -- "$1")"
production="$(realpath -e -- "$2")"
nm="$3"
work="$(mktemp -d /tmp/mfc-generator-join.XXXXXXXX)"
cleanup() {
  status=$?
  if (( status != 0 )); then
    for log in "$work"/*.stdout "$work"/*.stderr; do
      [[ ! -f "$log" ]] || { printf '%s\n' "--- $log ---" >&2; cat "$log" >&2; }
    done
  fi
  rm -rf -- "$work"
}
trap cleanup EXIT
cd -- "$work"
printf 'preserve me\n' > sentinel
cp sentinel expected
FC_GENERATOR_JOIN_FIXTURE=control timeout 10s "$fixture" \
  --output control --files 64 --threads 2 --seed 7 >control.stdout 2>control.stderr
test "$(find control -type f | wc -l)" -eq 64
grep -Fq 'Created 64 empty files' control.stdout

rc=0
FC_GENERATOR_JOIN_FIXTURE=startup timeout 10s "$fixture" \
  --output startup --files 64 --threads 2 --seed 7 >startup.stdout 2>startup.stderr || rc=$?
test "$rc" -eq 1
test "$(grep -Fxc 'fixture: create EAGAIN' startup.stderr)" -eq 1
test "$(grep -Fxc 'fixture: partial startup worker joined' startup.stderr)" -eq 1
grep -Fq 'Generation incomplete:' startup.stderr
test -d startup
test "$(find startup -type f | wc -l)" -le 32
test ! -s startup.stdout

rc=0
FC_GENERATOR_JOIN_FIXTURE=join timeout 10s "$fixture" \
  --output join --files 64 --threads 2 --seed 7 >join.stdout 2>join.stderr || rc=$?
test "$rc" -eq 1
test "$(grep -Fxc 'fixture: live join EINVAL' join.stderr)" -eq 1
grep -Fq 'pthread_join failed:' join.stderr
grep -Fxq 'Generator termination unconfirmed; partial output retained.' join.stderr
test ! -s join.stdout
test -d join
test "$(find join -mindepth 1 | wc -l)" -eq 0
if grep -Eq 'fixture: (unsafe|unexpected)' join.stderr; then
  exit 1
fi
cmp sentinel expected
"$nm" --defined-only "$production" >production.symbols
grep -Eq '[[:space:]]main$' production.symbols
if grep -Eq '[[:space:]]__wrap_(pthread_create|pthread_join|free|close)$' production.symbols; then
  echo 'Generator fixture wrappers leaked into ordinary target' >&2
  exit 1
fi
echo 'fixture_generator_join_ownership=PASS normal=1 partial_start=1 live_join_failure=1'

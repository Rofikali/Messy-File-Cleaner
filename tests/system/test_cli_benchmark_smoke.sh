#!/usr/bin/env bash
# Private output per invocation: no overwrite of saved benchmark evidence.
set -euo pipefail
umask 077
if [[ $# -ne 4 ]]; then
  exit 2
fi
work="$(mktemp -d /tmp/mfc-cli-benchmark-smoke.XXXXXXXX)"
trap 'rm -rf -- "$work"' EXIT
"$1" "$2" --binary "$3" --config "$4" --files 30 --runs 3 --workers 2 \
  --diagnostics --output "$work/cli"
test -s "$work/cli.csv"
test -s "$work/cli.json"
"$1" -c 'import json, sys
from pathlib import Path
m = json.loads(Path(sys.argv[1]).read_text())
assert m["files"] == 30 and m["measured_runs"] == 3
assert m["quiet_preview"] is False
assert m["verified_preview_reports"] == 5
assert m["expected_previewed_files_per_run"] == 30
assert len(m["elapsed_ns"]) == len(m["child_peak_rss_kib"]) == 3
print("cli_benchmark_smoke=PASS verified_reports=5")' "$work/cli.json"

"$1" "$2" --binary "$3" --config "$4" --files 30 --runs 3 --workers 2 \
  --diagnostics --quiet-preview --output "$work/quiet"
test -s "$work/quiet.csv"
test -s "$work/quiet.json"
"$1" -c 'import json, sys
from pathlib import Path
m = json.loads(Path(sys.argv[1]).read_text())
assert m["quiet_preview"] is True
assert m["files"] == 30 and m["measured_runs"] == 3
assert m["verified_preview_reports"] == 5
assert m["expected_previewed_files_per_run"] == 30
assert len(m["elapsed_ns"]) == len(m["child_peak_rss_kib"]) == 3
print("cli_benchmark_quiet_smoke=PASS verified_reports=5")' "$work/quiet.json"

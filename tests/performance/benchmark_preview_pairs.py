#!/usr/bin/env python3
"""Opt-in paired measurement of native CLI preview diagnostic overhead (Linux)."""

from __future__ import annotations

import argparse
import datetime as dt
import json
import math
import platform
import statistics
import sys
import tempfile
import time
from pathlib import Path

from benchmark_cli import (
    build_fixture, filesystem_context, open_private_output, peak_rss_kib,
    run_with_peak_rss, sha256_file, verify_measurement_checkpoint,
)


def policy_order(pair_index: int) -> tuple[str, str]:
    """Alternate AB/BA; an even pair count balances measured order."""
    return ("normal", "quiet") if pair_index % 2 == 0 else ("quiet", "normal")


def cpu_ns(seconds: float) -> int:
    if not math.isfinite(seconds) or seconds < 0:
        raise RuntimeError("invalid child CPU usage")
    return round(seconds * 1_000_000_000)


def summarize(pairs: list[dict]) -> dict:
    if not pairs:
        raise RuntimeError("no measured pairs")
    def mode_summary(policy):
        samples = [pair[policy] for pair in pairs]
        return {
            "elapsed_ns_median": statistics.median(s["elapsed_ns"] for s in samples),
            "cpu_total_ns_median": statistics.median(
                s["user_cpu_ns"] + s["system_cpu_ns"] for s in samples),
            "peak_rss_kib_median": statistics.median(s["peak_rss_kib"] for s in samples),
        }
    return {
        "normal": mode_summary("normal"),
        "quiet": mode_summary("quiet"),
        "normal_minus_quiet_elapsed_ns_median": statistics.median(
            p["normal"]["elapsed_ns"] - p["quiet"]["elapsed_ns"] for p in pairs),
        "normal_minus_quiet_cpu_ns_median": statistics.median(
            p["normal"]["user_cpu_ns"] + p["normal"]["system_cpu_ns"]
            - p["quiet"]["user_cpu_ns"] - p["quiet"]["system_cpu_ns"] for p in pairs),
        "paired_speedup_median": statistics.median(
            p["normal"]["elapsed_ns"] / p["quiet"]["elapsed_ns"] for p in pairs),
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--binary", required=True)
    parser.add_argument("--config", required=True)
    parser.add_argument("--files", type=int, default=5000)
    parser.add_argument("--pairs", type=int, default=4)
    parser.add_argument("--workers", type=int, default=1)
    parser.add_argument("--output", required=True, help="Fresh JSON result path")
    args = parser.parse_args()
    if not 1 <= args.files <= 1_000_000 or not 1 <= args.pairs <= 30 or not 1 <= args.workers <= 16:
        parser.error("files must be 1..1000000, pairs 1..30, workers 1..16")
    if not sys.platform.startswith("linux"):
        parser.error("Linux wait4 resource accounting required")
    binary = Path(args.binary).resolve(strict=True)
    config = Path(args.config).resolve(strict=True)
    if not binary.is_file() or not config.is_file():
        parser.error("binary and config must be regular files")
    output = Path(args.output)
    if output.exists() or output.is_symlink():
        raise FileExistsError(f"benchmark output already exists: {output}")
    fingerprints = {
        "binary_sha256": sha256_file(binary),
        "config_sha256": sha256_file(config),
    }
    pairs = []
    warmups = []
    with tempfile.TemporaryDirectory(prefix="fc-paired-preview-") as directory:
        workspace = Path(directory)
        root = workspace / "input"
        root.mkdir()
        capacity = filesystem_context(workspace)
        required = args.files + (args.files + 99) // 100
        if capacity["available_inodes"] is not None and capacity["available_inodes"] < required:
            raise RuntimeError("insufficient reported free inodes for fixture")
        build_fixture(root, args.files)
        command = [str(binary), str(root), "--config", str(config), "--dry-run",
                   "--once", "--report-json", "--workers", str(args.workers)]

        def checkpoint():
            verify_measurement_checkpoint(root, args.files, binary, config, fingerprints)
            if set(workspace.iterdir()) != {root}:
                raise RuntimeError("preview created unexpected workspace entries")

        def measure(policy):
            cmd = command + (["--quiet-preview"] if policy == "quiet" else [])
            start = time.perf_counter_ns()
            code, _, usage = run_with_peak_rss(cmd, workspace, False, args.files)
            elapsed = time.perf_counter_ns() - start
            if code != 0 or elapsed <= 0:
                raise RuntimeError(f"{policy} preview failed: exit={code}")
            sample = {
                "elapsed_ns": elapsed,
                "user_cpu_ns": cpu_ns(usage.ru_utime),
                "system_cpu_ns": cpu_ns(usage.ru_stime),
                "peak_rss_kib": peak_rss_kib(usage),
            }
            checkpoint()
            return sample

        checkpoint()
        for policy in ("normal", "quiet"):
            warmups.append({"policy": policy, **measure(policy)})
        for index in range(args.pairs):
            order = policy_order(index)
            pair = {"index": index + 1, "order": list(order)}
            for policy in order:
                pair[policy] = measure(policy)
            pairs.append(pair)

    report = {
        "schema_version": 1,
        "benchmark": "paired-cli-preview-diagnostic-overhead",
        "created_utc": dt.datetime.now(dt.timezone.utc).isoformat(),
        "not_release_evidence": True,
        "files": args.files,
        "workers": args.workers,
        "measured_pairs": args.pairs,
        "verified_preview_reports": 2 + 2 * args.pairs,
        "same_disposable_fixture": True,
        "stderr_policy": "both modes discarded to /dev/null",
        "order_policy": "normal/quiet warmups; alternating measured AB/BA pairs",
        "scope_note": "Warm-cache sequential child processes on one reused fixture. "
                      "Elapsed includes process startup and aggregate report read/validation. "
                      "CPU and peak RSS are per-child wait4 values. Fixture checks outside timing. "
                      "Not per-file latency, syscall profiling, independent host or move throughput.",
        **fingerprints,
        "platform": platform.platform(),
        "machine": platform.machine(),
        "python": sys.version,
        "filesystem_before": capacity,
        "warmups": warmups,
        "pairs": pairs,
        "summary": summarize(pairs),
    }
    output.parent.mkdir(parents=True, exist_ok=True)
    with open_private_output(output) as handle:
        handle.write(json.dumps(report, indent=2, allow_nan=False) + "\n")
    print(f"paired_preview=PASS pairs={args.pairs} verified_reports={report['verified_preview_reports']}")
    print(f"Median paired normal/quiet elapsed ratio: {report['summary']['paired_speedup_median']:.3f}")
    print(f"Metadata: {output}")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (RuntimeError, OSError) as error:
        print(f"paired benchmark error: {error}", file=sys.stderr)
        raise SystemExit(1)

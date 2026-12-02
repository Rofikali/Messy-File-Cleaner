"""Bounded paired-preview benchmark oracle; synthetic values are not performance evidence."""

import json
import stat
import subprocess
import sys
import tempfile
from pathlib import Path

from benchmark_preview_pairs import policy_order, summarize


def main():
    sample = lambda elapsed, user, system, rss: {
        "elapsed_ns": elapsed, "user_cpu_ns": user,
        "system_cpu_ns": system, "peak_rss_kib": rss,
    }
    assert [policy_order(i) for i in range(4)] == [
        ("normal", "quiet"), ("quiet", "normal"),
        ("normal", "quiet"), ("quiet", "normal"),
    ]
    synthetic = [
        {"normal": sample(20, 3, 5, 7), "quiet": sample(10, 1, 2, 6)},
        {"normal": sample(12, 4, 7, 9), "quiet": sample(24, 5, 8, 8)},
    ]
    s = summarize(synthetic)
    assert s["paired_speedup_median"] == 1.25
    assert s["normal_minus_quiet_elapsed_ns_median"] == -1
    assert s["normal_minus_quiet_cpu_ns_median"] == 1.5
    assert s["normal"]["cpu_total_ns_median"] == 9.5

    script = Path(__file__).resolve().with_name("benchmark_preview_pairs.py")
    with tempfile.TemporaryDirectory(prefix="fc-paired-smoke-") as temp:
        root = Path(temp)
        output = root / "report.json"
        command = [sys.executable, str(script), "--binary", sys.argv[1],
                   "--config", sys.argv[2], "--files", "30", "--pairs", "2",
                   "--workers", "2", "--output", str(output)]
        result = subprocess.run(command, check=True, capture_output=True, timeout=25)
        assert b"paired_preview=PASS pairs=2 verified_reports=6" in result.stdout
        assert stat.S_IMODE(output.stat().st_mode) == 0o600
        original = output.read_bytes()
        d = json.loads(original)
        assert d["schema_version"] == 1
        assert d["not_release_evidence"] is True
        assert d["same_disposable_fixture"] is True
        assert d["files"] == 30 and d["workers"] == 2
        assert d["measured_pairs"] == 2 and d["verified_preview_reports"] == 6
        assert [p["order"] for p in d["pairs"]] == [["normal", "quiet"], ["quiet", "normal"]]
        assert [p["policy"] for p in d["warmups"]] == ["normal", "quiet"]
        for pair in d["pairs"]:
            for policy in ("normal", "quiet"):
                assert pair[policy]["elapsed_ns"] > 0
                assert all(pair[policy][key] >= 0 for key in
                           ("user_cpu_ns", "system_cpu_ns", "peak_rss_kib"))
        assert d["summary"] == summarize(d["pairs"])
        assert len(d["binary_sha256"]) == len(d["config_sha256"]) == 64
        refused = subprocess.run(command, capture_output=True, timeout=5)
        assert refused.returncode != 0
        assert output.read_bytes() == original
        # A child that returns zero without a verified preview must not
        # produce evidence. Use a known harmless Linux utility.
        false_output = root / "false.json"
        false_command = command.copy()
        false_command[false_command.index("--binary") + 1] = "/bin/true"
        false_command[-1] = str(false_output)
        refused = subprocess.run(false_command, capture_output=True, timeout=5)
        assert refused.returncode != 0
        assert not false_output.exists()
    print("paired_preview_smoke=PASS pairs=2 verified_reports=6 no_clobber=1 false_success_rejected=1")


if __name__ == "__main__":
    main()

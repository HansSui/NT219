#!/usr/bin/env python3
"""Summarize Lab 6 pqtool benchmark CSVs into mean/median/stddev/95% CI."""
import argparse
import csv
import math
import statistics
from collections import defaultdict
from pathlib import Path

SIZE_LABELS = {1024: "1 KiB", 16384: "16 KiB", 1048576: "1 MiB",
               8388608: "8 MiB"}


def stats(values):
    n = len(values)
    mean = statistics.mean(values) if n else 0.0
    sd = statistics.stdev(values) if n > 1 else 0.0
    return n, mean, statistics.median(values) if n else 0.0, sd, (
        1.96 * sd / math.sqrt(n) if n else 0.0)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--dir", required=True)
    parser.add_argument("--out", default=None)
    args = parser.parse_args()
    directory = Path(args.dir)
    out = Path(args.out) if args.out else directory / "summary.csv"

    groups = defaultdict(list)
    for path in sorted(directory.glob("bench_*.csv")):
        with open(path, newline="", encoding="utf-8") as handle:
            for row in csv.DictReader(handle):
                groups[(row["algo"], row["operation"], int(row["size_bytes"]))].append(row)
    if not groups:
        raise SystemExit(f"no bench_*.csv rows in {directory}")

    with open(out, "w", newline="", encoding="utf-8") as handle:
        writer = csv.writer(handle)
        writer.writerow([
            "algo", "operation", "size_bytes", "size", "runs", "ops",
            "latency_mean_ms", "latency_median_ms", "latency_sd_ms",
            "latency_ci95_ms", "latency_cv",
            "throughput_mean_ops", "throughput_median_ops",
            "throughput_sd_ops", "throughput_ci95_ops",
        ])
        for key in sorted(groups):
            algo, operation, size = key
            rows = groups[key]
            ops = int(rows[0].get("ops") or 1)
            latency = stats([float(row["elapsed_ms"]) for row in rows])
            throughput = stats([float(row["ops_per_sec"]) for row in rows])
            cv = latency[3] / latency[1] if latency[1] else 0.0
            writer.writerow([
                algo, operation, size, SIZE_LABELS.get(size, str(size)),
                latency[0], ops,
                *[f"{value:.6g}" for value in latency[1:]],
                f"{cv:.4f}",
                *[f"{value:.6g}" for value in throughput[1:]],
            ])
    print(f"wrote {out}")


if __name__ == "__main__":
    main()

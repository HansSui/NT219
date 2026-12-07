#!/usr/bin/env python3
"""Summarize sigtool benchmark CSV rows into mean/median/stddev/95% CI."""
import argparse
import csv
import math
import statistics
from collections import defaultdict
from pathlib import Path


def stats(values):
    n = len(values)
    mean = statistics.mean(values) if n else 0.0
    sd = statistics.stdev(values) if n > 1 else 0.0
    return n, mean, statistics.median(values) if n else 0.0, sd, 1.96 * sd / math.sqrt(n) if n else 0.0


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--input", required=True)
    parser.add_argument("--out", required=True)
    args = parser.parse_args()

    groups = defaultdict(list)
    with open(args.input, newline="", encoding="utf-8") as handle:
        for row in csv.DictReader(handle):
            groups[(row["algo"], row["operation"], row["size_bytes"])].append(row)

    output = Path(args.out)
    output.parent.mkdir(parents=True, exist_ok=True)
    with open(output, "w", newline="", encoding="utf-8") as handle:
        writer = csv.writer(handle)
        writer.writerow([
            "algo", "operation", "size_bytes", "runs", "ops",
            "elapsed_mean_ms", "elapsed_median_ms", "elapsed_sd_ms", "elapsed_ci95_ms",
            "ops_mean", "ops_median", "ops_sd", "ops_ci95",
        ])
        for key in sorted(groups):
            rows = groups[key]
            ops = int(rows[0].get("ops") or 1)
            ms = stats([float(row["elapsed_ms"]) for row in rows])
            throughput_ops = stats([float(row["ops_per_sec"]) for row in rows])
            writer.writerow([*key, ms[0], ops, *[f"{v:.3f}" for v in ms[1:]],
                             *[f"{v:.3f}" for v in throughput_ops[1:]]])
    print(f"wrote {output}")


if __name__ == "__main__":
    main()

#!/usr/bin/env python3
"""Plot the Lab 3 bonus: AES-GCM vs AES-CTR+HMAC throughput and tag-failure timing.

Reads `summary_ctrhmac_gcc.csv` (one row per case/size) and writes a two-panel
figure: left = mean throughput with 95% CI, right = 1 MiB decrypt latency for a
valid tag versus one flipped bit at the first/middle/last tag byte.
"""
import argparse
import csv
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

COLORS = {"gcm": "#2b6cb0", "ctr": "#e07b39"}


def rows(path):
    with open(path, newline="", encoding="utf-8") as handle:
        return list(csv.DictReader(handle))


def find(data, case, size):
    for row in data:
        if row["case"] == case and int(row["size_bytes"]) == size:
            return float(row["mbps_mean"]), float(row["mbps_ci95"])
    return 0.0, 0.0


def find_ms(data, case, size):
    for row in data:
        if row["case"] == case and int(row["size_bytes"]) == size:
            return float(row["elapsed_mean_ms"]), float(row["elapsed_ci95_ms"])
    return 0.0, 0.0


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--summary", default="output/ubuntu/benchmarks/summary_ctrhmac_gcc.csv")
    parser.add_argument("--out", default="output/ubuntu/benchmarks/graph/ctrhmac_bonus.png")
    args = parser.parse_args()

    data = rows(args.summary)
    fig, (left, right) = plt.subplots(1, 2, figsize=(11, 4.5))

    sizes = [(1024, "1 KiB"), (1048576, "1 MiB"), (104857600, "100 MiB")]
    series = [
        ("aes_gcm", "GCM encrypt", COLORS["gcm"], 1.0),
        ("aes_ctr_hmac_encrypt", "CTR+HMAC encrypt", COLORS["ctr"], 1.0),
        ("aes_gcm_decrypt", "GCM decrypt", COLORS["gcm"], 0.55),
        ("aes_ctr_hmac_decrypt", "CTR+HMAC decrypt", COLORS["ctr"], 0.55),
    ]
    width = 0.8 / len(series)
    for index, (case, label, color, alpha) in enumerate(series):
        values, errors = [], []
        for size, _ in sizes:
            value, ci = find(data, case, size)
            values.append(value)
            errors.append(ci)
        positions = [i + (index - (len(series) - 1) / 2) * width for i in range(len(sizes))]
        left.bar(positions, values, width, label=label, color=color, alpha=alpha,
                 yerr=errors, capsize=3)
    left.set_xticks(range(len(sizes)))
    left.set_xticklabels([name for _, name in sizes])
    left.set_ylabel("Throughput (MB/s)")
    left.set_title("Throughput (1 thread)")
    left.legend(fontsize=8)
    left.grid(axis="y", alpha=0.3)

    timing = ["valid", "bad_tag_first", "bad_tag_mid", "bad_tag_last"]
    labels = ["valid", "bad: first", "bad: middle", "bad: last"]
    for offset, (prefix, label, color) in enumerate(
            [("aes_gcm_decrypt", "AES-256-GCM", COLORS["gcm"]),
             ("aes_ctr_hmac_decrypt", "AES-256-CTR+HMAC", COLORS["ctr"])]):
        values, errors = [], []
        for suffix in timing:
            value, ci = find_ms(data, f"{prefix}_{suffix}", 1048576)
            values.append(value * 1000.0)
            errors.append(ci * 1000.0)
        positions = [i + (offset - 0.5) * 0.38 for i in range(len(timing))]
        right.bar(positions, values, 0.38, label=label, color=color,
                  yerr=errors, capsize=3)
    right.set_xticks(range(len(timing)))
    right.set_xticklabels(labels)
    right.set_ylabel("Decrypt latency (µs)")
    right.set_title("1 MiB decrypt, one tag bit flipped")
    right.legend(fontsize=8)
    right.grid(axis="y", alpha=0.3)

    fig.tight_layout()
    Path(args.out).parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(args.out, dpi=150)
    print(f"wrote {args.out}")


if __name__ == "__main__":
    main()

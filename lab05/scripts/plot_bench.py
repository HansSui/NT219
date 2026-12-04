#!/usr/bin/env python3
"""Plot Lab 5 signature latency and throughput versus message size.

One grouped line per algorithm for sign/verify, plus a keygen latency bar
chart. Values are means with 95% CI whiskers.
"""
import argparse
import csv
import statistics
from collections import defaultdict
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

ALGO_LABELS = {"ecdsa-p256": "ECDSA P-256", "ecdsa-p384": "ECDSA P-384",
               "rsa-pss-3072": "RSA-PSS-3072"}
COLORS = {"ecdsa-p256": "#2b6cb0", "ecdsa-p384": "#2f855a", "rsa-pss-3072": "#e07b39"}


def grouped(path):
    groups = defaultdict(list)
    with open(path, newline="", encoding="utf-8") as handle:
        for row in csv.DictReader(handle):
            groups[(row["algo"], row["operation"], int(row["size_bytes"]))].append(row)
    return groups


def mean_ci(rows, column):
    values = [float(row[column]) for row in rows]
    mean = statistics.mean(values) if values else 0.0
    ci = 1.96 * statistics.stdev(values) / len(values) ** 0.5 if len(values) > 1 else 0.0
    return mean, ci


def size_label(value):
    if value >= 1024 ** 2:
        return f"{value // 1024 ** 2} MiB"
    if value >= 1024:
        return f"{value // 1024} KiB"
    return str(value)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--input", required=True)
    parser.add_argument("--out-dir", default="graph")
    parser.add_argument("--platform", default="")
    args = parser.parse_args()

    data = grouped(args.input)
    if not data:
        raise SystemExit(f"no rows in {args.input}")
    out = Path(args.out_dir)
    out.mkdir(parents=True, exist_ok=True)
    platform = args.platform.strip()

    for operation in ("sign", "verify"):
        fig, ax = plt.subplots(figsize=(8, 4.8))
        for algo in sorted({key[0] for key in data}):
            sizes = sorted(key[2] for key in data if key[0] == algo and key[1] == operation)
            if not sizes:
                continue
            stats = [mean_ci(data[(algo, operation, size)], "elapsed_ms") for size in sizes]
            label = ALGO_LABELS.get(algo, algo)
            ax.errorbar([size_label(size) for size in sizes],
                        [stat[0] for stat in stats], yerr=[stat[1] for stat in stats],
                        marker="o", capsize=3, label=label, color=COLORS.get(algo))
        ax.set_yscale("log")
        ax.set_xlabel("message size")
        ax.set_ylabel("per-operation latency (ms, log scale)")
        ax.set_title(f"{platform} {operation} latency ({operation}, 95% CI)")
        ax.grid(True, alpha=0.3)
        ax.legend(fontsize=8)
        fig.tight_layout()
        fig.savefig(out / f"{operation}_latency.png", dpi=150)
        plt.close(fig)

    keygen_cases = sorted((algo, rows) for (algo, operation, _), rows in data.items()
                          if operation == "keygen")
    if keygen_cases:
        fig, ax = plt.subplots(figsize=(6, 4))
        labels = [ALGO_LABELS.get(algo, algo) for algo, _ in keygen_cases]
        stats = [mean_ci(rows, "elapsed_ms") for _, rows in keygen_cases]
        colors = [COLORS.get(algo) for algo, _ in keygen_cases]
        rects = ax.bar(labels, [stat[0] for stat in stats],
                       yerr=[stat[1] for stat in stats], capsize=4, color=colors)
        for rect, (mean, _) in zip(rects, stats):
            ax.annotate(f"{mean:.3g}", (rect.get_x() + rect.get_width() / 2, mean),
                        textcoords="offset points", xytext=(0, 3),
                        ha="center", va="bottom", fontsize=8)
        ax.set_yscale("log")
        ax.set_ylabel("keygen latency (ms, log scale)")
        ax.set_title(f"{platform} key generation latency (95% CI)")
        ax.grid(True, axis="y", alpha=0.3)
        ax.margins(y=0.2)
        fig.tight_layout()
        fig.savefig(out / "keygen_latency.png", dpi=150)
        plt.close(fig)

    print(f"wrote plots to {out}")


if __name__ == "__main__":
    main()

#!/usr/bin/env python3
"""Plot Lab 6 PQ benchmark summaries (latency, throughput, keygen)."""
import argparse
import csv
from collections import defaultdict
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

SIZE_LABELS = {1024: "1 KiB", 16384: "16 KiB", 1048576: "1 MiB",
               8388608: "8 MiB"}
COLORS = {"mldsa-44": "#2b6cb0", "mldsa-65": "#2f855a",
          "mldsa-87": "#805ad5", "mlkem-512": "#e07b39",
          "mlkem-768": "#c53030", "mlkem-1024": "#4a5568"}


def load(path):
    with open(path, newline="", encoding="utf-8") as handle:
        return list(csv.DictReader(handle))


def label(size):
    return SIZE_LABELS.get(int(size), str(size))


def dsa_curves(rows, out):
    for operation in ("sign", "verify"):
        fig, ax = plt.subplots(figsize=(8, 4.8))
        for algo in sorted({row["algo"] for row in rows if row["operation"] == operation}):
            points = sorted((int(row["size_bytes"]), float(row["latency_mean_ms"]),
                             float(row["latency_ci95_ms"]))
                            for row in rows
                            if row["algo"] == algo and row["operation"] == operation)
            if not points:
                continue
            ax.errorbar([label(p[0]) for p in points], [p[1] for p in points],
                        yerr=[p[2] for p in points], marker="o", capsize=3,
                        label=algo.upper(), color=COLORS.get(algo))
        ax.set_yscale("log")
        ax.set_xlabel("message size")
        ax.set_ylabel("per-operation latency (ms, log)")
        ax.set_title(f"ML-DSA {operation} latency (95% CI)")
        ax.grid(True, alpha=0.3)
        ax.legend(fontsize=8)
        fig.tight_layout()
        fig.savefig(out / f"mldsa_{operation}_latency.png", dpi=150)
        plt.close(fig)


def bar(rows, operations, title, filename, out):
    selected = [row for row in rows if row["operation"] in operations]
    if not selected:
        return
    keys = sorted({(row["algo"], row["operation"]) for row in selected})
    fig, ax = plt.subplots(figsize=(8, 4.5))
    labels = [f"{algo.upper()}\n{op}" for algo, op in keys]
    means = []
    errors = []
    colors = []
    for algo, op in keys:
        row = next(item for item in selected
                   if item["algo"] == algo and item["operation"] == op)
        means.append(float(row["latency_mean_ms"]))
        errors.append(float(row["latency_ci95_ms"]))
        colors.append(COLORS.get(algo))
    ax.bar(labels, means, yerr=errors, capsize=4, color=colors)
    ax.set_yscale("log")
    ax.set_ylabel("latency (ms, log)")
    ax.set_title(title)
    ax.grid(True, axis="y", alpha=0.3)
    fig.tight_layout()
    fig.savefig(out / filename, dpi=150)
    plt.close(fig)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--dir", required=True)
    parser.add_argument("--out-dir", default=None)
    parser.add_argument("--platform", default="")
    args = parser.parse_args()
    source = Path(args.dir)
    out = Path(args.out_dir) if args.out_dir else source / "graphs"
    out.mkdir(parents=True, exist_ok=True)
    rows = load(source / "summary.csv")

    dsa_curves(rows, out)
    bar(rows, {"keygen"}, f"{args.platform} PQ keygen latency (95% CI)",
        "keygen_latency.png", out)
    bar(rows, {"encaps", "decaps"}, f"{args.platform} ML-KEM latency (95% CI)",
        "mlkem_latency.png", out)
    print(f"wrote plots to {out}")


if __name__ == "__main__":
    main()

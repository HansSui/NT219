#!/usr/bin/env python3
"""Compare matched Ubuntu and Windows RSA/hybrid benchmark summaries."""
import argparse
import csv
import sys
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np

PLATFORMS = (("ubuntu", "Ubuntu (GCC)", "#e07b39"), ("windows", "Windows (MSVC)", "#2b6cb0"))
NOTE = "Different hosts and OpenSSL builds; ratios are indicative, not OS-only effects."


def load_summary(path):
    with open(path, newline="", encoding="utf-8") as handle:
        rows = list(csv.DictReader(handle))
    data = {
        (row["case"], int(row["bits"]), int(row["size_bytes"])): row
        for row in rows
    }
    if not data:
        sys.exit(f"no benchmark rows in {path}")
    return data


def case_label(key):
    case, bits, size = key
    label = case.replace("_", " ")
    if case.startswith("rsa_"):
        return f"{label} {bits}-bit"
    return f"{label} {format_size(size)}"


def format_size(size):
    if size == 0:
        return "-"
    if size >= 1024 ** 2:
        return f"{size / 1024 ** 2:g} MiB"
    if size >= 1024:
        return f"{size / 1024:g} KiB"
    return f"{size} B"


def write_summary(ubuntu, windows, path):
    keys = sorted(ubuntu.keys() & windows.keys())
    if not keys:
        sys.exit("Ubuntu and Windows summaries have no matching cases")
    if ubuntu.keys() != windows.keys():
        print("warning: comparing matched cases only; input matrices differ", file=sys.stderr)
    fields = [
        "case", "bits", "size_bytes", "size",
        "ubuntu_latency_median_ms", "windows_latency_median_ms",
        "latency_ratio_windows_over_ubuntu",
        "ubuntu_throughput_median_aggregate_mbps",
        "windows_throughput_median_aggregate_mbps",
        "throughput_ratio_windows_over_ubuntu",
    ]
    with open(path, "w", newline="", encoding="utf-8") as handle:
        writer = csv.DictWriter(handle, fieldnames=fields, lineterminator="\n")
        writer.writeheader()
        for key in keys:
            u, w = ubuntu[key], windows[key]
            u_latency = float(u["elapsed_median_ms"])
            w_latency = float(w["elapsed_median_ms"])
            u_throughput = float(u["mbps_median"]) * int(u["threads"])
            w_throughput = float(w["mbps_median"]) * int(w["threads"])
            case, bits, size = key
            writer.writerow(
                {
                    "case": case,
                    "bits": bits,
                    "size_bytes": size,
                    "size": format_size(size),
                    "ubuntu_latency_median_ms": f"{u_latency:.3f}",
                    "windows_latency_median_ms": f"{w_latency:.3f}",
                    "latency_ratio_windows_over_ubuntu": (
                        f"{w_latency / u_latency:.4f}" if u_latency else ""
                    ),
                    "ubuntu_throughput_median_aggregate_mbps": f"{u_throughput:.3f}",
                    "windows_throughput_median_aggregate_mbps": f"{w_throughput:.3f}",
                    "throughput_ratio_windows_over_ubuntu": (
                        f"{w_throughput / u_throughput:.4f}" if u_throughput else ""
                    ),
                }
            )
    return keys


def plot_metric(ubuntu, windows, keys, metric, title, xlabel, filename, log=False):
    if metric == "throughput":
        keys = [
            key
            for key in keys
            if float(ubuntu[key]["mbps_median"]) > 0
            and float(windows[key]["mbps_median"]) > 0
        ]
    labels = [case_label(key) for key in keys]
    positions = np.arange(len(keys))
    height = 0.36
    fig, ax = plt.subplots(figsize=(11, max(5, len(keys) * 0.42)))
    for offset, (platform, label, color) in zip((-height / 2, height / 2), PLATFORMS):
        values = []
        for key in keys:
            row = (ubuntu if platform == "ubuntu" else windows)[key]
            if metric == "throughput":
                values.append(float(row["mbps_median"]) * int(row["threads"]))
            else:
                values.append(float(row["elapsed_median_ms"]))
        ax.barh(positions + offset, values, height, label=label, color=color)
    ax.set_yticks(positions)
    ax.set_yticklabels(labels)
    if log:
        ax.set_xscale("log")
    ax.set_xlabel(xlabel)
    ax.set_title(title)
    ax.grid(axis="x", which="both", alpha=0.3)
    ax.legend()
    ax.invert_yaxis()
    fig.text(0.5, 0.005, NOTE, ha="center", fontsize=8, color="#666")
    fig.tight_layout(rect=(0, 0.025, 1, 1))
    out = Path(filename)
    fig.savefig(out, dpi=150)
    plt.close(fig)
    print(f"wrote {out}")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--ubuntu-summary", default="output/ubuntu/benchmarks/summary_gcc.csv")
    parser.add_argument("--windows-summary", default="output/windows/benchmarks/summary_msvc.csv")
    parser.add_argument("--out-dir", default="output/compare")
    args = parser.parse_args()

    root = Path(__file__).resolve().parent.parent

    def resolve(path):
        candidate = Path(path)
        return candidate if candidate.is_absolute() else root / candidate

    ubuntu = load_summary(resolve(args.ubuntu_summary))
    windows = load_summary(resolve(args.windows_summary))
    out_dir = resolve(args.out_dir)
    graph_dir = out_dir / "graph"
    graph_dir.mkdir(parents=True, exist_ok=True)
    keys = write_summary(ubuntu, windows, out_dir / "cross_platform_summary.csv")
    plot_metric(
        ubuntu, windows, keys, "latency", "Windows vs Ubuntu - median latency",
        "median latency (ms)", graph_dir / "cross_latency_by_case.png", log=True,
    )
    plot_metric(
        ubuntu, windows, keys, "throughput", "Windows vs Ubuntu - median aggregate throughput",
        "median aggregate throughput (MB/s)", graph_dir / "cross_throughput_by_case.png",
        log=True,
    )


if __name__ == "__main__":
    main()

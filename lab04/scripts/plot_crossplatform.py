#!/usr/bin/env python3
"""Compare Lab 4 hash benchmarks on Ubuntu and Windows.

Reads the per-platform summary CSVs (mean, median, CI95) and writes a compact
cross-platform summary plus graphs under ``output/compare/``:

  cross_platform_summary.csv
  graph/cross_throughput_by_algo_1MB.png
  graph/cross_latency_by_algo_1MB.png
  graph/cross_throughput_vs_size.png
  graph/cross_latency_vs_size.png
  graph/heatmap_throughput_ratio_windows_vs_ubuntu.png
  graph/heatmap_latency_ratio_windows_vs_ubuntu.png

Defaults assume the committed layout:

  output/ubuntu/benchmarks/summary_ubuntu_gcc.csv
  output/windows/benchmarks/summary_windows_msvc.csv

Example (Windows):  py -3 scripts\\plot_crossplatform.py
Example (Ubuntu):   python3 scripts/plot_crossplatform.py
"""
import argparse
import csv
import sys
from pathlib import Path

import numpy as np

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.colors import TwoSlopeNorm
from matplotlib.lines import Line2D

ALGOS = ["sha256", "sha512", "sha3-256", "sha3-512"]
SIZES = [1, 100, 1024]
IOS = ["stream", "mmap"]
ALGO_COLORS = ("#2b6cb0", "#e07b39", "#2f855a", "#b83280")
UBUNTU_COLOR = "#e07b39"
WINDOWS_COLOR = "#2b6cb0"
SIZE_LABELS = {1: "1 MiB", 100: "100 MiB", 1024: "1024 MiB"}
NOTE = (
    "Ubuntu: GCC 15.2. Windows: MSVC 19.51. Different hosts, "
    "so absolute MB/s and ratios are indicative, not a controlled experiment."
)


def load_summary(path):
    data = {}
    with open(path, newline="", encoding="utf-8") as handle:
        for row in csv.DictReader(handle):
            key = (row["algo"], int(row["size_mib"]), row["io"])
            data[key] = row
    if not data:
        sys.exit(f"no rows in {path}")
    return data


def value(data, algo, size, io, column):
    row = data.get((algo, size, io))
    if row is None or row.get(column, "") == "":
        return float("nan")
    return float(row[column])


def find_summary(directory, preferred):
    path = directory / preferred
    if path.is_file():
        return path
    matches = sorted(directory.glob("summary_*.csv"))
    if len(matches) == 1:
        return matches[0]
    sys.exit(
        f"cannot choose a summary in {directory}; expected {preferred}"
        + (f" (found: {', '.join(p.name for p in matches)})" if matches else "")
    )


def annotate_bars(ax, bars, fmt, log=False):
    for bar in bars:
        height = bar.get_height()
        if not np.isfinite(height) or height <= 0:
            continue
        ax.annotate(
            fmt.format(height),
            (bar.get_x() + bar.get_width() / 2, height),
            textcoords="offset points",
            xytext=(0, 3 if not log else 2),
            ha="center",
            va="bottom",
            fontsize=7,
            rotation=90 if log else 0,
        )


def plot_bars(ubuntu, windows, size, metric, out_path):
    throughput = metric == "throughput"
    column = "mbps_mean" if throughput else "elapsed_mean_ms"
    ci_column = "mbps_ci95" if throughput else "elapsed_ci95_ms"
    ylabel = "Throughput (MB/s)" if throughput else "Latency (ms, log scale)"

    fig, axes = plt.subplots(1, 2, figsize=(15, 5.6))
    width = 0.8 / 2
    for ax, io in zip(axes, IOS):
        for index, (label, data, color) in enumerate(
            (("Ubuntu", ubuntu, UBUNTU_COLOR), ("Windows", windows, WINDOWS_COLOR))
        ):
            heights = [value(data, algo, size, io, column) for algo in ALGOS]
            errors = [value(data, algo, size, io, ci_column) for algo in ALGOS]
            errors = [0 if not np.isfinite(err) else err for err in errors]
            offset = (index - 0.5) * width
            bars = ax.bar(
                [x + offset for x in range(len(ALGOS))],
                heights,
                width,
                yerr=errors,
                capsize=3,
                label=label,
                color=color,
            )
            annotate_bars(ax, bars, "{:,.1f}" if not throughput else "{:,.0f}", log=not throughput)
        ax.set_xticks(range(len(ALGOS)))
        ax.set_xticklabels([algo.upper() for algo in ALGOS])
        ax.set_ylabel(ylabel)
        ax.set_title(f"{io} - {metric} at {SIZE_LABELS[size]}")
        ax.grid(axis="y", which="both" if not throughput else "major", alpha=0.3)
        ax.legend(title="platform")
        ax.margins(y=0.22)
        if not throughput:
            ax.set_yscale("log")

    fig.suptitle(
        f"Windows vs Ubuntu - SHA {metric} by algorithm at {SIZE_LABELS[size]}"
    )
    fig.text(0.5, 0.005, NOTE, ha="center", fontsize=8, color="#666")
    fig.tight_layout(rect=(0, 0.035, 1, 0.94))
    fig.savefig(out_path, dpi=150)
    plt.close(fig)
    print(f"wrote {out_path}")


def plot_vs_size(ubuntu, windows, metric, out_path):
    throughput = metric == "throughput"
    column = "mbps_mean" if throughput else "elapsed_mean_ms"
    ylabel = "Throughput (MB/s)" if throughput else "Latency (ms, log scale)"

    fig, axes = plt.subplots(1, 2, figsize=(15, 5.8))
    for ax, io in zip(axes, IOS):
        for algo_index, algo in enumerate(ALGOS):
            color = ALGO_COLORS[algo_index]
            for label, data, style in (
                ("Ubuntu", ubuntu, "-"),
                ("Windows", windows, "--"),
            ):
                ys = [value(data, algo, size, io, column) for size in SIZES]
                ax.plot(
                    SIZES,
                    ys,
                    marker="o",
                    markersize=4,
                    linewidth=1.6,
                    color=color,
                    linestyle=style,
                    label=f"{algo} {label}",
                )
        ax.set_xscale("log", base=2)
        ax.set_xticks(SIZES)
        ax.set_xticklabels([SIZE_LABELS[size] for size in SIZES])
        if not throughput:
            ax.set_yscale("log")
        ax.set_xlabel("input size")
        ax.set_ylabel(ylabel)
        ax.set_title(f"{io} - SHA {metric} vs input size")
        ax.grid(True, which="both", alpha=0.3)

    algo_handles = [
        Line2D([], [], color=ALGO_COLORS[index], linewidth=2, marker="o", label=algo.upper())
        for index, algo in enumerate(ALGOS)
    ]
    platform_handles = [
        Line2D([], [], color="#333", linewidth=2, linestyle=style, label=label)
        for label, style in (("Ubuntu", "-"), ("Windows", "--"))
    ]
    fig.legend(
        handles=algo_handles,
        loc="center left",
        bbox_to_anchor=(0.905, 0.45),
        title="algorithm",
        fontsize=8,
        title_fontsize=9,
    )
    fig.legend(
        handles=platform_handles,
        loc="upper center",
        bbox_to_anchor=(0.45, 0.925),
        ncol=2,
        title="platform (line style)",
        fontsize=8,
        title_fontsize=9,
    )
    fig.suptitle(
        f"Windows (dashed) vs Ubuntu (solid) - SHA {metric} across input sizes"
    )
    fig.text(0.5, 0.005, NOTE, ha="center", fontsize=8, color="#666")
    fig.tight_layout(rect=(0, 0.035, 0.9, 0.87))
    fig.savefig(out_path, dpi=150)
    plt.close(fig)
    print(f"wrote {out_path}")


def draw_heatmap(ax, matrix, title, cmap, norm):
    masked = np.ma.masked_invalid(matrix)
    image = ax.imshow(masked, cmap=cmap, norm=norm, aspect="auto")
    ax.set_title(title)
    ax.set_xticks(range(len(SIZES)))
    ax.set_xticklabels([SIZE_LABELS[size] for size in SIZES])
    ax.set_yticks(range(len(ALGOS)))
    ax.set_yticklabels([algo.upper() for algo in ALGOS])
    ax.set_xticks(np.arange(-0.5, len(SIZES), 1), minor=True)
    ax.set_yticks(np.arange(-0.5, len(ALGOS), 1), minor=True)
    ax.grid(which="minor", color="white", linewidth=0.8)
    ax.tick_params(which="minor", length=0)
    for row in range(len(ALGOS)):
        for col in range(len(SIZES)):
            val = matrix[row, col]
            if np.isfinite(val):
                ax.text(
                    col,
                    row,
                    f"{val:.2f}x",
                    ha="center",
                    va="center",
                    fontsize=8,
                    color="black",
                    fontweight="bold",
                )
    return image


def plot_ratio_heatmap(ubuntu, windows, metric, out_path):
    throughput = metric == "throughput"
    column = "mbps_mean" if throughput else "elapsed_mean_ms"
    cmap = plt.get_cmap("RdYlGn" if throughput else "RdYlGn_r")

    fig, axes = plt.subplots(1, 2, figsize=(14, 5.8))
    for ax, io in zip(axes, IOS):
        matrix = np.full((len(ALGOS), len(SIZES)), np.nan)
        for row, algo in enumerate(ALGOS):
            for col, size in enumerate(SIZES):
                ubuntu_value = value(ubuntu, algo, size, io, column)
                windows_value = value(windows, algo, size, io, column)
                if np.isfinite(ubuntu_value) and ubuntu_value != 0:
                    matrix[row, col] = windows_value / ubuntu_value
        finite = matrix[np.isfinite(matrix)]
        low = float(finite.min()) if finite.size else 0.5
        high = float(finite.max()) if finite.size else 1.5
        norm = TwoSlopeNorm(
            vcenter=1.0,
            vmin=min(0.9, low),
            vmax=max(1.1, high),
        )
        image = draw_heatmap(
            ax,
            matrix,
            f"{io} - {metric} ratio",
            cmap,
            norm,
        )
        fig.colorbar(image, ax=ax, label="Windows / Ubuntu", fraction=0.046, pad=0.03)

    note = (
        "green = Windows faster, red = Ubuntu faster"
        if throughput
        else "red = Windows slower (ratio > 1 means longer latency)"
    )
    fig.suptitle(
        f"Windows vs Ubuntu - {metric} ratio ({note}, 1.00x = equal)"
    )
    fig.text(0.5, 0.005, NOTE, ha="center", fontsize=8, color="#666")
    fig.tight_layout(rect=(0, 0.035, 1, 0.94))
    fig.savefig(out_path, dpi=150)
    plt.close(fig)
    print(f"wrote {out_path}")


def write_csv(ubuntu, windows, out_path):
    header = [
        "algo",
        "size_mib",
        "io",
        "ubuntu_mbps",
        "windows_mbps",
        "mbps_ratio_win_over_ubuntu",
        "ubuntu_ms",
        "windows_ms",
        "ms_ratio_win_over_ubuntu",
    ]
    with open(out_path, "w", newline="", encoding="utf-8") as handle:
        writer = csv.writer(handle, lineterminator="\n")
        writer.writerow(header)
        for algo in ALGOS:
            for size in SIZES:
                for io in IOS:
                    ubuntu_mbps = value(ubuntu, algo, size, io, "mbps_mean")
                    windows_mbps = value(windows, algo, size, io, "mbps_mean")
                    ubuntu_ms = value(ubuntu, algo, size, io, "elapsed_mean_ms")
                    windows_ms = value(windows, algo, size, io, "elapsed_mean_ms")
                    mbps_ratio = (
                        windows_mbps / ubuntu_mbps
                        if np.isfinite(ubuntu_mbps) and ubuntu_mbps
                        else float("nan")
                    )
                    ms_ratio = (
                        windows_ms / ubuntu_ms
                        if np.isfinite(ubuntu_ms) and ubuntu_ms
                        else float("nan")
                    )
                    writer.writerow(
                        [
                            algo,
                            size,
                            io,
                            "" if not np.isfinite(ubuntu_mbps) else f"{ubuntu_mbps:.3f}",
                            "" if not np.isfinite(windows_mbps) else f"{windows_mbps:.3f}",
                            "" if not np.isfinite(mbps_ratio) else f"{mbps_ratio:.4f}",
                            "" if not np.isfinite(ubuntu_ms) else f"{ubuntu_ms:.3f}",
                            "" if not np.isfinite(windows_ms) else f"{windows_ms:.3f}",
                            "" if not np.isfinite(ms_ratio) else f"{ms_ratio:.4f}",
                        ]
                    )
    print(f"wrote {out_path}")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--ubuntu-dir", default="output/ubuntu/benchmarks")
    parser.add_argument("--windows-dir", default="output/windows/benchmarks")
    parser.add_argument("--ubuntu-summary", default="summary_ubuntu_gcc.csv")
    parser.add_argument("--windows-summary", default="summary_windows_msvc.csv")
    parser.add_argument("--ubuntu-label", default="Ubuntu (GCC)")
    parser.add_argument("--windows-label", default="Windows (MSVC)")
    parser.add_argument("--out-dir", default="output/compare")
    parser.add_argument("--bar-size", type=int, default=1, choices=SIZES)
    args = parser.parse_args()

    root = Path(__file__).resolve().parent.parent

    def resolve(path):
        candidate = Path(path)
        return candidate if candidate.is_absolute() else root / candidate

    ubuntu_dir = resolve(args.ubuntu_dir)
    windows_dir = resolve(args.windows_dir)
    out_dir = resolve(args.out_dir)
    graph_dir = out_dir / "graph"
    graph_dir.mkdir(parents=True, exist_ok=True)

    ubuntu_path = find_summary(ubuntu_dir, args.ubuntu_summary)
    windows_path = find_summary(windows_dir, args.windows_summary)
    ubuntu = load_summary(ubuntu_path)
    windows = load_summary(windows_path)

    plot_bars(
        ubuntu,
        windows,
        args.bar_size,
        "throughput",
        graph_dir / f"cross_throughput_by_algo_{args.bar_size}MB.png",
    )
    plot_bars(
        ubuntu,
        windows,
        args.bar_size,
        "latency",
        graph_dir / f"cross_latency_by_algo_{args.bar_size}MB.png",
    )
    plot_vs_size(
        ubuntu,
        windows,
        "throughput",
        graph_dir / "cross_throughput_vs_size.png",
    )
    plot_vs_size(
        ubuntu,
        windows,
        "latency",
        graph_dir / "cross_latency_vs_size.png",
    )
    plot_ratio_heatmap(
        ubuntu,
        windows,
        "throughput",
        graph_dir / "heatmap_throughput_ratio_windows_vs_ubuntu.png",
    )
    plot_ratio_heatmap(
        ubuntu,
        windows,
        "latency",
        graph_dir / "heatmap_latency_ratio_windows_vs_ubuntu.png",
    )
    write_csv(ubuntu, windows, out_dir / "cross_platform_summary.csv")

    # Keep the labels visible to a caller reading the console output.
    print(f"platforms: {args.ubuntu_label} vs {args.windows_label}")
    print(f"sources: {ubuntu_path.name}, {windows_path.name}")


if __name__ == "__main__":
    main()

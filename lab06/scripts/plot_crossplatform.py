#!/usr/bin/env python3
"""Compare Lab 6 post-quantum (ML-DSA, ML-KEM) benchmarks on Ubuntu and Windows.

Reads per-platform summary CSVs and writes a matched summary table plus
Lab 1-style comparison charts and heatmaps under ``output/compare/``:

  cross_platform_summary.csv
  graph/cross_throughput_by_algo_1MB.png
  graph/cross_latency_by_algo_16KB.png
  graph/cross_mlkem_and_keygen.png
  graph/cross_throughput_vs_size.png
  graph/cross_latency_vs_size.png
  graph/heatmap_throughput_ubuntu.png
  graph/heatmap_throughput_windows.png
  graph/heatmap_throughput_ratio_windows_vs_ubuntu.png
  graph/heatmap_latency_ratio_windows_vs_ubuntu.png

Example:
  python3 scripts/plot_crossplatform.py
  python3 scripts/plot_crossplatform.py --stat median --out-dir output/compare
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

ALL_ALGOS = ["mldsa-44", "mldsa-65", "mlkem-512", "mlkem-768"]
DSA_ALGOS = ["mldsa-44", "mldsa-65"]
DSA_LABELS = {"mldsa-44": "ML-DSA-44", "mldsa-65": "ML-DSA-65"}
OP_ORDER = ["keygen", "sign", "verify", "encaps", "decaps"]
FIXED_OPS = [
    ("mldsa-44", "keygen", "DSA-44\nkeygen"),
    ("mldsa-65", "keygen", "DSA-65\nkeygen"),
    ("mlkem-512", "keygen", "KEM-512\nkeygen"),
    ("mlkem-512", "encaps", "KEM-512\nencaps"),
    ("mlkem-512", "decaps", "KEM-512\ndecaps"),
    ("mlkem-768", "keygen", "KEM-768\nkeygen"),
    ("mlkem-768", "encaps", "KEM-768\nencaps"),
    ("mlkem-768", "decaps", "KEM-768\ndecaps"),
]
SIZES = [1024, 16384, 1048576, 8388608]
SIZE_LABELS = {
    1024: "1 KiB",
    16384: "16 KiB",
    1048576: "1 MiB",
    8388608: "8 MiB",
}
SIZE_TAGS = {
    1024: "1KB",
    16384: "16KB",
    1048576: "1MB",
    8388608: "8MB",
}
ALGO_COLORS = ("#2b6cb0", "#e07b39")
UBUNTU_COLOR = "#e07b39"
WINDOWS_COLOR = "#2b6cb0"
NOTE = (
    "Ubuntu: GCC 15.2 (OpenSSL 4.0.2, CPU 0). "
    "Windows: MSVC (missing bench_environment.txt for Dec 19 run). "
    "Different hosts; ratios are indicative."
)


def load_summary(path):
    data = {}
    with open(path, newline="", encoding="utf-8") as handle:
        for row in csv.DictReader(handle):
            key = (row["algo"], row["operation"], int(row["size_bytes"]))
            data[key] = row
    if not data:
        sys.exit(f"no rows in {path}")
    return data


def value(data, algo, op, size, column):
    row = data.get((algo, op, size))
    if row is None or row.get(column, "") == "":
        return float("nan")
    return float(row[column])


def grid(dataset, op, column):
    matrix = np.full((len(DSA_ALGOS), len(SIZES)), np.nan)
    for row_idx, algo in enumerate(DSA_ALGOS):
        for col_idx, size in enumerate(SIZES):
            matrix[row_idx, col_idx] = value(dataset, algo, op, size, column)
    return matrix


def annotate_bars(ax, bars, fmt, errors=None, log=False):
    for i, bar in enumerate(bars):
        height = bar.get_height()
        if not np.isfinite(height) or height <= 0:
            continue
        err = errors[i] if (errors is not None and i < len(errors) and np.isfinite(errors[i])) else 0.0
        y_pos = height + err
        ax.annotate(
            fmt.format(height),
            (bar.get_x() + bar.get_width() / 2, y_pos),
            textcoords="offset points",
            xytext=(0, 4),
            ha="center",
            va="bottom",
            fontsize=7,
            rotation=90 if log else 0,
        )


def _cell_text_color(cmap, norm, val):
    red, green, blue, _ = cmap(norm(val))
    luminance = 0.299 * red + 0.587 * green + 0.114 * blue
    return "white" if luminance < 0.55 else "#111"


def draw_heatmap(ax, matrix, title, cmap, fmt, norm=None, fontsize=9):
    masked = np.ma.masked_invalid(matrix)
    image = ax.imshow(masked, cmap=cmap, norm=norm, aspect="auto")
    ax.set_title(title)
    ax.set_xticks(range(len(SIZES)))
    ax.set_xticklabels([SIZE_LABELS[s] for s in SIZES])
    ax.set_yticks(range(len(DSA_ALGOS)))
    ax.set_yticklabels([DSA_LABELS[a] for a in DSA_ALGOS])
    ax.set_xticks(np.arange(-0.5, len(SIZES), 1), minor=True)
    ax.set_yticks(np.arange(-0.5, len(DSA_ALGOS), 1), minor=True)
    ax.grid(which="minor", color="white", linewidth=0.8)
    ax.tick_params(which="minor", length=0)
    for row_idx in range(len(DSA_ALGOS)):
        for col_idx in range(len(SIZES)):
            val = matrix[row_idx, col_idx]
            if not np.isfinite(val):
                continue
            ax.text(
                col_idx,
                row_idx,
                fmt.format(val),
                ha="center",
                va="center",
                fontsize=fontsize,
                color=_cell_text_color(image.cmap, image.norm, val),
                fontweight="bold" if norm is not None else "normal",
            )
    return image


def plot_bars(ubuntu, windows, u_label, w_label, size, metric, stat, out_path):
    throughput = metric == "throughput"
    col = f"throughput_{stat}_ops" if throughput else f"latency_{stat}_ms"
    ci_col = "throughput_ci95_ops" if throughput else "latency_ci95_ms"
    ylabel = "Throughput (ops/s)" if throughput else "Latency (ms, log scale)"
    fmt = "{:,.0f}" if throughput else "{:.3f}"

    fig, axes = plt.subplots(1, 2, figsize=(13.5, 5.6))
    width = 0.34
    for ax, op in zip(axes, ("sign", "verify")):
        for idx, (label, data, color) in enumerate(
            ((u_label, ubuntu, UBUNTU_COLOR), (w_label, windows, WINDOWS_COLOR))
        ):
            heights = [value(data, algo, op, size, col) for algo in DSA_ALGOS]
            errors = [
                value(data, algo, op, size, ci_col) if stat == "mean" else 0.0
                for algo in DSA_ALGOS
            ]
            errors = [0.0 if not np.isfinite(e) else e for e in errors]
            offset = (idx - 0.5) * width
            bars = ax.bar(
                [x + offset for x in range(len(DSA_ALGOS))],
                heights,
                width,
                yerr=errors if stat == "mean" else None,
                capsize=3 if stat == "mean" else 0,
                label=label,
                color=color,
            )
            annotate_bars(ax, bars, fmt, errors=errors if stat == "mean" else None, log=not throughput)
        ax.set_xticks(range(len(DSA_ALGOS)))
        ax.set_xticklabels([DSA_LABELS[a] for a in DSA_ALGOS])
        ax.set_ylabel(ylabel)
        ax.set_title(f"ML-DSA {op} {metric} at {SIZE_LABELS[size]}")
        ax.grid(axis="y", which="both" if not throughput else "major", alpha=0.3)
        ax.legend(title="platform")
        ax.margins(y=0.28 if not throughput else 0.20)
        if not throughput:
            ax.set_yscale("log")

    fig.suptitle(
        f"Windows vs Ubuntu - ML-DSA {metric} ({stat}) at {SIZE_LABELS[size]}"
    )
    fig.text(0.5, 0.008, NOTE, ha="center", fontsize=8, color="#666")
    fig.tight_layout(rect=(0, 0.04, 1, 0.94))
    fig.savefig(out_path, dpi=150)
    plt.close(fig)
    print(f"wrote {out_path}")


def plot_mlkem_and_keygen(ubuntu, windows, u_label, w_label, stat, out_path):
    lat_col = f"latency_{stat}_ms"
    ops_col = f"throughput_{stat}_ops"

    fig, axes = plt.subplots(1, 2, figsize=(16, 6.2))
    width = 0.36
    panels = (
        ("Latency (ms, log scale)", lat_col, "latency_ci95_ms", "ms", "{:.4f}"),
        ("Throughput (ops/s, log scale)", ops_col, "throughput_ci95_ops", "ops/s", "{:,.0f}"),
    )
    labels = [item[2] for item in FIXED_OPS]
    for ax, (title, col, ci_col, ylabel, fmt) in zip(axes, panels):
        for idx, (label, data, color) in enumerate(
            ((u_label, ubuntu, UBUNTU_COLOR), (w_label, windows, WINDOWS_COLOR))
        ):
            heights = [value(data, a, op, 0, col) for a, op, _ in FIXED_OPS]
            errors = [
                value(data, a, op, 0, ci_col) if stat == "mean" else 0.0
                for a, op, _ in FIXED_OPS
            ]
            errors = [0.0 if not np.isfinite(e) else e for e in errors]
            offset = (idx - 0.5) * width
            bars = ax.bar(
                [x + offset for x in range(len(FIXED_OPS))],
                heights,
                width,
                yerr=errors if stat == "mean" else None,
                capsize=2 if stat == "mean" else 0,
                label=label,
                color=color,
            )
            annotate_bars(ax, bars, fmt, errors=errors if stat == "mean" else None, log=True)
        ax.set_yscale("log")
        ax.set_xticks(range(len(FIXED_OPS)))
        ax.set_xticklabels(labels, fontsize=8)
        ax.set_ylabel(ylabel)
        ax.set_title(title)
        ax.grid(axis="y", which="both", alpha=0.3)
        ax.legend(title="platform")
        ax.margins(y=0.34)

    fig.suptitle(f"Windows vs Ubuntu - ML-DSA keygen & ML-KEM operations ({stat})")
    fig.text(0.5, 0.008, NOTE, ha="center", fontsize=8, color="#666")
    fig.tight_layout(rect=(0, 0.04, 1, 0.94))
    fig.savefig(out_path, dpi=150)
    plt.close(fig)
    print(f"wrote {out_path}")


def plot_vs_size(ubuntu, windows, u_label, w_label, metric, stat, out_path):
    throughput = metric == "throughput"
    col = f"throughput_{stat}_ops" if throughput else f"latency_{stat}_ms"
    ylabel = "Throughput (ops/s, log scale)" if throughput else "Latency (ms, log scale)"

    fig, axes = plt.subplots(1, 2, figsize=(15, 5.8))
    for ax, op in zip(axes, ("sign", "verify")):
        for idx, algo in enumerate(DSA_ALGOS):
            color = ALGO_COLORS[idx]
            for data, style in ((ubuntu, "-"), (windows, "--")):
                ys = [value(data, algo, op, size, col) for size in SIZES]
                ax.plot(
                    SIZES,
                    ys,
                    marker="o",
                    markersize=4.5,
                    linewidth=1.8,
                    color=color,
                    linestyle=style,
                )
        ax.set_xscale("log", base=2)
        ax.set_yscale("log")
        ax.set_xticks(SIZES)
        ax.set_xticklabels([SIZE_LABELS[s] for s in SIZES])
        ax.set_xlabel("message size")
        ax.set_ylabel(ylabel)
        ax.set_title(f"ML-DSA {op} {metric} vs message size")
        ax.grid(True, which="both", alpha=0.3)

    algo_handles = [
        Line2D([], [], color=ALGO_COLORS[i], linewidth=2, marker="o", label=DSA_LABELS[a])
        for i, a in enumerate(DSA_ALGOS)
    ]
    plat_handles = [
        Line2D([], [], color="#333", linewidth=2, linestyle=s, label=l)
        for l, s in ((u_label, "-"), (w_label, "--"))
    ]
    fig.legend(
        handles=algo_handles,
        loc="center left",
        bbox_to_anchor=(0.895, 0.45),
        title="algorithm",
        fontsize=8,
        title_fontsize=9,
    )
    fig.legend(
        handles=plat_handles,
        loc="upper center",
        bbox_to_anchor=(0.45, 0.925),
        ncol=2,
        title="platform (line style)",
        fontsize=8,
        title_fontsize=9,
    )
    fig.suptitle(
        f"Windows (dashed) vs Ubuntu (solid) - ML-DSA {metric} ({stat}) vs message size"
    )
    fig.text(0.5, 0.008, NOTE, ha="center", fontsize=8, color="#666")
    fig.tight_layout(rect=(0, 0.04, 0.89, 0.87))
    fig.savefig(out_path, dpi=150)
    plt.close(fig)
    print(f"wrote {out_path}")


def plot_platform_heatmap(dataset, label, stat, out_path):
    col = f"throughput_{stat}_ops"
    fig, axes = plt.subplots(1, 2, figsize=(13.5, 4.4))
    for ax, op in zip(axes, ("sign", "verify")):
        matrix = grid(dataset, op, col)
        image = draw_heatmap(
            ax,
            matrix,
            f"{label} - ML-DSA {op} throughput (ops/s)",
            plt.get_cmap("viridis"),
            "{:,.0f}",
        )
        fig.colorbar(image, ax=ax, label="ops/s", fraction=0.046, pad=0.03)
    fig.suptitle(f"Throughput heatmap ({stat}) - {label}")
    fig.tight_layout(rect=(0, 0, 1, 0.91))
    fig.savefig(out_path, dpi=150)
    plt.close(fig)
    print(f"wrote {out_path}")


def plot_ratio_heatmap(ubuntu, windows, metric, stat, out_path):
    throughput = metric == "throughput"
    col = f"throughput_{stat}_ops" if throughput else f"latency_{stat}_ms"
    cmap = plt.get_cmap("RdYlGn" if throughput else "RdYlGn_r")

    fig, axes = plt.subplots(1, 2, figsize=(13.5, 4.6))
    for ax, op in zip(axes, ("sign", "verify")):
        u_mat = grid(ubuntu, op, col)
        w_mat = grid(windows, op, col)
        with np.errstate(divide="ignore", invalid="ignore"):
            ratio = np.where((u_mat != 0) & np.isfinite(u_mat), w_mat / u_mat, np.nan)
        finite = ratio[np.isfinite(ratio)]
        low = float(finite.min()) if finite.size else 0.5
        high = float(finite.max()) if finite.size else 1.5
        norm = TwoSlopeNorm(vcenter=1.0, vmin=min(0.9, low), vmax=max(1.1, high))
        image = draw_heatmap(
            ax,
            ratio,
            f"ML-DSA {op} {metric} ratio",
            cmap,
            "{:.2f}x",
            norm=norm,
        )
        fig.colorbar(image, ax=ax, label="Windows / Ubuntu", fraction=0.046, pad=0.03)

    legend_note = (
        "green = Windows faster, red = Ubuntu faster"
        if throughput
        else "green = Windows faster, red = Windows slower (ratio > 1 = longer latency)"
    )
    fig.suptitle(
        f"Windows vs Ubuntu - {metric} ratio ({stat}, {legend_note}, 1.00 = equal)"
    )
    fig.text(0.5, 0.008, NOTE, ha="center", fontsize=8, color="#666")
    fig.tight_layout(rect=(0, 0.05, 1, 0.91))
    fig.savefig(out_path, dpi=150)
    plt.close(fig)
    print(f"wrote {out_path}")


def write_csv(ubuntu, windows, out_path):
    keys = sorted(
        ubuntu.keys() & windows.keys(),
        key=lambda k: (ALL_ALGOS.index(k[0]) if k[0] in ALL_ALGOS else 99, OP_ORDER.index(k[1]) if k[1] in OP_ORDER else 99, k[2]),
    )
    if not keys:
        sys.exit("Ubuntu and Windows summaries have no matching rows")
    fields = [
        "algo",
        "operation",
        "size_bytes",
        "size",
        "ubuntu_mean_ms",
        "ubuntu_median_ms",
        "windows_mean_ms",
        "windows_median_ms",
        "latency_ratio_mean_win_over_ubuntu",
        "latency_ratio_median_win_over_ubuntu",
        "ubuntu_mean_ops",
        "ubuntu_median_ops",
        "windows_mean_ops",
        "windows_median_ops",
        "throughput_ratio_mean_win_over_ubuntu",
        "throughput_ratio_median_win_over_ubuntu",
    ]
    with open(out_path, "w", newline="", encoding="utf-8") as handle:
        writer = csv.DictWriter(handle, fieldnames=fields, lineterminator="\n")
        writer.writeheader()
        for algo, op, size in keys:
            u = ubuntu[(algo, op, size)]
            w = windows[(algo, op, size)]
            u_m_ms, u_med_ms = float(u["latency_mean_ms"]), float(u["latency_median_ms"])
            w_m_ms, w_med_ms = float(w["latency_mean_ms"]), float(w["latency_median_ms"])
            u_m_ops, u_med_ops = float(u["throughput_mean_ops"]), float(u["throughput_median_ops"])
            w_m_ops, w_med_ops = float(w["throughput_mean_ops"]), float(w["throughput_median_ops"])
            writer.writerow(
                {
                    "algo": algo,
                    "operation": op,
                    "size_bytes": size,
                    "size": "-" if size == 0 else SIZE_LABELS.get(size, str(size)),
                    "ubuntu_mean_ms": f"{u_m_ms:.4f}",
                    "ubuntu_median_ms": f"{u_med_ms:.4f}",
                    "windows_mean_ms": f"{w_m_ms:.4f}",
                    "windows_median_ms": f"{w_med_ms:.4f}",
                    "latency_ratio_mean_win_over_ubuntu": f"{w_m_ms / u_m_ms:.4f}" if u_m_ms else "",
                    "latency_ratio_median_win_over_ubuntu": f"{w_med_ms / u_med_ms:.4f}" if u_med_ms else "",
                    "ubuntu_mean_ops": f"{u_m_ops:.2f}",
                    "ubuntu_median_ops": f"{u_med_ops:.2f}",
                    "windows_mean_ops": f"{w_m_ops:.2f}",
                    "windows_median_ops": f"{w_med_ops:.2f}",
                    "throughput_ratio_mean_win_over_ubuntu": f"{w_m_ops / u_m_ops:.4f}" if u_m_ops else "",
                    "throughput_ratio_median_win_over_ubuntu": f"{w_med_ops / u_med_ops:.4f}" if u_med_ops else "",
                }
            )
    print(f"wrote {out_path} ({len(keys)} rows)")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--ubuntu-dir", default="output/ubuntu/benchmarks")
    parser.add_argument("--windows-dir", default="output/windows/benchmarks")
    parser.add_argument("--ubuntu-summary", default="summary.csv")
    parser.add_argument("--windows-summary", default="summary.csv")
    parser.add_argument("--ubuntu-label", default="Ubuntu (GCC)")
    parser.add_argument("--windows-label", default="Windows (MSVC)")
    parser.add_argument("--out-dir", default="output/compare")
    parser.add_argument("--bar-size", type=int, default=1048576, choices=SIZES)
    parser.add_argument("--latency-size", type=int, default=16384, choices=SIZES)
    parser.add_argument("--stat", choices=("mean", "median"), default="mean")
    args = parser.parse_args()

    root = Path(__file__).resolve().parent.parent

    def resolve(p):
        cand = Path(p)
        return cand if cand.is_absolute() else root / cand

    ubuntu = load_summary(resolve(args.ubuntu_dir) / args.ubuntu_summary)
    windows = load_summary(resolve(args.windows_dir) / args.windows_summary)
    out_dir = resolve(args.out_dir)
    graph_dir = out_dir / "graph"
    graph_dir.mkdir(parents=True, exist_ok=True)

    bar_tag = SIZE_TAGS[args.bar_size]
    lat_tag = SIZE_TAGS[args.latency_size]

    plot_bars(
        ubuntu, windows, args.ubuntu_label, args.windows_label,
        args.bar_size, "throughput", args.stat,
        graph_dir / f"cross_throughput_by_algo_{bar_tag}.png",
    )
    plot_bars(
        ubuntu, windows, args.ubuntu_label, args.windows_label,
        args.latency_size, "latency", args.stat,
        graph_dir / f"cross_latency_by_algo_{lat_tag}.png",
    )
    plot_mlkem_and_keygen(
        ubuntu, windows, args.ubuntu_label, args.windows_label,
        args.stat, graph_dir / "cross_mlkem_and_keygen.png",
    )
    plot_vs_size(
        ubuntu, windows, args.ubuntu_label, args.windows_label,
        "throughput", args.stat, graph_dir / "cross_throughput_vs_size.png",
    )
    plot_vs_size(
        ubuntu, windows, args.ubuntu_label, args.windows_label,
        "latency", args.stat, graph_dir / "cross_latency_vs_size.png",
    )
    plot_platform_heatmap(
        ubuntu, args.ubuntu_label, args.stat, graph_dir / "heatmap_throughput_ubuntu.png",
    )
    plot_platform_heatmap(
        windows, args.windows_label, args.stat, graph_dir / "heatmap_throughput_windows.png",
    )
    plot_ratio_heatmap(
        ubuntu, windows, "throughput", args.stat,
        graph_dir / "heatmap_throughput_ratio_windows_vs_ubuntu.png",
    )
    plot_ratio_heatmap(
        ubuntu, windows, "latency", args.stat,
        graph_dir / "heatmap_latency_ratio_windows_vs_ubuntu.png",
    )
    write_csv(ubuntu, windows, out_dir / "cross_platform_summary.csv")


if __name__ == "__main__":
    main()

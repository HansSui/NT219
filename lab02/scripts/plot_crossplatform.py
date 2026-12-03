#!/usr/bin/env python3
"""Compare Ubuntu and Windows AES-CTR benchmark summaries."""
import argparse
import csv
import sys
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt

NOTE = "Different hosts and compilers; ratios are indicative, not OS-only effects."


def load_summary(path):
    with open(path, newline="", encoding="utf-8") as handle:
        rows = list(csv.DictReader(handle))
    data = {
        int(row["size_bytes"]): row
        for row in rows
        if row["mode"].upper() == "CTR"
    }
    if not data:
        sys.exit(f"no CTR rows in {path}")
    return data


def write_summary(ubuntu, windows, path):
    sizes = sorted(ubuntu.keys() & windows.keys())
    if not sizes:
        sys.exit("Ubuntu and Windows summaries have no matching payload sizes")
    fields = [
        "size_bytes", "size",
        "ubuntu_enc_median_MBps", "windows_enc_median_MBps",
        "enc_ratio_windows_over_ubuntu",
        "ubuntu_dec_median_MBps", "windows_dec_median_MBps",
        "dec_ratio_windows_over_ubuntu",
        "ubuntu_enc_median_us", "windows_enc_median_us",
        "enc_latency_ratio_windows_over_ubuntu",
        "ubuntu_dec_median_us", "windows_dec_median_us",
        "dec_latency_ratio_windows_over_ubuntu",
    ]
    with open(path, "w", newline="", encoding="utf-8") as handle:
        writer = csv.DictWriter(handle, fieldnames=fields, lineterminator="\n")
        writer.writeheader()
        for size in sizes:
            u, w = ubuntu[size], windows[size]
            row = {"size_bytes": size, "size": u["size"]}
            for kind in ("enc", "dec"):
                for metric, suffix in (("median_MBps", "median_MBps"), ("median_us", "median_us")):
                    u_value = float(u[f"{kind}_{suffix}"])
                    w_value = float(w[f"{kind}_{suffix}"])
                    row[f"ubuntu_{kind}_{metric}"] = f"{u_value:.3f}"
                    row[f"windows_{kind}_{metric}"] = f"{w_value:.3f}"
                    row[f"{kind}_{'ratio' if metric.endswith('MBps') else 'latency_ratio'}_windows_over_ubuntu"] = (
                        f"{w_value / u_value:.4f}" if u_value else ""
                    )
            writer.writerow(row)
    return sizes


def plot_metric(ubuntu, windows, sizes, metric, ylabel, out_path):
    fig, axes = plt.subplots(1, 2, figsize=(12, 5))
    for ax, kind, title in zip(axes, ("enc", "dec"), ("Encrypt", "Decrypt")):
        for data, label, style in (
            (ubuntu, "Ubuntu (GCC)", "-o"),
            (windows, "Windows (MSVC)", "--s"),
        ):
            ax.plot(
                sizes,
                [float(data[size][f"{kind}_{metric}"]) for size in sizes],
                style,
                linewidth=1.8,
                markersize=5,
                label=label,
            )
        ax.set_xscale("log", base=2)
        ax.set_xticks(sizes)
        ax.set_xticklabels([ubuntu[size]["size"] for size in sizes])
        ax.set_xlabel("payload size")
        ax.set_ylabel(ylabel)
        ax.set_title(title)
        ax.grid(True, which="both", alpha=0.3)
        ax.legend()
    fig.suptitle(f"Windows vs Ubuntu - AES-CTR {ylabel.lower()} by payload size")
    fig.text(0.5, 0.01, NOTE, ha="center", fontsize=8, color="#666")
    fig.tight_layout(rect=(0, 0.04, 1, 0.94))
    fig.savefig(out_path, dpi=150)
    plt.close(fig)
    print(f"wrote {out_path}")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--ubuntu-summary", default="output/ubuntu/benchmarks/summary_robust.csv")
    parser.add_argument("--windows-summary", default="output/windows/benchmarks/summary_robust.csv")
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
    sizes = write_summary(ubuntu, windows, out_dir / "cross_platform_summary.csv")
    plot_metric(
        ubuntu, windows, sizes, "median_MBps", "Median throughput (MiB/s)",
        graph_dir / "cross_throughput_vs_size.png",
    )
    plot_metric(
        ubuntu, windows, sizes, "median_us", "Median latency (microseconds)",
        graph_dir / "cross_latency_vs_size.png",
    )


if __name__ == "__main__":
    main()

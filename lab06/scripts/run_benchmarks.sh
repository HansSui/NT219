#!/usr/bin/env bash
# Lab 6 benchmark matrix: 1 KiB/16 KiB/1 MiB/8 MiB = 30 runs x 1000 ops.
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
compiler="${1:-gcc}"
bin="$root/build/ubuntu-$compiler/pqtool"
out_dir="${OUT_DIR:-$root/output/ubuntu/benchmarks}"

if [[ ! -x "$bin" ]]; then
    "$root/scripts/build_linux.sh" "$compiler"
fi

runs="${RUNS:-30}"
ops="${OPS:-1000}"
runs_keygen="${RUNS_KEYGEN:-30}"
warmup="${WARMUP:-1.0}"
sizes="${SIZES:-1024,16384,1048576,8388608}"
algos="${ALGOS:-mldsa-44 mldsa-65 mlkem-512 mlkem-768}"

if [[ -z "${PIN_CPU:-}" ]]; then PIN_CPU="0"; fi
launcher=()
if [[ "$PIN_CPU" != "none" ]] && command -v taskset >/dev/null 2>&1; then
    launcher=(taskset -c "$PIN_CPU")
fi

mkdir -p "$out_dir"
rm -f "$out_dir"/bench_ubuntu_${compiler}_*.csv "$out_dir"/summary.csv "$out_dir"/summary_robust.csv
{
    echo "timestamp: $(date -Is)"
    echo "kernel: $(uname -srm)"
    echo "cpu: $(awk -F': ' '/model name/ {print $2; exit}' /proc/cpuinfo 2>/dev/null || echo unknown)"
    echo "logical_cpus: $(nproc 2>/dev/null || echo unknown)"
    echo "governor: $(cat /sys/devices/system/cpu/cpu0/cpufreq/scaling_governor 2>/dev/null || echo unknown)"
    echo "openssl_lib: $(ldd "$bin" 2>/dev/null | awk '/libcrypto/ {print $3; exit}')"
    echo "compiler: $compiler"
    echo "pin_cpus: $PIN_CPU"
    echo "runs: $runs"
    echo "ops_small: $ops"
    echo "ops_above_8MiB: 1"
    echo "runs_keygen: $runs_keygen"
    echo "sizes: $sizes"
    echo "algos: $algos"
    echo "warmup_s: $warmup"
} > "$out_dir/bench_environment.txt"

max_rss_kb=0
for algo in $algos; do
    csv="$out_dir/bench_ubuntu_${compiler}_${algo}.csv"
    echo "Benchmarking $algo: runs=$runs ops=$ops keygen=$runs_keygen -> $csv"
    if [[ -x /usr/bin/time ]]; then
        /usr/bin/time -f "%M" -o "$out_dir/.rss_tmp" \
            "${launcher[@]}" "$bin" bench --algo "$algo" --sizes "$sizes" \
            --runs "$runs" --runs-keygen "$runs_keygen" --ops "$ops" \
            --warmup "$warmup" --out "$csv" --verbose
        rss_now="$(cat "$out_dir/.rss_tmp" 2>/dev/null || echo 0)"
        if [[ "$rss_now" =~ ^[0-9]+$ ]] && (( rss_now > max_rss_kb )); then
            max_rss_kb="$rss_now"
        fi
        rm -f "$out_dir/.rss_tmp"
    else
        "${launcher[@]}" "$bin" bench --algo "$algo" --sizes "$sizes" \
            --runs "$runs" --runs-keygen "$runs_keygen" --ops "$ops" \
            --warmup "$warmup" --out "$csv" --verbose
    fi
done
if (( max_rss_kb > 0 )); then
    echo "peak_rss_kb: $max_rss_kb" >> "$out_dir/bench_environment.txt"
fi
python3 "$root/scripts/summarize_bench.py" --dir "$out_dir"
python3 "$root/scripts/plot_bench.py" --dir "$out_dir" \
    --out-dir "$out_dir/graphs" --platform "ubuntu-$compiler"
echo "benchmarks done: $out_dir"

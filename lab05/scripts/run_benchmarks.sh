#!/usr/bin/env bash
# Runs the Lab 5 ECDSA/RSA-PSS benchmark matrix and writes a CSV plus summary.
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
compiler="${1:-gcc}"
bin="$root/build/ubuntu-$compiler/sigtool"
out_dir="${OUT_DIR:-$root/output/ubuntu/benchmarks}"

if [[ ! -x "$bin" ]]; then
    "$root/scripts/build_linux.sh" "$compiler"
fi

runs="${RUNS:-30}"
runs_keygen="${RUNS_KEYGEN:-30}"
ops="${OPS:-1000}"
warmup="${WARMUP:-1.0}"
if [[ -z "${PIN_CPU:-}" ]]; then
    PIN_CPU="0"
fi
launcher=()
if [[ "$PIN_CPU" != "none" ]] && command -v taskset >/dev/null 2>&1; then
    launcher=(taskset -c "$PIN_CPU")
fi

mkdir -p "$out_dir"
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
    echo "runs_keygen: $runs_keygen"
    echo "ops_small_lte_8MiB: $ops"
    echo "ops_above_8MiB: 1"
    echo "warmup_s: $warmup"
    echo "tool: $bin"
} > "$out_dir/bench_environment.txt"

csv="$out_dir/bench_ubuntu_${compiler}_signatures.csv"
echo "Lab 5 benchmark: ECDSA-P256/P384 + RSA-PSS-3072, runs=$runs, ops=$ops (<=8 MiB), keygen=$runs_keygen"
echo "affinity=$PIN_CPU, warmup=${warmup}s -> $csv"
if [[ -x /usr/bin/time ]]; then
    /usr/bin/time -f "%M" -o "$out_dir/.rss_tmp" \
        "${launcher[@]}" "$bin" bench --runs "$runs" --runs-keygen "$runs_keygen" --ops "$ops" \
        --warmup "$warmup" --out "$csv" --verbose
    echo "peak_rss_kb: $(cat "$out_dir/.rss_tmp" 2>/dev/null || echo unknown)" >> "$out_dir/bench_environment.txt"
    rm -f "$out_dir/.rss_tmp"
else
    "${launcher[@]}" "$bin" bench --runs "$runs" --runs-keygen "$runs_keygen" --ops "$ops" \
        --warmup "$warmup" --out "$csv" --verbose
fi

python3 "$root/scripts/summarize_bench.py" --input "$csv" --out "$out_dir/summary_${compiler}.csv"
python3 "$root/scripts/plot_bench.py" --input "$csv" --out-dir "$out_dir/graph" --platform "ubuntu-$compiler"
echo "benchmarks done: $out_dir"

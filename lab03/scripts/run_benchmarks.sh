#!/usr/bin/env bash
# Runs the Lab 3 RSA/hybrid benchmark matrix and writes a CSV plus summary.
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
compiler="${1:-gcc}"
bin="$root/build/ubuntu-$compiler/rsatool"
out_dir="${OUT_DIR:-$root/output/ubuntu/benchmarks}"

if [[ ! -x "$bin" ]]; then
    "$root/scripts/build_linux.sh" "$compiler"
fi

runs_rsa="${RUNS_RSA:-${RUNS:-30}}"
runs_small="${RUNS_SMALL:-${RUNS:-30}}"
runs_large="${RUNS_LARGE:-${RUNS:-30}}"
ops_rsa="${OPS_RSA:-${OPS:-1000}}"
ops_small="${OPS_SMALL:-${OPS:-1000}}"
ops_large="${OPS_LARGE:-1}"
warmup="${WARMUP:-1.0}"
threads="${THREADS:-4}"
if [[ -z "${PIN_CPU:-}" ]]; then
    PIN_CPU="0-3"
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
    echo "compiler: $compiler"
    echo "pin_cpus: $PIN_CPU"
    echo "threads: $threads"
    echo "runs_rsa: $runs_rsa"
    echo "runs_small: $runs_small"
    echo "runs_large: $runs_large"
    echo "ops_rsa: $ops_rsa"
    echo "ops_small: $ops_small"
    echo "ops_large: $ops_large"
    echo "warmup_s: $warmup"
    echo "tool: $bin"
} > "$out_dir/bench_environment.txt"

csv="$out_dir/bench_ubuntu_${compiler}_rsa_hybrid.csv"
echo "Lab 3 benchmark: OpenSSL 4.0.x, RSA=${runs_rsa}x${ops_rsa}, <=1MiB=${runs_small}x${ops_small}, 100MiB=${runs_large}x${ops_large}"
echo "threads=$threads, affinity=$PIN_CPU, warmup=${warmup}s -> $csv"
"${launcher[@]}" "$bin" bench --runs-rsa "$runs_rsa" --runs-small "$runs_small" \
    --runs-large "$runs_large" --ops-rsa "$ops_rsa" --ops-small "$ops_small" \
    --ops-large "$ops_large" --threads "$threads" --warmup "$warmup" \
    --out "$csv" --verbose

python3 "$root/scripts/summarize_bench.py" --input "$csv" --out "$out_dir/summary_${compiler}.csv"
python3 "$root/scripts/plot_bench.py" --input "$csv" --out-dir "$out_dir/graph" --platform "ubuntu-$compiler"
echo "benchmarks done: $out_dir"

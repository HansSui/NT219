#!/usr/bin/env bash
# AES-256-GCM vs AES-256-CTR+HMAC throughput and auth-failure timing study.
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
compiler="${1:-gcc}"
bin="$root/build/ubuntu-$compiler/rsatool"
out_dir="${OUT_DIR:-$root/output/ubuntu/benchmarks}"

if [[ ! -x "$bin" ]]; then
    "$root/scripts/build_linux.sh" "$compiler"
fi

runs_small="${RUNS_SMALL:-30}"
runs_large="${RUNS_LARGE:-30}"
ops_small="${OPS_SMALL:-1000}"
ops_large="${OPS_LARGE:-1}"
warmup="${WARMUP:-1.0}"
pin_cpu="${PIN_CPU:-0}"
launcher=()
if [[ "$pin_cpu" != "none" ]] && command -v taskset >/dev/null 2>&1; then
    launcher=(taskset -c "$pin_cpu")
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
    echo "pin_cpus: $pin_cpu"
    echo "threads: 1"
    echo "runs_small: $runs_small"
    echo "runs_large: $runs_large"
    echo "ops_small: $ops_small"
    echo "ops_large: $ops_large"
    echo "warmup_s: $warmup"
    echo "tool: $bin"
} > "$out_dir/bench_ctrhmac_environment.txt"

csv="$out_dir/bench_ctrhmac_ubuntu_${compiler}.csv"
echo "CTR+HMAC suite: <=1 MiB=${runs_small}x${ops_small}, 100 MiB=${runs_large}x${ops_large}, threads=1, affinity=$pin_cpu"
"${launcher[@]}" "$bin" bench --cases ctrhmac --runs-small "$runs_small" \
    --runs-large "$runs_large" --ops-small "$ops_small" --ops-large "$ops_large" \
    --threads 1 --warmup "$warmup" --out "$csv" --verbose

python3 "$root/scripts/summarize_bench.py" --input "$csv" --out "$out_dir/summary_ctrhmac_${compiler}.csv"
echo "wrote $csv"

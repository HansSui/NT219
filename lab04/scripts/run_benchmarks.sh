#!/usr/bin/env bash
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
compiler="${1:-gcc}"
tool="$root/build/ubuntu-$compiler/hashtool"
outdir="${OUT_DIR:-$root/output/ubuntu/benchmarks}"
mkdir -p "$outdir"

echo "[$(date '+%H:%M:%S')] [1/4] Checking binary: $tool"
if [[ ! -x "$tool" ]]; then
    echo "[$(date '+%H:%M:%S')] [1/4] Building binary with build_linux.sh..."
    "$root/scripts/build_linux.sh" "$compiler"
fi

algos="${ALGOS:-sha256,sha512,sha3-256,sha3-512}"
sizes="${SIZES:-1,100,1024}"
io="${IO:-stream,mmap}"
warmup="${WARMUP:-1}"
if [[ -z "${PIN_CPU:-}" ]]; then
    PIN_CPU="0"
fi
runs_arg=()
if [[ -n "${RUNS:-}" ]]; then runs_arg=(--runs "$RUNS"); fi
ops_arg=()
if [[ -n "${OPS:-}" ]]; then ops_arg=(--ops "$OPS"); fi

{
    echo "timestamp: $(date -Is)"
    echo "kernel: $(uname -srm)"
    echo "cpu: $(awk -F': ' '/model name/ {print $2; exit}' /proc/cpuinfo 2>/dev/null || echo unknown)"
    echo "logical_cpus: $(nproc 2>/dev/null || echo unknown)"
    echo "governor: $(cat /sys/devices/system/cpu/cpu0/cpufreq/scaling_governor 2>/dev/null || echo unknown)"
    echo "openssl_lib: $(ldd "$tool" 2>/dev/null | awk '/libcrypto/ {print $3; exit}')"
    echo "compiler: $compiler"
    echo "pin_cpus: $PIN_CPU"
    echo "algos: $algos"
    echo "sizes_mib: $sizes"
    echo "io: $io"
    echo "runs: ${RUNS:-default}"
    echo "ops: ${OPS:-default}"
    echo "warmup_s: $warmup"
    echo "tool: $tool"
} > "$outdir/bench_environment.txt"

csv="$outdir/bench_ubuntu_${compiler}.csv"
echo "[$(date '+%H:%M:%S')] [2/4] Hash benchmark (compiler=$compiler): algos=[$algos], sizes_mib=[$sizes], io=[$io]"
echo "           runs=${RUNS:-default}, ops=${OPS:-default}, pin_cpus=$PIN_CPU, warmup=${warmup}s -> $csv"

launcher=()
if [[ "$PIN_CPU" != "none" ]] && command -v taskset >/dev/null 2>&1; then
    launcher=(taskset -c "$PIN_CPU")
fi
if command -v stdbuf >/dev/null 2>&1; then
    launcher=(stdbuf -oL -eL "${launcher[@]}")
fi

"${launcher[@]}" "$tool" bench --algos "$algos" --sizes "$sizes" --io "$io" --warmup "$warmup" \
    "${runs_arg[@]}" "${ops_arg[@]}" --out "$csv" &
bench_pid=$!

start_ts=$SECONDS
while kill -0 "$bench_pid" 2>/dev/null; do
    sleep 15
    if kill -0 "$bench_pid" 2>/dev/null; then
        cpu_now=$(ps -p "$bench_pid" -o %cpu= 2>/dev/null | xargs || echo "?")
        echo "[$(date '+%H:%M:%S')] [2/4] Still running hashtool... ($((SECONDS - start_ts))s elapsed | CPU: ${cpu_now}%)"
    fi
done
wait "$bench_pid"

echo "[$(date '+%H:%M:%S')] [3/4] Summarizing CSV -> summary_ubuntu_${compiler}.csv"
python3 "$root/scripts/summarize_bench.py" \
    --input "$csv" \
    --out "$outdir/summary_ubuntu_${compiler}.csv"

echo "[$(date '+%H:%M:%S')] [4/4] Plotting graphs -> $outdir/graphs"
python3 "$root/scripts/plot_bench.py" \
    --input "$outdir/summary_ubuntu_${compiler}.csv" \
    --out-dir "$outdir/graphs" --platform "Ubuntu ${compiler}"

echo "[$(date '+%H:%M:%S')] benchmarks written to $outdir"
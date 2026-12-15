#!/usr/bin/env bash
# Run every mode at every required payload size. Defaults: 30 runs x 1000 ops per CSV.
# A rerun replaces this platform/compiler's CSVs and summaries. Set KEEP=1 to
# keep older files (for example when running only a subset of modes/sizes).
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$root"

compiler="${1:-gcc}"
if [[ "$compiler" == "gcc" || "$compiler" == "clang" ]]; then
    tool="$root/build/ubuntu-$compiler/aestool"
else
    tool="$compiler"
    compiler="${COMPILER_NAME:-custom}"
fi
if [[ ! -x "$tool" ]]; then
    if [[ "$compiler" == "gcc" || "$compiler" == "clang" ]]; then
        echo "missing executable: $tool (building)"
        "$root/scripts/build_linux.sh" "$compiler"
    else
        echo "missing executable: $tool (build it first)" >&2
        exit 1
    fi
fi

runs="${RUNS:-50}"
ops="${OPS:-1000}"
warmup="${WARMUP:-1}"
threads="${THREADS:-4}"
pin="${PIN_CPUS:-0-3}"
platform="${PLATFORM:-ubuntu}"
out="${OUT:-output/$platform/benchmarks}"
key="${KEY:-output/$platform/key_bin/key.bin}"
sizes="${SIZES:-1024 4096 16384 262144 1048576 8388608}"
modes="${MODES:-ecb cbc ofb cfb ctr xts ccm gcm}"

if [[ -n "$pin" ]] && ! command -v taskset >/dev/null 2>&1; then
    echo "PIN_CPUS is set but taskset is not available" >&2
    exit 1
fi
governor="$(cat /sys/devices/system/cpu/cpu0/cpufreq/scaling_governor 2>/dev/null || echo unknown)"

mkdir -p "$out" "$(dirname "$key")"
if [[ "${KEEP:-0}" != "1" ]]; then
    # Remove this platform/compiler's previous results so a rerun cannot mix old
    # and new CSVs. Files from other platforms/compilers are left alone.
    rm -f "$out"/bench_${platform}_${compiler}_*.csv
    rm -f "$out"/summary.csv "$out"/summary_classes.csv "$out"/summary_tag_overhead.csv
fi
if [[ ! -f "$key" ]]; then
    head -c 32 /dev/urandom > "$key"
    echo "generated key: $key"
fi

log="$out/bench.log"
: > "$log"
echo "tool:  $tool"
echo "runs:  $runs per mode/size ($ops ops/run)"
echo "threads: $threads"
echo "pin:   ${pin:-none}"
echo "gov:   $governor"
echo "modes: $modes"
echo "sizes: $sizes"
echo "out:   $out"

if [[ "$governor" != "performance" ]]; then
    echo "warning: governor is '$governor'; use 'sudo cpupower frequency-set -g performance' for controlled data" >&2
fi

{
    echo "timestamp: $(date -Is)"
    echo "kernel: $(uname -srm)"
    echo "cpu: $(awk -F': ' '/model name/ {print $2; exit}' /proc/cpuinfo 2>/dev/null || echo unknown)"
    echo "logical_cpus: $(nproc 2>/dev/null || echo unknown)"
    echo "governor: $governor"
    echo "pin_cpus: ${pin:-none}"
    echo "threads: $threads"
    echo "runs: $runs"
    echo "ops: $ops"
    echo "warmup_s: $warmup"
    echo "tool: $tool"
} > "$out/bench_environment.txt"

size_label() {
    case "$1" in
        1024) echo "1KB" ;;
        4096) echo "4KB" ;;
        16384) echo "16KB" ;;
        262144) echo "256KB" ;;
        1048576) echo "1MB" ;;
        8388608) echo "8MB" ;;
        *) echo "${1}B" ;;
    esac
}

runner=()
if [[ -n "$pin" ]]; then
    runner=(taskset -c "$pin")
fi

for mode in $modes; do
    for size in $sizes; do
        label="$(size_label "$size")"
        csv="$out/bench_${platform}_${compiler}_${mode}_${label}.csv"
        args=(bench --mode "$mode" --key "$key" --size "$size" --runs "$runs" --ops "$ops"
              --warmup "$warmup" --threads "$threads" --out "$csv")
        [[ "$mode" == "ecb" ]] && args+=(--allow-ecb)
        echo "benchmarking $mode $label ($runs runs x $ops ops)"
        if ! "${runner[@]}" "$tool" "${args[@]}" >/dev/null 2>>"$log"; then
            echo "failed: $csv (see $log)" >&2
            exit 1
        fi
        echo "  wrote $(basename "$csv")"
    done
done

if command -v python3 >/dev/null 2>&1; then
    python3 scripts/summarize_bench.py --dir "$out"
fi

if [[ "${PLOT:-0}" == "1" ]]; then
    python3 scripts/plot_compare.py --dir "$out" --out-dir "$out/graph"
fi

echo "done: $out"

#!/usr/bin/env bash
# Lab 06 +15 bonus evidence: formula-level ML-KEM tests, perf comparison & timing check.
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
compiler="${1:-gcc}"
build_dir="$root/build/ubuntu-$compiler"
bin="$build_dir/pqtool"
out_dir="${OUT_DIR:-$root/output/ubuntu/bonus}"

if [[ ! -x "$bin" ]]; then
    "$root/scripts/build_linux.sh" "$compiler"
fi

runs="${RUNS:-30}"
ops="${OPS:-1000}"
runs_keygen="${RUNS_KEYGEN:-30}"
warmup="${WARMUP:-1.0}"
timing_runs="${TIMING_RUNS:-30}"
timing_ops="${TIMING_OPS:-1000}"
algos="${ALGOS:-mlkem-512 mlkem-768 mlkem-1024}"

if [[ -z "${PIN_CPU:-}" ]]; then PIN_CPU="0"; fi
launcher=()
if [[ "$PIN_CPU" != "none" ]] && command -v taskset >/dev/null 2>&1; then
    launcher=(taskset -c "$PIN_CPU")
fi

mkdir -p "$out_dir"

{
    echo "timestamp: $(date -Is)"
    echo "os: $(uname -srm)"
    echo "cpu: $(awk -F': ' '/model name/ {print $2; exit}' /proc/cpuinfo 2>/dev/null || echo unknown)"
    echo "logical_cpus: $(nproc 2>/dev/null || echo unknown)"
    echo "governor: $(cat /sys/devices/system/cpu/cpu0/cpufreq/scaling_governor 2>/dev/null || echo unknown)"
    echo "openssl_lib: $(ldd "$bin" 2>/dev/null | awk '/libcrypto/ {print $3; exit}')"
    echo "compiler: $compiler"
    echo "pin_cpus: $PIN_CPU"
    echo "load_average: $(uptime 2>/dev/null || echo unknown)"
    echo "runs: $runs"
    echo "ops: $ops"
    echo "runs_keygen: $runs_keygen"
    echo "warmup_s: $warmup"
    echo "timing_runs: $timing_runs"
    echo "timing_ops: $timing_ops"
    echo "note: an external HashClash CPU job may be running concurrently; treat absolute timings accordingly and rely on interleaved/relative comparisons"
} > "$out_dir/bonus_environment.txt"

(cd "$build_dir" && ctest -R formula -V) > "$out_dir/ctest_formula.txt" 2>&1
"$bin" --kat "$root/kat/pq_vectors.json" > "$out_dir/kat_formula.txt" 2>&1

for algo in $algos; do
    compact="${algo//-/}"
    echo "Bonus bench formula $algo..."
    "${launcher[@]}" "$bin" bench --algo "$algo" --impl formula \
        --runs "$runs" --runs-keygen "$runs_keygen" --ops "$ops" \
        --warmup "$warmup" --out "$out_dir/bench_formula_${compact}.csv"
    echo "Bonus bench evp $algo..."
    "${launcher[@]}" "$bin" bench --algo "$algo" --impl evp \
        --runs "$runs" --runs-keygen "$runs_keygen" --ops "$ops" \
        --warmup "$warmup" --out "$out_dir/bench_evp_${compact}.csv"
done

{
    echo "=== EVP mlkem-512 decaps timing (valid vs tampered) ==="
    "${launcher[@]}" "$bin" timing --algo mlkem-512 --impl evp \
        --runs "$timing_runs" --ops "$timing_ops" \
        --out "$out_dir/timing_evp_mlkem512.csv"
    echo
    echo "=== Formula mlkem-512 decaps timing (valid vs tampered) ==="
    "${launcher[@]}" "$bin" timing --algo mlkem-512 --impl formula \
        --runs "$timing_runs" --ops "$timing_ops" \
        --out "$out_dir/timing_formula_mlkem512.csv"
} > "$out_dir/timing_summary.txt" 2>&1

echo "bonus evidence done: $out_dir"

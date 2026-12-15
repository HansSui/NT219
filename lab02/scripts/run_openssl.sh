#!/usr/bin/env bash
# Reruns the OpenSSL CTR oracle used for the Lab 2 comparison table.
# Policy: 30 runs x 1000 ops at 1 MiB, 100 x 1 at 100 MiB, 30 x 1 at 1 GiB.
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
compiler="${1:-gcc}"
bin="$root/build/ubuntu-$compiler/bench_openssl"
out="${OUT_DIR:-$root/output/ubuntu/benchmarks/openssl}"
threads="${THREADS:-4}"
pin="${PIN_CPU:-0-3}"

if [[ ! -x "$bin" ]]; then
    echo "missing $bin; building (needs ENABLE_CROSSVAL=ON)"
    "$root/scripts/build_linux.sh" "$compiler"
fi

launcher=()
if [[ "$pin" != "none" ]] && command -v taskset >/dev/null 2>&1; then
    launcher=(taskset -c "$pin")
fi

mkdir -p "$out"
rm -f "$out"/bench_openssl_${compiler}_ctr_*.csv "$out"/summary.csv "$out"/summary_robust.csv
{
    echo "timestamp: $(date -Is)"
    echo "kernel: $(uname -srm)"
    echo "cpu: $(awk -F': ' '/model name/ {print $2; exit}' /proc/cpuinfo 2>/dev/null || echo unknown)"
    echo "compiler: $compiler"
    echo "pin_cpus: $pin"
    echo "threads: $threads"
    echo "runs_1mb: 30"
    echo "runs_100mb: 100"
    echo "runs_1gb: 30"
    echo "ops_1mb: 1000"
    echo "ops_100mb: 1"
    echo "ops_1gb: 1"
    echo "tool: $bin"
} > "$out/bench_environment.txt"

for spec in "1048576 30 1000" "104857600 100 1" "1073741824 30 1"; do
    read -r size runs ops <<<"$spec"
    echo "OpenSSL oracle: size=$size runs=$runs ops=$ops"
    "${launcher[@]}" "$bin" --size "$size" --runs "$runs" --ops "$ops" \
        --warmup 1.0 --threads "$threads" \
        --out "$out/bench_openssl_${compiler}_ctr_${size}.csv"
done

python3 "$root/scripts/summarize_bench.py" --dir "$out"
echo "done: $out"

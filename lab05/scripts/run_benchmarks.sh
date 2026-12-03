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

runs="${RUNS:-1000}"
runs_keygen="${RUNS_KEYGEN:-50}"
warmup="${WARMUP:-1.0}"
if [[ -z "${PIN_CPU:-}" ]]; then
    PIN_CPU="0"
fi
launcher=()
if [[ "$PIN_CPU" != "none" ]] && command -v taskset >/dev/null 2>&1; then
    launcher=(taskset -c "$PIN_CPU")
fi

mkdir -p "$out_dir"
csv="$out_dir/bench_ubuntu_${compiler}_signatures.csv"
echo "Lab 5 benchmark: ECDSA-P256 + RSA-PSS-3072, sign/verify=$runs, keygen=$runs_keygen"
echo "affinity=$PIN_CPU, warmup=${warmup}s -> $csv"
"${launcher[@]}" "$bin" bench --runs "$runs" --runs-keygen "$runs_keygen" \
    --warmup "$warmup" --out "$csv" --verbose

python3 "$root/scripts/summarize_bench.py" --input "$csv" --out "$out_dir/summary_${compiler}.csv"
python3 "$root/scripts/plot_bench.py" --input "$csv" --out-dir "$out_dir/graph" --platform "ubuntu-$compiler"
echo "benchmarks done: $out_dir"

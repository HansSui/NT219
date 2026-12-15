#!/usr/bin/env bash
# Bonus C rerun: table-based AES vs AES-NI on the same binary, one thread.
# Writes output/ubuntu/benchmarks/aesni/1t/{soft,ni}/{CSV,summary.csv}.
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
compiler="${1:-gcc}"

for impl in soft ni; do
    echo "== AES-NI comparison: impl=$impl, 1 thread"
    THREADS=1 IMPL="$impl" OUT_DIR="$root/output/ubuntu/benchmarks/aesni/1t/$impl" \
        "$root/scripts/run_benchmarks.sh" "$compiler"
done

echo "done: $root/output/ubuntu/benchmarks/aesni/1t"

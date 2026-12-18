#!/usr/bin/env bash
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
compiler="${1:-gcc}"

case "$compiler" in
    gcc)   cxx="${CXX:-g++}" ;;
    clang) cxx="${CXX:-clang++}" ;;
    *)     echo "usage: $0 [gcc|clang]" >&2; exit 1 ;;
esac

build="$root/build/ubuntu-$compiler"
# -U drops a cached library path so a switch from static to shared is picked up.
args=(-S "$root" -B "$build" -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER="$cxx" -U CRYPTOPP_LIBRARY)
if [[ -n "${CRYPTOPP_ROOT:-}" ]]; then
    args+=(-DCRYPTOPP_ROOT="$CRYPTOPP_ROOT")
fi

cmake "${args[@]}"
cmake --build "$build" -j "${JOBS:-$(nproc)}"
(cd "$build" && ctest --output-on-failure)
echo "built: $build/aestool"

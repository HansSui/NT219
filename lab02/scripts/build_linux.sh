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
# Drop a stale cache when the cached OpenSSL library moved or disappeared.
if [[ -f "$build/CMakeCache.txt" ]]; then
    cached="$(sed -n 's/^OPENSSL_CRYPTO_LIBRARY:FILEPATH=//p' "$build/CMakeCache.txt" | head -n1)"
    want="${OPENSSL_ROOT_DIR:-}"
    if [[ -n "$cached" ]] &&
       { [[ ! -e "$cached" ]] ||
         [[ -n "$want" && "$cached" != "$want/"* ]] ||
         [[ -z "$want" && "$cached" == "$HOME"/* ]]; }; then
        rm -f "$build/CMakeCache.txt"
    fi
fi
args=(-S "$root" -B "$build" -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER="$cxx")

cmake "${args[@]}"
cmake --build "$build" -j "${JOBS:-$(nproc)}"
(cd "$build" && ctest --output-on-failure)
echo "Successfully built and verified: $build/aestool"


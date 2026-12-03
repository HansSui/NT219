#!/usr/bin/env bash
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
compiler="${1:-gcc}"

case "$compiler" in
    gcc)   cxx="${CXX:-g++}" ;;
    clang) cxx="${CXX:-clang++}" ;;
    *)     echo "usage: $0 [gcc|clang]" >&2; exit 1 ;;
esac

# Lab 5 needs OpenSSL >= 3.2 (deterministic ECDSA nonce-type). Prefer the
# course 4.0.x prefix when present; otherwise let CMake find the system one.
if [[ -z "${OPENSSL_ROOT_DIR:-}" ]]; then
    for candidate in "$HOME/CryptoLib/lib/openssl/gcc" /usr/local /opt/openssl; do
        if [[ -f "$candidate/include/openssl/evp.h" ]] &&
           grep -Eq 'OPENSSL_VERSION_STR "4\.0\.[0-9]+"' "$candidate/include/openssl/opensslv.h"; then
            OPENSSL_ROOT_DIR="$candidate"
            break
        fi
    done
fi

build="$root/build/ubuntu-$compiler"
args=(-S "$root" -B "$build" -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER="$cxx")
if [[ -n "${OPENSSL_ROOT_DIR:-}" ]]; then
    args+=(-DOPENSSL_ROOT_DIR="$OPENSSL_ROOT_DIR")
fi
cmake "${args[@]}"
cmake --build "$build" -j "${JOBS:-$(nproc)}"
(cd "$build" && ctest --output-on-failure)
echo "built: $build/sigtool"

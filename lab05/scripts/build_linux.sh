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
# global install; fall back to a course prefix only when it is too old.
need="3.2.0"
version_ge() { [[ "$(printf '%s\n%s\n' "$1" "$2" | sort -V | head -n1)" == "$1" ]]; }
global_ok=0

if [[ -n "${OPENSSL_ROOT_DIR:-}" ]] &&
   ! grep -Eq 'OPENSSL_VERSION_STR "([4-9]\.|3\.([2-9]|[1-9][0-9]))' \
        "$OPENSSL_ROOT_DIR/include/openssl/opensslv.h" 2>/dev/null; then
    echo "ignoring OPENSSL_ROOT_DIR=$OPENSSL_ROOT_DIR (lab needs OpenSSL >= 3.2)" >&2
    unset OPENSSL_ROOT_DIR
fi
if [[ -z "${OPENSSL_ROOT_DIR:-}" ]]; then
    global_ver="$(pkg-config --modversion openssl 2>/dev/null || true)"
    if [[ -z "$global_ver" ]] && command -v openssl >/dev/null 2>&1; then
        global_ver="$(openssl version | awk '{print $2}')"
    fi
    if [[ -n "$global_ver" ]] && version_ge "$need" "$global_ver"; then
        global_ok=1
        echo "using global OpenSSL $global_ver"
    fi
fi
if [[ -z "${OPENSSL_ROOT_DIR:-}" && "$global_ok" -eq 0 ]]; then
    for candidate in /usr/local /opt/openssl "$HOME/CryptoLib/lib/openssl/gcc"; do
        hdr="$candidate/include/openssl/opensslv.h"
        [[ -f "$hdr" ]] || continue
        ver="$(sed -n 's/.*OPENSSL_VERSION_STR "\([0-9.]*\)".*/\1/p' "$hdr" | head -n1)"
        if [[ -n "$ver" ]] && version_ge "$need" "$ver"; then
            OPENSSL_ROOT_DIR="$candidate"
            break
        fi
    done
fi
if [[ -z "${OPENSSL_ROOT_DIR:-}" && "$global_ok" -eq 0 ]]; then
    echo "OpenSSL $need not found; install it globally or set OPENSSL_ROOT_DIR" >&2
    exit 1
fi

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
if [[ -n "${OPENSSL_ROOT_DIR:-}" ]]; then
    args+=(-DOPENSSL_ROOT_DIR="$OPENSSL_ROOT_DIR")
fi
cmake "${args[@]}"
cmake --build "$build" -j "${JOBS:-$(nproc)}"
(cd "$build" && ctest --output-on-failure)
echo "built: $build/sigtool"

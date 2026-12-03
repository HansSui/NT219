#!/usr/bin/env bash
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
compiler="${1:-gcc}"

if [[ -z "${OPENSSL_ROOT_DIR:-}" && "$compiler" == "gcc" && -d "$HOME/CryptoLib/lib/openssl/gcc" ]]; then
    export OPENSSL_ROOT_DIR="$HOME/CryptoLib/lib/openssl/gcc"
elif [[ -z "${OPENSSL_ROOT_DIR:-}" && "$compiler" == "clang" && -d "$HOME/CryptoLib/lib/openssl/clang" ]]; then
    export OPENSSL_ROOT_DIR="$HOME/CryptoLib/lib/openssl/clang"
fi

echo "== Building hashtool and make_certs ($compiler) =="
"$root/scripts/build_linux.sh" "$compiler"

export HASHTOOL="$root/build/ubuntu-$compiler/hashtool"
export MAKE_CERTS="$root/build/ubuntu-$compiler/make_certs"

echo "== Demo 1: MD5 PNG collision =="
"$root/demos/md5_collision/run_demo.sh"

echo "== Demo 2: SHA-256 length extension =="
"$root/demos/length_extension/run_demo.sh"

echo "== Demo 3: MD5/RSA certificate collision fallback =="
"$root/demos/chosen_prefix_cert/run_demo.sh"

echo "all offline Lab 4 demos passed"

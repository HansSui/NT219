#!/usr/bin/env bash
# Build md5_fastcoll from the local HashClash checkout without Autotools/Boost.
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
hc="${HASHCLASH_DIR:-$HOME/Downloads/hashclash}"
src="$hc/src/md5fastcoll"
out="$hc/bin/md5_fastcoll"

if [[ ! -d "$src" ]]; then
    echo "HashClash sources not found: $src (set HASHCLASH_DIR)" >&2
    exit 1
fi
if [[ ! -w "$hc" ]]; then
    echo "HashClash checkout is not writable: $hc" >&2
    exit 1
fi

mkdir -p "$hc/bin"
if [[ -x "$out" && -z "$(find "$src" "$root/demos/fastcoll_driver.cpp" -newer "$out" -print -quit)" ]]; then
    echo "up to date: $out"
    exit 0
fi
g++ -O2 -std=c++11 -I"$src" \
    "$root/demos/fastcoll_driver.cpp" \
    "$src/md5.cpp" "$src/block0.cpp" "$src/block1.cpp" \
    "$src/block1wang.cpp" "$src/block1stevens00.cpp" "$src/block1stevens01.cpp" \
    "$src/block1stevens10.cpp" "$src/block1stevens11.cpp" \
    -o "$out"
echo "built: $out"

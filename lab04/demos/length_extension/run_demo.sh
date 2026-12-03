#!/usr/bin/env bash
set -euo pipefail
demo_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
lab_root="$(cd "$demo_dir/../.." && pwd)"
cd "$demo_dir"

find_tool() {
    if [[ -n "${HASHTOOL:-}" && -x "$HASHTOOL" ]]; then
        printf '%s\n' "$HASHTOOL"
        return 0
    fi
    for cand in \
        "$lab_root/build/ubuntu-gcc/hashtool" \
        "$lab_root/build/ubuntu-clang/hashtool" \
        "$lab_root/build/ubuntu-gcc-system/hashtool" \
        "$lab_root/build/hashtool"; do
        if [[ -x "$cand" ]]; then
            printf '%s\n' "$cand"
            return 0
        fi
    done
    if command -v hashtool >/dev/null 2>&1; then
        command -v hashtool
        return 0
    fi
    return 1
}

if ! tool="$(find_tool)"; then
    if [[ -z "${OPENSSL_ROOT_DIR:-}" && -d "$HOME/CryptoLib/lib/openssl/gcc" ]]; then
        export OPENSSL_ROOT_DIR="$HOME/CryptoLib/lib/openssl/gcc"
    fi
    "$lab_root/scripts/build_linux.sh" gcc
    tool="$lab_root/build/ubuntu-gcc/hashtool"
fi

printf '0123456789abcdef' > key.bin
printf 'amount=100&to=alice' > original_message.bin
printf '&to=mallory' > append.bin
cat key.bin original_message.bin > macinput.bin
mac="$("$tool" --algo sha256 --in macinput.bin)"
echo "$mac" > original_mac.txt
"$tool" lenext --mac "$mac" --key-len 16 --in original_message.bin \
    --append append.bin --out forged_message.bin > forged_report.txt
forged_mac="$(awk '/^forged_mac:/ {print $2}' forged_report.txt)"
echo "$forged_mac" > forged_mac.txt
cat key.bin forged_message.bin > verifyinput.bin
actual="$("$tool" --algo sha256 --in verifyinput.bin)"
[[ "$actual" == "$forged_mac" ]]
echo "original MAC: $mac"
echo "forged MAC:   $forged_mac"
echo "verification: $actual"
rm -f macinput.bin verifyinput.bin

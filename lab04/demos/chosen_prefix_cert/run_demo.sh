#!/usr/bin/env bash
set -euo pipefail
demo_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
lab_root="$(cd "$demo_dir/../.." && pwd)"
chosen=0
if [[ "${1:-}" == "--chosen-prefix" ]]; then
    chosen=1
    shift
fi
in_place=0
if [[ "${1:-}" == "--in-place" ]]; then
    in_place=1
fi

find_bin() {
    local name="$1"
    local env_var="$2"
    if [[ -n "${!env_var:-}" && -x "${!env_var}" ]]; then
        printf '%s\n' "${!env_var}"
        return 0
    fi
    for cand in \
        "$lab_root/build/ubuntu-gcc/$name" \
        "$lab_root/build/ubuntu-clang/$name" \
        "$lab_root/build/ubuntu-gcc-system/$name" \
        "$lab_root/build/$name"; do
        if [[ -x "$cand" ]]; then
            printf '%s\n' "$cand"
            return 0
        fi
    done
    if command -v "$name" >/dev/null 2>&1; then
        command -v "$name"
        return 0
    fi
    return 1
}

if ! make_certs_bin="$(find_bin make_certs MAKE_CERTS)" || ! hashtool_bin="$(find_bin hashtool HASHTOOL)"; then
    if [[ -z "${OPENSSL_ROOT_DIR:-}" && -d "$HOME/CryptoLib/lib/openssl/gcc" ]]; then
        export OPENSSL_ROOT_DIR="$HOME/CryptoLib/lib/openssl/gcc"
    fi
    "$lab_root/scripts/build_linux.sh" gcc
    make_certs_bin="$lab_root/build/ubuntu-gcc/make_certs"
    hashtool_bin="$lab_root/build/ubuntu-gcc/hashtool"
fi

hc="${HASHCLASH_DIR:-$HOME/Downloads/hashclash}"
if [[ ! -r "${OPENSSL_CONF:-}" && -r /etc/ssl/openssl.cnf ]]; then
    export OPENSSL_CONF=/etc/ssl/openssl.cnf
fi

if [[ "$chosen" -eq 1 ]]; then
    cpc="$hc/scripts/cpc.sh"
    for binary in md5_birthdaysearch md5_diffpathhelper md5_diffpathforward \
                  md5_diffpathbackward md5_diffpathconnect; do
        if [[ ! -x "$hc/bin/$binary" ]]; then
            echo "missing $hc/bin/$binary; build HashClash or unpack hashclash-static-release-v1.2b there" >&2
            exit 1
        fi
    done
    out_dir="${CPC_DIR:-$demo_dir/cpc_work}"
    mkdir -p "$out_dir"
    if [[ -f "$out_dir/prefixA.bin" && -f "$out_dir/prefixB.bin" && -f "$out_dir/demo_key.pem" ]]; then
        echo "reusing prepared prefixes in $out_dir (delete the directory to regenerate)"
    else
        "$make_certs_bin" --mode prepare --out-dir "$out_dir"
    fi
    echo "starting cpc.sh in $out_dir (hours on CPU; Ctrl-C is safe, rerun this command to restart)"
    (cd "$out_dir" && "$cpc" prefixA.bin prefixB.bin)
    "$make_certs_bin" --mode assemble --out-dir "$out_dir"
else
    "$lab_root/scripts/build_fastcoll.sh"
    if [[ "$in_place" -eq 1 ]]; then
        out_dir="$demo_dir"
    else
        out_dir="$(mktemp -d)"
        trap 'rm -rf "$out_dir"' EXIT
    fi
    "$make_certs_bin" --hashclash "$hc/bin/md5_fastcoll" --out-dir "$out_dir"
    if [[ "$in_place" -eq 1 ]]; then
        rm -f "$out_dir/demo_key.pem"
    fi
fi

python3 - "$out_dir" "$chosen" <<'PY'
import hashlib, pathlib, sys
from cryptography import x509

out_dir = pathlib.Path(sys.argv[1])
chosen = sys.argv[2] == "1"
digests = []
sigs = []
subjects = []
for name in ("certA.pem", "certB.pem"):
    cert = x509.load_pem_x509_certificate((out_dir / name).read_bytes())
    d = hashlib.md5(cert.tbs_certificate_bytes).hexdigest()
    s = cert.signature.hex()
    digests.append(d)
    sigs.append(s)
    subjects.append(cert.subject.rfc4514_string())
    print(name, "MD5(TBS) =", d, "signature =", s[:32] + "...")
    print(name, "subject =", subjects[-1])
assert digests[0] == digests[1], "MD5(TBS) mismatch"
assert sigs[0] == sigs[1], "signature mismatch"
if chosen:
    assert subjects[0] != subjects[1], "chosen-prefix subjects are identical"
PY

"$hashtool_bin" cert --in "$out_dir/certB.pem" --issuer "$out_dir/certA.pem" --require-verified >/dev/null
echo "hashtool verified regenerated certB.pem against certA.pem"

if [[ "$in_place" -eq 0 && "$chosen" -eq 0 ]]; then
    "$hashtool_bin" cert --in "$demo_dir/certB.pem" --issuer "$demo_dir/certA.pem" --require-verified >/dev/null
    echo "hashtool verified committed certB.pem against certA.pem"
fi

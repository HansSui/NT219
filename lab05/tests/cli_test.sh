#!/usr/bin/env bash
set -euo pipefail

tool="${1:?usage: cli_test.sh /path/to/sigtool}"
kat="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)/kat/signature_vectors.json"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
cd "$tmp"
if [[ -f /etc/ssl/openssl.cnf ]]; then export OPENSSL_CONF=/etc/ssl/openssl.cnf; fi

printf 'detached signature payload' > msg.bin
printf 'different payload' > msg2.bin

# Key generation: PEM and DER.
"$tool" keygen --algo ecdsa-p256 --pub ec.pub --priv ec.priv
"$tool" keygen --algo ecdsa-p384 --pub ec384.pub --priv ec384.priv
"$tool" keygen --algo rsa-pss-3072 --pub rsa.pub --priv rsa.priv
"$tool" keygen --algo ecdsa-p256 --format der --pub ec.pub.der --priv ec.priv.der
[[ -s ec.pub && -s ec.priv && -s ec384.pub && -s ec384.priv && -s rsa.pub && -s rsa.priv && -s ec.pub.der && -s ec.priv.der ]]
[[ "$(stat -c '%a' ec.priv)" == "600" && "$(stat -c '%a' ec384.priv)" == "600" && "$(stat -c '%a' rsa.priv)" == "600" && "$(stat -c '%a' ec.priv.der)" == "600" ]]

# ECDSA DER, raw and base64.
"$tool" sign --algo ecdsa-p256 --in msg.bin --priv ec.priv --out ec.sig
"$tool" verify --algo ecdsa-p256 --in msg.bin --sig ec.sig --pub ec.pub
"$tool" sign --algo ecdsa-p256 --in msg.bin --priv ec.priv --out ec.raw --encode raw
[[ "$(wc -c < ec.raw)" -eq 64 ]]
"$tool" verify --algo ecdsa-p256 --in msg.bin --sig ec.raw --pub ec.pub --decode raw
"$tool" sign --algo ecdsa-p256 --in msg.bin --priv ec.priv --out ec.b64 --encode base64
"$tool" verify --algo ecdsa-p256 --in msg.bin --sig ec.b64 --pub ec.pub --decode base64

# ECDSA P-384 DER/raw/base64.
"$tool" sign --algo ecdsa-p384 --in msg.bin --priv ec384.priv --out ec384.sig
"$tool" verify --algo ecdsa-p384 --in msg.bin --sig ec384.sig --pub ec384.pub
"$tool" sign --algo ecdsa-p384 --in msg.bin --priv ec384.priv --out ec384.raw --encode raw
[[ "$(wc -c < ec384.raw)" -eq 96 ]]
"$tool" verify --algo ecdsa-p384 --in msg.bin --sig ec384.raw --pub ec384.pub --decode raw
"$tool" sign --algo ecdsa-p384 --in msg.bin --priv ec384.priv --out ec384.b64 --encode base64
"$tool" verify --algo ecdsa-p384 --in msg.bin --sig ec384.b64 --pub ec384.pub --decode base64
"$tool" sign --algo ecdsa-p384 --in msg.bin --priv ec384.priv --out ec384.hash.sig --hash sha384
"$tool" verify --algo ecdsa-p384 --in msg.bin --sig ec384.hash.sig --pub ec384.pub --hash SHA-384

# DER key round-trip for both algorithms.
"$tool" keygen --algo rsa-pss-3072 --format der --pub rsa.pub.der --priv rsa.priv.der
[[ -s rsa.pub.der && -s rsa.priv.der ]]
"$tool" sign --algo ecdsa-p256 --in msg.bin --priv ec.priv.der --out ec.der.sig
"$tool" verify --algo ecdsa-p256 --in msg.bin --sig ec.der.sig --pub ec.pub.der
"$tool" sign --algo rsa-pss-3072 --in msg.bin --priv rsa.priv.der --out rsa.der.sig
"$tool" verify --algo rsa-pss-3072 --in msg.bin --sig rsa.der.sig --pub rsa.pub.der

# RSA-PSS raw and base64.
"$tool" sign --algo rsa-pss-3072 --in msg.bin --priv rsa.priv --out rsa.sig
[[ "$(wc -c < rsa.sig)" -eq 384 ]]
"$tool" verify --algo rsa-pss-3072 --in msg.bin --sig rsa.sig --pub rsa.pub
"$tool" sign --algo rsa-pss-3072 --in msg.bin --priv rsa.priv --out rsa.b64 --encode base64
"$tool" verify --algo rsa-pss-3072 --in msg.bin --sig rsa.b64 --pub rsa.pub --decode base64

# Formula path must verify EVP output and vice versa.
"$tool" verify --algo ecdsa-p256 --in msg.bin --sig ec.sig --pub ec.pub --impl formula
"$tool" sign --algo ecdsa-p256 --in msg.bin --priv ec.priv --out ec.formula.sig --impl formula
"$tool" verify --algo ecdsa-p256 --in msg.bin --sig ec.formula.sig --pub ec.pub
"$tool" verify --algo rsa-pss-3072 --in msg.bin --sig rsa.sig --pub rsa.pub --impl formula
"$tool" sign --algo rsa-pss-3072 --in msg.bin --priv rsa.priv --out rsa.formula.sig --impl formula
"$tool" verify --algo rsa-pss-3072 --in msg.bin --sig rsa.formula.sig --pub rsa.pub
if "$tool" sign --algo ecdsa-p384 --in msg.bin --priv ec384.priv --out p384.formula.sig --impl formula 2>/dev/null; then
    echo "P-384 formula signing was accepted" >&2
    exit 1
fi
if "$tool" verify --algo ecdsa-p384 --in msg.bin --sig ec384.sig --pub ec384.pub --impl formula 2>/dev/null; then
    echo "P-384 formula verification was accepted" >&2
    exit 1
fi

# Negative cases fail closed.
if "$tool" verify --algo ecdsa-p256 --in msg2.bin --sig ec.sig --pub ec.pub 2>/dev/null; then
    echo "modified message was accepted" >&2
    exit 1
fi
if "$tool" verify --algo rsa-pss-3072 --in msg2.bin --sig rsa.sig --pub rsa.pub 2>/dev/null; then
    echo "modified RSA-PSS message was accepted" >&2
    exit 1
fi

cp ec.sig tampered.sig
printf 'X' >> tampered.sig
if "$tool" verify --algo ecdsa-p256 --in msg.bin --sig tampered.sig --pub ec.pub 2>/dev/null; then
    echo "modified signature was accepted" >&2
    exit 1
fi

"$tool" keygen --algo ecdsa-p256 --pub other.pub --priv other.priv
if "$tool" verify --algo ecdsa-p256 --in msg.bin --sig ec.sig --pub other.pub 2>/dev/null; then
    echo "wrong public key was accepted" >&2
    exit 1
fi

if "$tool" sign --algo rsa-pss-3072 --in msg.bin --priv ec.priv --out wrong.sig 2>/dev/null; then
    echo "wrong algorithm identifier was accepted" >&2
    exit 1
fi
if "$tool" sign --algo ecdsa-p256 --in msg.bin --priv ec.priv --hash sha1 --out wrong.sig 2>/dev/null; then
    echo "wrong hash was accepted" >&2
    exit 1
fi
if "$tool" sign --algo ecdsa-p384 --in msg.bin --priv ec384.priv --hash sha256 --out wrong.sig 2>/dev/null; then
    echo "P-384 accepted SHA-256" >&2
    exit 1
fi
if "$tool" keygen --algo ecdsa-p521 --pub p521.pub --priv p521.priv 2>/dev/null; then
    echo "unsupported algorithm was accepted" >&2
    exit 1
fi

# Batch verification: one good, one bad must fail as a whole.
cat > batch.json <<'JSON'
{"entries":[
  {"id":"good","algo":"ecdsa-p256","in":"msg.bin","sig":"ec.sig","pub":"ec.pub"},
  {"id":"bad","algo":"ecdsa-p256","in":"msg2.bin","sig":"ec.sig","pub":"ec.pub"}
]}
JSON
if "$tool" verify --batch batch.json > batch.out 2>&1; then
    echo "batch with one bad signature was accepted" >&2
    exit 1
fi
grep -q "1 passed, 1 failed" batch.out

"$tool" --kat "$kat" | grep -q "4 passed, 0 failed"

# Independent OpenSSL format and signature cross-checks.
if command -v openssl >/dev/null 2>&1; then
    openssl pkey -in ec.pub -pubin -noout
    openssl pkey -in ec.priv -noout
    openssl pkeyutl -verify -pubin -inkey ec.pub -rawin -digest sha256 \
        -in msg.bin -sigfile ec.sig
    openssl pkeyutl -sign -inkey ec.priv -rawin -digest sha256 \
        -in msg.bin -out ec.openssl.sig
    "$tool" verify --algo ecdsa-p256 --in msg.bin --sig ec.openssl.sig --pub ec.pub

    openssl pkeyutl -verify -pubin -inkey ec384.pub -rawin -digest sha384 \
        -in msg.bin -sigfile ec384.sig
    openssl pkeyutl -sign -inkey ec384.priv -rawin -digest sha384 \
        -in msg.bin -out ec384.openssl.sig
    "$tool" verify --algo ecdsa-p384 --in msg.bin --sig ec384.openssl.sig --pub ec384.pub

    openssl pkeyutl -sign -inkey rsa.priv -rawin -digest sha256 \
        -pkeyopt rsa_padding_mode:pss -pkeyopt rsa_pss_saltlen:32 \
        -in msg.bin -out rsa.openssl.sig
    "$tool" verify --algo rsa-pss-3072 --in msg.bin --sig rsa.openssl.sig --pub rsa.pub
    openssl pkeyutl -verify -pubin -inkey rsa.pub -rawin -digest sha256 \
        -pkeyopt rsa_padding_mode:pss -pkeyopt rsa_pss_saltlen:32 \
        -in msg.bin -sigfile rsa.sig
fi

echo "all Lab 5 CLI cases passed"

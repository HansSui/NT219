#!/usr/bin/env bash
set -euo pipefail

tool="${1:?usage: cli_test.sh /path/to/pqtool}"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
cd "$tmp"

fail() { echo "FAIL: $*" >&2; exit 1; }

# --- ML-DSA sign/verify and negative cases ---------------------------------
"$tool" keygen --algo mldsa-44 --pub dsa.pub --priv dsa.priv
[[ "$(stat -c '%a' dsa.priv)" == "600" ]]
printf 'NT219 ML-DSA CLI message' > msg.bin
"$tool" sign --algo mldsa-44 --in msg.bin --priv dsa.priv --out sig.bin
"$tool" verify --algo mldsa-44 --in msg.bin --sig sig.bin --pub dsa.pub >/dev/null

printf 'tampered' > badmsg.bin
if "$tool" verify --algo mldsa-44 --in badmsg.bin --sig sig.bin --pub dsa.pub >/dev/null 2>&1; then
    fail "modified message verified"
fi

cp sig.bin bad.sig
printf '\x00' | dd of=bad.sig bs=1 seek=0 conv=notrunc status=none
if "$tool" verify --algo mldsa-44 --in msg.bin --sig bad.sig --pub dsa.pub >/dev/null 2>&1; then
    fail "modified signature verified"
fi

"$tool" keygen --algo mldsa-44 --pub other.pub --priv other.priv
if "$tool" verify --algo mldsa-44 --in msg.bin --sig sig.bin --pub other.pub >/dev/null 2>&1; then
    fail "signature verified under the wrong public key"
fi

# Base64 signature round trip.
"$tool" sign --algo mldsa-44 --text "base64 signature" --priv dsa.priv --encode base64 --out sig.b64
"$tool" verify --algo mldsa-44 --text "base64 signature" --sig sig.b64 --pub dsa.pub --decode base64 >/dev/null

# Wrong algorithm for a key must fail.
if "$tool" verify --algo mldsa-65 --in msg.bin --sig sig.bin --pub dsa.pub >/dev/null 2>&1; then
    fail "ML-DSA-44 key accepted as ML-DSA-65"
fi

# --- ML-KEM encaps/decaps and negative cases -------------------------------
"$tool" keygen --algo mlkem-512 --pub kem.pub --priv kem.priv
[[ "$(stat -c '%a' kem.priv)" == "600" ]]
"$tool" encaps --algo mlkem-512 --pub kem.pub --ct ct.bin --ss ss.bin
"$tool" decaps --algo mlkem-512 --priv kem.priv --ct ct.bin --ss ss2.bin
[[ "$(stat -c '%a' ss.bin)" == "600" && "$(stat -c '%a' ss2.bin)" == "600" ]]
cmp -s ss.bin ss2.bin || fail "valid ciphertext did not recover the shared secret"

cp ct.bin bad.ct
printf '\x01' | dd of=bad.ct bs=1 seek=0 conv=notrunc status=none
"$tool" decaps --algo mlkem-512 --priv kem.priv --ct bad.ct --ss ssbad.bin
if cmp -s ss.bin ssbad.bin; then
    fail "tampered ciphertext recovered the sender shared secret"
fi

"$tool" keygen --algo mlkem-512 --pub wrong.pub --priv wrong.priv
"$tool" decaps --algo mlkem-512 --priv wrong.priv --ct ct.bin --ss sswrong.bin
if cmp -s ss.bin sswrong.bin; then
    fail "wrong private key recovered the sender shared secret"
fi

# --- ML-KEM formula bonus cross-check --------------------------------------
"$tool" keygen --algo mlkem-512 --impl formula --pub fkem.pub --priv fkem.priv
[[ "$(stat -c '%a' fkem.priv)" == "600" ]] || fail "formula private key is not 0600"
"$tool" encaps --algo mlkem-512 --pub fkem.pub --ct fct1.bin --ss fss1.bin
"$tool" decaps --algo mlkem-512 --impl formula --priv fkem.priv --ct fct1.bin --ss fss1d.bin
[[ "$(stat -c '%a' fss1d.bin)" == "600" ]] || fail "formula decaps secret is not 0600"
cmp -s fss1.bin fss1d.bin || fail "EVP encaps -> formula decaps mismatch"

"$tool" encaps --algo mlkem-512 --impl formula --pub fkem.pub --ct fct2.bin --ss fss2.bin
[[ "$(stat -c '%a' fss2.bin)" == "600" ]] || fail "formula encaps secret is not 0600"
"$tool" decaps --algo mlkem-512 --priv fkem.priv --ct fct2.bin --ss fss2d.bin
cmp -s fss2.bin fss2d.bin || fail "formula encaps -> EVP decaps mismatch"

if "$tool" sign --algo mldsa-44 --impl formula --text "nope" --priv dsa.priv --out bad.sig >/dev/null 2>&1; then
    fail "sign --impl formula accepted for ML-DSA"
fi

# --- PQ certificate --------------------------------------------------------
"$tool" keygen --algo mldsa-44 --pub ca.pub --priv ca.priv
"$tool" keygen --algo mldsa-44 --pub subject.pub --priv subject.priv
"$tool" cert sign --algo mldsa-44 --ca-priv ca.priv --subject Alice \
    --subject-pub subject.pub --issuer PQ-CA --out cert.json >/dev/null
"$tool" cert verify --algo mldsa-44 --ca-pub ca.pub --cert cert.json >/dev/null
sed 's/Alice/Mallory/' cert.json > tampered.json
if "$tool" cert verify --algo mldsa-44 --ca-pub ca.pub --cert tampered.json >/dev/null 2>&1; then
    fail "tampered certificate verified"
fi

# --- Batch verification ----------------------------------------------------
printf 'msg.bin\tsig.bin\n' > verify.list
"$tool" batch verify --algo mldsa-44 --pub dsa.pub --in verify.list >/dev/null
printf 'ct.bin\tss.bin\n' > decaps.list
"$tool" batch decaps --algo mlkem-512 --priv kem.priv --in decaps.list >/dev/null

# --- Benchmark CSV ---------------------------------------------------------
"$tool" bench --algo mldsa-44 --sizes 1024 --runs 2 --runs-keygen 2 --ops 2 \
    --warmup 0 --out bench_dsa.csv 2>/dev/null
[[ "$(wc -l < bench_dsa.csv)" -eq 7 ]] || fail "unexpected ML-DSA bench row count"
grep -q '^algo,operation,size_bytes,run,ops,elapsed_ms,ops_per_sec$' bench_dsa.csv || \
    fail "missing benchmark header"

"$tool" bench --algo mlkem-512 --runs 2 --runs-keygen 2 --ops 2 \
    --warmup 0 --out bench_kem.csv 2>/dev/null
[[ "$(wc -l < bench_kem.csv)" -eq 7 ]] || fail "unexpected ML-KEM bench row count"

# --- KAT and fail-closed argument handling ---------------------------------
"$tool" --kat >/dev/null 2>&1 && fail "--kat accepted without a path"
if "$tool" keygen --algo rsa-2048 --pub p --priv q >/dev/null 2>&1; then
    fail "unsupported algorithm accepted"
fi

echo "cli: all checks passed"

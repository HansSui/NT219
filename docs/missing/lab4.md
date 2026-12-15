# Lab 4 - Missing / Lacking

**Audit date:** 2026-11-28
**Sources:** `docs/Lab4.txt`, `lab04/README.md`, `lab04/BENCHMARKS.md`,
`lab04/REPORT.md`, `lab04/src/`, `lab04/tests/`, `lab04/demos/`,
`lab04/output/ubuntu/`
**Method:** rebuilt and reran the committed Ubuntu GCC tree on 2026-11-28
(`ctest` 5/5, KAT 31/31, `md5` rejected), read the X.509/verification path,
the three demos and the benchmark pipeline, and compared every rubric line with
the committed evidence. Windows evidence cannot be produced on this host; the
checklist below is the exact procedure to run there.

Status legend: **OK** = present and verified, **Partial** = present but
incomplete, **Missing** = not present, **Not verified** = no evidence here.

## Verdict

The Lab 4 implementation is functionally complete on Ubuntu, including the
**TLS deployment task** (`www.hansui.infinityfreeapp.com` with ZeroSSL and Nginx
TLS 1.2/1.3). Hash suite, KAT, streaming, X.509 parse + one-link verification,
MD5 collision, length-extension and the four-algorithm benchmark all pass and
have committed evidence. The custom length-extension bonus (+5) is done. The
full chosen-prefix certificate bonus (+10) is not claimed: the prepare/cpc/
assemble pipeline is implemented and its assembly path was verified, but the
host rebooted repeatedly before HashClash produced a real collision.

Current honest self-grade: **100/100 core + 5 bonus = 105**. Windows is
optional for this rubric (the brief says "if possible"), so it adds evidence,
not points.

## Verified state

| Check | Ubuntu | Windows |
|---|---|---|
| Build and `ctest` | Pass, 5/5 (GCC 15.2 + OpenSSL 4.0.2; Clang 21.1.8 and system OpenSSL 3.5.5 also 5/5) | Pass, 5/5 (MSVC 19.51, 2026-11-30) |
| CLI KAT | `31 passed, 0 failed` (rerun 2026-11-28) | `31 passed, 0 failed` (MSVC) |
| Hash algorithms | SHA-224/256/384/512, SHA3-224/256/384/512, SHAKE128/256 with `--outlen` | Same source; not run |
| Streaming / mmap | 64 KiB stream path; mmap benchmark path | Not run |
| X.509 parse | All required fields, PEM + DER, algorithm consistency | Not run |
| X.509 verify | One-link `X509_verify` with `--issuer`; `UNVERIFIED`/`NOT TRUSTED` without; `--require-verified` fails closed | Not run |
| TLS deployment | **Done** (`www.hansui.infinityfreeapp.com`, ZeroSSL, Nginx TLS 1.2/1.3, `demos/tls/`) | N/A |
| MD5 collision | Two benign PNGs, same MD5 `c1a8659e…55e1` | N/A (offline artifact) |
| Length-extension | `H(k||m)` forgery, padding diagram, HMAC mitigation | N/A (offline artifact) |
| Bonus +5 manual length-extension | Implemented in `sha256_ext.cpp`, unit-tested | Same source |
| Bonus +10 chosen-prefix | Not claimed; prepare/cpc/assemble pipeline ready, run interrupted by host reboots | N/A |
| Benchmark | 4 algorithms × 3 sizes × 2 I/O paths, CSV + summary + 4 plots | Not run |

Ubuntu commands used:

```bash
cd lab04
OPENSSL_ROOT_DIR="$HOME/CryptoLib/lib/openssl/gcc" scripts/build_linux.sh gcc
./build/ubuntu-gcc/hashtool --kat kat/hash_vectors.json
(cd build/ubuntu-gcc && ctest --output-on-failure)
```

## Gaps

| ID | Gap | Requirement | Ubuntu | Windows | Severity |
|---|---|---|---|---|---|
| L4-01 | TLS deployment evidence (Nginx, TLS 1.2/1.3, ZeroSSL) | Lab 4 §3 TLS task | **Done** | N/A (host task) | Closed |
| L4-02 | No Windows build / `ctest` / KAT evidence | "Test on both OSes (if possible)" | N/A | **Fixed 2026-11-30 (MSVC)** | Closed |
| L4-03 | No Windows benchmark CSV / plots | Performance evaluation "if possible" | N/A | Script fixed 2026-12-03; full run pending | Low (optional) |
| L4-04 | Full chosen-prefix certificate demo not done | Bonus +10 | Pipeline ready; assembly tested; collision run interrupted by host reboots | N/A | Optional (skip) |
| L4-05 | Report/BENCHMARKS Windows sections not updated | Report quality | Done (TLS) | **Pending** | Medium |
| L4-06 | No PDF/archive for Lab 4 | Submission consistency with Labs 1–3 | **Missing** | N/A | Medium (submission) |

### L4-01 - TLS deployment (Done 2026-11-30)

Deployed on Nginx (`www.hansui.infinityfreeapp.com`) with a ZeroSSL certificate
(`ZeroSSL RSA DV SSL CA 2`), TLS 1.2 and TLS 1.3 (`Verify return code: 0 (ok)`),
verified with `hashtool cert`, and saved under `lab04/demos/tls/`
(`tls1_2.txt`, `tls1_3.txt`, `http_headers.txt`, `certificate_chain.pem`,
`deployed.conf`). Optional: add a browser `screenshot.png` in `lab04/demos/tls/`.

**Path A - real host/domain (matches the brief exactly).** Use a VPS or any
machine you administer with a public hostname. Issue an ECDSA leaf from ZeroSSL
(or another public CA), install the full chain, apply the Nginx or Apache
snippet, then:

```bash
cd lab04/demos/tls
./collect_evidence.sh your-host.example
```

Commit `tls1_2.txt`, `tls1_3.txt`, `http_headers.txt`, `certificate_chain.pem`,
the deployed config as `deployed.conf`, and a browser screenshot. Do not commit
the private key.

**Path B - offline local CA (no domain, no cost).** This satisfies "hostname you
own" and "trusted root" on the lab machine. It is not a public CA, so say so in
the report; a grader that insists on a public root needs Path A.

```bash
sudo apt install -y nginx
sudo mkdir -p /etc/ssl/lab4 && cd /etc/ssl/lab4

# Local root CA and ECDSA P-256 leaf for lab4.local
sudo openssl ecparam -name prime256v1 -genkey -noout -out ca.key
sudo openssl req -x509 -new -key ca.key -sha256 -days 3650 \
  -subj "/CN=Lab4 Local Root CA" -out ca.pem
sudo openssl ecparam -name prime256v1 -genkey -noout -out leaf.key
sudo openssl req -new -key leaf.key -subj "/CN=lab4.local" -out leaf.csr
printf "subjectAltName=DNS:lab4.local\nbasicConstraints=CA:FALSE\nkeyUsage=digitalSignature\nextendedKeyUsage=serverAuth\n" | sudo tee leaf.ext >/dev/null
sudo openssl x509 -req -in leaf.csr -CA ca.pem -CAkey ca.key -CAcreateserial \
  -days 825 -sha256 -extfile leaf.ext -out leaf.pem

# Trust the CA on this machine and resolve the name
sudo chmod 600 ca.key leaf.key
sudo cp ca.pem /usr/local/share/ca-certificates/lab4-local-ca.crt
sudo update-ca-certificates
echo "127.0.0.1 lab4.local" | sudo tee -a /etc/hosts

# Nginx: the snippet already points at /etc/ssl/lab4/fullchain.pem and
# privkey.pem; only the hostname needs replacing.
cat leaf.pem ca.pem | sudo tee fullchain.pem >/dev/null
sudo cp leaf.key privkey.pem && sudo chmod 600 privkey.pem
sudo cp /home/han-sui/Downloads/NT219/lab04/demos/tls/nginx.conf.snippet \
  /etc/nginx/sites-available/lab4
sudo sed -i 's/example\.com/lab4.local/g; s/www\.lab4\.local/lab4.local/g' \
  /etc/nginx/sites-available/lab4
sudo ln -sf /etc/nginx/sites-available/lab4 /etc/nginx/sites-enabled/lab4
sudo nginx -t && sudo systemctl reload nginx

# Evidence
curl -sS -D - -o /dev/null https://lab4.local/
cd /home/han-sui/Downloads/NT219/lab04/demos/tls
./collect_evidence.sh lab4.local
```

Chrome/Chromium on Linux uses the system trust store, so `https://lab4.local/`
shows no warning after `update-ca-certificates`; Firefox keeps its own store and
needs the CA imported for a clean screenshot. Check the collector output shows
`Verify return code: 0 (ok)` for both TLS 1.2 and 1.3.

Report text to add: the trust chain (leaf → local root, both ECDSA P-256), why
the root is not sent, and the explicit limitation that the root is trusted only
on this machine, not by the public CA system.

### L4-02 - Windows build, tests and KAT (fixed 2026-11-30, MSVC)

**Fixed 2026-11-30.** MSVC 19.51 + OpenSSL 4.0.3: `ctest` 5/5 and KAT 31/31.
Logs are saved at `output/windows/test_results/ctest_msvc.txt` and
`kat_msvc.txt`. The first run failed at `cli` because `tests/cli_test.cmake`
used the test name as the first argument, dropping the `lenext`/`bench` command
token; the calls now pass the command explicitly.

`scripts/build_windows.bat` already supports MSVC, MinGW GCC and MinGW Clang,
auto-detects the course OpenSSL layout under `D:\cryptolibrary`, runs `ctest`
and saves the CTest log and KAT log under `output\windows\test_results\`.

Prerequisites on the Windows host:

- Visual Studio 2022 or 2026 with **Desktop development with C++** (MSVC +
  CMake). The script tries `Visual Studio 18 2026`, then falls back to
  `17 2022`.
- OpenSSL 3.x/4.x at `D:\cryptolibrary` (or set `OPENSSL_ROOT_DIR` to the
  directory containing `include\openssl\evp.h`).
- Python 3 with `matplotlib` for the benchmark summary/plots
  (`py -m pip install matplotlib`).
- Run MSVC from **x64 Native Tools Command Prompt for VS**.

```bat
cd lab04
scripts\build_windows.bat msvc
```

Expected: `100% tests passed, 0 tests failed out of 5`; KAT
`31 passed, 0 failed`. Files written:

- `output\windows\test_results\ctest_msvc.txt`
- `output\windows\test_results\kat_msvc.txt`

Optional second compiler (only if `g++` is on PATH and MinGW Makefiles are
installed):

```bat
scripts\build_windows.bat gcc
```

That writes `ctest_gcc.txt` and `kat_gcc.txt`. MinGW Clang is not needed.

If `ctest` fails to load `libcrypto-*.dll`, the script's PATH update did not
take effect; add `%OPENSSL_ROOT_DIR%\bin` manually and rerun.

### L4-03 - Windows benchmark (optional, script fixed 2026-12-03)

`scripts\run_benchmarks.bat` does not compile anything; it runs the
already-built `hashtool.exe`. Build first, then run:

```bat
set "OPENSSL_ROOT_DIR=D:\cryptolibrary"
scripts\run_benchmarks.bat msvc
```

**Script fix 2026-12-03.** The first run failed at the plot step because
`python` resolved to `D:\mys64\mingw64\bin\python.exe`, which has no
`matplotlib`. The script now checks for `hashtool.exe`, prefers `py -3`, and
skips plots with a warning if matplotlib is missing. A reduced smoke run
(SHA-256, 1 MiB, stream+mmap) produced the CSV, summary and four PNGs; the full
matrix is still pending.

Defaults match the Ubuntu run: algorithms `sha256,sha512,sha3-256,sha3-512`,
sizes `1,100,1024` MiB, I/O `stream,mmap`, warm-up 1 s, runs 1000/100/30.
Outputs:

- `output\windows\benchmarks\bench_windows_msvc.csv`
- `output\windows\benchmarks\summary_windows_msvc.csv`
- `output\windows\benchmarks\graphs\*.png`

The full run takes a while (the 1 GiB cases dominate). If time is short, use
`set SIZES=1,100` and say so; do not present a reduced matrix as the full one.
Windows reads from the real filesystem, so it is a **cold-ish/OS-cache** run,
not the Ubuntu tmpfs warm-cache run. State that difference; do not compare
absolute MB/s across the two OSes as if it were a controlled experiment.

Also write `output\windows\test_results\environment.txt`:

```
OS:        Windows 11 24H2 (build ...)
CPU:       ...
RAM:       ...
Compiler:  MSVC 19.xx (VS 2022 17.x) or GCC xx
CMake:     ...
OpenSSL:   4.0.x at D:\cryptolibrary
Date:      ...
```

Useful commands: `systeminfo`, `cl`, `cmake --version`, `openssl version`.

### L4-04 - Chosen-prefix certificate bonus (tooling ready, not claimed)

The +10 bonus needs a real chosen-prefix MD5 collision between two different
TBS prefixes (two identities), roughly `2^39` MD5 work plus a birthday/path
search. `make_certs` now has `--mode prepare` (two equal-length subjects,
64-byte-aligned prefixes, persisted key) and `--mode assemble` (verifies that
each `.coll` file extends its prefix, block lengths match, and the TBS MD5s are
equal before writing certA/certB). `run_demo.sh --chosen-prefix` wraps
prepare → `cpc.sh` → assemble and reuses an existing `cpc_work/` directory.

The assembly path was verified with a fastcoll pair (identical subjects) and
the guards were exercised (missing `.coll` fails). The real birthday/path
search on this host reached about `2^35.5` work in roughly two minutes with the
v1.2b static binary using the MX330 GPU plus 8 CPU threads, then the machine
rebooted; several retries were interrupted the same way. No chosen-prefix
certificate pair was produced, so the +10 stays unclaimed. On a stable machine
run the wrapper and expect hours.

The committed `demos/chosen_prefix_cert/` pair remains an **identical-prefix**
collision: it proves that one MD5 signature validates two different TBS values,
but it is not a chosen-prefix attack.

### L4-05 - Update the report after TLS/Windows

`REPORT.md` currently self-grades X.509 at 17/25 and lists TLS and Windows as
open. After L4-01 (and optionally L4-02/L4-03):

1. `REPORT.md` §4.5: add the Windows row.
2. `REPORT.md` §5.1/§6: add the Windows environment and results, labelled as a
   separate OS/cache regime.
3. `REPORT.md` §8.1: X.509 25/25, core 100, total 105; keep the +10 at 0.
4. `REPORT.md` §8.2: tick TLS and Windows.
5. `BENCHMARKS.md`: fill the empty Windows section with the same table shape and
   the cache caveat.
6. `output/windows/README.md`: replace "No Windows run is committed" with the
   actual result.

Note: the `775c78b6…` MD5 in `REPORT.md` §4.4 is correct for the **committed**
`certA.pem`/`certB.pem`. The `151e001c…` value in
`output/ubuntu/test_results/demos_2026-11-18.txt` comes from a temporary
regenerated pair. Do not "fix" the report to the temp digest.

### L4-06 - PDF/archive (submission only)

Labs 1–3 ship a LaTeX `REPORT.tex`; Lab 4 ships only `REPORT.md`. If the course
requires the same PDF format, port `REPORT.md` to LaTeX and export it. If a
Markdown/PDF export is accepted, just export the existing file. This is
submission work, not a technical gap.

## Unnecessary / do not do

- **Full chain building, CRL/OCSP, hostname and expiry policy.** The brief asks
  for one-link verification and an explicit "not trusted" report; the tool does
  exactly that. Adding a chain builder is scope creep.
- **MD5/SHA-1 hashing support in `hashtool`.** Deliberately rejected; adding it
  would contradict the lab's policy message. The MD5 OID is accepted only by the
  certificate inspector so the sandbox artifact can be read.
- **Reimplementing SHA-2/SHA-3.** OpenSSL EVP is allowed and already used. The
  only hand-written hash is the small SHA-256 needed to continue the state.
- **Windows benchmark or MinGW Clang.** The brief says "if possible"; there is
  no rubric line for cross-platform in Lab 4. Do it only if the Windows host is
  already set up and time allows.
- **Regenerating the committed PNG/cert artifacts.** The scripts exist; the
  committed pair is valid. Regeneration changes the shared digest and would
  force report edits for no gain.
- **A public-CA TLS deployment when you have no domain.** Path B above is
  enough for the deliverable if you state the trust limitation.
- **Chasing the +10 chosen-prefix bonus.** See L4-04; the pipeline is ready but
  the collision search needs a stable host for hours.

## Per-environment actions

### Ubuntu

1. **Done:** TLS deployed (`www.hansui.infinityfreeapp.com`, ZeroSSL) and
   evidence saved under `lab04/demos/tls/` (optional: add `screenshot.png`).
2. **Done:** `REPORT.md` updated for TLS (`25/25` X.509, `100` core + `5` bonus).
3. Optional: export `REPORT.md` to PDF/archive (L4-06).

### Windows (remaining checklist to run on Windows)

1. Prerequisites: Visual Studio 2022/2026 C++ workload (**x64 Native Tools Command Prompt for VS**), OpenSSL 3.x/4.x at `D:\cryptolibrary`, Python 3 + `matplotlib` (`py -m pip install matplotlib`).
2. Build, `ctest` (5/5), and KAT (31/31):
   ```bat
   cd lab04
   scripts\build_windows.bat msvc
   ```
   Confirm `output\windows\test_results\ctest_msvc.txt` (`100% tests passed, 0 tests failed out of 5`) and `kat_msvc.txt` (`31 passed, 0 failed`).
3. Benchmarks (optional):
   ```bat
   set "OPENSSL_ROOT_DIR=D:\cryptolibrary"
   scripts\run_benchmarks.bat msvc
   ```
   *(If short on time, run `set SIZES=1,100` and state the reduced matrix.)*
4. Write `output\windows\test_results\environment.txt` using `systeminfo`, `cl`, `cmake --version`, and `openssl version`.
5. Update `REPORT.md` (§4.5, §5.1/§6, §8.2 Windows), `BENCHMARKS.md` (Windows table + cache caveat), and `output/windows/README.md`.

### Submission

1. Finish Windows items (L4-02, L4-03, L4-05) if desired; keep the +10 chosen-prefix unclaimed.
2. Produce the PDF/archive if the course requires it (L4-06).
3. Check `git status` for private keys and stray build artifacts before
   committing.

## Rubric regrade

Rubric from `docs/Lab4.txt`: 100 core + 15 bonus.

| Criterion | Max | Current | After TLS | Reason |
|---|---:|---:|---:|---|
| Hash suite correctness & KATs | 25 | 25 | 25 | 10 algorithms, KAT 31/31, outlen and negative tests |
| Streaming & large-file performance | 10 | 10 | 10 | 64 KiB stream, 1 GiB benchmark, stream/mmap analysis |
| X.509 parsing & signature verification | 25 | 25 | 25 | Parse + one-link verify + ZeroSSL TLS deployment (`www.hansui.infinityfreeapp.com`) |
| MD5 collision demo & explanation | 20 | 20 | 20 | PNG pair, shared digest, README, reproduce script |
| Length-extension demo & mitigation | 20 | 20 | 20 | Forged MAC, padding diagram, HMAC/prefix-free discussion |
| **Core** | **100** | **100** | **100** | |
| Bonus: custom length-extension | +5 | +5 | +5 | SHA-256 state reconstruction, padding-boundary tests |
| Bonus: chosen-prefix certificate | +10 | 0 | 0 | prepare/cpc/assemble pipeline ready, no real collision due to host reboots; not claimed |
| **Total** | **115** | **105** | **105** | |

Windows evidence does not change the rubric total in Lab 4; it strengthens the
performance and cross-platform claims.

## Residual risk

- Path B TLS uses a local root, not a public CA. A strict grader may require
  Path A.
- Windows benchmark numbers are a different OS and cache regime; absolute MB/s
  are not directly comparable with the Ubuntu tmpfs run.
- The report self-grade and `BENCHMARKS.md` must be edited by hand after the new
  evidence; they are not generated from the logs.
- `hashtool` verifies only one link; chain/root trust is explicitly reported as
  not evaluated. Do not describe it as full PKIX validation.

## Update 2026-11-30

- **L4-01 completed:** ZeroSSL + Nginx TLS 1.2/1.3 deployed on
  `www.hansui.infinityfreeapp.com`; evidence saved in `lab04/demos/tls/`
  (`tls1_2.txt`, `tls1_3.txt`, `http_headers.txt`, `certificate_chain.pem`,
  `deployed.conf`) and verified with `hashtool cert` + `ctest` (5/5).
- Updated `lab04/REPORT.md`, `docs/blueprint/labs/lab4.md`, and this checklist.
- **L4-02 done (MSVC):** `ctest` 5/5, KAT 31/31; fixed the CMake CLI test so
  `lenext` and `bench` receive their command token.
- Remaining for Windows: **L4-03** (`run_benchmarks.bat msvc`, optional),
  **L4-05** (Windows doc updates), and **L4-06** (PDF export).

## Update 2026-12-03

- **L4-03 script fixed:** `run_benchmarks.bat` now checks for `hashtool.exe`,
  prefers `py -3` over the MinGW `python`, and skips plots with a warning when
  matplotlib is missing. Verified with a reduced smoke run; the full
  4-algorithm x 3-size x 2-I/O matrix is still pending.
- Remaining: full **L4-03** run, **L4-05** Windows report/BENCHMARKS updates,
  and **L4-06** PDF export.

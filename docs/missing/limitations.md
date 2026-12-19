# Lab 01–06 limitations — disposition after report/report.pdf audit

Audited 2026-12-19 against `report/report.pdf` / `report/report.tex` and the
committed evidence under `lab01/`–`lab06/`. This pass was **documentation-only**:
no source, test, CMake, build-script or benchmark code was changed and no
benchmark was run (active HashClash jobs in
`lab04/demos/chosen_prefix_cert/cpc_work/`; see
[`benchmarks.md`](benchmarks.md)).

Legend: **Fixed** = already implemented/verified in the repository and only
mis-described in docs, or corrected in docs this pass; **Accepted** = inherent /
out-of-scope limitation now stated honestly; **Deferred** = benchmark, external
machine or rerun work tracked in [`benchmarks.md`](benchmarks.md).

## Lab 01 — `aestool` (AES modes)

| Limitation | Disposition | Where / note |
|---|---|---|
| KAT lacks boundary lengths `{0,1,15,16,17}` B, large AAD and multi-sector XTS | **Fixed (test coverage)** / **Accepted (XTS)** | `boundary plaintext lengths and large AAD` unit test covers the boundary lengths and 4096 B AAD for GCM/CCM plus 1-bit AAD tamper; KAT set stays 29 vectors. `CryptoPP::XTS_Mode` processes one data unit per call, so multi-sector semantics are not claimed. Docs corrected. |
| Nonce registry is per working directory/machine; CCM 8-byte tag tradeoff | **Accepted** | Documented in README/REPORT; distributed consensus and 16-byte GCM recommendation out of scope. |
| Parser fuzzing absent; `--threads` only smoke-tested; >8 MB files untested | **Accepted** / **Deferred** | Mutation test exists; threaded benchmark belongs to benchmark work. |
| GUI keys not zeroized / no key store | **Accepted** | Bonus Tkinter GUI; documented. |
| Committed Windows benchmark env log lacks OS/CPU/power/affinity; Ubuntu log has `governor`/`pin_cpus` | **Fixed (script)** / **Deferred (rerun)** | Windows `run_benchmarks.bat` metadata block fixed earlier; committed Dec 9 log still lacks fields (`power_scheme.txt` is a separate older capture). Optional clean Windows rerun in `benchmarks.md`. |
| Stale benchmark descriptions (25/10 controlled run, 1000 runs/CSV, 5 noisy configs) | **Fixed (docs)** | Corrected to committed 50 runs × 1000 ops per CSV, 10/48 Windows and 5/48 Ubuntu noisy configs. |

## Lab 02 — pure C++ AES-128 + CTR

| Limitation | Disposition | Where / note |
|---|---|---|
| Windows CTest/cross-validation logs predate the OpenSSL oracle switch | **Deferred** | Needs a Windows rerun; committed logs are kept as pre-OpenSSL evidence. Listed in `benchmarks.md`. |
| Windows main benchmark env log has `!os_ver!`/`!cpu_name!`/`!active_plan!` | **Fixed (script)** / **Deferred (rerun)** | `.bat` metadata expansion fixed earlier; Dec 9 log retained. Optional Windows rerun in `benchmarks.md`. |
| AES-NI (Bonus C) only AES-128 CTR; no Windows AES-NI run | **Accepted** / **Deferred** | Ubuntu 1t `soft`/`ni` complete under `powersave`; optional `performance` / Windows run in `benchmarks.md`. |
| Table-based AES is not constant-time; core has no nonce registry | **Accepted** | Explicitly documented API/security contract; timing attacks not measured. |
| Whole-file memory; finite negative tests; no fuzzing | **Accepted** | Documented. |

## Lab 03 — RSA-OAEP and hybrid AES-GCM

| Limitation | Disposition | Where / note |
|---|---|---|
| Private keys unencrypted; no `0600` claim vs actual POSIX mode | **Fixed (code/test + docs)** | POSIX `util::writePrivateFile` creates `0600`; `tests/cli_test.sh` checks it. Missing passphrase encryption is **Accepted**. |
| 100 MiB was 30×1; Windows CTest 5/5; Windows env log missing | **Fixed (evidence + docs)** | Committed 17–18/12 rerun is 820 rows/platform (100 MiB = 100×1) and 6/6 CTest on Windows. `BENCHMARKS.md` got a status note for old tables. |
| Windows CTR+HMAC bonus benchmark not run | **Deferred** | `scripts/bench_ctrhmac.bat` exists; run on Windows listed in `benchmarks.md`. Ubuntu bootstrap evidence only. |
| Ubuntu committed env log lacks `governor:` | **Fixed (script)** / **Deferred (rerun)** | `.sh` scripts log `governor`/`openssl_lib`; optional Ubuntu rerun after HashClash finishes. |
| No forward secrecy, single OpenSSL implementation, manual OAEP best-effort CT, whole-file input | **Accepted** | Documented; OpenSSL CLI is cross-check only, not a second linked implementation. |

## Lab 04 — hashing, X.509 and attacks

| Limitation | Disposition | Where / note |
|---|---|---|
| Chosen-prefix certificate (+10) has no real collision pair | **Deferred (external)** | Unclaimed; blocked on HashClash `cpc.sh` (active job / GPU recipe in `chosen_prefix_cert/KAGGLE.md`). Do not run timed benchmarks while `cpc_work/` is active. |
| `cert --issuer` checks one link only; no chain/root trust/CRL/OCSP/hostname | **Accepted** | Documented as teaching verifier; chain trust explicitly out of scope. |
| Windows env log missing CPU/OS/OpenSSL/power/affinity; Ubuntu missing `governor`/`pin_cpus` | **Fixed (script)** / **Deferred (rerun)** | Script fixes earlier 19/12; committed logs old. Optional reruns in `benchmarks.md`. |
| `md5_fastcoll` needs 64-byte prefix alignment; demos offline only | **Accepted** | Documented; online chosen-prefix attack not claimed. |
| KAT 31 vectors generated by `hashlib`, not ACVP; benchmark tmpfs/cache warm/no pinning | **Accepted** | Documented. |

## Lab 05 — ECDSA-P256/P-384 and RSA-PSS-3072

| Limitation | Disposition | Where / note |
|---|---|---|
| README/REPORT/BENCHMARKS claimed Ubuntu-only benchmarks, 8 MiB rerun pending, no REPORT, no Peak RSS | **Fixed (docs)** | Windows 810-row benchmark (19/12), `REPORT.md`, and Peak RSS **17,844 KiB** (`peak_rss_gcc.txt`) exist; docs corrected. |
| Ubuntu env log lacks `governor:`; Windows env log lacks timestamp/OS/CPU/power metadata | **Fixed (script)** / **Deferred (rerun)** | Scripts log metadata + `peak_rss_kb` on rerun; committed logs retained. Optional reruns in `benchmarks.md`. |
| Windows P-256 1 MiB / 8 MiB throttling noise (CV 77.6% / 14.9%) | **Deferred (conditional rerun)** | Committed as-is with noise disclaimer; clean Windows rerun when machine idle listed in `benchmarks.md`. |
| `--impl formula` P-256 only, not constant-time; no fault-injection check in offline CLI | **Accepted** | Bonus/teaching path, never default; documented. |
| Single-threaded, required message sizes only | **Accepted** | Documented matrix in `BENCHMARKS.md`. |

## Lab 06 — ML-DSA, ML-KEM and PQ certificate

| Limitation | Disposition | Where / note |
|---|---|---|
| README claimed benchmarks Ubuntu-only / Windows not run | **Fixed (docs)** | Windows MSVC 720 rows committed 19/12; README status/limitations corrected. Peak RSS 17,500 KiB (ML-DSA-44) / 9,476 KiB (ML-KEM-768) documented. |
| Windows 19/12 run missing `bench_environment.txt`; Ubuntu 17/12 lacks `governor:` | **Fixed (script)** / **Deferred (rerun)** | `.bat`/`.sh` metadata + `peak_rss_kb` fixed 19/12; optional clean Windows/Ubuntu reruns in `benchmarks.md`. |
| KAT = 2 deterministic regression vectors from OpenSSL 4.0.2, not NIST ACVP | **Accepted** | Marked `shortcut:`; adding ACVP prompt/expected files is optional offline work. |
| `pqcert` is a teaching JSON format, not X.509; NTT +15 bonus not implemented/claimed | **Accepted** | Documented; no AES/hybrid envelope here (Lab 3). |
| ML-DSA-44 sign 8 MiB Windows CV 28.0% | **Accepted** | Observation caveat already in `REPORT.md`; rerun optional. |

## Deferred benchmark / build-wide items

All benchmark-matrix reruns, optional clean metadata reruns, bonus benchmark
runs (Lab 2 AES-NI, Lab 3 CTR+HMAC), P-256 quiet rerun, Lab 4 chosen-prefix
HashClash dependency, and env-log completion stay in
[`benchmarks.md`](benchmarks.md). No build-wide or benchmark-script change was
made in this pass.

## Verification note

Docs-only pass: no binaries, CTest/KAT suites or benchmarks were executed;
build/test status remains the previously committed evidence. In the same
docs-only pass, `report/report.tex` limitation lists and the conclusion
`tab:limits` were reduced to deferred/rerun items only; fixed/accepted-only
entries were removed from those lists and from the report summary, then
`report/report.pdf` was rebuilt with XeLaTeX (**83 pages, 0 errors,
0 Overfull**). Rubric mapping and bonus/rubric score values were also removed
from `report/report.tex`; per-lab `REPORT.md`/README files were restored to
their prior state (including their original self-grade sections).

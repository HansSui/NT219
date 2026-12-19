# Missing / misrun benchmarks — audit and rerun status

Initially audited 2026-12-18; **updated 2026-12-19** after Windows reruns, Ubuntu
script fixes, Lab 5/6 Peak RSS probes, and combined report rebuild (83 pages).
Per-lab limitation dispositions (fixed docs/tests vs accepted vs deferred) are
in [`limitations.md`](limitations.md).

Matrix policy (`AGENTS.md` §4):

- Labs 2, 3, 5, 6: 30 runs × 1000 ops at sizes ≤ 8 MiB; 100 runs × 1 op at
  100 MiB; 30 runs × 1 op at 1 GiB where measured.
- Lab 4: 30 × 1000 at 1 MiB, 100 × 1 at 100 MiB, 30 × 1 at 1 GiB.
- Lab 1: 50 runs × 1000 ops across 8 modes × 6 sizes.
- Bonus benchmarks (Lab 2 AES-NI, Lab 3 CTR+HMAC) follow their own documented matrix.

## 1. Status of Dec 18 required reruns (all DONE)

| # | Lab | Platform | Dec 18 issue | Status (2026-12-19) |
|---|---|---|---|---|
| 1 | Lab 02 | Windows | OpenSSL oracle 1 MiB was 1000×1 (no `ops` column) | **DONE** (19/12/2026): rerun with `--ops` (30×1000 / 100×1 / 30×1). Note 1 MiB & 1 GiB flagged `noisy` (CV 25.6% / 36.1%); report uses median. |
| 2 | Lab 03 | Windows | 100 MiB was 30×1 | **DONE** (18/12/2026): rerun `100×1` (820 rows, full `bench_environment.txt`). |
| 3 | Lab 05 | Windows | Benchmark directory empty | **DONE** (19/12/2026): 810 rows committed (`affinity_mask: 1`, `priority: high`). Note P-256 1/8 MiB throttling noise (CV 77.6% / 14.9%). |
| 4 | Lab 06 | Windows | Benchmark directory empty | **DONE** (19/12/2026): 720 rows committed (`bench_environment.txt` missing from that run; script fixed 19/12). |

## 2. Optional / bonus benchmarks

- **Lab 02 AES-NI (Bonus C):**
  - Ubuntu `1t/soft/` (12/12/2026, restored from `f750628`) and `1t/ni/`
    (13/12/2026) are complete 3-size pairs under the **same `powersave` governor**.
  - Optional: rerun both under `performance` (`scripts/run_aesni.sh gcc`) or on Windows (`scripts\run_aesni.bat msvc`).
- **Lab 03 CTR+HMAC bonus:**
  - Ubuntu exists (30×1000 at 1 KiB/1 MiB, 30×1 at 100 MiB, `pin_cpus: 0`).
  - Windows runner **`lab03/scripts/bench_ctrhmac.bat` added 2026-12-19** (not yet executed on Windows). Run: `scripts\bench_ctrhmac.bat msvc`.

## 3. Compliant matrix inventory

| Lab | Platform | Rows / Status | Peak RSS / Notes |
|---|---|---|---|
| 01 | Ubuntu + Windows | 48/48 CSVs each (50×1000) | Boundary `{0,1,15,16,17}` B & 4096 B AAD unit tests added 19/12 |
| 02 | Ubuntu + Windows | Main 30×1000 / 100×1 / 30×1 + OpenSSL oracle | Windows Dec 9 CSVs match `AUDIT.md`; Dec 9 env has `!os_ver!` (script fixed) |
| 03 | Ubuntu + Windows | 820 rows each (100 MiB = `100×1`) | POSIX `0600` private keys verified; `BENCHMARKS.md` updated |
| 04 | Ubuntu + Windows | 1,280 rows each (30×1000 / 100×1 / 30×1) | `REPORT.md` fixed to `21/24` Win<Ubu; `cpc_work/` live (`step1.log`) |
| 05 | Ubuntu + Windows | 810 rows each (`≤ 8 MiB` = `30×1000`) | Ubuntu Peak RSS **17,844 KiB** (`peak_rss_gcc.txt`); POSIX `0600` keys |
| 06 | Ubuntu + Windows | 720 rows each (`≤ 8 MiB` = `30×1000`) | Ubuntu Peak RSS **17,500 KiB** (`mldsa-44`) / **9,476 KiB** (`mlkem-768`); `0600` keys/SS |

## 4. Environment logging & script status (FIXED 2026-12-19)

All benchmark scripts now log complete metadata (`timestamp`, `kernel`/`os`,
`cpu`, `logical_cpus`, `governor`/`power_plan`, `pin_cpus`/`affinity_mask`,
`openssl_lib` on Linux, and `peak_rss_kb` on Labs 5–6):

| Lab | Ubuntu `.sh` script | Windows `.bat` script | Historical committed logs note |
|---|---|---|---|
| 01 | Logs `governor`, `pin_cpus` | **Fixed 19/12:** adds `timestamp`, `os`, `cpu`, `power_plan`, `priority`, `affinity_mask` | Dec 9 Windows log predates fix |
| 02 | Logs `governor`, `pin_cpus` | **Fixed 19/12:** `%var%` replaces unexpanded `!os_ver!` | Dec 9 Windows log still shows `!os_ver!` |
| 03 | **Fixed 19/12:** adds `governor`, `openssl_lib` (`run_benchmarks.sh` + `bench_ctrhmac.sh`) | Full metadata + **new `bench_ctrhmac.bat`** | Dec 17 Ubuntu log lacks `governor:` |
| 04 | **Fixed 19/12:** adds `PIN_CPU` (`taskset`), `governor`, `pin_cpus`, `openssl_lib` | **Fixed 19/12:** adds `PIN_MASK`, `PRIORITY`, `SCHEME_MIN` + full metadata | Dec 9 Win & Dec 17 Ubu lack those lines |
| 05 | **Fixed 19/12:** adds `governor`, `openssl_lib`, `peak_rss_kb` | **Fixed 19/12:** adds `timestamp`, `os`, `cpu`, `logical_cpus`, `power_plan` | Dec 17 Ubu lacks `governor:`; Dec 19 Win P-256 noisy |
| 06 | **Fixed 19/12:** adds `governor`, `peak_rss_kb` | **Fixed 19/12:** adds `PIN_MASK`, `PRIORITY`, `SCHEME_MIN` + full metadata | Dec 19 Win run lacks `bench_environment.txt` |

> **Do NOT run timed Ubuntu benchmarks while `lab04/demos/chosen_prefix_cert/cpc_work/` HashClash is active.**
> Optional clean reruns once `cpc_work/` completes (Linux) and on Windows:
>
> - Linux (after `cpc_work/` finishes): `sudo cpupower frequency-set -g performance`, then `scripts/run_benchmarks.sh gcc` in `lab03`–`lab06`.
> - Windows (x64 Native Tools prompt):
  - `lab01` `run_benchmarks.bat msvc` (optional clean env metadata; 50×1000),
    `lab02` `run_benchmarks.bat msvc` (fixes `!os_ver!`)
  - `lab02` `scripts\run_aesni.bat msvc` (optional AES-NI Windows),
    `lab03` `bench_ctrhmac.bat msvc`
  - `lab04` `run_benchmarks.bat msvc`, `lab05` `run_benchmarks.bat msvc`
    (clean P-256), `lab06` `run_benchmarks.bat msvc` (adds
    `bench_environment.txt`)
- Linux optional AES-NI clean pair under `performance`: `lab02/scripts/run_aesni.sh gcc`.
- Windows test (not benchmark) rerun: `lab02` `ctest`/`crossval` after the
  OpenSSL oracle switch (see `limitations.md`).

## 5. One-liner chạy lại benchmark Ubuntu qua đêm

Chạy một dòng sau trong bash tại repo root (cần `sudo` cho `cpupower` ngay từ
đầu để không bị hỏi mật khẩu sau khi chờ). Lệnh đặt governor `performance`,
chờ `cpc.sh`/`run_demo.sh --chosen-prefix` của HashClash kết thúc, rồi chạy lại
matrix Lab 01–06 + OpenSSL oracle Lab 02 + bonus AES-NI Lab 02 + CTR+HMAC
Lab 03; log ghi vào `docs/missing/overnight_rerun.log`.

```bash
cd /home/han-sui/Downloads/NT219 && sudo cpupower frequency-set -g performance && { while pgrep -f '[h]ashclash/scripts/cpc.sh|[r]un_demo.sh --chosen-prefix' >/dev/null; do echo "[$(date -Is)] waiting for HashClash"; sleep 60; done; ( set -o pipefail; { for lab in lab01 lab02 lab03 lab04 lab05 lab06; do (cd "$lab" && scripts/run_benchmarks.sh gcc) || exit 1; done; (cd lab02 && scripts/run_openssl.sh gcc) && (cd lab02 && scripts/run_aesni.sh gcc) && (cd lab03 && scripts/bench_ctrhmac.sh gcc); } 2>&1 | tee docs/missing/overnight_rerun.log ); }
```

## 6. One-liner chạy lại benchmark Windows qua đêm

Chạy một dòng sau trong Windows PowerShell (đổi `C:\NT219` nếu repo nằm
chỗ khác), lý tưởng là sau khi mở “x64 Native Tools Command Prompt for VS”
rồi gõ `powershell` để môi trường MSVC có sẵn nếu script phải build bù. Cần
`python` trên `PATH` (kèm `matplotlib`; Lab 05–06 gọi trực tiếp `python`).
Lệnh tạm đặt power plan **High performance** (các script Lab 02–06 cũng tự
chuyển/khôi phục plan) và luôn khôi phục plan cũ trong `finally`, rồi chạy lại
matrix Lab 01–06 bằng MSVC + OpenSSL oracle Lab 02 + bonus AES-NI Lab 02 +
CTR+HMAC Lab 03; log ghi vào `docs\missing\overnight_rerun_windows.log`.
Không cần chờ HashClash vì đây là host Windows riêng.

```powershell
Set-Location C:\NT219; $log='docs\missing\overnight_rerun_windows.log'; Remove-Item $log -ErrorAction SilentlyContinue; $old=[regex]::Match((powercfg /getactivescheme | Out-String),'[0-9a-fA-F-]{36}').Value; powercfg /setactive SCHEME_MIN | Out-Null; try { $cmds=@('lab01\scripts\run_benchmarks.bat msvc','lab02\scripts\run_benchmarks.bat msvc','lab03\scripts\run_benchmarks.bat msvc','lab04\scripts\run_benchmarks.bat msvc','lab05\scripts\run_benchmarks.bat msvc','lab06\scripts\run_benchmarks.bat msvc','lab02\scripts\run_openssl.bat msvc','lab02\scripts\run_aesni.bat msvc','lab03\scripts\bench_ctrhmac.bat msvc'); "=== $(Get-Date -Format o) Windows benchmark rerun ===" | Tee-Object -FilePath $log; foreach($c in $cmds){ "[$(Get-Date -Format o)] $c" | Tee-Object -FilePath $log -Append; cmd.exe /c "$c 2>&1" | Tee-Object -FilePath $log -Append; if($LASTEXITCODE -ne 0){ $msg="FAILED ($LASTEXITCODE): $c"; $msg | Tee-Object -FilePath $log -Append; throw $msg } }; "[$(Get-Date -Format o)] ALL DONE" | Tee-Object -FilePath $log -Append } finally { if($old){ powercfg /setactive $old | Out-Null } }
```

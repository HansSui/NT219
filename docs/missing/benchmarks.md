# Missing / misrun benchmarks — audit and rerun plan

Audited 2026-12-18 against `AGENTS.md` §4 (benchmark matrix) and each lab's
`BENCHMARKS.md`. Covers committed evidence under `lab0N/output/ubuntu/` and
`lab0N/output/windows/`.

Matrix policy used here:

- Labs 2, 3, 5, 6: 30 runs × 1000 ops at sizes ≤ 8 MiB; 100 runs × 1 op at
  100 MiB; 30 runs × 1 op at 1 GiB where the lab measures that size.
- Lab 4: 30 × 1000 at 1 MiB, 100 × 1 at 100 MiB, 30 × 1 at 1 GiB.
- Lab 1: 50 runs × 1000 ops across 8 modes × 6 sizes.
- Bonus benchmarks (Lab 2 AES-NI, Lab 3 CTR+HMAC) are optional and follow
  their own documented matrix, not the base requirement.

## 1. Required reruns (missing or wrong matrix)

| # | Lab | Platform | Issue | Evidence | Rerun |
|---|---|---|---|---|---|
| 1 | Lab 02 | Windows | OpenSSL oracle 1 MiB is **1000 runs × 1 op** (old CSV without an `ops` column), not 30 × 1000. 100 MiB / 1 GiB row counts (100 / 30) are fine. | `lab02/output/windows/benchmarks/openssl/bench_openssl_msvc_ctr_1048576.csv` has 1000 rows and header `run,mode,size_bytes,encrypt_us,...` (no `ops`). `lab02/README.md` also calls this data stale/pre-`--ops`. | `scripts\run_openssl.bat msvc` |
| 2 | Lab 03 | Windows | 100 MiB uses **30 runs × 1 op**; policy is 100 × 1 (`runs_large=30` in env log). Ubuntu is already fixed (100 × 1). | `lab03/output/windows/benchmarks/bench_environment.txt` (`runs_large: 30`), CSV has 30 rows for each 100 MiB case. | `scripts\run_benchmarks.bat msvc` (default `RUNS_LARGE=100`) |
| 3 | Lab 05 | Windows | **Never run** — benchmark directory is empty. | `lab05/output/windows/benchmarks/` has no files. | `scripts\run_benchmarks.bat msvc` |
| 4 | Lab 06 | Windows | **Never run** — benchmark directory is empty. | `lab06/output/windows/benchmarks/` has no files. | `scripts\run_benchmarks.bat msvc` |

Notes for the Windows runs:

- Run from an x64 Native Tools prompt (MSVC) on the Windows host; each
  `run_benchmarks.bat` builds the binary first if it is missing.
- `lab03/scripts/run_benchmarks.bat` defaults to `RUNS_RSA=30`,
  `RUNS_SMALL=30`, `RUNS_LARGE=100`, `OPS_RSA=1000`, `OPS_SMALL=1000`,
  `OPS_LARGE=1`; it writes to `output\windows\benchmarks\`.
- `lab05/scripts/run_benchmarks.bat` defaults to `RUNS=30`,
  `RUNS_KEYGEN=30`, `OPS=1000`, `PIN_MASK=1` (CPU 0), High performance plan,
  restores the previous plan afterwards.
- `lab06/scripts/run_benchmarks.bat` defaults to `RUNS=30`, `OPS=1000`,
  `RUNS_KEYGEN=30`, sizes `1024,16384,1048576,8388608`, algos
  `mldsa-44 mldsa-65 mlkem-512 mlkem-768`.
- `lab02/scripts/run_openssl.bat` rewrites
  `output\windows\benchmarks\openssl\` with 30×1000 (1 MiB), 100×1 (100 MiB),
  30×1 (1 GiB).

Optional metadata rerun (not a matrix error): Lab 02 Windows main benchmark
(`lab02/output/windows/benchmarks/bench_environment.txt`) has unresolved
`!os_ver!`, `!cpu_name!`, `!active_plan!`. Cause: `run_benchmarks.bat` uses
`!var!` delayed expansion without `setlocal EnableDelayedExpansion` (or should
use `%var%`). Rerunning `scripts\run_benchmarks.bat msvc` fixes the CSV/env
only after that script line is fixed.

## 2. Optional / bonus benchmarks

### Lab 02 AES-NI (Bonus C) — not required unless claiming the bonus

Current evidence is incomplete and mixed:

- `output/ubuntu/benchmarks/aesni/1t/soft/`: only the 1 MiB CSV exists now.
  The tracked `bench_ubuntu_gcc_ctr_104857600.csv`,
  `bench_ubuntu_gcc_ctr_1073741824.csv`, `summary.csv`,
  `summary_robust.csv` are currently **deleted in the working tree** (git
  status `D`) because the last run at 2026-12-17 21:08 stopped after 1 MiB.
  The new 1 MiB CSV/env was run under `performance`.
- `1t/ni/`: complete 3 sizes, but the env log says `governor: powersave`.
- `4t/soft/` and `4t/ni/`: 2026-11-15 runs, `powersave`, no own env file.
- Windows: never run.

To claim Bonus C, rerun a complete 1-thread `soft`/`ni` pair under
`performance` (and the 4-thread pair if reporting it):

```bash
cd lab02
sudo cpupower frequency-set -g performance
scripts/run_aesni.sh gcc        # runs 1t soft + ni under out/.../aesni/1t
# or by hand:
THREADS=1 IMPL=soft OUT_DIR=output/ubuntu/benchmarks/aesni/1t/soft scripts/run_benchmarks.sh gcc
THREADS=1 IMPL=ni   OUT_DIR=output/ubuntu/benchmarks/aesni/1t/ni   scripts/run_benchmarks.sh gcc
python3 scripts/plot_aesni.py
```

Do not commit the deleted CSVs unless deliberately dropping the AES-NI claim.
For Windows AES-NI (optional): `scripts\run_aesni.bat msvc`.

### Lab 03 CTR+HMAC bonus

- Ubuntu exists: 30 × 1000 at 1 KiB/1 MiB and 30 × 1 at 100 MiB; this matches
  the bonus matrix documented in `lab03/BENCHMARKS.md` (it is not a policy
  misrun; the 100 × 1 policy figure applies to the main Lab 3 matrix).
- Windows CTR+HMAC run is missing: `scripts\bench_ctrhmac.sh` is Linux-only
  here; run on Windows only if claiming the bonus.

## 3. Already compliant (no rerun needed)

| Lab | Platform | Status |
|---|---|---|
| 01 | Ubuntu + Windows | 48/48 CSVs, 50 runs × 1000 ops; Windows power scheme `High performance` recorded (note: old prose saying 25/10 is stale). |
| 02 | Ubuntu | Main 30×1000 / 100×1 / 30×1, OpenSSL oracle 30×1000 / 100×1 / 30×1, `governor: performance`. |
| 02 | Windows | Main 30×1000 / 100×1 / 30×1 counts correct; only env metadata unresolved (see above). |
| 03 | Ubuntu | 100 MiB now 100 × 1 after the 2026-12-17 rerun; RSA/≤1 MiB 30 × 1000. (`BENCHMARKS.md` prose still says the old run used 30 — update the note.) |
| 04 | Ubuntu + Windows | 1280 rows each: 30×1000 / 100×1 / 30×1 for 4 algos × 2 I/O modes. See fairness caveat below. |
| 05 | Ubuntu | 30 × 1000 including 8 MiB after the 2026-12-17 rerun. |
| 06 | Ubuntu | 30 × 1000 including 8 MiB after the 2026-12-17 rerun (all 4 algos). |

## 4. Why governor / pinning is not in the logs

The logging gap is in the scripts, not in the CPU settings you applied. The
governor change itself is system-wide (`/sys/devices/system/cpu/cpu0/cpufreq/scaling_governor`)
and works for the benchmark, but only labs that explicitly read and print the
governor put it in `bench_environment.txt`:

| Lab | Script writes `governor:`? | Script pins CPU? / logs `pin_cpus:`? |
|---|---|---|
| 01 | Yes — reads `scaling_governor` and logs it | Yes (`taskset`), logs `pin_cpus` |
| 02 | Yes — reads and logs governor (main + AESNI) | Yes, logs `pin_cpus` |
| 03 | **No** — env block has no governor line | Yes (`PIN_CPU=0-3`), logs `pin_cpus` |
| 04 | **No** — env block has no governor line | **No** — `run_benchmarks.sh` never calls `taskset`; env has no `pin_cpus` |
| 05 | **No** — env block has no governor line | Yes (`PIN_CPU=0`), logs `pin_cpus` |
| 06 | **No** — env block has no governor line | Yes (`PIN_CPU=0`), logs `pin_cpus` |

So if you ran `sudo cpupower frequency-set -g performance` and pinned CPUs
for Labs 03–06, the runs used them, but `bench_environment.txt` for Labs 03–06
has no `governor:` field to prove it. Lab 04 additionally has no pinning at
all (documented limitation in `lab04/BENCHMARKS.md`).

Verification commands:

```bash
# governor currently applied? (should print performance)
cat /sys/devices/system/cpu/cpu0/cpufreq/scaling_governor

# what was logged for each lab?
for l in 01 02 03 04 05 06; do
  echo "== lab$l"
  grep -E "^(governor|pin_cpus|power_plan):" lab$l/output/ubuntu/benchmarks/bench_environment.txt 2>/dev/null
done
```

What was logged at audit time:

- Lab 01 Ubuntu: `governor: performance`, `pin_cpus: 0-3`
- Lab 02 Ubuntu: `governor: performance`, `pin_cpus: 0-3`
- Lab 03 Ubuntu: `pin_cpus: 0-3` (no governor line)
- Lab 04 Ubuntu: neither (no governor, no `pin_cpus`)
- Lab 05 Ubuntu: `pin_cpus: 0` (no governor line)
- Lab 06 Ubuntu: `pin_cpus: 0` (no governor line)

To make future logs prove the settings, each of `lab03`–`lab06` needs the
governor read in its env block, e.g.:

```bash
echo "governor: $(cat /sys/devices/system/cpu/cpu0/cpufreq/scaling_governor 2>/dev/null || echo unknown)"
```

and `lab04/scripts/run_benchmarks.sh` needs a `taskset` launcher (like
`lab03`/`lab05`/`lab06`) plus `pin_cpus:` in the env block. Until then, treat
the missing governor/pinning lines as a **metadata/proof gap**: rerun only if
the submission must show governor/pinning in the committed logs, or note the
governor and pinning in the report as unlogged manual setup.

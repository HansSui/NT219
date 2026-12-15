# Windows benchmark audit - measurement 2026-12-09, audit 2026-12-12

Input files:

| File | Rows | Bytes | SHA-256 |
|---|---:|---:|---|
| `bench_windows_msvc_ctr_1048576.csv` | 30 | 1615 | `6AEBACB10814834EB40565305038F944C45F6889C3C49CBFFBC665599A2EEE75` |
| `bench_windows_msvc_ctr_104857600.csv` | 100 | 5488 | `710D09BF7FA970A39DBE3CBC1D35B4934C6AEB3BC14143766D8F4E11162B5418` |
| `bench_windows_msvc_ctr_1073741824.csv` | 30 | 1812 | `5DE2BF0F75A74A55D1CF3603382E22CAEE9233F0669F2EC9B736EDF666FBEE17` |

## Validation

- Header matches `run,mode,size_bytes,ops,encrypt_us,decrypt_us,throughput_encrypt_MBps,throughput_decrypt_MBps`.
- `run` is sequential from 0 to N-1 for every file.
- Every row uses `mode=ctr` and one constant `size_bytes`/`ops` per file.
- No zero/negative latency or throughput values.
- No duplicate or missing rows in the recorded ranges.
- Statistical summary: `summary.csv`; robust summary: `summary_robust.csv`.
- Plots regenerated from these files for all three sizes under `graphs/`.

## Results

| Size | Runs | Enc mean | Enc median | Enc CV | Dec mean | Dec median | Dec CV | Enc MiB/s | Dec MiB/s | Stability |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| 1 MiB | 30 | 102720.535 us | 101360.905 us | 5.99% | 101773.084 us | 101308.655 us | 1.61% | 9.761 | 9.829 | ok |
| 100 MiB | 100 | 10039735.787 us | 10021747.300 us | 2.34% | 10046494.051 us | 10022406.400 us | 1.81% | 9.965 | 9.957 | ok |
| 1 GiB | 30 | 102755977.907 us | 102683081.050 us | 0.57% | 102978515.307 us | 102770009.100 us | 1.08% | 9.965 | 9.945 | ok |

All three configurations are marked `ok` by `summary_robust.csv`
(CV <= 0.25 and outlier percentage <= 5%).

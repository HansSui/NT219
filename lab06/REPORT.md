# BÁO CÁO LAB 6 — CHỮ KÝ VÀ CHỨNG CHỈ HẬU LƯỢNG TỬ (ML-DSA, ML-KEM)

**Học phần:** NT219 — An toàn thông tin  
**Bài thực hành:** Lab 6 — Post-Quantum Signatures & Certificates (ML-DSA, ML-KEM)  
**Sinh viên:** Nguyễn Công Tuấn  
**MSSV:** 25522012  
**Lớp:** NT219.R11.ANTT  
**Ngày hoàn thành:** 11/12/2026  
**Ngày cập nhật:** 19/12/2026  

> Báo cáo này được viết bằng tiếng Việt theo cùng cấu trúc thống nhất cho cả 6 lab. Toàn bộ số liệu hiệu năng lấy từ các tệp CSV trong `output/ubuntu/benchmarks/` (đo ngày 17/12/2026, GCC 15.2, CPU 0, OpenSSL 4.0.2) và `output/windows/benchmarks/` (MSVC, commit `0b5dfdc` ngày 19/12/2026); không có số liệu nào được tạo thủ công. Hai giới hạn trung thực được ghi nhận: (1) bộ KAT gồm 2 vector hồi quy tất định sinh bởi OpenSSL 4.0.2, chưa phải tệp NIST ACVP; (2) bản chạy Windows ngày 19/12/2026 chưa có `bench_environment.txt` (đã sửa `scripts/run_benchmarks.bat` để ghi cho các lần chạy sau).

---

## Mục lục

1. Tóm tắt điều hành
2. Mục tiêu và phạm vi
3. Thiết kế và cài đặt
4. Kiểm chứng tính đúng đắn
5. Phương pháp đo hiệu năng
6. Kết quả và so sánh hiệu năng
7. Phân tích bảo mật
8. Đối chiếu yêu cầu, rubric và tự chấm điểm
9. Bài học rút ra và kết luận
10. Tài liệu tham khảo
11. Phụ lục

---

## 1. Tóm tắt điều hành

Lab 6 yêu cầu xây dựng công cụ dòng lệnh `pqtool` hỗ trợ chữ ký hậu lượng tử **ML-DSA** (FIPS 204: bắt buộc ML-DSA-44, mở rộng ML-DSA-65 +5 điểm, hỗ trợ thêm ML-DSA-87), cơ chế đóng gói khóa **ML-KEM** (FIPS 203: bắt buộc ML-KEM-512, benchmark thêm ML-KEM-768, hỗ trợ thêm ML-KEM-1024), một mô hình chứng chỉ hậu lượng tử tối giản do ML-DSA ký, kiểm thử từ chối ngầm (implicit rejection) cho ML-KEM, batch verify/decaps, và đo hiệu năng trên bốn kích thước thông điệp (`1 KiB`, `16 KiB`, `1 MiB`, `8 MiB`).

Kết quả chính:

- **Cài đặt:** `pqtool` dùng C++17/CMake và provider chuẩn của OpenSSL (>= 3.5; chạy kiểm chứng trên OpenSSL 4.0.2 và 3.5.5). Đường mặc định dùng OpenSSL EVP; phần bonus **+15** (`--impl formula`) tự cài đặt FIPS 203 **ML-KEM-512/768/1024** từ các primitive đại số (NTT, Barrett, `SampleNTT`, CBD, compress/decompress, FO transform và implicit rejection hằng số thời gian).
- **Chứng chỉ hậu lượng tử (`pqcert`):** Định dạng JSON (`subject`, `public_key`, `issuer`, `signature`), ký trên biểu diễn chuẩn hóa có tiền tố độ dài `NT219-PQCERT-V1` (loại trừ trường `signature`), phát hiện mọi sửa đổi đối với chủ thể, khóa công khai hoặc issuer.
- **Tính đúng đắn:** KAT đạt **2/2** vector hồi quy tất định FIPS 204/203 (vector ML-KEM đối chiếu khớp từng byte cả EVP lẫn `--impl formula`); `ctest` đạt **7/7** (`mldsa`, `mlkem`, `pqcert`, `formula`, `negative`, `kat`, `cli`) trên Ubuntu GCC 15.2, Clang 21.1.8 (stdlib GCC 15) và ASan+UBSan, và đạt **6/6** trên Windows MSVC / MinGW GCC / MinGW Clang (bản chạy Windows trước khi thêm `formula`). Bài kiểm thử ML-KEM xác minh **từ chối ngầm**: sửa ciphertext không gây lỗi giả mà trả về bí mật chung giả ngẫu nhiên khác bí mật bên gửi (khớp từng byte giữa EVP và `formula`).
- **Hiệu năng Ubuntu (GCC 15.2, OpenSSL 4.0.2, 17/12/2026, CPU 0):** Đủ **720 dòng** dữ liệu (30×1.000 đến 8 MiB, keygen 30×1). ML-DSA-44 keygen **0,116 ms**, sign 1 KiB **0,642 ms**, verify 1 KiB **0,126 ms**; ML-DSA-65 chậm hơn tương ứng (**0,197 / 1,038 / 0,199 ms**). Ở 8 MiB, chi phí băm nội bộ chiếm ưu thế (**21,5–22,4 ms**). ML-KEM rất nhẹ và nhanh: ML-KEM-512 encaps **0,016 ms** (~61.859 ops/s), decaps **0,025 ms**; ML-KEM-768 encaps **0,021 ms**, decaps **0,032 ms**.
- **Hiệu năng Windows (MSVC, 19/12/2026):** Đủ **720 dòng** dữ liệu cùng ma trận 30×1.000 / 30×1. ML-DSA chậm hơn Ubuntu **1,19×–1,48×**; ML-KEM chậm hơn **2,00×–3,01×**. Riêng `mldsa-44 sign 8 MiB` có CV **28,0%** (median 27,230 ms, mean 30,403 ms).
- **So sánh với Lab 5 (số đo thực tế, khác phiên):** Tạo khóa ML-DSA-44 nhanh hơn RSA-PSS-3072 hơn **1.400×** (0,116 ms vs 163,593 ms), nhưng chữ ký ML-DSA-44 (2.420 B) lớn gấp **37,8×** ECDSA-P256 raw (64 B) và **6,3×** RSA-PSS-3072 (384 B).
- **Giới hạn:** KAT dùng vector hồi quy OpenSSL 4.0.2 (chưa phải NIST ACVP); private key và shared secret trên POSIX được khóa quyền **`0600`** (`util::writePrivateFile`, kiểm chứng trong `cli_test.sh`); peak RSS đo riêng đạt **17.500 KiB** (`mldsa-44`, buffer 8 MiB) và **9.476 KiB** (`mlkem-768`) tại `output/ubuntu/benchmarks/peak_rss_gcc.txt`; bản chạy benchmark Windows ngày 19/12/2026 thiếu `bench_environment.txt` và env log Ubuntu ngày 17/12 chưa ghi `governor:` (cả `.sh` và `.bat` đã sửa 19/12 để ghi đủ metadata, affinity, power plan và peak RSS); cài đặt `mlkem_formula` là C++ tham khảo (không vector hóa AVX2), hằng số thời gian theo thiết kế nhưng chưa kiểm chứng bằng `dudect`/ctgrind, và chưa chạy lại trên Windows.

---

## 2. Mục tiêu và phạm vi

### 2.1 Mục tiêu của Lab 6

Theo đề bài `docs/Lab6.txt` và blueprint `docs/blueprint/labs/lab6.md`:

1. Tạo cặp khóa hậu lượng tử ML-DSA (FIPS 204) và ML-KEM (FIPS 203) qua thư viện đã kiểm định.
2. Ký và xác minh chữ ký tách rời với ML-DSA-44 (bắt buộc) và ML-DSA-65 (+5 điểm).
3. Thực hiện encapsulation/decapsulation ML-KEM-512 (và ML-KEM-768) và kiểm chứng hành vi từ chối ngầm (implicit rejection).
4. Xây dựng chứng chỉ hậu lượng tử tối giản với dữ liệu đầu vào ký chuẩn hóa, phát hiện giả mạo.
5. Đo hiệu năng keygen/sign/verify (1 KiB, 16 KiB, 1 MiB, 8 MiB) và keygen/encaps/decaps; phân tích chi phí băm, kích thước chữ ký/ciphertext và so sánh với Lab 5.
6. Thảo luận IND-CCA2, biến đổi Fujisaki–Okamoto, vì sao không dùng ML-KEM để ký, chứng chỉ lai và lộ trình chuyển đổi PQ TLS.

### 2.2 Yêu cầu kỹ thuật và cách đáp ứng

| Yêu cầu | Cài đặt trong bài | Bằng chứng | Trạng thái |
|---|---|---|---|
| ML-DSA-44 (bắt buộc) | `src/pq.cpp` qua OpenSSL EVP | KAT, `test_mldsa`, `cli` | Đạt |
| ML-DSA-65 (+5 bonus) | `src/pq.cpp` (hỗ trợ cả ML-DSA-87) | `test_mldsa`, bench đầy đủ | Đạt |
| ML-KEM-512 (bắt buộc) | `src/pq.cpp` (hỗ trợ cả 768/1024) | KAT, `test_mlkem`, `cli` | Đạt |
| Implicit rejection test | So sánh bí mật chung, không kỳ vọng exit code lỗi | `test_mlkem` (14 assertions/4 cases) | Đạt |
| Định dạng khóa/chữ ký/CT | SPKI/PKCS#8 PEM/DER; sig raw/base64; CT raw | `src/pq.cpp`, `test_negative` | Đạt |
| Chứng chỉ PQ (`pqcert`) | JSON + chuẩn hóa `NT219-PQCERT-V1` length-prefixed | `src/pqcert.cpp`, `test_pqcert` | Đạt |
| Batch verify & batch decaps | `pqtool batch verify\|decaps --in list.tsv` | `tests/cli_test.sh`, `cli_test.cmake` | Đạt |
| Kiểm thử âm & fail-closed | Sai msg/sig/pub/ct/priv, encoding hỏng, giả mạo cert | `test_negative`, `cli` | Đạt |
| Benchmark 4 cỡ thông điệp | `pqtool bench` + `scripts/run_benchmarks.{sh,bat}` | CSV Ubuntu & Windows (720 dòng/nền tảng) | Đạt |
| Cross-platform Linux + Windows | CMake + script build/test/bench cả hai HĐH | `output/{ubuntu,windows}/test_results/` | Đạt |
| Bonus +15 ML-KEM mức công thức (FIPS 203) | `src/mlkem_formula.{hpp,cpp}` (`--impl formula`, `timing`) | `test_formula` (93/6), `kat`, `cli`, `output/ubuntu/bonus/` | Đạt |

### 2.3 Phạm vi và giới hạn của báo cáo

**Trong phạm vi:** CLI `pqtool`, thư viện `pqcore` (gồm đường `mlkem_formula` bonus +15), chứng chỉ giảng dạy `pqcert`, KAT hồi quy 2 vector, CTest 7 suite trên Ubuntu (6 suite trên bản Windows cũ), benchmark Ubuntu GCC và Windows MSVC, bằng chứng bonus (`output/ubuntu/bonus/`), so sánh với Lab 5, và phân tích bảo mật.

**Ngoài phạm vi:** Cài đặt lại ML-DSA mức công thức, tối ưu SIMD/AVX2, kiểm chứng kênh kề bằng `dudect`/ctgrind, chuẩn X.509/PKIX thực thụ với chuỗi tin cậy/CRL/OCSP (chứng chỉ ở đây là định dạng JSON phục vụ giảng dạy), và phong bì mã hóa lai AES (đã làm ở Lab 3).

---

## 3. Thiết kế và cài đặt

### 3.1 Kiến trúc mã nguồn

```text
lab06/
  CMakeLists.txt           build lib pqcore, CLI pqtool, 4 unit tests, KAT, CLI test
  src/
    pq.{hpp,cpp}           OpenSSL EVP wrapper cho ML-DSA-44/65/87 & ML-KEM-512/768/1024 + raw key helpers
    mlkem_formula.{hpp,cpp} cài đặt tham khảo FIPS 203 ML-KEM-512/768/1024 (+15 bonus, --impl formula)
    pqcert.{hpp,cpp}       định dạng chứng chỉ JSON và canonical input NT219-PQCERT-V1
    minijson.hpp           parser JSON tối giản
    util.hpp               hex/base64 strict, file I/O nhị phân, quyền 0600, kiểm tra lỗi
    main.cpp               CLI parsing, --impl formula, timing, batch verify/decaps, bench harness, KAT runner
  kat/pq_vectors.json      2 vector hồi quy tất định (ML-DSA-44, ML-KEM-512)
  tests/                   Catch2 (catch.hpp), test_{mldsa,mlkem,pqcert,formula,negative}.cpp, cli_test.{sh,cmake}
  scripts/                 build_{linux.sh,windows.bat}, run_benchmarks.{sh,bat}, run_bonus.sh, summarize_bench.py, plot_bench.py
  output/{ubuntu,windows}/ test_results/, benchmarks/, ubuntu/bonus/
```

### 3.2 Đóng gói ML-DSA và ML-KEM trên OpenSSL EVP

- Thuật toán được nạp theo tên từ default provider của OpenSSL >= 3.5 (`ML-DSA-44`, `ML-DSA-65`, `ML-DSA-87`, `ML-KEM-512`, `ML-KEM-768`, `ML-KEM-1024`).
- Tạo khóa và đóng gói khóa dùng CSPRNG nội bộ của OpenSSL; tùy chọn seed tất định / `ikme` chỉ mở cho đường chạy KAT.
- Mọi khóa đọc từ đĩa đều kiểm tra loại bằng `EVP_PKEY_is_a` đối chiếu thuật toán được yêu cầu; thao tác ký/decaps bắt buộc có khóa riêng.
- Fail-closed: khóa hỏng, sai thuật toán, ciphertext cắt ngắn hoặc chữ ký không hợp lệ đều thoát khác 0 và không ghi tệp đầu ra dở dang.

### 3.3 Định dạng khóa, chữ ký và ciphertext

| Thành phần | Định dạng hỗ trợ | Kích thước chuẩn |
|---|---|---|
| Khóa ML-DSA / ML-KEM | PEM hoặc DER (`SubjectPublicKeyInfo` / `PKCS#8`) | Theo định nghĩa OpenSSL cho FIPS 204/203 |
| Chữ ký ML-DSA-44 / 65 / 87 | raw (mặc định) hoặc base64 | 2.420 B / 3.309 B / 4.627 B |
| Ciphertext ML-KEM-512 / 768 / 1024 | raw binary | 768 B / 1.088 B / 1.568 B |
| Bí mật chung ML-KEM | raw binary | 32 B |

### 3.4 Chứng chỉ hậu lượng tử tối giản (`pqcert`)

Chứng chỉ là tệp JSON gồm bốn trường: `subject`, `public_key` (base64 của DER SPKI), `issuer`, và `signature` (base64 của chữ ký ML-DSA). Thay vì ký trực tiếp chuỗi JSON (dễ bị lỗi thứ tự khóa hoặc khoảng trắng), `pqcert` ký trên biểu diễn chuẩn hóa có tiền tố độ dài:

```text
NT219-PQCERT-V1\n
<len(subject)>:<subject>\n
<len(public_key DER)>:<public_key DER>\n
<len(issuer)>:<issuer>\n
```

Trường `signature` luôn được loại khỏi dữ liệu đầu vào ký. Bất kỳ sửa đổi nào trên `subject`, `public_key` hay `issuer` đều khiến `pqtool cert verify` thất bại.

### 3.5 CLI và thao tác theo lô (Batch)

- `pqtool keygen --algo ALGO --pub FILE --priv FILE [--format pem|der]`
- `pqtool sign --algo mldsa-44|65|87 --in FILE | --text STR --priv FILE --out FILE [--encode raw|base64]`
- `pqtool verify --algo mldsa-44|65|87 --in FILE | --text STR --sig FILE --pub FILE [--decode raw|base64]`
- `pqtool encaps --algo mlkem-512|768|1024 --pub FILE --ct FILE --ss FILE`
- `pqtool decaps --algo mlkem-512|768|1024 --priv FILE --ct FILE --ss FILE`
- `pqtool cert sign --algo mldsa-44|65|87 --ca-priv FILE --subject STR --subject-pub FILE --issuer STR --out cert.json`
- `pqtool cert verify --algo mldsa-44|65|87 --ca-pub FILE --cert cert.json`
- `pqtool batch verify|decaps --algo ALGO --pub|--priv FILE --in list.tsv` (mỗi dòng `path1<TAB>path2`, in `passed/total`).

---

## 4. Kiểm chứng tính đúng đắn

### 4.1 Known Answer Tests (KAT)

`kat/pq_vectors.json` lưu 2 vector hồi quy tất định:
1. `ML-DSA-44` — sinh khóa từ seed 32 B, ký tất định, so khớp byte-for-byte.
2. `ML-KEM-512` — sinh khóa từ seed và đóng gói từ entropy `ikme`, so khớp byte-for-byte ciphertext và shared secret.

> `shortcut:` Hai vector này do OpenSSL 4.0.2 sinh để kiểm tra hồi quy, chưa phải vector chính thức từ bộ NIST ACVP; hướng nâng cấp là nạp trực tiếp tệp prompt/expected của NIST ACVP.

Kết quả chạy trực tiếp ngày 19/12/2026 trên `lab06/build/ubuntu-gcc/pqtool` (OpenSSL 4.0.2): **2/2 KAT vectors passed**.

### 4.2 Kiểm thử đơn vị và tích hợp (CTest)

Số assertion trích từ log Catch2 trong `output/windows/test_results/ctest_msvc.txt`:

| Suite | Assertions / Test cases | Nội dung chính |
|---|---:|---|
| `mldsa` | 13 / 4 | Keygen/sign/verify ML-DSA-44/65, round-trip raw/base64 |
| `mlkem` | 14 / 4 | Encaps/decaps ML-KEM-512/768, **implicit rejection** (sửa CT trả bí mật khác, không so exit code) |
| `pqcert` | 11 / 3 | Ký, xác minh `NT219-PQCERT-V1`, phát hiện sửa subject/issuer/public_key |
| `formula` | 93 / 6 | `barrettReduce` toàn bộ `[0, 2^24)`, NTT/invNTT, khớp OpenSSL từng byte (512/768/1024), implicit rejection, test âm, `fromRawPrivate` (Ubuntu) |
| `negative` | 15 / 5 | Sai thông điệp/chữ ký/khóa công khai, sai thuật toán, CT cắt ngắn, encoding sai |
| `kat` | 2 vector | `pqtool --kat kat/pq_vectors.json` (vector ML-KEM kiểm chéo cả `formula`) |
| `cli` | script | CLI end-to-end, `cert`, `batch verify`, `batch decaps`, vòng lặp `--impl formula` & từ chối `sign --impl formula` |

### 4.3 Kết quả đa nền tảng

| Nền tảng / Compiler | OpenSSL | KAT | CTest | Bằng chứng |
|---|---|---|---|---|
| Ubuntu GCC 15.2 (19/12/2026) | 4.0.2 (`libcrypto.so.4`) | 2/2 | 7/7 | `output/ubuntu/bonus/ctest_formula.txt`, `kat_formula.txt` |
| Ubuntu Clang 21.1.8 (stdlib GCC 15, 19/12/2026) | 4.0.2 (`libcrypto.so.4`) | 2/2 | 7/7 | Chạy xác minh trong phiên bonus 19/12/2026 |
| Ubuntu ASan + UBSan (GCC 15.2, 19/12/2026) | 4.0.2 (`libcrypto.so.4`) | 2/2 | 7/7 | Không lỗi sanitizer trong phiên bonus 19/12/2026 |
| Windows MSVC 19.51 | 4.0.x | 2/2 | 6/6 | `output/windows/test_results/ctest_msvc.txt` (trước khi thêm `formula`) |
| Windows MinGW GCC | 4.0.x | 2/2 | 6/6 | `output/windows/test_results/ctest_gcc.txt` (trước khi thêm `formula`) |
| Windows MinGW Clang | 4.0.x | 2/2 | 6/6 | `output/windows/test_results/ctest_clang.txt` (trước khi thêm `formula`) |

> Ghi chú kỹ thuật: `lab06/scripts/build_linux.sh` đã được bổ sung tự động xóa `CMakeCache.txt` cũ khi đường dẫn `libcrypto.so` không còn tồn tại; `lab06/scripts/run_benchmarks.bat` đã được bổ sung ghi `bench_environment.txt` cho các lần chạy sau.

---

## 5. Phương pháp đo hiệu năng

### 5.1 Mô hình đo và thống kê

`pqtool bench` đo bằng `std::chrono::steady_clock` trên 1 luồng, warm-up 1,0 s trước mỗi tổ hợp. Schema CSV thô: `algo,operation,size_bytes,run,ops,elapsed_ms,ops_per_sec`. `scripts/summarize_bench.py` xuất `mean`, `median`, `sd`, `CI95` (`1,96 * sd / sqrt(n)`) và `CV = sd / mean`. Không loại outlier.

### 5.2 Ma trận đo

| Thuật toán | Phép đo | Kích thước thông điệp | Runs × Ops/run |
|---|---|---|---|
| `mldsa-44`, `mldsa-65` | keygen | — | 30 × 1 |
| `mldsa-44`, `mldsa-65` | sign, verify | 1 KiB, 16 KiB, 1 MiB, 8 MiB | 30 × 1.000 |
| `mlkem-512`, `mlkem-768` | keygen | — | 30 × 1 |
| `mlkem-512`, `mlkem-768` | encaps, decaps | `0` (không phụ thuộc payload) | 30 × 1.000 |

Tổng số dòng mỗi nền tảng: **720 dòng** (270 × 2 cho ML-DSA + 90 × 2 cho ML-KEM).

### 5.3 Môi trường đo

| Thông số | Ubuntu (GCC) | Windows (MSVC) |
|---|---|---|
| Ngày đo | 17/12/2026 | Commit `0b5dfdc` (19/12/2026) |
| CPU | Intel Core i5-1135G7 @ 2.40 GHz (8 logical CPUs) | Host Windows (thiếu env log) |
| OS / Kernel | Linux 7.0.0-48-generic x86_64 | Windows (thiếu env log) |
| Compiler / OpenSSL | GCC 15.2.0, Release, OpenSSL 4.0.2 (`libcrypto.so.4`) | MSVC Release, OpenSSL 4.0.x |
| Pinning / Governor | `taskset -c 0` (chưa ghi dòng `governor:`) | `run_benchmarks.bat` cũ chưa đặt affinity/power plan và chưa ghi `bench_environment.txt` |
| Runs / Ops | keygen 30×1; ≤ 8 MiB 30×1.000; warmup 1,0 s | keygen 30×1; ≤ 8 MiB 30×1.000; warmup 1,0 s |

> Lưu ý: Vì bản chạy Windows ngày 19/12/2026 thiếu `bench_environment.txt` và chưa kiểm soát affinity/power plan, mọi so sánh Windows vs Ubuntu chỉ mang tính quan sát, không phải thí nghiệm nhân quả tách riêng hệ điều hành.

### 5.4 Cách tái lập

```bash
# Ubuntu
cd lab06
scripts/build_linux.sh gcc
PIN_CPU=0 RUNS=30 RUNS_KEYGEN=30 OPS=1000 WARMUP=1.0 scripts/run_benchmarks.sh gcc

# Windows (x64 Native Tools Command Prompt)
cd lab06
scripts\build_windows.bat msvc
scripts\run_benchmarks.bat msvc
```

---

## 6. Kết quả và so sánh hiệu năng

### 6.1 Kết quả ML-DSA (Ubuntu GCC & Windows MSVC)

| Thuật toán | Phép | Cỡ | Ubu mean (ms) | Ubu ops/s | Ubu CV | Win mean (ms) | Win ops/s | Win CV | Win / Ubu |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| mldsa-44 | keygen | — | 0,1158 | 8.672 | 6,8% | 0,1682 | 5.975 | 8,0% | 1,45× |
| mldsa-44 | sign | 1 KiB | 0,6425 | 1.559 | 3,8% | 0,8209 | 1.224 | 7,0% | 1,28× |
| mldsa-44 | sign | 16 KiB | 0,6918 | 1.449 | 4,9% | 0,9782 | 1.043 | 14,8% | 1,41× |
| mldsa-44 | sign | 1 MiB | 3,0863 | 324,1 | 1,8% | 4,2254 | 239,6 | 12,2% | 1,37× |
| mldsa-44 | sign | 8 MiB | 21,4842 | 46,6 | 3,7% | 30,4031 | 34,4 | **28,0%** | 1,42× |
| mldsa-44 | verify | 1 KiB | 0,1262 | 7.927 | 2,1% | 0,1544 | 6.486 | 4,2% | 1,22× |
| mldsa-44 | verify | 16 KiB | 0,1733 | 5.804 | 8,9% | 0,2572 | 4.007 | 20,8% | 1,48× |
| mldsa-44 | verify | 1 MiB | 2,7172 | 369,1 | 5,6% | 3,4682 | 290,9 | 10,5% | 1,28× |
| mldsa-44 | verify | 8 MiB | 20,8216 | 48,1 | 5,0% | 27,3123 | 36,7 | 5,5% | 1,31× |
| mldsa-65 | keygen | — | 0,1973 | 5.072 | 2,9% | 0,2558 | 3.912 | 2,5% | 1,30× |
| mldsa-65 | sign | 1 KiB | 1,0377 | 967,0 | 6,2% | 1,2834 | 782,1 | 6,4% | 1,24× |
| mldsa-65 | sign | 16 KiB | 1,1087 | 907,8 | 8,7% | 1,3189 | 760,7 | 6,0% | 1,19× |
| mldsa-65 | sign | 1 MiB | 3,7487 | 267,2 | 4,2% | 4,6692 | 216,1 | 10,3% | 1,25× |
| mldsa-65 | sign | 8 MiB | 22,3900 | 44,7 | 4,0% | 28,0097 | 35,8 | 4,9% | 1,25× |
| mldsa-65 | verify | 1 KiB | 0,1993 | 5.039 | 7,4% | 0,2501 | 4.022 | 8,0% | 1,25× |
| mldsa-65 | verify | 16 KiB | 0,2459 | 4.097 | 9,9% | 0,2939 | 3.467 | 17,6% | 1,20× |
| mldsa-65 | verify | 1 MiB | 2,6604 | 376,0 | 2,0% | 3,5537 | 283,3 | 8,8% | 1,34× |
| mldsa-65 | verify | 8 MiB | 19,9191 | 50,2 | 1,0% | 27,7692 | 36,1 | 6,2% | 1,39× |

### 6.2 Kết quả ML-KEM (Ubuntu GCC & Windows MSVC)

| Thuật toán | Phép | Ubu mean (ms) | Ubu ops/s | Ubu CV | Win mean (ms) | Win ops/s | Win CV | Win / Ubu |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| mlkem-512 | keygen | 0,0252 | 39.801 | 5,0% | 0,0596 | 16.904 | 8,7% | 2,37× |
| mlkem-512 | encaps | 0,0162 | 61.859 | 4,5% | 0,0435 | 23.309 | 12,1% | 2,68× |
| mlkem-512 | decaps | 0,0245 | 40.901 | 5,2% | 0,0600 | 16.665 | 1,4% | 2,45× |
| mlkem-768 | keygen | 0,0429 | 23.581 | 11,9% | 0,0856 | 11.721 | 6,4% | 2,00× |
| mlkem-768 | encaps | 0,0213 | 47.109 | 5,1% | 0,0640 | 15.682 | 6,0% | 3,01× |
| mlkem-768 | decaps | 0,0323 | 30.972 | 3,3% | 0,0887 | 11.327 | 6,6% | 2,74× |

### 6.3 Phân tích kỹ thuật

- **Chi phí băm chiếm ưu thế tại 1–8 MiB:** ML-DSA dùng SHAKE256 nội bộ (Keccak-f[1600], không có tập lệnh tăng tốc phần cứng tương đương SHA-NI trên i5-1135G7). Do đó tại 8 MiB, cả ML-DSA-44 lẫn ML-DSA-65 đều mất ~20–22 ms trên Ubuntu (sign và verify gần như bằng nhau), khiến chênh lệch giữa Level 2 và Level 3 biến mất ở thông điệp lớn.
- **Sign chậm hơn Verify ở kích thước nhỏ:** Ở 1 KiB, ML-DSA-44 sign (0,642 ms) chậm hơn verify (0,126 ms) **5,1×** vì signing phải chạy vòng lặp lấy mẫu từ chối (rejection sampling), còn verification chỉ tính một lần kiểm tra phương trình lattice.
- **ML-KEM rất nhanh và nhỏ gọn:** Encaps/decaps chỉ tốn vài chục micro-giây (16–32 µs trên Ubuntu), nhanh gấp hàng chục lần so với RSA-3072 ở Lab 3 (decaps 1.298 µs!). Tỉ lệ Windows/Ubuntu cao hơn ở ML-KEM (2,0–3,0×) một phần do phép đo rất ngắn nên chi phí nền OS/lời gọi EVP chiếm tỉ trọng lớn hơn.
- **Kích thước dữ liệu & bộ nhớ:** Chữ ký ML-DSA-44/65 là 2.420 B / 3.309 B; ciphertext ML-KEM-512/768 là 768 B / 1.088 B. Cần cân nhắc MTU gói tin khi dùng trong TLS/chứng chỉ. Harness giữ một buffer thông điệp tối đa 8 MiB trong RAM (chưa đo riêng peak RSS).

Bộ biểu đồ so sánh đa nền tảng (dữ liệu tổng hợp tại `output/compare/cross_platform_summary.csv`, sinh bằng `python3 scripts/plot_crossplatform.py`):

![Hình 6.1 — Windows vs Ubuntu: throughput ML-DSA tại 1 MiB](output/compare/graph/cross_throughput_by_algo_1MB.png)

![Hình 6.2 — Windows vs Ubuntu: keygen ML-DSA và các phép ML-KEM](output/compare/graph/cross_mlkem_and_keygen.png)

![Hình 6.3 — Windows vs Ubuntu: độ trễ ML-DSA theo kích thước thông điệp](output/compare/graph/cross_latency_vs_size.png)

![Hình 6.4 — Windows vs Ubuntu: heatmap tỉ lệ độ trễ ML-DSA](output/compare/graph/heatmap_latency_ratio_windows_vs_ubuntu.png)

### 6.4 So sánh thực tế với Lab 5 (ECDSA, RSA-PSS)

Trên cùng CPU Ubuntu (hai phiên riêng ngày 17/12/2026):

| Tiêu chí | ECDSA-P256 | RSA-PSS-3072 | ML-DSA-44 | ML-DSA-65 |
|---|---:|---:|---:|---:|
| Mức an toàn cổ điển / NIST | ~128-bit (L1) | ~128-bit | L2 (~128-bit PQ) | L3 (~192-bit PQ) |
| Keygen mean (ms) | 0,014 | 163,593 | 0,116 | 0,197 |
| Sign 1 KiB mean (ms) | 0,023 | 0,752 | 0,642 | 1,038 |
| Verify 1 KiB mean (ms) | 0,059 | 0,037 | 0,126 | 0,199 |
| Sign 8 MiB mean (ms) | 4,927 | 6,054 | 21,484 | 22,390 |
| Kích thước chữ ký | 64 B (raw) | 384 B | 2.420 B | 3.309 B |

So với chữ ký cổ điển, ML-DSA đạt ưu thế vượt trội về tốc độ keygen so với RSA-3072 (>1.400×), tương đương RSA về tốc độ ký thông điệp ngắn, nhưng trả giá bằng kích thước chữ ký lớn (2,4–3,3 KiB) và tốc độ băm SHAKE256 chậm hơn SHA-256 (~4× tại 8 MiB).

---

## 7. Phân tích bảo mật

### 7.1 Kích thước chữ ký, signing tất định và rejection sampling

- **Trade-off kích thước / an toàn:** ML-DSA-44 (2.420 B) → ML-DSA-65 (3.309 B) → ML-DSA-87 (4.627 B) tăng kích thước tuyến tính với tham số ma trận lattice `(k, l)` để nâng mức an toàn từ NIST Level 2 lên 3 và 5.
- **Không gặp lỗi tái sử dụng nonce kiểu ECDSA:** FIPS 204 suy diễn ngẫu nhiên từng chữ ký từ khóa riêng và thông điệp (chế độ deterministic) hoặc pha thêm entropy tươi (chế độ hedged mặc định trong ứng dụng thật để chống side-channel).
- **Rejection sampling:** khi ký, ML-DSA bỏ các chữ ký ứng viên nằm gần biên (có thể làm lộ phân bố của khóa bí mật `s_1, s_2`) và thử lại. Vì số lần thử phụ thuộc dữ liệu bí mật, thời gian ký ML-DSA không hằng số theo số vòng lặp, đòi hỏi che giấu thông tin rò rỉ trong cài đặt thực tế.

### 7.2 ML-KEM: IND-CCA2, biến đổi Fujisaki–Okamoto và từ chối ngầm

ML-KEM được xây dựng từ một sơ đồ PKE an toàn IND-CPA cộng biến đổi **Fujisaki–Okamoto (FO)** để đạt an toàn **IND-CCA2**. Khi `decaps` nhận một ciphertext bị sửa đổi:
- Nó tái mã hóa bản rõ giải mã được để kiểm chứng khớp với ciphertext gốc.
- Nếu không khớp, **từ chối ngầm (implicit rejection)** trả về một khóa giả ngẫu nhiên `KDF(z || ct)` (với `z` bí mật) thay vì báo lỗi. Điều này chặn tấn công chosen-ciphertext dựa trên oracle giải mã lỗi.
- **Hệ quả cho lập trình viên:** không bao giờ giả định `decaps` trả exit code lỗi khi ciphertext bị sửa; giao thức bắt buộc phải dùng shared secret để xác thực transcript (ví dụ HMAC/AEAD ở TLS).

### 7.3 So sánh kích thước ciphertext, vì sao ML-KEM không ký, và lộ trình PQ TLS

- **Ciphertext size:** ML-KEM-512 (768 B) và ML-KEM-768 (1.088 B) lớn hơn bản mã RSA-2048 (256 B) và public share ECDH X25519 (32 B), nhưng vẫn nhỏ hơn nhiều chữ ký ML-DSA và rất nhanh khi giải mã.
- **Vì sao ML-KEM không dùng để ký:** KEM chỉ thiết lập bí mật chung giữa bên có khóa công khai (tạo ngẫu nhiên) và bên có khóa riêng (giải bọc). Bất kỳ ai có khóa công khai đều tạo được ciphertext hợp lệ — không tồn tại ràng buộc không thể chối bỏ (unforgeability) gắn với thông điệp do chủ khóa riêng chứng thực.
- **Chứng chỉ lai và di chuyển sang PQ TLS:** Trong giai đoạn chuyển tiếp, ngành công nghiệp kết hợp cổ điển + hậu lượng tử (ví dụ **X25519MLKEM768** cho trao đổi khóa TLS 1.3 và **chứng chỉ lai ECDSA + ML-DSA**) để bảo đảm an toàn chừng nào *ít nhất một* trong hai họ thuật toán chưa bị phá vỡ.

### 7.4 Rủi ro kênh kề (Side-channel) và bonus +15 (`mlkem_formula`)

Các cài đặt lattice dùng biến đổi NTT và giảm modulo phải tránh hoàn toàn nhánh rẽ và truy cập bảng phụ thuộc bí mật. Đường mặc định của `pqtool` vẫn dùng provider OpenSSL đã được kiểm định; song song đó, phần bonus **+15** (`src/mlkem_formula.{hpp,cpp}`, cờ `--impl formula`) cài đặt đầy đủ **FIPS 203 ML-KEM-512/768/1024** từ các primitive đại số:

- **Số học & lấy mẫu:** NTT/invNTT (Alg. 9/10), `multiplyNtts`, giảm Barrett (`barrettReduce`, kiểm thử vét cạn $2^{24}$ đầu vào), `SampleNTT` dùng `EVP_DigestSqueeze` (SHAKE128; chỉ rẽ nhánh trên seed công khai `rho`), CBD, `Compress_d` không nhánh bằng phép chia Barrett chính xác, và `ByteEncode_d`/`ByteDecode_d`.
- **Kiểm chứng khớp từng byte:** với cùng `seed = d || z` và `ikme = m`, khóa công khai/khóa bí mật (`ek`/`dk`), bản mã, bí mật chung và kết quả implicit rejection đều khớp từng byte với OpenSSL trên cả ba bộ tham số (`test_formula`: 93 assertions / 6 cases).
- **Bảo vệ kênh kề & đo timing xen kẽ:** `decapsulate` so sánh `c` và `c'` bằng OR tích lũy và chọn mặt nạ không nhánh, xóa bộ đệm bí mật bằng `OPENSSL_cleanse`. Đo xen kẽ `pqtool timing` (`30 × 1.000`, `mlkem-512`, `output/ubuntu/bonus/timing_summary.txt`) dưới `governor: powersave`, `load_average: 8.05, 10.14, 8.44`:

| Cài đặt | Valid mean (ms) | Invalid mean (ms) | Rel diff | Welch `t` |
|---|---:|---:|---:|---:|
| OpenSSL EVP | 0,097191 | 0,097189 | -0,001% | -0,003 |
| Formula (`--impl formula`) | 0,265170 | 0,266151 | +0,370% | +0,990 |

Cả hai đều có $|t| < 4{,}5$ (không phát hiện rò rỉ thời gian ở cỡ mẫu này theo quy ước `dudect`). So sánh cùng phiên (`30 × 1.000`, keygen `30 × 1`): `formula` chậm hơn OpenSSL EVP **1,55–1,68×** (keygen), **3,04–3,72×** (encaps) và **2,73–3,64×** (decaps) trên 512/768/1024 — hợp lý vì `mlkem_formula` là C++ tham khảo không vector hóa AVX2.

---

## 8. Đối chiếu yêu cầu, rubric và tự chấm điểm

### 8.1 Rubric của Lab 6

| Thành phần | Điểm tối đa | Tự chấm | Căn cứ |
|---|---:|---:|---|
| Correct ML-DSA sign/verify | 25 | 25 | ML-DSA-44/65 qua OpenSSL EVP, KAT, `test_mldsa` |
| Correct ML-KEM encaps/decaps | 20 | 20 | ML-KEM-512/768, implicit rejection verified (`test_mlkem`) |
| Robust key handling & formats | 15 | 15 | SPKI/PKCS#8 PEM/DER, raw/base64, check `EVP_PKEY_is_a` |
| Certificate implementation | 10 | 10 | JSON + `NT219-PQCERT-V1` length-prefixed, `test_pqcert` |
| Negative tests & UX | 10 | 10 | `negative` (15/5), `batch`, `cli`, fail-closed |
| Performance study & analysis | 15 | 14 | Đủ 720 dòng/HĐH (30×1.000 đến 8 MiB), so sánh Lab 5; trừ 1 do thiếu env log Windows & governor Ubuntu |
| Cross-platform build & docs | 5 | 5 | Ubuntu GCC/Clang/ASan 7/7 + Windows MSVC/MinGW GCC/Clang 6/6 (pre-bonus) + 2/2 |
| Report quality | 10 | 10 | Báo cáo 11 mục đầy đủ số liệu & phân tích bảo mật |
| **Cộng phần bắt buộc** | **100** | **99** | (Chú ý tổng trọng số đề gốc liệt kê 110; tự quy đổi theo 100 điểm core) |
| Bonus: ML-DSA-65 | +5 | +5 | Đầy đủ keygen/sign/verify và benchmark |
| Bonus: formula-level ML-KEM (FIPS 203) | +15 | +15 | `src/mlkem_formula.{hpp,cpp}`, `--impl formula`, `test_formula` (93/6), timing Welch `t` (tính **một lần**, không cộng đúp) |

### 8.2 Checklist nộp bài

- [x] Mã nguồn C++17 + `CMakeLists.txt` độc lập, build ngoài source.
- [x] `README.md` và `BENCHMARKS.md` đầy đủ phụ thuộc, build, CLI, giới hạn.
- [x] KAT 2/2 (`kat/pq_vectors.json`), CTest 7/7 trên Ubuntu (`mldsa`, `mlkem`, `pqcert`, `formula`, `negative`, `kat`, `cli`) và 6/6 trên bản Windows trước bonus.
- [x] Bonus +15 ML-KEM mức công thức (`src/mlkem_formula.{hpp,cpp}`, `--impl formula`, `timing`, `output/ubuntu/bonus/`).
- [x] Chứng chỉ PQ `NT219-PQCERT-V1` + kiểm thử giả mạo + batch ops.
- [x] Benchmark Ubuntu (17/12/2026) và Windows (19/12/2026), đủ 30×1.000 đến 8 MiB + đồ thị.
- [x] Báo cáo `REPORT.md` đầy đủ 11 mục và so sánh thực tế với Lab 5.
- [ ] Thêm vector NIST ACVP chính thức & env log cho bản chạy Windows mới.
- [ ] Xuất PDF/DOCX và gói ZIP nộp bài.

---

## 9. Bài học rút ra và kết luận

### 9.1 Bài học kỹ thuật

1. **Từ chối ngầm thay đổi cách viết test:** Kiểm thử ML-KEM không thể kiểm tra `exit != 0` khi sửa ciphertext; phải so sánh trực tiếp bí mật chung thu được.
2. **Định dạng ký chứng chỉ phải chuẩn hóa:** Tiền tố độ dài `NT219-PQCERT-V1` tránh mọi rủi ro nhập nhằng serialization JSON (thứ tự khóa, whitespace, escape).
3. **SHAKE256 chi phối tốc độ ML-DSA với payload lớn:** Trên x86 không có phần cứng tăng tốc Keccak, ML-DSA mất ~20–22 ms cho 8 MiB bất kể cấp độ bảo mật 44 hay 65.
4. **Cần ghi đủ metadata ngay trong script benchmark:** Thiếu `bench_environment.txt` ở bản Windows ngày 19/12/2026 khiến so sánh Windows/Ubuntu phải gắn thêm cảnh báo phương pháp luận; đã sửa script để các lần chạy sau tự động lưu.

### 9.2 Bài học bảo mật

- Khác với RSA/ECDSA, PQC hiện đại được thiết kế tránh bẫy nonce yếu và hỗ trợ chuyển đổi lai (hybrid) trong TLS.
- Chỉ dựa vào provider đã được kiểm định (OpenSSL >= 3.5) thay vì tự triển khai primitive lattice cho mục đích thật.

### 9.3 Kết luận

`pqtool` đáp ứng đầy đủ các yêu cầu bắt buộc của Lab 6 cùng phần mở rộng ML-DSA-65 (+5) và bonus **+15** ML-KEM mức công thức (`--impl formula`, FIPS 203 ML-KEM-512/768/1024 khớp OpenSSL từng byte), vượt qua CTest **7/7** và KAT **2/2** trên Ubuntu (GCC, Clang, ASan+UBSan) và **6/6** / **2/2** trên bản chạy Windows trước bonus. Dữ liệu hiệu năng 720 dòng/nền tảng minh họa rõ tốc độ vượt trội của ML-KEM so với RSA-3072, chi phí băm SHAKE256 ở thông điệp lớn, và sự đánh đổi giữa kích thước chữ ký với an toàn hậu lượng tử so với Lab 5.

---

## 10. Tài liệu tham khảo

1. NIST, *FIPS 204 — Module-Lattice-Based Digital Signature Standard (ML-DSA)*, 2024.
2. NIST, *FIPS 203 — Module-Lattice-Based Key-Encapsulation Mechanism Standard (ML-KEM)*, 2024.
3. NIST, *FIPS 202 — SHA-3 Standard (SHAKE128/256)*, 2015.
4. OpenSSL 3.5/4.0 documentation — EVP ML-DSA / ML-KEM provider interfaces.
5. IETF Draft, *Hybrid key exchange in TLS 1.3 (X25519MLKEM768)*.
6. Catch2 v2.13.10 documentation.
7. Đề bài Lab 6 (`docs/Lab6.txt`) và blueprint (`docs/blueprint/labs/lab6.md`).

---

## 11. Phụ lục

### Phụ lục A — Bảng thống kê hiệu năng đầy đủ (Ubuntu GCC & Windows MSVC)

| Thuật toán | Phép | Cỡ | Ubu median (ms) | Ubu CI95 (ms) | Win median (ms) | Win CI95 (ms) |
|---|---|---:|---:|---:|---:|---:|
| mldsa-44 | keygen | 0 | 0,1168 | 0,0028 | 0,1635 | 0,0048 |
| mldsa-44 | sign | 1 KiB | 0,6373 | 0,0088 | 0,8009 | 0,0204 |
| mldsa-44 | sign | 16 KiB | 0,6809 | 0,0121 | 0,9688 | 0,0520 |
| mldsa-44 | sign | 1 MiB | 3,0794 | 0,0201 | 4,1056 | 0,1847 |
| mldsa-44 | sign | 8 MiB | 21,3635 | 0,2854 | 27,2303 | 3,0416 |
| mldsa-44 | verify | 1 KiB | 0,1255 | 0,0009 | 0,1524 | 0,0023 |
| mldsa-44 | verify | 16 KiB | 0,1686 | 0,0055 | 0,2466 | 0,0191 |
| mldsa-44 | verify | 1 MiB | 2,6772 | 0,0545 | 3,3392 | 0,1306 |
| mldsa-44 | verify | 8 MiB | 20,9802 | 0,3735 | 26,6738 | 0,5329 |
| mldsa-65 | keygen | 0 | 0,1964 | 0,0021 | 0,2543 | 0,0023 |
| mldsa-65 | sign | 1 KiB | 1,0193 | 0,0230 | 1,2502 | 0,0293 |
| mldsa-65 | sign | 16 KiB | 1,0794 | 0,0344 | 1,2946 | 0,0285 |
| mldsa-65 | sign | 1 MiB | 3,7010 | 0,0562 | 4,5330 | 0,1725 |
| mldsa-65 | sign | 8 MiB | 22,4190 | 0,3188 | 27,3883 | 0,4935 |
| mldsa-65 | verify | 1 KiB | 0,1945 | 0,0053 | 0,2428 | 0,0071 |
| mldsa-65 | verify | 16 KiB | 0,2378 | 0,0087 | 0,2771 | 0,0185 |
| mldsa-65 | verify | 1 MiB | 2,6449 | 0,0189 | 3,5033 | 0,1116 |
| mldsa-65 | verify | 8 MiB | 19,8703 | 0,0723 | 27,0452 | 0,6107 |
| mlkem-512 | keygen | 0 | 0,0247 | 0,0005 | 0,0575 | 0,0018 |
| mlkem-512 | encaps | 0 | 0,0160 | 0,0003 | 0,0425 | 0,0019 |
| mlkem-512 | decaps | 0 | 0,0241 | 0,0005 | 0,0605 | 0,0003 |
| mlkem-768 | keygen | 0 | 0,0419 | 0,0018 | 0,0839 | 0,0020 |
| mlkem-768 | encaps | 0 | 0,0209 | 0,0004 | 0,0642 | 0,0014 |
| mlkem-768 | decaps | 0 | 0,0321 | 0,0004 | 0,0878 | 0,0021 |

### Phụ lục B — Ví dụ tái lập nhanh qua CLI

```bash
cd lab06
scripts/build_linux.sh gcc
./build/ubuntu-gcc/pqtool --kat kat/pq_vectors.json
./build/ubuntu-gcc/pqtool keygen --algo mldsa-44 --pub ca.pub --priv ca.priv
./build/ubuntu-gcc/pqtool keygen --algo mldsa-44 --pub alice.pub --priv alice.priv
./build/ubuntu-gcc/pqtool cert sign   --algo mldsa-44 --ca-priv ca.priv --subject Alice --subject-pub alice.pub --issuer PQ-CA --out cert.json
./build/ubuntu-gcc/pqtool cert verify --algo mldsa-44 --ca-pub ca.pub --cert cert.json
```

### Phụ lục C — Danh mục bằng chứng

| Đường dẫn | Nội dung |
|---|---|
| `kat/pq_vectors.json` | 2 vector hồi quy tất định (ML-DSA-44, ML-KEM-512) |
| `output/ubuntu/test_results/ctest_gcc.txt`, `kat_gcc.txt` | CTest 6/6 và KAT 2/2 Ubuntu GCC (bản lưu trước khi thêm `formula`) |
| `output/windows/test_results/ctest_msvc.txt`, `ctest_gcc.txt`, `ctest_clang.txt` | CTest 6/6 Windows (kèm số assertion) |
| `output/windows/test_results/kat_msvc.txt`, `kat_gcc.txt`, `kat_clang.txt` | KAT 2/2 Windows |
| `output/ubuntu/benchmarks/bench_ubuntu_gcc_*.csv` | 4 tệp CSV thô (720 dòng) Ubuntu |
| `output/ubuntu/benchmarks/summary.csv`, `bench_environment.txt` | Thống kê và log môi trường Ubuntu |
| `output/ubuntu/benchmarks/graphs/*.png` | 4 đồ thị Ubuntu |
| `output/windows/benchmarks/bench_windows_msvc_*.csv` | 4 tệp CSV thô (720 dòng) Windows |
| `output/windows/benchmarks/summary.csv` | Thống kê Windows |
| `output/windows/benchmarks/graphs/*.png` | 4 đồ thị Windows |
| `output/compare/cross_platform_summary.csv` | Bảng so sánh 24 dòng Ubuntu vs Windows (mean & median) |
| `output/compare/graph/*.png` | 9 biểu đồ và heatmap so sánh đa nền tảng (sinh bằng `scripts/plot_crossplatform.py`) |
| `output/ubuntu/bonus/` | Bằng chứng bonus +15: `bonus_environment.txt`, `ctest_formula.txt` (93/6), `kat_formula.txt`, `bench_{evp,formula}_mlkem*.csv`, `timing_{evp,formula}_mlkem512.csv`, `timing_summary.txt` |

### Phụ lục D — Cam kết liêm chính học thuật

**Tuyên bố tính nguyên bản:** Mã nguồn, bộ kiểm thử, chứng chỉ giảng dạy và báo cáo này do tác giả thực hiện cho học phần NT219. OpenSSL (>= 3.5) là provider mật mã chính thức cho ML-DSA và ML-KEM; Catch2 dùng cho unit test. Các khóa và chứng chỉ trong repo chỉ là dữ liệu kiểm thử cục bộ.

**Khai báo hỗ trợ công cụ:** Trợ lý AI hỗ trợ tổng hợp số liệu từ tệp CSV, kiểm tra bằng chứng và định dạng báo cáo. Không có số liệu hiệu năng hay nhật ký kiểm thử nào được tạo thủ công; mọi kết quả đều truy vết được về `output/`.

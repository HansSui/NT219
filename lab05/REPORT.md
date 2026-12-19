# BÁO CÁO LAB 5 — CHỮ KÝ SỐ CỔ ĐIỂN (ECDSA, RSA-PSS)

**Học phần:** NT219 — An toàn thông tin  
**Bài thực hành:** Lab 5 — Chữ ký số cổ điển (ECDSA-P256/P-384, RSA-PSS-3072)  
**Sinh viên:** Nguyễn Công Tuấn  
**MSSV:** 25522012  
**Lớp:** NT219.R11.ANTT  
**Ngày hoàn thành:** 04/12/2026  
**Ngày cập nhật:** 19/12/2026  

> Báo cáo này được viết bằng tiếng Việt theo cùng cấu trúc thống nhất cho cả 6 lab. Toàn bộ số liệu hiệu năng lấy từ các tệp CSV trong `output/ubuntu/benchmarks/` (đo ngày 17/12/2026, GCC 15.2, CPU 0) và `output/windows/benchmarks/` (đo ngày 19/12/2026, MSVC, affinity CPU 0); không có số liệu nào được tạo thủ công. Kết quả KAT và CTest trên Ubuntu (GCC OpenSSL 4.0.2, GCC system OpenSSL 3.5.5, Clang) và Windows (MSVC, MinGW GCC, MinGW Clang) đều đạt 100%.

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

Lab 5 yêu cầu xây dựng công cụ dòng lệnh `sigtool` tạo cặp khóa, ký và xác minh chữ ký số tách rời (detached signature) cho **ECDSA-P256/SHA-256** (nonce tất định RFC 6979) và **RSA-PSS-3072/SHA-256** (salt ngẫu nhiên 32 byte), hỗ trợ kiểm thử âm, xác minh theo lô (batch verify), đo hiệu năng qua bốn kích thước thông điệp (`1 KiB`, `16 KiB`, `1 MiB`, `8 MiB`), và so sánh với thuật toán hậu lượng tử ở Lab 6. Hai phần mở rộng tùy chọn cũng được cài đặt đầy đủ: **ECDSA-P384/SHA-384** (+5 điểm) và **cài đặt mức công thức** qua cờ `--impl formula` (+15 điểm, chỉ cho P-256, không hằng số thời gian).

Kết quả chính:

- **Cài đặt:** `sigtool` dùng C++17/CMake và OpenSSL EVP (>= 3.2), tách rõ lõi `sigcore` (`keyio`, `ecdsa`, `rsapss`, `formula`) khỏi CLI (`main.cpp`). Hỗ trợ khóa PEM/DER, chữ ký ECDSA DER/raw/base64, chữ ký RSA-PSS raw 384 B/base64 (từ chối DER cho RSA-PSS), kiểm tra chặt hash khớp thuật toán và fail-closed.
- **Bonus đã cài đặt:** ECDSA P-384/SHA-384 (`OSSL_SIGNATURE_PARAM_NONCE_TYPE=1`) và đường `--impl formula` cài đặt trực tiếp phép cộng/nhân đôi/nhân vô hướng trên đường cong P-256, nghịch đảo modulo Fermat, lũy thừa modulo RSA square-and-multiply, padding PSS và RFC 6979 HMAC-DRBG.
- **Tính đúng đắn:** KAT đạt **4/4** (gồm RFC 6979 A.2.5 P-256, vector OpenSSL P-256, RFC 6979 A.2.6 P-384, và vector verify-only RSA-PSS-3072). `ctest` đạt **6/6** (`ecdsa`, `rsapss`, `formula`, `negative`, `kat`, `cli`) trên Ubuntu GCC 15.2 (cả OpenSSL 4.0.2 và system OpenSSL 3.5.5), Ubuntu Clang 21.1.8 (với `--gcc-install-dir` trỏ GCC 15), và Windows MSVC / MinGW GCC / MinGW Clang.
- **Hiệu năng Ubuntu (GCC 15.2, 17/12/2026, CPU 0):** Toàn bộ các kích thước ≤ 8 MiB đều đo **30 run × 1.000 op**, keygen **30 run × 1 op** (tổng 810 dòng dữ liệu). Ở 1 KiB, ECDSA-P256 ký nhanh nhất (**0,023 ms**, ~43.962 ops/s), nhanh hơn RSA-PSS-3072 (**0,752 ms**) gấp **32,7×**; ngược lại khi xác minh 1 KiB, RSA-PSS-3072 (**0,037 ms**) nhanh hơn ECDSA-P256 (**0,059 ms**) gấp **1,59×** nhờ `e = 65537`. Ở 8 MiB, chi phí băm chiếm ưu thế tuyệt đối: ECDSA-P256 ký/xác minh hội tụ về **4,927 ms / 4,954 ms** (tỉ lệ 0,99×).
- **Hiệu năng Windows (MSVC, 19/12/2026, affinity CPU 0):** Đủ 810 dòng dữ liệu theo cùng ma trận 30×1.000 / 30×1. Nhìn chung chậm hơn Ubuntu **1,27×–1,83×** ở các ca ổn định; riêng **ECDSA-P256 tại 1 MiB và 8 MiB có đột biến nhiễu/throttling rất lớn** (sign 1 MiB mean 1,734 ms, CV 77,6%; sign 8 MiB mean 23,132 ms, CV 14,9%, chậm hơn cả P-384 17,766 ms cùng phiên), nên cần đọc kèm độ lệch chuẩn và median.
- **So sánh với Lab 6 (số đo thực tế, khác phiên):** Trên Ubuntu, tại 1 KiB, ML-DSA-44 ký (**0,642 ms**) chậm hơn ECDSA-P256 **27,9×** nhưng nhanh hơn RSA-PSS-3072 (**0,85×**); tạo khóa ML-DSA-44 (**0,116 ms**) nhanh hơn RSA-PSS-3072 (**163,593 ms**) hơn **1.400×**; kích thước chữ ký ML-DSA-44 (2.420 B) lớn hơn ECDSA-P256 raw (64 B) gấp **37,8×** và RSA-PSS-3072 (384 B) gấp **6,3×**.
- **Giới hạn:** Đường `--impl formula` chỉ hỗ trợ P-256 và **không hằng số thời gian** (chỉ phục vụ học thuật/kiểm chứng công thức); private key trên POSIX được khóa quyền **`0600`** (`util::writePrivateFile`, kiểm chứng trong `cli_test.sh`); peak RSS đo riêng đạt **17.844 KiB** (`output/ubuntu/benchmarks/peak_rss_gcc.txt`); hai bộ dữ liệu Ubuntu và Windows (cũng như Lab 5 và Lab 6) đo ở các phiên/môi trường khác nhau nên chỉ so sánh ở mức quan sát; log `bench_environment.txt` Ubuntu ngày 17/12 chưa ghi `governor:` (script `.sh`/`.bat` đã sửa 19/12 để ghi đủ `governor`, `openssl_lib`, `peak_rss_kb`, `os`/`cpu`/`power_plan`).

---

## 2. Mục tiêu và phạm vi

### 2.1 Mục tiêu của Lab 5

Theo đề bài `docs/Lab5.txt` và blueprint `docs/blueprint/labs/lab5.md`, Lab 5 hướng tới các năng lực:

1. Tạo cặp khóa công khai/riêng tư an toàn cho ECDSA (P-256, tùy chọn P-384) và RSA-PSS (3072-bit).
2. Sinh và xác minh chữ ký số tách rời với tham số chuẩn (RFC 6979 cho ECDSA, SHA-256 + salt 32 B cho RSA-PSS).
3. Kiểm tra chặt định dạng khóa/chữ ký/encoding và từ chối mọi tham số không hợp lệ theo mô hình fail-closed.
4. Viết bộ kiểm thử tự động (KAT, unit test, negative test, batch verify) và đối chiếu với OpenSSL CLI.
5. Đo hiệu năng keygen/sign/verify ở 1 KiB, 16 KiB, 1 MiB, 8 MiB; phân tích chi phí băm, bất đối xứng sign/verify, kích thước chữ ký và bộ nhớ.
6. So sánh định lượng với thuật toán hậu lượng tử ở Lab 6 (ML-DSA / ML-KEM).
7. Phân tích sâu bảo mật: nonce tất định vs ngẫu nhiên, lỗ hổng tái sử dụng nonce, PSS vs PKCS#1 v1.5, ranh giới hằng số thời gian và side-channel.

### 2.2 Yêu cầu kỹ thuật và cách đáp ứng

| Yêu cầu | Cài đặt trong bài | Bằng chứng | Trạng thái |
|---|---|---|---|
| ECDSA-P256 / SHA-256 (RFC 6979) | `src/ecdsa.cpp` (`OSSL_SIGNATURE_PARAM_NONCE_TYPE=1`) | KAT RFC 6979 A.2.5, `test_ecdsa` | Đạt |
| ECDSA-P384 / SHA-384 (+5 bonus) | `src/ecdsa.cpp` | KAT RFC 6979 A.2.6, `test_ecdsa` | Đạt |
| RSA-PSS-3072 / SHA-256 / salt-32 | `src/rsapss.cpp` (`e=65537`, salt ngẫu nhiên 32 B) | KAT verify-only, `test_rsapss` | Đạt |
| Key formats PEM / DER | `src/keyio.cpp` (PKCS#8 priv / SPKI pub, kiểm tra curve/size) | `test_ecdsa`, `test_rsapss`, `cli` | Đạt |
| Signature formats raw / DER / base64 | `src/ecdsa.cpp`, `src/rsapss.cpp`, `src/main.cpp` (DER bị từ chối cho PSS) | `test_negative`, `cli` | Đạt |
| Validation & fail-closed | Từ chối khóa sai loại/cỡ, hash lệch, encoding hỏng; thông báo lỗi chung | `test_negative`, `cli` | Đạt |
| Batch verification | `sigtool verify --batch manifest.json` | `tests/cli_test.sh`, `cli_test.cmake` | Đạt |
| Benchmark 4 cỡ thông điệp | `sigtool bench` + `scripts/run_benchmarks.{sh,bat}` | CSV Ubuntu & Windows (810 dòng/nền tảng) | Đạt |
| So sánh với Lab 6 (PQC) | Đối chiếu số đo thực tế Ubuntu giữa Lab 5 và Lab 6 | Mục 6.5 báo cáo này | Đạt |
| Bonus +15 formula-level (`--impl formula`) | `src/formula.cpp` (P-256, Fermat inv, square-and-multiply, PSS, RFC 6979) | `test_formula` (10 assertions/4 cases) | Đạt |
| Cross-platform Linux + Windows | CMake + script build/test/bench cả hai HĐH | `output/{ubuntu,windows}/test_results/` | Đạt |

### 2.3 Phạm vi và giới hạn của báo cáo

**Trong phạm vi:** CLI `sigtool`, lõi `sigcore`, đường `--impl formula` P-256, KAT 4 vector, CTest 6 suite, benchmark Ubuntu GCC và Windows MSVC, so sánh Lab 5 vs Lab 6, và phân tích bảo mật.

**Ngoài phạm vi:** Bảo vệ phần cứng trước tấn công kênh kề vật lý hoặc fault injection (như RSA-CRT Bellcore attack), quản lý chuỗi chứng chỉ PKI (thuộc Lab 4), mã hóa khóa riêng bằng passphrase trên đĩa, và cài đặt công thức P-384 (chỉ chạy qua EVP).

---

## 3. Thiết kế và cài đặt

### 3.1 Kiến trúc mã nguồn

Dự án `lab05/` là project CMake C++17 độc lập, liên kết động OpenSSL `libcrypto`:

```text
lab05/
  CMakeLists.txt             build lib sigcore, CLI sigtool, 4 unit tests, KAT, CLI test
  src/
    keyio.{hpp,cpp}          đọc/ghi/xác thực khóa PEM/DER (PKCS#8, SPKI)
    ecdsa.{hpp,cpp}          ECDSA P-256/P-384 qua EVP (RFC 6979 nonce-type=1)
    rsapss.{hpp,cpp}         RSA-PSS-3072/SHA-256/salt-32 qua EVP
    formula.{hpp,cpp}        cài đặt mức công thức (P-256, PSS, RSA modexp, RFC 6979)
    minijson.hpp             parser JSON tối giản dùng cho KAT và --batch
    util.hpp                 hex/base64 strict, file I/O nhị phân, kiểm tra lỗi
    main.cpp                 CLI parsing, verify --batch, bench harness, KAT runner
  kat/signature_vectors.json 4 vector kiểm chuẩn
  tests/                     Catch2 (catch.hpp), test_{ecdsa,rsapss,formula,negative}.cpp, cli_test.{sh,cmake}
  scripts/                   build_{linux.sh,windows.bat}, run_benchmarks.{sh,bat}, summarize_bench.py, plot_bench.py
  output/{ubuntu,windows}/   test_results/, benchmarks/
```

Phân lớp rõ ràng: `main.cpp` chỉ chịu trách nhiệm phân tích tham số dòng lệnh và I/O tệp; toàn bộ mật mã, mã hóa/giải mã chữ ký và kiểm tra biên nằm trong `sigcore` và được các bài kiểm thử đơn vị liên kết trực tiếp.

### 3.2 ECDSA tất định (RFC 6979)

Trong `src/ecdsa.cpp`, đường mặc định (`--impl evp`) thiết lập cả hàm băm lẫn tham số `OSSL_SIGNATURE_PARAM_NONCE_TYPE = 1` ngay trong cùng lời gọi `EVP_DigestSignInit_ex` (SHA-256 cho P-256, SHA-384 cho P-384). Nếu gọi tách rời hoặc thiếu digest, OpenSSL >= 3.2 có thể bỏ qua chế độ tất định hoặc trả lỗi. Mọi tham số `--hash` không khớp đường cong (ví dụ SHA-384 với P-256 hoặc SHA-256 với P-384) đều bị từ chối rõ ràng thay vì tự động đổi.

Định dạng chữ ký ECDSA:
- Mặc định: ASN.1 DER (xấp xỉ 70–72 B với P-256, 102–104 B với P-384).
- `--encode raw`: cố định `r || s` big-endian **64 B** (P-256) hoặc **96 B** (P-384), chuyển đổi qua codec `ECDSA_SIG` của OpenSSL.
- `--encode base64`: mã hóa base64 nghiêm ngặt (từ chối padding sai khi giải mã).

### 3.3 RSA-PSS-3072

Trong `src/rsapss.cpp`:
- Độ dài modulus bắt buộc đúng **3072 bit**; khóa nhỏ hơn hoặc lớn hơn đều bị từ chối.
- Số mũ công khai mặc định của OpenSSL: `e = 65537`.
- Hàm băm: **SHA-256**, MGF1-SHA-256, **salt ngẫu nhiên 32 byte** (`saltlen = hashLen = 32`).
- Định dạng chữ ký: **raw 384 byte** (mặc định) hoặc **base64**. Định dạng DER bị từ chối rõ ràng cho RSA-PSS vì tiêu chuẩn PKCS#1 v2.2 không đóng gói chữ ký PSS dạng ASN.1 `(r, s)`.

### 3.4 Đường cài đặt mức công thức (`--impl formula`, bonus +15)

`src/formula.cpp` chỉ phục vụ mục đích học thuật và kiểm chứng công thức (mặc định luôn là `evp`):
- **Số học đường cong P-256:** biểu diễn điểm affine/Jacobian bằng `BIGNUM`, cài đặt thủ công phép cộng điểm, nhân đôi điểm và nhân vô hướng double-and-add; nghịch đảo modulo bằng định lý nhỏ Fermat (`a^(p-2) mod p`).
- **RFC 6979 §3.2:** cài đặt HMAC-DRBG với SHA-256 để sinh `k` tất định (chú ý bước lặp bổ sung `V = HMAC_K(V)` theo §3.2(h)(2) khi ứng viên `k` bị từ chối).
- **Lũy thừa modulo RSA & PSS padding:** square-and-multiply, tạo salt ngẫu nhiên bằng `RAND_bytes`, MGF1-SHA-256, khi xác minh PSS xóa đúng `8*emLen - emBits` bit trái nhất của `DB` theo RFC 8017 §9.1.2.
- **Sở hữu bộ nhớ:** gọi `ECDSA_SIG_set0` phải nhân bản `BIGNUM` nếu đang do RAII quản lý để tránh double-free.
- **Cảnh báo bảo mật:** đường này có nhánh rẽ phụ thuộc bit khóa/scalar, không blinding và **không hằng số thời gian**, chỉ được dùng để kiểm thử tương đương với EVP.

### 3.5 CLI, batch verify và fail-closed

Các lệnh chính:
- `sigtool keygen --algo ecdsa-p256|ecdsa-p384|rsa-pss-3072 --pub FILE --priv FILE [--format pem|der]`
- `sigtool sign --algo ALGO --in FILE | --text STR --priv KEY --out FILE [--hash ...] [--encode der|raw|base64] [--impl evp|formula]`
- `sigtool verify --algo ALGO --in FILE | --text STR --sig FILE --pub KEY [--hash ...] [--decode der|raw|base64] [--impl evp|formula]`
- `sigtool verify --batch manifest.json [--impl evp|formula]`
- `sigtool bench [--runs N] [--runs-keygen N] [--ops N] [--warmup S] [--out CSV]`
- `sigtool --kat FILE`

Nguyên tắc fail-closed: kiểm tra khóa (đúng loại, đúng curve/size, có private key khi ký), hash, encoding trước khi thực hiện và trước khi ghi tệp đầu ra; khi xác minh thất bại chỉ in một thông báo chung `error: verification failed` và trả mã thoát khác 0. Với `--batch`, in `PASS`/`FAIL` từng mục và thoát khác 0 nếu có bất kỳ mục nào thất bại.

---

## 4. Kiểm chứng tính đúng đắn

### 4.1 Known Answer Tests (KAT)

`kat/signature_vectors.json` gồm **4 vector**:
1. `rfc6979-p256-sha256-sample` — RFC 6979 Appendix A.2.5, so khớp từng byte (tất định).
2. `openssl-p256-sha256-sample` — chữ ký ECDSA P-256 sinh độc lập bằng OpenSSL, so khớp từng byte.
3. `rfc6979-p384-sha384-sample` — RFC 6979 Appendix A.2.6, so khớp từng byte.
4. `openssl-rsa-pss-3072-sha256-sample` — kiểm tra xác minh (verify-only do PSS có salt ngẫu nhiên).

Kết quả chạy trực tiếp ngày 19/12/2026 trên `lab05/build/ubuntu-gcc/sigtool` (OpenSSL 4.0.2): **4 passed, 0 failed**.

### 4.2 Kiểm thử đơn vị và tích hợp (CTest)

CTest gồm 6 bài: `ecdsa`, `rsapss`, `formula`, `negative`, `kat`, `cli`. Số assertion lấy từ log Catch2 trong `output/windows/test_results/ctest_msvc.txt`:

| Suite | Assertions / Test cases | Nội dung chính |
|---|---:|---|
| `ecdsa` | 16 / 4 | P-256 & P-384 keygen/sign/verify, tính tất định, round-trip DER/raw |
| `rsapss` | 12 / 3 | RSA-3072 sign/verify, salt-32 ngẫu nhiên (hai chữ ký khác nhau đều hợp lệ) |
| `formula` | 10 / 4 | Tương đương EVP↔formula cho P-256, RFC 6979, RSA modexp, PSS encode/verify |
| `negative` | 24 / 5 | Sai thông điệp/chữ ký/khóa công khai, sai thuật toán/hash/encoding, DER cho PSS |
| `kat` | 4 vector | Chạy `sigtool --kat kat/signature_vectors.json` |
| `cli` | script | Toàn bộ CLI end-to-end, `--batch`, và đối chiếu chéo với `openssl` CLI |

### 4.3 Kết quả đa nền tảng

| Nền tảng / Compiler | OpenSSL | KAT | CTest | Bằng chứng |
|---|---|---|---|---|
| Ubuntu GCC 15.2 (chạy lại 19/12/2026) | 4.0.2 (`libcrypto.so.4`) | 4/4 | 6/6 | `output/ubuntu/test_results/ctest_gcc.txt`, `kat_gcc.txt` |
| Ubuntu GCC 15.2 (system OpenSSL) | 3.5.5 (`libcrypto.so.3`) | 4/4 | 6/6 | `output/ubuntu/test_results/ctest_gcc_system_openssl355.txt` |
| Ubuntu Clang 21.1.8 (stdlib GCC 15, 19/12/2026) | 4.0.2 (`libcrypto.so.4`) | 4/4 | 6/6 | Chạy xác minh trong phiên audit 19/12/2026 |
| Windows MSVC 19.51 | 4.0.x | 4/4 | 6/6 | `output/windows/test_results/ctest_msvc.txt`, `kat_msvc.txt` |
| Windows MinGW GCC | 4.0.x | 4/4 | 6/6 | `output/windows/test_results/ctest_gcc.txt`, `kat_gcc.txt` |
| Windows MinGW Clang | 4.0.x | 4/4 | 6/6 | `output/windows/test_results/ctest_clang.txt`, `kat_clang.txt` |

> Ghi chú môi trường Ubuntu: `clang++` mặc định chọn libstdc++ GCC 16 vốn thiếu header `/usr/include/c++/16` trên máy; khi truyền `--gcc-install-dir=/usr/lib/gcc/x86_64-linux-gnu/15`, bản Clang build và vượt qua CTest 6/6 bình thường. Script `lab05/scripts/build_linux.sh` cũng đã được bổ sung tự động xóa `CMakeCache.txt` cũ nếu `OPENSSL_CRYPTO_LIBRARY` không còn tồn tại hoặc đổi prefix.

---

## 5. Phương pháp đo hiệu năng

### 5.1 Mô hình đo và công thức thống kê

`sigtool bench` đo thời gian thực bằng `std::chrono::steady_clock` theo từng run gồm `ops` phép đo liên tiếp (mặc định đơn luồng). Mỗi dòng CSV thô (`algo,operation,size_bytes,run,ops,elapsed_ms,ops_per_sec`) ghi độ trễ trung bình một phép (`elapsed_ms`) và thông lượng (`ops_per_sec`). Script `scripts/summarize_bench.py` tính `mean`, `median`, độ lệch chuẩn mẫu `sd`, và khoảng tin cậy 95% `CI95 = 1,96 * sd / sqrt(n)`. Không loại bỏ outlier.

### 5.2 Ma trận đo

| Thuật toán | Phép đo | Kích thước thông điệp | Runs × Ops/run |
|---|---|---|---|
| `ecdsa-p256` | keygen | — | 30 × 1 |
| `ecdsa-p256` | sign, verify | 1 KiB, 16 KiB, 1 MiB, 8 MiB | 30 × 1.000 |
| `ecdsa-p384` | keygen | — | 30 × 1 |
| `ecdsa-p384` | sign, verify | 1 KiB, 16 KiB, 1 MiB, 8 MiB | 30 × 1.000 |
| `rsa-pss-3072` | keygen | — | 30 × 1 |
| `rsa-pss-3072` | sign, verify | 1 KiB, 16 KiB, 1 MiB, 8 MiB | 30 × 1.000 |

Tổng số dòng dữ liệu: **810 dòng** cho mỗi nền tảng (3 thuật toán × [30 keygen + 4 cỡ × 2 phép × 30 run]). Warm-up 1,0 s trước mỗi tổ hợp. Chỉ đo đường `--impl evp` (đường sản xuất); `--impl formula` không đưa vào benchmark vì chậm và không hằng số thời gian.

### 5.3 Môi trường đo

| Thông số | Ubuntu (GCC) | Windows (MSVC) |
|---|---|---|
| Ngày đo | 17/12/2026 | 19/12/2026 (commit `0b5dfdc`) |
| CPU | Intel Core i5-1135G7 @ 2.40 GHz (8 logical CPUs) | Host Windows (xem `bench_environment.txt`) |
| OS / Kernel | Linux 7.0.0-48-generic x86_64 | Windows (không ghi chi tiết version trong env log) |
| Compiler / Build | GCC 15.2.0, CMake Release | MSVC Release |
| Pinning / Priority | `taskset -c 0` (1 thread) | `affinity_mask: 1` (CPU 0), `priority: high`, High performance plan |
| Governor | Không được script ghi log (khoảng trống metadata) | Power plan được bat đặt tạm `SCHEME_MIN` |
| Runs / Ops | keygen 30×1; ≤ 8 MiB 30×1.000; warmup 1,0 s | keygen 30×1; ≤ 8 MiB 30×1.000; warmup 1,0 s |

> Lưu ý: Hai bộ dữ liệu được đo ở hai phiên/HĐH khác nhau (và env log Windows chưa ghi chuỗi OS/CPU/OpenSSL chi tiết, env log Ubuntu chưa ghi `governor`). So sánh Windows vs Ubuntu bên dưới là **quan sát thực nghiệm**, không phải thí nghiệm nhân quả tách riêng hệ điều hành.

### 5.4 Cách tái lập

```bash
# Ubuntu
cd lab05
scripts/build_linux.sh gcc
PIN_CPU=0 RUNS=30 RUNS_KEYGEN=30 OPS=1000 WARMUP=1.0 scripts/run_benchmarks.sh gcc

# Windows (x64 Native Tools Command Prompt)
cd lab05
scripts\build_windows.bat msvc
scripts\run_benchmarks.bat msvc
```

---

## 6. Kết quả và so sánh hiệu năng

### 6.1 Tạo khóa (Keygen, 30 run × 1 op)

| Thuật toán | Ubuntu mean (ms) | Ubuntu median (ms) | Ubuntu CV | Windows mean (ms) | Windows median (ms) | Windows CV | Win / Ubu |
|---|---:|---:|---:|---:|---:|---:|---:|
| ECDSA-P256 | 0,014 | 0,014 | 7,1% | 0,031 | 0,031 | 3,2% | 2,21× |
| ECDSA-P384 | 0,736 | 0,736 | 0,7% | 1,159 | 1,155 | 1,3% | 1,57× |
| RSA-PSS-3072 | 163,593 | 137,129 | 65,7% | 207,739 | 220,194 | 46,2% | 1,27× |

Tạo khóa RSA-3072 tốn nhiều bậc độ lớn hơn ECDSA (chậm hơn **~11.685×** so với P-256 trên Ubuntu) và biến thiên rất mạnh (CV 46–66%) do thuật toán tìm số nguyên tố ngẫu nhiên 1536-bit.

### 6.2 Ký và xác minh trên Ubuntu (GCC, CPU 0)

| Thuật toán | Cỡ | Sign mean (ms) | Sign ops/s | Verify mean (ms) | Verify ops/s | Sign / Verify |
|---|---:|---:|---:|---:|---:|---:|
| ECDSA-P256 | 1 KiB | 0,023 | 43.962 | 0,059 | 17.067 | 0,39× |
| ECDSA-P256 | 16 KiB | 0,032 | 31.675 | 0,068 | 14.745 | 0,47× |
| ECDSA-P256 | 1 MiB | 0,631 | 1.584 | 0,668 | 1.496 | 0,94× |
| ECDSA-P256 | 8 MiB | 4,927 | 203,0 | 4,954 | 201,9 | 0,99× |
| ECDSA-P384 | 1 KiB | 0,783 | 1.277 | 0,635 | 1.574 | 1,23× |
| ECDSA-P384 | 16 KiB | 0,796 | 1.256 | 0,655 | 1.526 | 1,22× |
| ECDSA-P384 | 1 MiB | 2,151 | 464,9 | 2,012 | 497,0 | 1,07× |
| ECDSA-P384 | 8 MiB | 12,813 | 78,4 | 12,520 | 80,1 | 1,02× |
| RSA-PSS-3072 | 1 KiB | 0,752 | 1.331 | 0,037 | 27.036 | 20,32× |
| RSA-PSS-3072 | 16 KiB | 0,765 | 1.307 | 0,046 | 21.656 | 16,63× |
| RSA-PSS-3072 | 1 MiB | 1,352 | 739,6 | 0,647 | 1.547 | 2,09× |
| RSA-PSS-3072 | 8 MiB | 6,054 | 165,5 | 5,026 | 199,2 | 1,20× |

Nhận xét kỹ thuật:
- **Chi phí băm chiếm ưu thế (hash dominance):** Từ 1 KiB lên 8 MiB, chi phí toán học chữ ký giữ nguyên nhưng thời gian SHA-256 (tăng tốc phần cứng SHA-NI) tăng tuyến tính khoảng ~4,9 ms (khớp tốc độ ~1,6 GB/s ở Lab 4). SHA-384 trên P-384 không có SHA-NI tương ứng trên x86 này nên chi phí băm 8 MiB lên tới ~12 ms, làm P-384 chậm hơn hẳn RSA-PSS-3072 (dùng SHA-256) tại 1 MiB và 8 MiB!
- **Bất đối xứng RSA vs ECDSA:** Tại 1 KiB, RSA-PSS-3072 ký chậm hơn xác minh **20,3×** (lũy thừa khóa riêng `d` so với `e = 65537`), trong khi ECDSA-P256 ký thậm chí *nhanh hơn* xác minh (0,023 ms vs 0,059 ms) do OpenSSL tối ưu nhân vô hướng cố định điểm sinh `kG` (bảng tính sẵn), còn xác minh phải tính `u1*G + u2*Q` với điểm công khai `Q` bất kỳ.
- **Tỉ lệ RSA vs ECDSA-P256 (Ubuntu):** Tại 1 KiB, RSA ký chậm hơn **32,7×** nhưng xác minh nhanh hơn (**1,59×**); đến 8 MiB, cả hai đều bị SHA-256 chi phối nên chỉ còn chênh **1,23×** (sign) và **0,99×** (verify).

### 6.3 So sánh Ubuntu và Windows

| Thuật toán | Phép | Cỡ | Ubuntu mean (ms) | Windows mean (ms) | Windows CV | Win / Ubu |
|---|---|---:|---:|---:|---:|---:|
| ECDSA-P256 | sign | 1 KiB | 0,023 | 0,038 | 5,3% | 1,65× |
| ECDSA-P256 | sign | 1 MiB | 0,631 | 1,734 | **77,6%** | 2,75× |
| ECDSA-P256 | sign | 8 MiB | 4,927 | 23,132 | **14,9%** | 4,69× |
| ECDSA-P256 | verify | 1 KiB | 0,059 | 0,093 | 20,4% | 1,58× |
| ECDSA-P256 | verify | 1 MiB | 0,668 | 2,924 | **19,6%** | 4,38× |
| ECDSA-P256 | verify | 8 MiB | 4,954 | 9,997 | **29,4%** | 2,02× |
| ECDSA-P384 | sign | 1 KiB | 0,783 | 1,241 | 5,0% | 1,58× |
| ECDSA-P384 | sign | 8 MiB | 12,813 | 17,766 | 6,7% | 1,39× |
| ECDSA-P384 | verify | 8 MiB | 12,520 | 17,233 | 5,8% | 1,38× |
| RSA-PSS-3072 | sign | 1 KiB | 0,752 | 1,230 | 14,2% | 1,64× |
| RSA-PSS-3072 | sign | 8 MiB | 6,054 | 8,486 | 7,2% | 1,40× |
| RSA-PSS-3072 | verify | 1 KiB | 0,037 | 0,053 | 1,9% | 1,43× |
| RSA-PSS-3072 | verify | 8 MiB | 5,026 | 7,456 | 8,7% | 1,48× |

> **Phát hiện nhiễu trên Windows:** Ở các ca P-384 và RSA-PSS-3072, tỉ lệ Windows/Ubuntu rất nhất quán (**1,38×–1,83×**). Riêng **ECDSA-P256 tại 1 MiB và 8 MiB** trên Windows bị nhiễu mạnh (sign 1 MiB median 0,936 ms nhưng mean 1,734 ms, CV 77,6%; sign 8 MiB mean 23,132 ms, lớn hơn cả P-384 17,766 ms vốn chậm gấp ~2,6× trên Ubuntu). Nguyên nhân nhiều khả năng là throttling nhiệt hoặc tiến trình nền Windows xen vào giữa lần chạy `ecdsa-p256`; bảng đầy đủ nằm ở Phụ lục A và `output/compare/cross_platform_summary.csv`.

Bộ biểu đồ so sánh đa nền tảng (sinh bằng `python3 scripts/plot_crossplatform.py`):

![Hình 6.1 — Windows vs Ubuntu: throughput chữ ký tại 1 MiB](output/compare/graph/cross_throughput_by_algo_1MB.png)

![Hình 6.2 — Windows vs Ubuntu: độ trễ tạo khóa](output/compare/graph/cross_keygen_by_algo.png)

![Hình 6.3 — Windows vs Ubuntu: throughput theo kích thước thông điệp](output/compare/graph/cross_throughput_vs_size.png)

![Hình 6.4 — Windows vs Ubuntu: heatmap tỉ lệ độ trễ](output/compare/graph/heatmap_latency_ratio_windows_vs_ubuntu.png)

### 6.4 Kích thước chữ ký và cân nhắc bộ nhớ

| Thuật toán | Khóa công khai (raw / SPKI) | Chữ ký (raw / DER) | Ghi chú RAM/giao thức |
|---|---|---|---|
| ECDSA-P256 | ~65 B / ~91 B | 64 B / ~70–72 B | Buffer làm việc nhỏ, tối ưu cho gói tin/TLS |
| ECDSA-P384 | ~97 B / ~120 B | 96 B / ~102–104 B | Lớn hơn P-256 ~50%, vẫn rất gọn |
| RSA-PSS-3072 | 384 B / ~422 B | **384 B** (cố định) | Cần buffer số nguyên lớn 3072-bit khi lũy thừa |

Harness tạo một bộ đệm thông điệp duy nhất trong RAM (lớn nhất 8 MiB) dùng chung suốt vòng lặp. Peak RSS đã đo riêng ngày 19/12/2026 bằng `/usr/bin/time -v` (một lượt probe không tính timing): **17.844 KiB** cho tiến trình Ubuntu GCC, lưu trong `output/ubuntu/benchmarks/peak_rss_gcc.txt`. Các script `.sh`/`.bat` đã được sửa để ghi thêm `peak_rss_kb` khi chạy lại.

### 6.5 So sánh thực tế với Lab 6 (PQC — ML-DSA)

Số liệu mean trên Ubuntu (GCC 15.2, OpenSSL 4.0.2, CPU 0). Lưu ý Lab 5 và Lab 6 đo ở hai phiên khác nhau cùng ngày 17/12/2026:

| Phép / Cỡ | ECDSA-P256 | ECDSA-P384 | RSA-PSS-3072 | ML-DSA-44 | ML-DSA-65 | ML-DSA-44 / P-256 | ML-DSA-44 / RSA |
|---|---:|---:|---:|---:|---:|---:|---:|
| Keygen (ms) | 0,014 | 0,736 | 163,593 | 0,116 | 0,197 | 8,27× | 0,0007× |
| Sign 1 KiB (ms) | 0,023 | 0,783 | 0,752 | 0,642 | 1,038 | 27,93× | 0,85× |
| Sign 1 MiB (ms) | 0,631 | 2,151 | 1,352 | 3,086 | 3,749 | 4,89× | 2,28× |
| Sign 8 MiB (ms) | 4,927 | 12,813 | 6,054 | 21,484 | 22,390 | 4,36× | 3,55× |
| Verify 1 KiB (ms) | 0,059 | 0,635 | 0,037 | 0,126 | 0,199 | 2,14× | 3,41× |
| Verify 1 MiB (ms) | 0,668 | 2,012 | 0,647 | 2,717 | 2,660 | 4,07× | 4,20× |
| Verify 8 MiB (ms) | 4,954 | 12,520 | 5,026 | 20,822 | 19,919 | 4,20× | 4,14× |
| Chữ ký (B) | 64 (raw) | 96 (raw) | 384 | 2.420 | 3.309 | 37,8× | 6,3× |

Ở thông điệp lớn, ML-DSA chậm hơn khoảng 4× so với ECDSA-P256 / RSA-PSS-3072 do dùng SHAKE256 nội bộ thay vì SHA-256 (có SHA-NI). Tuy nhiên keygen ML-DSA nhanh hơn RSA-3072 hơn 1.000×, đổi lại chữ ký lớn gấp hàng chục lần ECDSA.

---

## 7. Phân tích bảo mật

### 7.1 Nonce tất định (RFC 6979) vs nonce ngẫu nhiên

Với ECDSA dùng nonce ngẫu nhiên, bất kỳ lỗi PRNG, thiếu entropy (thiết bị nhúng, snapshot VM) hay lặp nonce `k` nào đều dẫn tới **mất khóa riêng tức thì**. RFC 6979 loại bỏ sự phụ thuộc RNG lúc ký bằng cách suy `k` qua HMAC-DRBG từ khóa riêng `d` và băm thông điệp `h`. Đổi lại, chữ ký trở nên tái lập được (cùng khóa + cùng thông điệp → cùng chữ ký), cần lưu ý trong giao thức nhạy cảm về liên kết (unlinkability) hoặc khi gặp fault injection có chủ đích. Tạo khóa và salt RSA-PSS vẫn bắt buộc dùng CSPRNG (`RAND_bytes`).

### 7.2 Khôi phục khóa khi tái sử dụng nonce

Giả sử hai thông điệp khác nhau (băm `e_1`, `e_2`) được ký bằng cùng nonce `k`:
`s_1 = k^-1 (e_1 + r d) mod n` và `s_2 = k^-1 (e_2 + r d) mod n`.
Vì `r = (kG)_x mod n` giống nhau, kẻ tấn công chỉ cần dữ liệu công khai để tính:
`k = (e_1 - e_2)(s_1 - s_2)^-1 mod n`, sau đó suy trực tiếp khóa riêng:
`d = (s_1 k - e_1) r^-1 mod n`.
Vụ việc PS3 (2010) và các ví Bitcoin lỗi PRNG đều khai thác đúng lỗ hổng này.

### 7.3 Vì sao RSA-PSS ưu việt hơn PKCS#1 v1.5 và vai trò của salt

- **RSA-PSS** có chứng minh an toàn chặt (tight reduction) trong mô hình random oracle về bài toán nghịch đảo RSA, trong khi PKCS#1 v1.5 dùng encoding cố định, không có chứng minh chặt và đã chịu nhiều tấn công giả mạo (chữ ký `e=3` Bleichenbacher, lỗi parser ASN.1, tấn công cross-protocol).
- **Salt ngẫu nhiên 32 B (`saltlen = hashLen`):** làm `H' = SHA-256(0x00^8 || mHash || salt)` khác nhau mỗi lần ký, ngăn kẻ tấn công tiền tính toán (precomputation) khối padding cho thông điệp chọn trước và tăng độ bền khi gặp fault. Salt không phải bí mật và nằm ngay trong chữ ký đã mã hóa.
- **Số mũ công khai `e = 65537`:** đủ nhỏ để xác minh rất nhanh (chỉ 17 phép bình phương + 1 phép nhân) nhưng đủ lớn và có trọng số Hamming thấp, tránh các tấn công số mũ nhỏ `e = 3` khi thiếu padding chuẩn.

### 7.4 Hằng số thời gian, rò rỉ lỗi và bề mặt kênh kề

- **Phạm vi hằng số thời gian:** Keygen và sign xử lý bí mật (`d`, `k`, thừa số `p, q`) nên bắt buộc tránh nhánh rẽ/truy cập bộ nhớ phụ thuộc bí mật. Đường mặc định `--impl evp` ủy thác hoàn toàn cho OpenSSL (dùng arithmetic hằng số thời gian và RSA blinding). Ngược lại, **verify** chỉ thao tác trên dữ liệu công khai (`Q`, `e`, `m`, `sig`) nên không đòi hỏi hằng số thời gian để bảo vệ khóa bí mật, dù việc parse vẫn nên đồng nhất để tránh lỗi biên.
- **Rò rỉ qua thông báo lỗi:** `sigtool verify` luôn trả một dòng lỗi chung `error: verification failed` khi chữ ký, khóa hay hash không khớp — không để lộ bước nào thất bại.
- **Rủi ro của `--impl formula`:** dùng nhánh rẽ theo bit trong lũy thừa và nhân vô hướng, dùng nghịch đảo Fermat, không có RSA blinding và không kiểm tra sign-then-verify chống fault CRT — tuyệt đối chỉ dùng để học tập/kiểm thử, không dùng cho khóa thật.

---

## 8. Đối chiếu yêu cầu, rubric và tự chấm điểm

### 8.1 Rubric của Lab 5

| Thành phần | Điểm tối đa | Tự chấm | Căn cứ |
|---|---:|---:|---|
| Correct ECDSA sign/verify | 20 | 20 | RFC 6979 P-256 KAT, `ecdsa` suite, EVP/formula parity |
| Correct RSA-PSS sign/verify | 20 | 20 | Salt-32 randomness, KAT verify, `rsapss` suite |
| Robust key handling & formats | 15 | 15 | PEM/DER, DER/raw/base64, từ chối DER cho PSS, check curve/size |
| Negative tests & UX | 10 | 10 | `negative` (24/5), `cli`, `--batch`, lỗi fail-closed |
| Performance study & analysis | 20 | 19 | Đủ 810 dòng/HĐH (30×1.000 đến 8 MiB), so sánh Lab 6; trừ 1 do thiếu governor log Ubuntu & nhiễu Windows P-256 |
| Cross-platform build & docs | 5 | 5 | Ubuntu GCC/Clang + Windows MSVC/MinGW GCC/Clang 6/6 + 4/4 |
| Report quality | 10 | 10 | Báo cáo 11 mục đầy đủ số liệu & phân tích bảo mật |
| **Cộng phần bắt buộc** | **100** | **99** | |
| Bonus: formula-level implementation | +15 | +15 | `--impl formula` (P-256, RSA modexp, PSS, RFC 6979), `test_formula` |
| Bonus: ECDSA P-384/SHA-384 | +5 | +5 | Keygen/sign/verify, KAT RFC 6979 A.2.6, bench đầy đủ |
| **Tổng** | **120** | **119** | |

### 8.2 Checklist nộp bài

- [x] Mã nguồn C++17 + `CMakeLists.txt` độc lập, build ngoài source.
- [x] `README.md` và `BENCHMARKS.md` đầy đủ phụ thuộc, build, CLI, giới hạn.
- [x] KAT 4/4 (`kat/signature_vectors.json`), CTest 6/6 trên Ubuntu & Windows.
- [x] Benchmark Ubuntu (17/12/2026) và Windows (19/12/2026), đủ 30×1.000 đến 8 MiB + đồ thị.
- [x] Báo cáo `REPORT.md` đầy đủ 11 mục và so sánh thực tế với Lab 6.
- [ ] Xuất PDF/DOCX và gói ZIP nộp bài.

---

## 9. Bài học rút ra và kết luận

### 9.1 Bài học kỹ thuật

1. **Tham số OpenSSL phải đi cùng lời gọi init:** đặt `OSSL_SIGNATURE_PARAM_NONCE_TYPE=1` không kèm digest trong `EVP_DigestSignInit_ex` dễ dẫn tới hành vi sai; cần ép cả hai trong cùng call và từ chối hash lệch.
2. **Kiểm soát encoding là tuyến phòng thủ thiết yếu:** tách rõ DER vs raw cố định (64/96 B) và từ chối DER đối với RSA-PSS ngăn lỗi tương thích âm thầm.
3. **Ở thông điệp lớn, tốc độ băm quan trọng hơn thuật toán ký:** SHA-256 (có SHA-NI) giúp RSA-PSS-3072 vượt ECDSA-P384 (SHA-384) tại 1 MiB và 8 MiB.
4. **Đọc phân bố, không chỉ mean:** độ lệch chuẩn/CV phát hiện ngay nhiễu throttling trên Windows P-256 (CV 77,6% tại 1 MiB).

### 9.2 Bài học bảo mật

- Không bao giờ dùng ECDSA với nonce ngẫu nhiên yếu; ưu tiên RFC 6979.
- Tách bạch rõ code học thuật (`--impl formula`) khỏi đường sản xuất (`--impl evp`).
- Báo lỗi xác minh đồng nhất, không tiết lộ chi tiết failure.

### 9.3 Kết luận

`sigtool` hoàn thành đầy đủ mọi yêu cầu bắt buộc của Lab 5 và hai phần mở rộng ECDSA-P384 (+5) cùng cài đặt mức công thức P-256 (+15). Bộ kiểm thử 6/6 CTest và 4/4 KAT đạt trên cả Ubuntu (GCC/Clang, OpenSSL 4.0.2 & 3.5.5) và Windows (MSVC, MinGW GCC, MinGW Clang). Dữ liệu hiệu năng 30×1.000 hoàn chỉnh ở cả hai nền tảng, làm rõ vai trò của SHA-NI, bất đối xứng RSA/ECDSA và sự đánh đổi kích thước/tốc độ so với ML-DSA ở Lab 6.

---

## 10. Tài liệu tham khảo

1. NIST, *FIPS 186-5 — Digital Signature Standard (DSS)*, 2023.
2. T. Pornin, *RFC 6979 — Deterministic Usage of the Digital Signature Algorithm (DSA) and Elliptic Curve Digital Signature Algorithm (ECDSA)*, 2013.
3. K. Moriarty et al., *RFC 8017 — PKCS #1: RSA Cryptography Specifications Version 2.2*, 2016.
4. NIST, *SP 800-186 — Recommendations for Discrete Logarithm-based Cryptography: Elliptic Curve Domain Parameters*, 2023.
5. OpenSSL 3.2/4.0 documentation — `EVP_DigestSignInit_ex`, `OSSL_SIGNATURE_PARAM_NONCE_TYPE`, `RSA_PKCS1_PSS_PADDING`.
6. Catch2 v2.13.10 documentation.
7. Đề bài Lab 5 (`docs/Lab5.txt`) và blueprint (`docs/blueprint/labs/lab5.md`).

---

## 11. Phụ lục

### Phụ lục A — Bảng tổng hợp hiệu năng đầy đủ (Ubuntu GCC & Windows MSVC)

| Thuật toán | Phép | Cỡ | Ubu mean (ms) | Ubu median (ms) | Ubu CI95 (ms) | Win mean (ms) | Win median (ms) | Win CI95 (ms) |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| ecdsa-p256 | keygen | 0 | 0,014 | 0,014 | 0,000 | 0,031 | 0,031 | 0,000 |
| ecdsa-p256 | sign | 1 KiB | 0,023 | 0,023 | 0,000 | 0,038 | 0,037 | 0,001 |
| ecdsa-p256 | sign | 16 KiB | 0,032 | 0,032 | 0,000 | 0,056 | 0,057 | 0,001 |
| ecdsa-p256 | sign | 1 MiB | 0,631 | 0,632 | 0,001 | 1,734 | 0,936 | 0,481 |
| ecdsa-p256 | sign | 8 MiB | 4,927 | 4,922 | 0,005 | 23,132 | 24,337 | 1,237 |
| ecdsa-p256 | verify | 1 KiB | 0,059 | 0,058 | 0,000 | 0,093 | 0,088 | 0,007 |
| ecdsa-p256 | verify | 16 KiB | 0,068 | 0,068 | 0,000 | 0,098 | 0,095 | 0,003 |
| ecdsa-p256 | verify | 1 MiB | 0,668 | 0,668 | 0,002 | 2,924 | 2,768 | 0,205 |
| ecdsa-p256 | verify | 8 MiB | 4,954 | 4,953 | 0,003 | 9,997 | 9,008 | 1,052 |
| ecdsa-p384 | keygen | 0 | 0,736 | 0,736 | 0,002 | 1,159 | 1,155 | 0,005 |
| ecdsa-p384 | sign | 1 KiB | 0,783 | 0,782 | 0,003 | 1,241 | 1,208 | 0,022 |
| ecdsa-p384 | sign | 16 KiB | 0,796 | 0,796 | 0,002 | 1,454 | 1,420 | 0,101 |
| ecdsa-p384 | sign | 1 MiB | 2,151 | 2,151 | 0,001 | 3,317 | 3,265 | 0,128 |
| ecdsa-p384 | sign | 8 MiB | 12,813 | 12,998 | 0,308 | 17,766 | 17,312 | 0,428 |
| ecdsa-p384 | verify | 1 KiB | 0,635 | 0,635 | 0,001 | 1,025 | 0,993 | 0,025 |
| ecdsa-p384 | verify | 16 KiB | 0,655 | 0,655 | 0,001 | 1,120 | 0,992 | 0,070 |
| ecdsa-p384 | verify | 1 MiB | 2,012 | 2,011 | 0,002 | 3,039 | 2,854 | 0,124 |
| ecdsa-p384 | verify | 8 MiB | 12,520 | 12,535 | 0,256 | 17,233 | 16,922 | 0,358 |
| rsa-pss-3072 | keygen | 0 | 163,593 | 137,129 | 38,473 | 207,739 | 220,194 | 34,365 |
| rsa-pss-3072 | sign | 1 KiB | 0,752 | 0,750 | 0,001 | 1,230 | 1,210 | 0,063 |
| rsa-pss-3072 | sign | 16 KiB | 0,765 | 0,764 | 0,002 | 1,182 | 1,177 | 0,024 |
| rsa-pss-3072 | sign | 1 MiB | 1,352 | 1,352 | 0,001 | 2,117 | 2,031 | 0,090 |
| rsa-pss-3072 | sign | 8 MiB | 6,054 | 6,107 | 0,088 | 8,486 | 8,326 | 0,217 |
| rsa-pss-3072 | verify | 1 KiB | 0,037 | 0,037 | 0,000 | 0,053 | 0,052 | 0,000 |
| rsa-pss-3072 | verify | 16 KiB | 0,046 | 0,046 | 0,000 | 0,071 | 0,069 | 0,002 |
| rsa-pss-3072 | verify | 1 MiB | 0,647 | 0,647 | 0,001 | 0,940 | 0,899 | 0,026 |
| rsa-pss-3072 | verify | 8 MiB | 5,026 | 4,951 | 0,059 | 7,456 | 7,343 | 0,233 |

### Phụ lục B — Ví dụ tái lập nhanh qua CLI

```bash
cd lab05
scripts/build_linux.sh gcc
./build/ubuntu-gcc/sigtool --kat kat/signature_vectors.json
./build/ubuntu-gcc/sigtool keygen --algo ecdsa-p256 --pub ec.pub --priv ec.priv
./build/ubuntu-gcc/sigtool sign   --algo ecdsa-p256 --text "NT219" --priv ec.priv --out ec.sig --impl formula
./build/ubuntu-gcc/sigtool verify --algo ecdsa-p256 --text "NT219" --sig ec.sig --pub ec.pub --impl evp
```

### Phụ lục C — Danh mục bằng chứng

| Đường dẫn | Nội dung |
|---|---|
| `kat/signature_vectors.json` | 4 vector KAT (RFC 6979 A.2.5/A.2.6, OpenSSL P-256 & RSA-PSS-3072) |
| `output/ubuntu/test_results/build_gcc.log` | Log build Ubuntu GCC + OpenSSL 4.0.2 |
| `output/ubuntu/test_results/ctest_gcc.txt` | CTest 6/6 trên Ubuntu GCC (OpenSSL 4.0.2) |
| `output/ubuntu/test_results/ctest_gcc_system_openssl355.txt` | CTest 6/6 trên Ubuntu GCC (system OpenSSL 3.5.5) |
| `output/ubuntu/test_results/kat_gcc.txt` | KAT 4/4 Ubuntu GCC |
| `output/ubuntu/test_results/environment.txt`, `environment_system_openssl355.txt` | Thông tin môi trường kiểm thử Ubuntu |
| `output/windows/test_results/ctest_msvc.txt`, `ctest_gcc.txt`, `ctest_clang.txt` | CTest 6/6 Windows (kèm số assertion) |
| `output/windows/test_results/kat_msvc.txt`, `kat_gcc.txt`, `kat_clang.txt` | KAT 4/4 Windows |
| `output/ubuntu/benchmarks/bench_ubuntu_gcc_signatures.csv` | 810 dòng dữ liệu benchmark Ubuntu |
| `output/ubuntu/benchmarks/summary_gcc.csv`, `bench_environment.txt` | Thống kê và log môi trường benchmark Ubuntu |
| `output/ubuntu/benchmarks/graph/*.png` | Đồ thị keygen/sign/verify Ubuntu |
| `output/windows/benchmarks/bench_windows_msvc_signatures.csv` | 810 dòng dữ liệu benchmark Windows |
| `output/windows/benchmarks/summary_msvc.csv`, `bench_environment.txt` | Thống kê và log môi trường benchmark Windows |
| `output/windows/benchmarks/graph/*.png` | Đồ thị keygen/sign/verify Windows |
| `output/compare/cross_platform_summary.csv` | Bảng so sánh 27 dòng Ubuntu vs Windows (mean & median) |
| `output/compare/graph/*.png` | 9 biểu đồ và heatmap so sánh đa nền tảng (sinh bằng `scripts/plot_crossplatform.py`) |

### Phụ lục D — Cam kết liêm chính học thuật

**Tuyên bố tính nguyên bản:** Mã nguồn, bộ kiểm thử và báo cáo này do tác giả thực hiện cho học phần NT219. OpenSSL được dùng làm nhà cung cấp mật mã chính và công cụ kiểm chứng chéo; Catch2 dùng cho unit test. Các khóa sử dụng trong repo và demo chỉ là khóa kiểm thử.

**Khai báo hỗ trợ công cụ:** Trợ lý AI hỗ trợ tổng hợp bảng số liệu trực tiếp từ tệp CSV, kiểm tra chéo đường dẫn bằng chứng và định dạng báo cáo. Không có số liệu hiệu năng hay nhật ký kiểm thử nào được tạo thủ công; mọi kết quả đều truy vết được về `output/`.

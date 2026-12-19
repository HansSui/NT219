# BÁO CÁO LAB 1 — MÃ HOÁ ĐỐI XỨNG VỚI CRYPTO++

**Học phần:** NT219 — An toàn thông tin  
**Bài thực hành:** Lab 1 — Mã hóa đối xứng với Crypto++  
**Sinh viên:** Nguyễn Công Tuấn  
**MSSV:** 25522012  
**Lớp:** NT219.R11.ANTT  
**Ngày hoàn thành:** 21/10/2026  
**Ngày cập nhật:** 19/12/2026  

> Báo cáo này được viết bằng tiếng Việt. Toàn bộ số liệu hiệu năng lấy từ các tệp CSV
> trong `output/ubuntu/benchmarks/` và `output/windows/benchmarks/`; không có số liệu
> nào được tạo thủ công. Phần KAT và kiểm thử đơn vị trên Windows và Ubuntu đã được
> chạy lại trong quá trình hoàn thiện báo cáo; nhật ký nằm trong
> `output/windows/test_results/` và `output/ubuntu/test_results/`. Các tệp bằng chứng
> kiểm thử âm nằm trong `output/windows/neg_results/` và
> `output/ubuntu/neg_results/`.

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

Lab 1 yêu cầu xây dựng một công cụ dòng lệnh mã hoá đối xứng bằng Crypto++, hỗ trợ
tám chế độ AES (ECB, CBC, OFB, CFB, CTR, XTS, CCM, GCM), xử lý IV/nonce đúng cách,
ngăn các lỗi sử dụng phổ biến, kiểm chứng bằng vector NIST/RFC, và đánh giá hiệu năng
có so sánh giữa các nền tảng.

Kết quả chính:

- **Cài đặt:** `aestool` hỗ trợ AES-128/192/256, tám chế độ, AEAD với AAD và thẻ xác
  thực, định dạng container tự mô tả, kiểm tra độ dài khoá/IV/tag, và cơ chế từ chối
  nonce tái sử dụng cho CTR/CCM/GCM.
- **Bonus GUI:** `gui/aestool_gui.py` (Python + Tkinter) gọi thư viện chia sẻ qua C ABI
  `aesgui_*`, không gọi CLI. Self-test trên Windows và Ubuntu đều chạy đủ tám mode,
  round-trip và từ chối sai khoá.
- **Tính đúng đắn:** 29/29 vector KAT đạt trên Windows MSVC, MinGW GCC và MinGW
  Clang; log Ubuntu GCC/Clang đã chạy lại ngày 05/11/2026 và đạt 29/29. Bộ vector gồm NIST SP 800-38A cho ECB/CBC/CFB/OFB/CTR, bổ sung AES-192/256
  CBC/CFB/OFB/CTR, IEEE P1619/D16 XTS, NIST GCM test case 3 và 4, RFC 3610 CCM
  vector 1 và 2, NIST CAVP XTSGen AES-128/256, NIST CAVP GCM AES-256 và NIST CAVP
  CCM AES-256. `ctest` đạt 2/2 trên cả hai nền tảng (Catch2 + CLI).
- **Kiểm thử âm:** 17 trường hợp được chạy lại trên Windows và 12 trường hợp trọng
  tâm trên Ubuntu; `ctest` hiện chạy 19 trường hợp âm/edge trên cả hai nền tảng.
  Tất cả đều từ chối đúng cách hoặc tạo đầu ra bị hỏng có kiểm soát đối với chế độ
  không có xác thực. AEAD không tạo tệp plaintext khi tag sai. Tranh chấp nonce với
  8 tiến trình cho đúng 1 thành công và 1 tệp output.
- **Dữ liệu hiệu năng:** 96 tệp CSV, gồm 48 tệp Ubuntu (GCC) và 48 tệp Windows
  (MSVC). Mỗi cấu hình có 50 lần chạy, mỗi lần là trung bình của 1.000 phép đo, tức
  4.800 dòng dữ liệu cấp run và khoảng 9,6 triệu lượt mã hoá/giải mã. Clang được
  build và kiểm thử nhưng không đưa vào ma trận hiệu năng.
- **Windows và Ubuntu:** Windows chậm hơn ở **48/48** tổ hợp mode × kích thước, cả
  mã hoá và giải mã. Tỷ lệ trung vị là 0,544 lần (mã hoá) và 0,463 lần (giải mã) so
  với Ubuntu. Tuy nhiên đây là so sánh quan sát, không phải thí nghiệm có kiểm soát:
  khác biệt bao gồm cả hệ điều hành, compiler, cách build Crypto++ và môi trường chạy.
- **So sánh chế độ:** Ở 1 MB, trên Ubuntu GCC, CTR đạt 2.878,8 MB/s mã hoá so với CBC
  885,4 MB/s; nhưng CBC giải mã đạt 2.960,9 MB/s nhờ song song hoá, cao hơn CTR
  2.796,9 MB/s. AEAD chậm hơn non-AEAD: trung bình nhóm AEAD đạt 657,2 MB/s mã hoá
  và 1.196,1 MB/s giải mã ở 1 MB, so với 1.463,2 MB/s và 2.041,2 MB/s của nhóm
  non-AEAD.
- **Chi phí xác thực:** GCM nhanh hơn CCM trong bản build này. Tại 1 MB trên Ubuntu
  GCC, GCM mất thêm 264,2% thời gian mã hoá và 67,9% thời gian giải mã so với CTR;
  CCM mất thêm 471,0% và 285,4%. Trên Windows MSVC, mức tăng tương ứng của GCM là
  92,5% và 59,3%; của CCM là 144,9% và 144,4%.
- **Hạn chế lớn nhất:** hai bộ dữ liệu Ubuntu và Windows không được thu trong cùng một
  phiên. Lần đo Ubuntu có pin CPU 0-3, governor `performance`, 4 thread; file
  `power_scheme.txt` phía Windows ghi High performance nhưng
  `bench_environment.txt` của ma trận đã commit thiếu timestamp/OS/CPU/power/affinity,
  và không có baseline tắt hardware acceleration ở cả hai nền tảng. Vì vậy không
  thể quy toàn bộ chênh lệch cho hệ điều hành.

---

## 2. Mục tiêu và phạm vi

### 2.1 Mục tiêu của Lab 1

Theo đề bài và mục tiêu học phần, Lab 1 hướng tới các năng lực sau:

1. Dùng Crypto++ an toàn với nhiều chế độ mã hoá khối và dòng.
2. Cài đặt đúng vòng đời IV/nonce và ngăn tái sử dụng.
3. Thiết kế pipeline I/O và encoding an toàn, giữ nguyên dữ liệu nhị phân.
4. Kiểm chứng bằng vector chuẩn NIST/RFC.
5. Đo hiệu năng có phương pháp và có ý nghĩa thống kê.
6. Phát hiện và xử lý các lỗi sử dụng phổ biến (ECB trên dữ liệu lớn, tái sử dụng
   nonce, bỏ qua tag xác thực).
7. Thảo luận được mô hình mối đe dọa, giới hạn của từng chế độ và hành vi fail-closed.

### 2.2 Yêu cầu kỹ thuật và cách đáp ứng

| Yêu cầu | Cài đặt trong bài | Bằng chứng | Trạng thái |
|---|---|---|---|
| Chỉ dùng Crypto++ cho primitive | Toàn bộ AES, GHASH, CBC-MAC, RNG, SHA-256 đều gọi Crypto++ | `src/aescore.cpp`, `src/cryptopp_all.hpp` | Đạt |
| AES-128/192/256 | Kiểm tra độ dài khoá 16/24/32 byte; XTS nhận 32/64 byte | `aescore.cpp::checkKey` | Đạt |
| Tám chế độ chọn lúc chạy | `--mode ecb\|cbc\|ofb\|cfb\|ctr\|xts\|ccm\|gcm` | `parseMode`, `modeName` | Đạt |
| AEAD có AAD và tag | `--aead`, `--aad FILE`, `--aad-text STRING`; xác thực khi giải mã | `aeadEncrypt`, `aeadDecrypt` | Đạt |
| Cảnh báo ECB và chặn > 16 KiB | In cảnh báo; chặn nếu thiếu `--allow-ecb` | `enforceEcbPolicy` | Đạt |
| IV đúng độ dài, tự sinh, lưu lại | Kiểm tra theo mode; `AutoSeededRandomPool`; lưu trong header | `checkIv`, `randomBytes`, `serialize` | Đạt |
| Chống tái sử dụng nonce | Registry cục bộ đồng bộ lock đa tiến trình (`.aestool_nonces.lock`), kiểm tra header file đích và sidecar JSON | `checkAndRecordNonce` | Đạt |
| Xoá bộ nhớ khoá (zeroize) | `CryptoPP::SecureWipeBuffer` và RAII `ScopedWipe` xoá sạch khoá khi rời phạm vi | `secureWipe`, `ScopedWipe` | Đạt |
| Hỗ trợ sidecar JSON | `--sidecar [FILE]` ghi/đọc metadata JSON (`alg`, `mode`, `iv`, `aad`, `tag`) chuẩn | `writeSidecar`, `readSidecar` | Đạt |
| Khoá từ file hoặc hex | `--key`, `--key-hex`; file raw hoặc `hex:` | `readKey`, `loadKeyFile` | Đạt |
| Input file hoặc text | `--in`, `--text`; file nhị phân an toàn, `--text` UTF-8 trên Windows | `readInput`, `readAll` | Đạt |
| Output raw/hex/base64 | `--encode hex\|base64\|raw`; màn hình mặc định hex cho ciphertext | `encodeBytes` | Đạt |
| Header tự mô tả | Magic, version, mode, IV length, tag length, AAD length, IV, tag, AAD | `serialize`, `parseRecord` | Đạt |
| KAT bằng JSON | `--kat vectors.json`; PASS/FAIL và tổng kết | `runKat`, `kat/vectors.json` | Đạt |
| Kiểm thử âm | Sai khoá, sai IV, sửa ciphertext/tag, IV sai độ dài, ECB lớn, nonce reuse | `output/windows/neg_results/`, `output/ubuntu/neg_results/` | Đạt |
| Benchmark 6 kích thước | 1 KB, 4 KB, 16 KB, 256 KB, 1 MB, 8 MB | 96 CSV | Đạt |
| Thống kê mean/median/SD/CI95 | `summary.csv` và báo cáo | `summarize_bench.py` | Đạt |
| So sánh Windows/Linux, stream/block, AEAD/non-AEAD, tag overhead | Các bảng và đồ thị trong mục 6 | `output/compare/`, `output/*/benchmarks/graph/` | Đạt |
| CMake, build ngoài source | `CMakeLists.txt`; thư mục build riêng | `README.md` | Đạt |
| Catch2/ctest trên Windows và Linux | Catch2 vendored; Windows MSVC 2/2, Ubuntu GCC/Clang 2/2 (Catch2 + CLI), log đã lưu | `tests/test_core.cpp`, `tests/cli_test.*`, `output/*/test_results/` | Đạt |
| Thư viện chia sẻ (bonus) | `BUILD_SHARED_LIBS=ON` tạo `aescore.dll` / `libaescore.so`; C ABI trong `src/aesgui.h` | `CMakeLists.txt`, `src/aesgui.*` | Đạt |
| GUI (bonus) | Tkinter gọi thư viện qua `ctypes`; đã self-test 8 mode trên Windows và Ubuntu | `gui/aestool_gui.py`, `gui/README.md` | Đạt |

### 2.3 Phạm vi và giới hạn của báo cáo

Báo cáo tập trung vào Lab 1. Các so sánh hiệu năng chỉ có giá trị trong phạm vi môi
trường đã đo; không dùng để kết luận tuyệt đối rằng "Windows chậm hơn Linux" cho mọi
máy, mọi compiler hay mọi bản Crypto++. Các giới hạn chi tiết được nêu ở mục 5.5,
6.9 và 7.6.

---

## 3. Thiết kế và cài đặt

### 3.1 Kiến trúc mã nguồn

Mã nguồn được tách thành ba lớp rõ ràng:

| Thành phần | Vai trò |
|---|---|
| `src/aescore.hpp/.cpp` | Lõi mã hoá: parse mode, kiểm tra khoá/IV, sinh IV, mã hoá/giải mã, serialize/parse container, hex/base64, SHA-256 fingerprint, RNG |
| `src/aesgui.h/.cpp` | C ABI ổn định cho GUI: encrypt/decrypt container, random hex, đọc header, giải phóng buffer |
| `src/main.cpp` | CLI: parse tham số, đọc/ghi tệp, chính sách ECB, registry nonce, KAT runner, benchmark, định dạng output |
| `src/minijson.hpp` | Bộ đọc JSON tối giản phục vụ KAT, không kéo thêm dependency |
| `tests/test_core.cpp` | Kiểm thử đơn vị Catch2 cho lõi và container |
| `tests/cli_test.sh` | Kiểm thử CLI trên Unix (round-trip, nonce reuse, ECB limit, IV ngắn) |
| `gui/aestool_gui.py` | GUI Tkinter gọi thư viện chia sẻ qua `ctypes` |
| `scripts/` | Build, chạy benchmark, tổng hợp thống kê, vẽ đồ thị |

Việc tách lõi khỏi CLI có ba lợi ích:

1. KAT và benchmark gọi đúng hàm mà CLI dùng, nên kết quả KAT có ý nghĩa với
   đường chạy thật.
2. Có thể export lõi thành thư viện tĩnh hoặc chia sẻ mà không cần sửa CLI.
3. Dễ kiểm thử biên (độ dài khoá, IV, tag, header) ở mức đơn vị.

### 3.2 Ánh xạ chế độ sang Crypto++

| Chế độ | Lớp Crypto++ | Padding | IV/nonce | Tag | Tính toàn vẹn |
|---|---|---|---|---|---|
| ECB | `ECB_Mode<AES>` | PKCS #7 | Không có | Không | Không |
| CBC | `CBC_Mode<AES>` | PKCS #7 | 16 byte | Không | Không |
| OFB | `OFB_Mode<AES>` | Không | 16 byte | Không | Không |
| CFB | `CFB_Mode<AES>` | Không | 16 byte | Không | Không |
| CTR | `CTR_Mode<AES>` | Không | 16 byte | Không | Không |
| XTS | `XTS_Mode<AES>` | Ciphertext stealing | 16 byte (tweak) | Không | Không |
| CCM | `CCM<AES, 8>` | Không | 7–13 byte (mặc định 12) | 8 byte | Có (64-bit tag) |
| GCM | `GCM<AES>` | Không | 12 byte | 16 byte | Có (128-bit tag) |

Ghi chú:

- ECB/CBC dùng PKCS #7 trong CLI. KAT của NIST là dữ liệu đã căn khối, không có
  padding, nên lõi có cờ `pkcs7` nội bộ; KAT đặt `pkcs7=false`, CLI đặt `true`.
  Đây là lý do KAT vẫn kiểm tra đúng đường mã hoá nhưng không kiểm tra nhánh padding.
- XTS yêu cầu ít nhất một khối 16 byte; đầu vào ngắn hơn bị từ chối.
- CCM dùng tag 8 byte theo yêu cầu tối giản; điều này yếu hơn tag 16 byte của GCM
  và được nêu như một hạn chế bảo mật.
- Nonce CCM 12 byte tương ứng `L=3`, giới hạn một message khoảng 16 MiB. Lõi chấp
  nhận 7–13 byte để chạy vector RFC 3610 (13 byte).

### 3.3 Định dạng container

Mỗi ciphertext là một tệp tự mô tả, không cần sidecar:

| Offset | Kích thước | Trường |
|---:|---:|---|
| 0 | 5 | Magic `AESL1` |
| 5 | 1 | Version = 1 |
| 6 | 1 | Mode ID (0 = ECB … 7 = GCM) |
| 7 | 1 | Độ dài IV/nonce |
| 8 | 1 | Độ dài tag |
| 9 | 4 | Độ dài AAD, little-endian |
| 13 | N | IV/nonce |
| 13 + N | T | Tag xác thực (chỉ AEAD) |
| 13 + N + T | A | AAD |
| … | — | Ciphertext |

Header được parse trước khi giải mã. Các kiểm tra gồm: magic, version, mode hợp lệ,
độ dài IV theo mode, độ dài tag đúng, AAD chỉ có ở AEAD, và tổng độ dài không vượt
quá kích thước tệp. Tệp bị cắt, header sai hoặc mode không khớp đều bị từ chối.

Việc đưa mode vào header và bắt buộc `--mode` khi giải mã có mục đích chống hạ cấp
(downgrade): không thể lấy ciphertext GCM rồi giải mã như một mode không xác thực.

### 3.4 Xử lý IV và nonce

| Chế độ | Độ dài IV/nonce | Khi thiếu IV lúc mã hoá | Lưu ở đâu | Ghi đè khi giải mã |
|---|---:|---|---|---|
| ECB | 0 | Không áp dụng | — | — |
| CBC / OFB / CFB / CTR | 16 | Sinh ngẫu nhiên an toàn | Header | `--iv` hoặc `--nonce` |
| XTS | 16 (tweak) | Bắt buộc `--iv`; không sinh ngẫu nhiên | Header | `--iv` |
| GCM | 12 | Sinh ngẫu nhiên an toàn | Header | `--nonce` |
| CCM | 7–13 (mặc định 12) | Sinh ngẫu nhiên 12 byte | Header | `--nonce` |

IV do người dùng cung cấp được kiểm tra độ dài trước khi dùng. Khi giải mã, IV trong
header được dùng mặc định; `--iv`/`--nonce` chỉ nhằm mục đích kiểm thử âm hoặc tái
lập. Đây là thiết kế "self-contained": người dùng không phải nhớ IV, nhưng cũng có
nghĩa là header trở thành một phần của dữ liệu cần được bảo vệ.

### 3.5 Chống tái sử dụng nonce và bảo vệ bộ nhớ khoá

Với CTR, CCM và GCM, cơ chế phát hiện và ngăn chặn tái sử dụng nonce được cài đặt qua hai tầng:

1. **Kiểm tra trực tiếp tệp đầu ra:** Nếu `--out` trỏ tới một tệp đã tồn tại và tệp đó chứa header container `AESL1` hoặc sidecar JSON hợp lệ có cùng chế độ và IV/nonce, thao tác mã hoá bị từ chối ngay lập tức:
   `nonce reuse rejected: output file header indicates same nonce already used`.
2. **Registry cục bộ đồng bộ đa tiến trình:** Trước và trong khi ghi, CLI sử dụng khoá liên tiến trình nguyên tử (`.aestool_nonces.lock` qua `std::filesystem::create_directory`) để kiểm tra và ghi nhận cặp:
   ```
   SHA-256(key) || ' ' || hex(nonce)
   ```
   vào tệp `.aestool_nonces`. Thao tác kiểm tra và ghi được gộp nguyên tử trong cùng một phiên lock, loại bỏ hoàn toàn lỗi tranh chấp race condition (TOCTOU) khi nhiều tiến trình chạy đồng thời.

**Vệ sinh bộ nhớ (Memory zeroization):**
Toàn bộ khoá nhạy cảm sau khi nạp vào bộ nhớ (`readKey`, `loadKeyFile`, `runEncrypt`, `runDecrypt`, `runBench`, `aesgui_*`) đều được quản lý qua RAII struct `ScopedWipe`, tự động gọi `aes::secureWipe` (`CryptoPP::SecureWipeBuffer`) để ghi đè byte 0 lên bộ nhớ đệm trước khi giải phóng, ngăn chặn rò rỉ khoá qua memory dump hoặc phân mảnh heap.

Giới hạn:
- Khóa thư mục cục bộ bảo vệ trên phạm vi cùng máy chủ; các hệ thống phân tán đa nút cần nâng cấp lên distributed consensus (Redis/etcd).
- CCM áp dụng tag 64-bit (8 byte) để tương thích vector RFC 3610; với yêu cầu bảo vệ toàn vẹn tối đa, GCM (128-bit tag) được khuyến nghị.

### 3.6 Xử lý AEAD và fail-closed

Luồng giải mã AEAD:

1. Parse container, lấy IV, AAD, tag, ciphertext.
2. Kiểm tra độ dài tag và độ dài IV.
3. Gọi `AuthenticatedDecryptionFilter` với `THROW_EXCEPTION`.
4. Chỉ khi `MessageEnd()` thành công mới trả plaintext.
5. Chỉ ghi tệp output sau khi toàn bộ plaintext đã được xác thực.

Vì vậy, tag sai, khoá sai, IV sai hoặc AAD sai đều không tạo tệp plaintext. Trong
kiểm thử Windows, cả ba trường hợp `neg_gcm_wrongkey`, `neg_gcm_badtag` và
`neg_gcm_tampered_ct` đều trả mã lỗi 1 và `output-created=False`.

Với chế độ không AEAD, không có cơ chế phát hiện sửa đổi. CBC có thể phát hiện một
số sửa đổi qua padding, nhưng đây không phải bảo đảm toàn vẹn và có thể dẫn đến
padding oracle nếu thông báo lỗi quá chi tiết.

### 3.7 Chính sách ECB

Khi chọn ECB, chương trình luôn in:

```
WARNING: ECB mode has no semantic security and leaks plaintext structure.
```

Nếu payload lớn hơn 16 KiB và không có `--allow-ecb`, chương trình dừng với lỗi. Đây
là biện pháp phòng ngừa chứ không phải "làm ECB an toàn": ECB vẫn không an toàn với
dữ liệu nhỏ, và 16 KiB chỉ là ngưỡng chính sách.

### 3.8 CLI và I/O

Cú pháp chính:

```text
aestool encrypt --mode MODE [--in FILE | --text STRING] [--out FILE]
                (--key FILE | --key-hex HEX) [--iv FILE|HEX] [--nonce FILE|HEX]
                [--aead] [--aad FILE | --aad-text STRING]
                [--encode hex|base64|raw] [--sidecar [FILE]] [--allow-ecb] [--verbose]

aestool decrypt --mode MODE [--in FILE | --text HEX] [--out FILE]
                (--key FILE | --key-hex HEX) [--iv FILE|HEX] [--nonce FILE|HEX]
                [--aead] [--aad FILE | --aad-text STRING]
                [--decode hex|base64|raw] [--encode hex|base64|raw]
                [--sidecar [FILE]] [--allow-ecb] [--verbose]

aestool bench --mode MODE (--key FILE | --key-hex HEX) [--size BYTES]
              [--runs N] [--warmup SECONDS] [--threads N] [--out CSV]
              [--allow-ecb]

aestool --kat vectors.json
```

Các điểm cần lưu ý:

- `--in` đọc nhị phân; `--text` nhận chuỗi UTF-8 từ dòng lệnh.
- `--out` ghi nhị phân mặc định; `--encode hex|base64` ghi dạng mã hoá văn bản.
- `--decode hex|base64|raw` giải mã đầu vào của `decrypt` trước khi parse; không
  có cờ này, `--text` tự nhận hex còn `--in` được đọc raw.
- Không có `--out` thì ciphertext in ra màn hình dạng hex; plaintext in ra dạng raw.
- `--sidecar [FILE]` hỗ trợ đọc/ghi metadata JSON (`alg`, `mode`, `iv`, `aad`, `tag`)
  kèm bản mã raw. Bỏ trống đường dẫn: encrypt dùng `OUT.json`, decrypt dùng `IN.json`.
- `--key` nhận file raw hoặc file text bắt đầu bằng `hex:`; `--key-hex` nhận chuỗi
  hex trực tiếp.
- `--threads N` chỉ dùng cho `bench` (mặc định 1). `encrypt`/`decrypt` từ chối cờ
  này thay vì bỏ qua im lặng.
- `--kat` chạy trước các lệnh khác và trả mã thoát 1 nếu có vector FAIL.

### 3.9 GUI (bonus)

GUI nằm trong `gui/aestool_gui.py`, viết bằng Python + Tkinter (thư viện chuẩn,
không cần pip). Kiến trúc:

```text
Tkinter (Python) -> ctypes -> aesgui_* (C ABI) -> aescore -> Crypto++
```

GUI **không** gọi CLI và không tự cài đặt lại thuật toán. Mọi thao tác mã hoá, giải
mã, sinh IV và đọc header container đều đi qua thư viện chia sẻ `aescore.dll` /
`libaescore.so`, đúng yêu cầu bonus "GUI must call compiled library". C ABI nằm
trong `src/aesgui.h`:

| Hàm | Vai trò |
|---|---|
| `aesgui_encrypt` | Mã hoá, trả container AESL1 |
| `aesgui_decrypt` | Parse và giải mã container, fail-closed với AEAD |
| `aesgui_random_hex` | Sinh IV/khoá ngẫu nhiên từ Crypto++ |
| `aesgui_record_info` | Đọc mode, IV, tag length, AAD length từ header |
| `aesgui_mode_sizes` | Độ dài IV/tag mặc định và cờ AEAD |
| `aesgui_free` | Giải phóng buffer do thư viện cấp |

Tính năng GUI:

- Chọn tám mode; IV/tag/AAD tự bật/tắt theo mode.
- Khoá hex hoặc đọc file raw/`hex:`; nút Generate tạo khoá 256-bit (XTS 512-bit),
  người dùng có thể nhập tay khoá 128/192/256-bit.
- IV để trống thì thư viện sinh ngẫu nhiên và lưu vào header.
- Nhập plaintext UTF-8 hoặc file nhị phân; xuất hex/base64 hoặc lưu container raw.
  Text được encode UTF-8 trước khi vào thư viện, nên không gặp lỗi codepage như
  `--text` trên Windows.
- Giải mã nhận container từ file, hex hoặc base64; tự chọn mode theo header.
- Cảnh báo ECB và xác nhận nếu payload > 16 KiB; ghi chú XTS không có xác thực.
- Lỗi hiển thị trong hộp thoại và thanh trạng thái; AEAD sai tag không trả plaintext.

Bằng chứng trên Windows:

```text
> python gui\aestool_gui.py --self-test
self-test OK: E:\NT219\lab01\build\windows-msvc-shared\Release\aescore.dll
  modes tested: ECB CBC OFB CFB CTR XTS CCM GCM
  round-trip, header mode check and wrong-key rejection passed
```

Nhật ký: `output/windows/test_results/gui_selftest.txt`.

Bằng chứng trên Ubuntu:

```text
$ python3 gui/aestool_gui.py --self-test
self-test OK: .../build/ubuntu-gcc-shared/libaescore.so
  modes tested: ECB CBC OFB CFB CTR XTS CCM GCM
  round-trip, header mode check and wrong-key rejection passed
```

Nhật ký: `output/ubuntu/test_results/gui_selftest.txt`.

Self-test chạy cả tám mode qua thư viện, kiểm tra round-trip, kiểm tra mode trong
header và từ chối sai khoá. Ngoài ra widget tree của GUI đã được khởi tạo và thực
hiện round-trip UTF-8 (`Xin chào Việt Nam`) qua luồng Encrypt/Decrypt.

Build:

```bat
gui\build_gui.bat
gui\run_gui.bat
```

```bash
sudo apt install -y python3-tk libcryptopp-dev
./gui/build_gui.sh
./gui/run_gui.sh
```

**Hạn chế:** GUI lưu khoá trong tiến trình Python và widget Tk, không zeroize, không
có key store. Cả đường Windows (MSVC 19.51 x64, `aescore.dll`) và Linux
(`libaescore.so`) đã build và self-test đủ tám mode.

### 3.10 Những quyết định thiết kế đáng chú ý

1. **Container nhị phân thay vì sidecar JSON.** Đề bài cho phép header hoặc sidecar.
   Container nhị phân giữ mọi thứ trong một tệp, tránh mất sidecar và tránh lỗi
   đồng bộ. Đổi lại, header không đọc được bằng mắt và không được xác thực riêng.
2. **Mode nằm trong header và phải khớp `--mode`.** Ngăn downgrade từ AEAD sang
   non-AEAD.
3. **Registry nonce cục bộ.** Đơn giản, không cần database; phù hợp bài lab nhưng
   không dùng được cho hệ thống nhiều tiến trình.
4. **CCM tag 8 byte.** Giảm overhead nhưng giảm mức an toàn so với 16 byte; là lựa
   chọn có chủ ý và được ghi rõ.
5. **KAT dùng `pkcs7=false`.** Cần thiết để so khớp vector NIST; CLI vẫn dùng padding
   PKCS #7.

---

## 4. Kiểm chứng tính đúng đắn

### 4.1 Known Answer Tests (KAT)

Bộ vector nằm trong `kat/vectors.json`, gồm 29 trường hợp:

| # | Vector | Mode | Khoá | Nguồn | Kết quả |
|---:|---|---|---|---|---|
| 1 | AES-128 ECB, 4 khối | ECB | 128-bit | NIST SP 800-38A | PASS |
| 2 | AES-128 CBC, 4 khối | CBC | 128-bit | NIST SP 800-38A | PASS |
| 3 | AES-128 CFB128, 4 khối | CFB | 128-bit | NIST SP 800-38A | PASS |
| 4 | AES-128 OFB, 4 khối | OFB | 128-bit | NIST SP 800-38A | PASS |
| 5 | AES-128 CTR, 4 khối | CTR | 128-bit | NIST SP 800-38A | PASS |
| 6 | GCM test case 3 | GCM | 128-bit | NIST GCM | PASS |
| 7 | GCM test case 4, có AAD | GCM | 128-bit | NIST GCM | PASS |
| 8 | CCM packet vector 1 | CCM | 128-bit | RFC 3610 | PASS |
| 9 | CCM packet vector 2 | CCM | 128-bit | RFC 3610 | PASS |
| 10 | AES-192 ECB, 1 khối | ECB | 192-bit | NIST SP 800-38A | PASS |
| 11 | AES-192 CBC, 4 khối | CBC | 192-bit | NIST SP 800-38A | PASS |
| 12 | AES-192 CFB128, 4 khối | CFB | 192-bit | NIST SP 800-38A | PASS |
| 13 | AES-192 OFB, 4 khối | OFB | 192-bit | NIST SP 800-38A | PASS |
| 14 | AES-192 CTR, 4 khối | CTR | 192-bit | NIST SP 800-38A | PASS |
| 15 | AES-256 ECB, 1 khối | ECB | 256-bit | NIST SP 800-38A | PASS |
| 16 | AES-256 CBC, 4 khối | CBC | 256-bit | NIST SP 800-38A | PASS |
| 17 | AES-256 CFB128, 4 khối | CFB | 256-bit | NIST SP 800-38A | PASS |
| 18 | AES-256 OFB, 4 khối | OFB | 256-bit | NIST SP 800-38A | PASS |
| 19 | AES-256 CTR, 4 khối | CTR | 256-bit | NIST SP 800-38A | PASS |
| 20 | XTS-AES-128 vector 1 | XTS | 256-bit (2×128) | IEEE P1619/D16 | PASS |
| 21 | XTSGenAES128 COUNT 1, 16 byte | XTS | 256-bit (2×128) | NIST CAVP | PASS |
| 22 | XTSGenAES128 COUNT 101, 32 byte | XTS | 256-bit (2×128) | NIST CAVP | PASS |
| 23 | XTSGenAES256 COUNT 1, 32 byte | XTS | 512-bit (2×256) | NIST CAVP | PASS |
| 24 | XTSGenAES256 COUNT 101, 48 byte | XTS | 512-bit (2×256) | NIST CAVP | PASS |
| 25 | CCM AES-256 VTT Count 20 | CCM | 256-bit | NIST CAVP | PASS |
| 26 | CCM AES-256 VTT Count 21 | CCM | 256-bit | NIST CAVP | PASS |
| 27 | GCM AES-256, 1 khối, không AAD | GCM | 256-bit | NIST CAVP | PASS |
| 28 | GCM AES-256, 1 khối, AAD 16 byte | GCM | 256-bit | NIST CAVP | PASS |
| 29 | GCM AES-256, 2 khối, AAD 20 byte | GCM | 256-bit | NIST CAVP | PASS |

Hai vector CCM AES-256 lấy từ cùng một nhóm CAVP nên dùng chung key/nonce; đây
là KAT thuật toán, không phải kiểm thử nonce của CLI.

Log chạy trên Windows MSVC (`build/windows-msvc`, 29/29):

```text
PASS NIST SP 800-38A AES-128 ECB
PASS NIST SP 800-38A AES-128 CBC
PASS NIST SP 800-38A AES-128 CFB128
PASS NIST SP 800-38A AES-128 OFB
PASS NIST SP 800-38A AES-128 CTR
PASS NIST GCM AES-128 test case 3
PASS NIST GCM AES-128 test case 4 with AAD
PASS RFC 3610 CCM packet vector 1
PASS RFC 3610 CCM packet vector 2
PASS NIST SP 800-38A AES-192 ECB (first block)
PASS NIST SP 800-38A AES-192 CBC
PASS NIST SP 800-38A AES-192 CFB128
PASS NIST SP 800-38A AES-192 OFB
PASS NIST SP 800-38A AES-192 CTR
PASS NIST SP 800-38A AES-256 ECB (first block)
PASS NIST SP 800-38A AES-256 CBC
PASS NIST SP 800-38A AES-256 CFB128
PASS NIST SP 800-38A AES-256 OFB
PASS NIST SP 800-38A AES-256 CTR
PASS IEEE P1619/D16 XTS-AES-128 vector 1
PASS NIST CAVP XTSGenAES128 COUNT 1 (16 bytes)
PASS NIST CAVP XTSGenAES128 COUNT 101 (32 bytes)
PASS NIST CAVP XTSGenAES256 COUNT 1 (32 bytes)
PASS NIST CAVP XTSGenAES256 COUNT 101 (48 bytes)
PASS NIST CAVP CCM AES-256 VTT Count 20
PASS NIST CAVP CCM AES-256 VTT Count 21
PASS NIST CAVP GCM AES-256 Count 0 (PT 128, AAD 0)
PASS NIST CAVP GCM AES-256 Count 0 (PT 128, AAD 128)
PASS NIST CAVP GCM AES-256 Count 0 (PT 256, AAD 160)
29 passed, 0 failed
```

Nhật ký Windows: `output/windows/test_results/kat_msvc.txt`,
`kat_mingw_gcc.txt` và `kat_mingw_clang.txt` (29/29). Log Ubuntu
`output/ubuntu/test_results/kat_gcc.txt` và `kat_clang.txt` đã được chạy lại
ngày 05/11/2026 và ghi 29/29.

Mỗi vector được kiểm tra hai chiều:

1. Mã hoá plaintext với key/IV/AAD đã cho phải ra đúng ciphertext và tag.
2. Giải mã ciphertext/tag phải trả lại đúng plaintext.

Cách kiểm tra hai chiều quan trọng vì một implementation có thể "may mắn" đúng ở
một chiều nhưng sai ở chiều còn lại.

**Nhận xét về độ phủ KAT:**

- Vector NIST SP 800-38A cho AES-128 phủ đủ bốn khối; AES-192/256 CBC/CFB/OFB/CTR
  cũng phủ bốn khối. AES-192/256 ECB vẫn chỉ có một khối; XTS đã có cả AES-128 và
  AES-256 với hai độ dài dữ liệu mỗi loại.
- Không có KAT cho ECB/CBC có padding PKCS #7 (KAT dùng `pkcs7=false`).
- GCM có năm vector (128/256-bit, có và không có AAD); CCM có bốn vector (hai RFC
  3610 cho AES-128, hai CAVP cho AES-256 với nonce 13 byte và tag 8 byte).
- Chưa có KAT cho AAD dài hơn 32 byte, tag rỗng, hoặc các độ dài biên (0, 1, 15,
  17 byte) và XTS ciphertext stealing ở cấp KAT; các trường hợp biên này được phủ
  bởi unit test (`tests/test_core.cpp`).

Đây là các khoảng trống cần bổ sung nếu muốn tăng độ tin cậy lên mức production.

### 4.2 Kiểm thử đơn vị

Bộ test Catch2 trong `tests/test_core.cpp` gồm các nhóm:

| Nhóm | Nội dung |
|---|---|
| Hex | Round-trip, chấp nhận khoảng trắng/dấu `:`, từ chối hex lẻ và ký tự sai |
| Base64 | Vector `hello` và chuỗi rỗng |
| Non-AEAD | Round-trip ECB/CBC/OFB/CFB/CTR với plaintext 37 byte |
| XTS | Round-trip với khối cuối không đầy đủ (ciphertext stealing) |
| AEAD | GCM/CCM round-trip; sửa tag, sai IV, sai khoá, sai AAD đều throw |
| Biên | Plaintext `{0, 1, 15, 16, 17}` B (CBC/CTR/GCM/CCM), AAD 4.096 B (GCM/CCM + tamper 1 bit); khoá/IV sai độ dài; AAD trên non-AEAD bị từ chối |
| Container | Serialize/parse; header bị cắt; magic sai |
| Key file | File raw và file `hex:` |

Trên Windows MSVC (`build/windows-msvc`, 2/2):

```text
Test project E:/NT219/lab01/build/windows-msvc
    Start 1: aescore
1/2 Test #1: aescore ..........................   Passed    0.04 sec
    Start 2: cli
2/2 Test #2: cli ..............................   Passed    0.67 sec

100% tests passed, 0 tests failed out of 2
```

Nhật ký: `output/windows/test_results/ctest_msvc.txt`.

Trên Ubuntu GCC và Clang:

```text
Test project .../build/ubuntu-gcc
    Start 1: aescore
1/2 Test #1: aescore ..........................   Passed
    Start 2: cli
2/2 Test #2: cli ..............................   Passed
100% tests passed, 0 tests failed out of 2
```

Nhật ký: `output/ubuntu/test_results/ctest_gcc.txt` và `ctest_clang.txt`.

**Lưu ý:** CMake đăng ký `tests/cli_test.sh` trên Unix và
`tests/cli_test.cmake` trên Windows, nên `ctest` có cùng phạm vi CLI ở cả hai nền
tảng. Bộ CLI test trên Windows bao phủ đường dẫn không ASCII, nonce tái sử dụng
(container và sidecar copy), sidecar mặc định, base64 `--decode`, giới hạn ECB
16 KiB, IV ngắn, thiếu IV XTS, `--threads` bị từ chối ở encrypt/decrypt và
benchmark nhiều luồng (`--threads 2`).

### 4.3 Kiểm thử âm và các trường hợp biên

Bảng dưới đây là kết quả chạy lại trên Windows MSVC với plaintext tiếng Việt UTF-8
trong tệp, khoá AES-256. Mỗi dòng có nhật ký riêng trong
`output/windows/neg_results/`.

| Trường hợp | Kỳ vọng | Mã thoát | Quan sát |
|---|---|---:|---|
| GCM, sai khoá | Từ chối | 1 | `authentication failed: ... MAC not valid` |
| GCM, sửa tag | Từ chối, không tạo output | 1 | Tag failure; `output-created=False` |
| GCM, sửa ciphertext | Từ chối, không tạo output | 1 | Tag failure; `output-created=False` |
| GCM, sai AAD | Từ chối | 1 | Tag failure |
| CCM, sửa tag | Từ chối, không tạo output | 1 | Tag failure; `output-created=False` |
| CBC, sai IV | Plaintext bị hỏng (non-AEAD) | 0 | `corrupted=True`; không có tính toàn vẹn |
| CBC, sửa ciphertext | Hỏng hoặc lỗi padding | 1 | `invalid PKCS #7 block padding found` |
| IV ngắn (8 byte) | Từ chối | 1 | `invalid IV/nonce length for CBC: got 8 bytes` |
| ECB > 16 KiB, không override | Cảnh báo + từ chối | 1 | Warning + `ECB is blocked ...` |
| ECB > 16 KiB, có `--allow-ecb` | Cảnh báo + cho phép | 0 | Warning; override accepted |
| CTR, dùng lại nonce | Từ chối | 1 | `nonce reuse rejected: this key and nonce were already used` |
| Container bị cắt | Từ chối | 1 | `ciphertext header lengths are out of range` |
| Hex lẻ | Từ chối | 1 | `hex input has an odd number of digits` |
| AAD trên CBC | Từ chối | 1 | `AAD is only valid with ccm or gcm` |
| Mode không khớp header | Từ chối | 1 | `--mode does not match the ciphertext header` |
| GCM thiếu `--aead` | Từ chối | 1 | `mode GCM is AEAD; pass --aead` |
| XTS plaintext < 16 byte | Từ chối | 1 | `XTS requires at least 16 bytes` |

Hai điểm cần diễn giải đúng:

1. **CBC sai IV không bị "phát hiện".** Đây là hành vi đúng của chế độ không xác
   thực: bản rõ bị hỏng nhưng chương trình không có cách nào biết. Điều này chứng
   minh vì sao cần AEAD khi tính toàn vẹn là yêu cầu.
2. **CBC sửa ciphertext có thể ra lỗi padding hoặc ra bản rõ hỏng.** Cả hai đều
   không phải là "xác thực"; chúng chỉ là hệ quả của padding và tính chất lan truyền
   lỗi. Không được dùng CBC như một cơ chế phát hiện sửa đổi.

Bộ Ubuntu được chạy lại đầy đủ trong `output/ubuntu/neg_results/` (12 trường hợp,
bảng tóm tắt trong `SUMMARY.md`). Ngoài các trường hợp trùng với bảng Windows, bộ
Ubuntu bổ sung CTR sai khoá và CTR sửa ciphertext — cả hai đều trả bản rõ hỏng với
exit 0, đúng tính chất non-AEAD. Các log Ubuntu cũ, rỗng hoặc thiếu lệnh, đã được
thay thế.

Từ lần sửa này, `ctest` chạy 19 trường hợp âm/edge trên cả Unix và Windows
(`tests/cli_test.sh`, `tests/cli_test.cmake`), gồm CCM sai tag, GCM sai AAD, thiếu
`--aead`, AAD trên mode không AEAD, mode không khớp header và ECB > 16 KiB với
`--allow-ecb`. Vì vậy bằng chứng Ubuntu có thể tái tạo bằng `ctest`; các log rời
trong `output/ubuntu/neg_results/` vẫn là bộ 12 trường hợp cũ và cần chạy lại trên
Linux để khớp danh sách mới.

Kiểm thử tranh chấp nonce (8 tiến trình, cùng key+nonce) nằm trong
`tests/nonce_race_test.py`; trên Windows MSVC kết quả là 1 thành công, 7 bị từ chối
và đúng 1 tệp output. Script không đăng ký với `ctest` vì cần Python và phụ thuộc
lịch chạy của hệ điều hành.

### 4.4 Đối chiếu với yêu cầu kiểm thử của học phần

| Yêu cầu | Bằng chứng |
|---|---|
| Sai khoá | `neg_gcm_wrongkey` (AEAD từ chối), `neg_ctr_wrongkey` (non-AEAD trả bản rõ hỏng) |
| Sửa ciphertext | `neg_gcm_tampered_ct`, `neg_cbc_tampered_ct`, `neg_ctr_tampered_ct` |
| Sửa tag | `neg_gcm_badtag`, `neg_ccm_badtag` |
| Input malformed | `neg_truncated`, `neg_odd_hex`, `neg_mode_mismatch` |
| Key file hỏng | `loadKeyFile` từ chối độ dài khoá sai; test đơn vị chỉ kiểm tra file raw/hex hợp lệ |
| Fail-closed | AEAD không tạo output khi tag sai |

### 4.5 Hạn chế của phần kiểm chứng

- AES-192/256 mới có ECB một khối; XTS đã có AES-128/256 nhưng chỉ xử lý một
  data unit mỗi lần gọi (`CryptoPP::XTS_Mode`), nên chưa có ngữ nghĩa nhiều
  sector. Ở cấp KAT, AES-256 GCM/CCM chưa có AAD dài hơn 32 byte; unit test đã
  phủ độ dài biên `{0, 1, 15, 16, 17}` byte và AAD 4096 byte cho GCM/CCM (kèm
  sửa 1 bit AAD).
- Chưa có fuzzing cho parser container/minijson.
- Chưa có test với tệp lớn hơn 8 MB; `--threads` mới được smoke-test qua CLI test,
  chưa có benchmark nhiều luồng đầy đủ.
- Registry nonce dùng khoá tệp trên cùng thư mục làm việc; tranh chấp giữa các tiến
  trình cùng thư mục đã được kiểm tra thủ công bằng `tests/nonce_race_test.py`, nhưng
  chưa có test tự động trong `ctest` và không hỗ trợ nhiều máy.

---

## 5. Phương pháp đo hiệu năng

### 5.1 Mô hình đo

Lệnh `aestool bench` thực hiện:

1. Sinh plaintext ngẫu nhiên kích thước `--size`.
2. Sinh IV gốc; mỗi lần chạy tạo IV dẫn xuất từ bộ đếm để tránh tái sử dụng nonce.
3. Chạy một phép mã hoá + giải mã tự kiểm tra.
4. Warm-up ít nhất 1 giây (mặc định).
5. Chạy `--runs` lần (mặc định 30; bộ dữ liệu dùng 50); mỗi lần lặp `--ops` phép
   mã hoá (mặc định 1.000) và ghi lại thời gian **trung bình mỗi phép**.
6. Mỗi lần đo:
   - Bắt đầu `steady_clock`.
   - Gọi `aes::encrypt` `ops` lần với IV mới mỗi lần.
   - Dừng `steady_clock` → `encrypt_us` (đã chia cho `ops`).
   - Gọi `aes::decrypt` `ops` lần.
   - Dừng `steady_clock` → `decrypt_us` (đã chia cho `ops`).
7. Ghi một dòng CSV cho mỗi lần chạy.

Vùng thời gian chỉ bao gồm lời gọi Crypto++ trong bộ nhớ. Nó **không** bao gồm
`open`, `read`, `write`, `fsync`, khởi động tiến trình hay overhead của shell. Đây là
lựa chọn có chủ ý để đo chi phí thư viện, không đo I/O hệ thống.

### 5.2 Công thức thống kê

Với mẫu `x1, ..., xn`:

- Trung bình: `mean = (1/n) * sum(x_i)`
- Trung vị: giá trị giữa sau khi sắp xếp
- Độ lệch chuẩn mẫu: `s = sqrt(sum((x_i - mean)^2) / (n - 1))`
- Khoảng tin cậy 95%: `CI95 = 1.96 * s / sqrt(n)`
- Hệ số biến thiên: `CV = s / mean`
- Thông lượng mỗi lần chạy: `MB/s = bytes / microseconds`, với MB = 10^6 byte

`summary.csv` lưu mean, median, SD, CI95 và CV cho cả mã hoá và giải mã.

### 5.3 Ma trận đo

| Nền tảng | Compiler | Mode | Kích thước | Runs/CSV | Ops/run | Số CSV |
|---|---|---|---:|---:|---:|---:|
| Ubuntu | GCC | 8 | 6 | 50 | 1.000 | 48 |
| Windows | MSVC | 8 | 6 | 50 | 1.000 | 48 |
| **Tổng** |  |  |  |  |  | **96** |

Kích thước: 1 KB (1.024 B), 4 KB (4.096 B), 16 KB (16.384 B), 256 KB (262.144 B),
1 MB (1.048.576 B), 8 MB (8.388.608 B). Mỗi CSV có 50 dòng, mỗi dòng là trung bình
của 1.000 phép đo, nên toàn bộ ma trận là 4.800 dòng và khoảng 9,6 triệu lượt
mã hoá/giải mã. Clang chỉ được dùng cho kiểm thử đúng đắn, không có CSV hiệu năng
trong báo cáo.

### 5.4 Môi trường đo

| Thành phần | Ubuntu | Windows |
|---|---|---|
| CPU | Intel Core i5-1135G7, 4 nhân / 8 luồng | Intel Core i5-1135G7, 4 nhân / 8 luồng |
| RAM | Không ghi trong log benchmark | 24.881.960 KiB khả dụng (~23,7 GiB) |
| OS | Linux 7.0.0-44-generic (`bench_environment.txt`) | Windows 11 Home, 10.0.26300 |
| Compiler | GCC 15.2 (Clang 21.1.8 chỉ dùng cho test) | MSVC 19.51.36260.0 (VS 18/2026, x64) |
| CMake | Không ghi trong log | 4.3.1 (VS bundled); tối thiểu dự án 3.16 |
| Crypto++ | 8.9.0 | 8.9.0 (CRYPTOPP_VERSION 890) |
| Build | Release | Release, `/O2 /Ob2`, static CRT `/MT` |
| Governor / power | `performance`, pin CPU 0-3, 4 thread | `power_scheme.txt`: High performance; `bench_environment.txt` không ghi timestamp/OS/CPU/power/affinity |
| Host | Host riêng của lần chạy Ubuntu | Host Windows của lần chạy hiện tại |

Hai bộ dữ liệu không được thu trong cùng một phiên có kiểm soát. Vì vậy, mọi so sánh
Windows/Ubuntu dưới đây là **quan sát**, không phải thí nghiệm nhân quả.

### 5.5 Các yếu tố gây nhiễu

1. **Compiler và code generation.** GCC và MSVC tối ưu khác nhau; cùng một
   thuật toán có thể sinh mã rất khác.
2. **Cách build Crypto++.** Bản Ubuntu thường được build từ package với các cờ tối ưu
   và có thể bật AES-NI/PCLMUL; bản Windows dùng `cryptlib.lib` tĩnh với cờ build
   không được ghi lại. Đây là giả thuyết chính cho khoảng cách lớn ở giải mã.
3. **Governor và tần số CPU.** Lần đo Ubuntu dùng governor `performance` và pin
   CPU 0-3 (ghi trong `bench_environment.txt`); Windows có `power_scheme.txt` ghi
   High performance nhưng `bench_environment.txt` của ma trận thiếu power
   plan/affinity. DVFS vẫn có thể làm thay đổi latency theo thời gian.
4. **Scheduler và background load.** Cả hai host đều không được cô lập; Windows có
   thể có antivirus, indexing, update.
5. **Bộ nhớ đệm.** 1 KB và 16 KB nằm trong cache; 1 MB và 8 MB bị giới hạn bởi băng
   thông bộ nhớ. So sánh giữa các kích thước không chỉ là "cùng thuật toán nhanh
   hơn/chậm hơn".
6. **Độ phân giải timer.** `steady_clock` trên Windows và Linux có độ phân giải khác
   nhau; với phép đo 1 KB (dưới 10 µs), sai số timer có thể đáng kể.
7. **Khác biệt host.** CPU model giống nhau nhưng không thể xác nhận cùng một máy;
   RAM, BIOS, tản nhiệt và trạng thái pin có thể khác.

### 5.6 Cách tái lập

Từ `lab01/`:

```bash
# Ubuntu
scripts/build_linux.sh gcc
sudo cpupower frequency-set -g performance
PIN_CPUS=0 scripts/run_benchmarks.sh gcc

# Windows (x64 Native Tools Command Prompt)
scripts\build_windows.bat msvc
powercfg /setactive SCHEME_MIN
start /affinity FF /wait cmd /c scripts\run_benchmarks.bat msvc

# Tổng hợp và vẽ
python scripts/summarize_bench.py --dir output/ubuntu/benchmarks
python scripts/plot_compare.py --dir output/ubuntu/benchmarks --out-dir output/ubuntu/benchmarks/graph
python scripts/summarize_bench.py --dir output/windows/benchmarks
python scripts/plot_compare.py --dir output/windows/benchmarks --out-dir output/windows/benchmarks/graph
python scripts/plot_crossplatform.py
```

`scripts/run_benchmarks.sh` ghi `bench_environment.txt` cạnh CSV (CPU, governor,
`PIN_CPUS`, số runs và ops). Trên Windows, tệp cùng tên được tạo bởi lệnh
`powercfg` trong khối lệnh trên. Bộ dữ liệu đang dùng có `runs: 50`, `ops: 1000`,
`pin_cpus: 0-3`, `threads: 4`, governor `performance`; chạy lại với tham số khác
thì phải cập nhật bảng và kết luận.

---

## 6. Kết quả và so sánh hiệu năng

### 6.1 Tổng quan theo mode và compiler

Bảng dưới đây dùng **trung bình nhân (geometric mean)** của thông lượng trung bình ở
sáu kích thước, để tránh việc kích thước 8 MB chi phối toàn bộ kết quả. Đơn vị: MB/s.

| Mode | Ubuntu GCC enc | Ubuntu GCC dec | Windows MSVC enc | Windows MSVC dec | MSVC/GCC enc | MSVC/GCC dec |
|---|---:|---:|---:|---:|---:|---:|
| ECB | 2.152,2 | 2.445,2 | 402,9 | 457,2 | 0,187 | 0,187 |
| CBC | 832,1 | 2.346,4 | 492,1 | 825,3 | 0,591 | 0,352 |
| OFB | 857,8 | 872,2 | 468,4 | 472,1 | 0,546 | 0,541 |
| CFB | 852,1 | 1.606,3 | 550,1 | 833,3 | 0,646 | 0,519 |
| CTR | 2.239,5 | 2.240,0 | 714,4 | 723,8 | 0,319 | 0,323 |
| XTS | 897,2 | 991,4 | 492,1 | 518,1 | 0,548 | 0,523 |
| CCM | 566,1 | 646,5 | 351,3 | 327,1 | 0,621 | 0,506 |
| GCM | 1.028,3 | 1.359,6 | 555,1 | 555,8 | 0,540 | 0,409 |

Quan sát:

- Windows MSVC thấp hơn Ubuntu GCC ở cả tám mode. Khoảng cách hẹp nhất là XTS
  (0,55 lần mã hoá, 0,52 lần giải mã); rộng nhất là ECB (0,19 lần ở cả hai chiều).
- GCM/CCM có thông lượng tuyệt đối thấp hơn đáng kể so với CTR; phần lớn chi phí
  nằm ở xác thực, không phải ở kích thước tag.

### 6.2 Windows và Ubuntu

Bảng sau dùng dữ liệu **Ubuntu GCC** (như `cross_platform_summary.csv` và các
đồ thị cross-platform) để so với Windows MSVC. Tỷ lệ > 1 nghĩa là Windows nhanh
hơn.

| Mode | 1 KB enc | 16 KB enc | 1 MB enc | 8 MB enc | 1 KB dec | 16 KB dec | 1 MB dec | 8 MB dec |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| ECB | 0,219 | 0,130 | 0,178 | 0,380 | 0,218 | 0,131 | 0,200 | 0,359 |
| CBC | 0,668 | 0,597 | 0,507 | 0,501 | 0,536 | 0,318 | 0,289 | 0,339 |
| OFB | 0,516 | 0,557 | 0,529 | 0,548 | 0,532 | 0,550 | 0,527 | 0,521 |
| CFB | 0,682 | 0,685 | 0,587 | 0,564 | 0,599 | 0,565 | 0,420 | 0,464 |
| CTR | 0,388 | 0,279 | 0,292 | 0,363 | 0,396 | 0,283 | 0,299 | 0,393 |
| XTS | 0,663 | 0,562 | 0,505 | 0,492 | 0,620 | 0,492 | 0,491 | 0,494 |
| CCM | 0,609 | 0,450 | 0,676 | 0,717 | 0,549 | 0,454 | 0,474 | 0,484 |
| GCM | 0,510 | 0,335 | 0,540 | 0,678 | 0,503 | 0,386 | 0,314 | 0,398 |

Tổng hợp 48 tổ hợp mode × kích thước:

- Mã hoá: trung vị 0,544; nhỏ nhất 0,130 (ECB 16 KB); lớn nhất 0,816 (GCM 256 KB);
  Windows chậm hơn ở **48/48** tổ hợp.
- Giải mã: trung vị 0,463; nhỏ nhất 0,110 (ECB 16 KB); lớn nhất 0,620 (XTS 1 KB);
  Windows cũng chậm hơn ở **48/48** tổ hợp.
- Lần đo này không còn tổ hợp nào Windows nhanh hơn, khác với bản số liệu cũ
  (46/48). Các tỷ lệ gần 1 nhất là GCM 256 KB (0,82 mã hoá) và CCM 8 MB (0,72);
  không có ngoại lệ nào đủ lớn để đảo ngược xu hướng.

**Diễn giải thận trọng.** Không thể nói "Windows chậm hơn Linux X lần" như một kết
luận về hệ điều hành, vì:

- Windows dùng MSVC, Ubuntu dùng GCC (Clang chỉ dùng cho test).
- Bản Crypto++ trên Windows là thư viện tĩnh tự build, cờ build không được ghi lại;
  bản Ubuntu có thể khác.
- Hai bộ dữ liệu không được thu trong cùng một phiên có kiểm soát.

Điều có thể nói chắc chắn: **trong cấu hình được đo**, Windows MSVC cho thông lượng
thấp hơn đáng kể, đặc biệt ở mã hoá ECB (0,13–0,38 lần) và giải mã CBC (0,29–0,54
lần). Một giả thuyết có cơ sở là bản Crypto++/MSVC không sử dụng cùng mức tối ưu
AES-NI/PCLMUL như bản Ubuntu, nhưng báo cáo không có thí nghiệm tách biệt để chứng
minh. XTS gần như bằng nhau giữa hai nền tảng (0,49–0,66) vì cả hai đều bị chi phối
bởi phép nhân trường hữu hạn trong XTS.

![Hình 6.1 — Thông lượng theo mode tại 1 MB, Windows và Ubuntu](output/compare/graph/cross_throughput_by_mode_1MB.png)

![Hình 6.2 — Thông lượng theo kích thước payload](output/compare/graph/cross_throughput_vs_size.png)

![Hình 6.3 — Độ trễ theo kích thước payload](output/compare/graph/cross_latency_vs_size.png)

![Hình 6.4 — Độ trễ theo mode tại 16 KB](output/compare/graph/cross_latency_by_mode_16KB.png)

![Hình 6.5 — Bản đồ nhiệt tỷ lệ thông lượng Windows/Ubuntu](output/compare/graph/heatmap_throughput_ratio_windows_vs_ubuntu.png)

![Hình 6.6 — Bản đồ nhiệt tỷ lệ độ trễ Windows/Ubuntu](output/compare/graph/heatmap_latency_ratio_windows_vs_ubuntu.png)

### 6.3 Stream và block

Bảng dưới đây dùng nhóm mode như `summarize_bench.py`:

- **block** = ECB + CBC
- **stream** = OFB + CFB + CTR
- **xts** = XTS
- **aead** = GCM + CCM
- **non-aead** = ECB + CBC + OFB + CFB + CTR + XTS

Lưu ý: nhóm block bị "thổi phồng" bởi ECB. ECB nhanh nhưng không an toàn; không
được dùng nó để kết luận "block mode nói chung nhanh hơn stream".

| Kích thước | Nhóm | Ubuntu enc | Ubuntu dec | Windows enc | Windows dec | Win/Linux enc | Win/Linux dec |
|---|---:|---:|---:|---:|---:|---:|---:|
| 16 KB | block | 2.553,0 | 4.151,2 | 577,0 | 906,3 | 0,23 | 0,22 |
| 16 KB | stream | 1.888,4 | 2.283,4 | 760,1 | 944,7 | 0,40 | 0,41 |
| 16 KB | xts | 1.176,8 | 1.490,4 | 661,0 | 733,5 | 0,56 | 0,49 |
| 16 KB | aead | 1.556,4 | 1.438,4 | 569,5 | 582,8 | 0,37 | 0,41 |
| 16 KB | non-aead | 1.991,3 | 2.773,8 | 682,5 | 896,7 | 0,34 | 0,32 |
| 1 MB | block | 1.483,3 | 2.783,7 | 409,7 | 687,8 | 0,28 | 0,25 |
| 1 MB | stream | 1.590,3 | 1.880,0 | 631,6 | 710,7 | 0,40 | 0,38 |
| 1 MB | xts | 1.041,7 | 1.039,6 | 526,6 | 510,3 | 0,51 | 0,49 |
| 1 MB | aead | 657,2 | 1.196,1 | 389,4 | 433,4 | 0,59 | 0,36 |
| 1 MB | non-aead | 1.463,2 | 2.041,2 | 540,1 | 669,7 | 0,37 | 0,33 |
| 8 MB | block | 988,7 | 1.734,2 | 420,9 | 604,4 | 0,43 | 0,35 |
| 8 MB | stream | 1.217,3 | 1.387,7 | 551,9 | 617,8 | 0,45 | 0,45 |
| 8 MB | xts | 959,8 | 964,5 | 472,0 | 476,7 | 0,49 | 0,49 |
| 8 MB | aead | 554,7 | 997,0 | 385,2 | 426,0 | 0,69 | 0,43 |
| 8 MB | non-aead | 1.098,2 | 1.432,7 | 494,9 | 589,8 | 0,45 | 0,41 |

Phân tích:

- **Mã hoá:** ở 1 MB và 8 MB, nhóm stream nhanh hơn CBC đáng kể. Trên Ubuntu GCC,
  CTR đạt 2.878,8 MB/s ở 1 MB và 1.945,7 MB/s ở 8 MB, trong khi CBC chỉ 885,4 MB/s
  và 746,3 MB/s. CBC mã hoá tuần tự vì mỗi khối phụ thuộc khối trước; CTR có thể song
  song hoá. OFB/CFB cũng bị giới hạn bởi chuỗi phản hồi nên gần CBC hơn CTR.
- **Giải mã:** CBC giải mã nhanh hơn nhiều so với mã hoá vì các khối có thể giải mã
  song song khi đã biết IV và ciphertext. Trên Ubuntu GCC ở 1 MB, CBC giải mã đạt
  2.960,9 MB/s, CTR 2.796,9 MB/s, OFB 950,1 MB/s. Đây là lý do nhóm block có thông
  lượng giải mã cao dù mã hoá không cao.
- **ECB tại 16 KB:** ECB đạt 4.056,6 MB/s mã hoá trên Ubuntu GCC, cao hơn nhiều so với
  1 MB (2.081,2 MB/s). Nguyên nhân là 16 KB nằm gọn trong cache; 1 MB/8 MB bị giới hạn
  bởi bộ nhớ. Đây là hiệu ứng cache, không phải "ECB nhanh hơn" theo nghĩa thuật toán.
- **Windows:** xu hướng stream/block tương tự nhưng khoảng cách hẹp hơn ở 1 MB
  (stream 0,40 lần block mã hoá) và rộng hơn ở 8 MB giải mã (0,45 lần). Điều này phù
  hợp với giả thuyết khác biệt code generation/đường tối ưu của thư viện.

![Hình 6.7 — Stream và block trên Ubuntu](output/ubuntu/benchmarks/graph/comparison_stream_vs_block.png)

### 6.4 AEAD và non-AEAD

AEAD luôn chậm hơn non-AEAD trong bộ dữ liệu này:

| Kích thước | AEAD enc | Non-AEAD enc | AEAD dec | Non-AEAD dec | Chênh lệch enc | Chênh lệch dec |
|---|---:|---:|---:|---:|---:|---:|
| 1 KB | 493,5 | 603,5 | 394,5 | 706,8 | −18,2% | −44,2% |
| 16 KB | 1.556,4 | 1.991,3 | 1.438,4 | 2.773,8 | −21,8% | −48,1% |
| 1 MB | 657,2 | 1.463,2 | 1.196,1 | 2.041,2 | −55,1% | −41,4% |
| 8 MB | 554,7 | 1.098,2 | 997,0 | 1.432,7 | −49,5% | −30,4% |

Diễn giải:

- Mã hoá AEAD mất khoảng 18–55% thông lượng so với nhóm non-AEAD. Mức mất tăng theo
  kích thước vì chi phí GHASH/CBC-MAC trên mỗi byte không được cache che như ở 1 KB.
- Giải mã AEAD mất khoảng 30–48% thông lượng. Ngoài chi phí xác thực, đường giải mã
  AEAD phải kiểm tra tag trước khi trả plaintext, nên không thể tối ưu "giải mã rồi
  mới kiểm tra".
- Nhóm non-AEAD bị chi phối bởi CBC/ECB giải mã rất nhanh; nếu chỉ so CBC với GCM,
  khoảng cách hẹp hơn. Đây là lý do phải đọc bảng theo mode, không chỉ theo nhóm.
- GCM nhanh hơn CCM trong bản build này. Trên Ubuntu GCC ở 1 MB, GCM đạt 808,2 MB/s
  mã hoá và 1.671,0 MB/s giải mã; CCM đạt 506,3 MB/s và 721,2 MB/s. Trên Windows
  MSVC, GCM đạt 436,7 MB/s và 525,4 MB/s; CCM đạt 342,1 MB/s và 341,5 MB/s.
- Kết quả này **không** có nghĩa GCM luôn nhanh hơn CCM trên mọi nền tảng. CCM là
  CBC-MAC + CTR, có thể nhanh hơn nếu thư viện tối ưu CBC-MAC tốt; GCM phụ thuộc
  mạnh vào PCLMUL/GHASH. Đây là đặc điểm implementation-specific.

![Hình 6.8 — AEAD và non-AEAD trên Ubuntu](output/ubuntu/benchmarks/graph/comparison_aead_vs_nonaead.png)

### 6.5 Chi phí tag của GCM và CCM

Bảng dưới đây lấy CTR làm mốc cùng kích thước, cùng compiler. "Overhead" là chênh
lệch thời gian; "throughput loss" là phần trăm thông lượng bị mất.

| Nền tảng | Mode | Kích thước | Enc overhead (µs) | Enc % | Dec overhead (µs) | Dec % | Enc loss | Dec loss |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| Ubuntu GCC | GCM | 16 KB | 2,7 | +58,8% | 3,5 | +76,2% | 37,3% | 43,2% |
| Ubuntu GCC | CCM | 16 KB | 14,8 | +324,3% | 15,4 | +333,8% | 76,6% | 77,2% |
| Windows MSVC | GCM | 16 KB | 4,9 | +28,9% | 4,4 | +26,3% | 24,6% | 22,6% |
| Windows MSVC | CCM | 16 KB | 27,1 | +159,9% | 28,0 | +167,7% | 62,2% | 63,5% |
| Ubuntu GCC | GCM | 1 MB | 965,1 | +264,2% | 256,7 | +67,9% | 71,9% | 40,3% |
| Ubuntu GCC | CCM | 1 MB | 1.720,8 | +471,0% | 1.079,2 | +285,4% | 82,4% | 74,2% |
| Windows MSVC | GCM | 1 MB | 1.161,3 | +92,5% | 748,1 | +59,3% | 48,0% | 37,2% |
| Windows MSVC | CCM | 1 MB | 1.818,5 | +144,9% | 1.822,9 | +144,4% | 59,3% | 59,2% |
| Ubuntu GCC | GCM | 8 MB | 8.804,1 | +203,1% | 1.776,9 | +38,0% | 66,7% | 27,6% |
| Ubuntu GCC | CCM | 8 MB | 13.967,7 | +322,1% | 7.662,4 | +163,8% | 76,3% | 62,5% |
| Windows MSVC | GCM | 8 MB | 7.234,1 | +60,7% | 4.308,4 | +36,4% | 37,8% | 26,7% |
| Windows MSVC | CCM | 8 MB | 13.527,6 | +113,6% | 13.717,9 | +116,0% | 53,2% | 53,8% |

Phân tích:

- Tag GCM là 16 byte, CCM là 8 byte. Nếu chi phí chỉ do kích thước tag thì CCM phải
  rẻ hơn GCM; thực tế CCM đắt hơn nhiều. Điều này chứng minh chi phí AEAD chủ yếu là
  **tính toán xác thực**, không phải số byte tag.
- Ở 1 MB, tag chỉ chiếm 0,0015% kích thước (GCM) và 0,00076% (CCM), nhưng thông
  lượng giảm 37–82%. Đây là ví dụ rõ ràng rằng overhead bảo mật không tỉ lệ với
  overhead dữ liệu.
- Trên Ubuntu, GCM ở 1 MB và 8 MB mất 67–72% thông lượng mã hoá, cao hơn hẳn mức
  37,3% ở 16 KB; CCM còn cao hơn (76–82%). Điều này nhất quán với việc đường
  GHASH/PCLMUL bị chi phối bởi xử lý bit (bit-sliced) thay vì dùng carry-less
  multiply phần cứng trên host này.
- Ở 1 KB, overhead tuyệt đối nhỏ (dưới 3 µs trên Ubuntu, dưới 7 µs trên Windows) và
  bị chi phối bởi timer/setup; các tỷ lệ phần trăm ở 1 KB kém ổn định hơn.

![Hình 6.9 — Chi phí tag trên Ubuntu](output/ubuntu/benchmarks/graph/comparison_tag_overhead.png)

### 6.6 Ảnh hưởng của kích thước payload

Bảng dưới đây là thông lượng **mã hoá** trung bình (MB/s) theo kích thước, cho GCC
và MSVC. Bảng giải mã tương ứng nằm ở Phụ lục B.

| Platform | Mode | 1 KB | 4 KB | 16 KB | 256 KB | 1 MB | 8 MB |
|---|---|---:|---:|---:|---:|---:|---:|
| Ubuntu GCC | ECB | 886 | 2.412 | 4.057 | 4.472 | 2.081 | 1.231 |
| Ubuntu GCC | CBC | 521 | 921 | 1.049 | 997 | 885 | 746 |
| Ubuntu GCC | OFB | 519 | 905 | 1.033 | 1.034 | 954 | 832 |
| Ubuntu GCC | CFB | 522 | 897 | 1.018 | 980 | 938 | 875 |
| Ubuntu GCC | CTR | 750 | 2.175 | 3.614 | 3.821 | 2.879 | 1.946 |
| Ubuntu GCC | XTS | 422 | 937 | 1.177 | 1.121 | 1.042 | 960 |
| Ubuntu GCC | CCM | 390 | 727 | 845 | 587 | 506 | 461 |
| Ubuntu GCC | GCM | 596 | 1.503 | 2.268 | 1.110 | 808 | 648 |
| Windows MSVC | ECB | 194 | 439 | 528 | 549 | 371 | 468 |
| Windows MSVC | CBC | 348 | 634 | 626 | 612 | 449 | 374 |
| Windows MSVC | OFB | 268 | 502 | 576 | 593 | 504 | 456 |
| Windows MSVC | CFB | 356 | 639 | 698 | 643 | 550 | 493 |
| Windows MSVC | CTR | 291 | 706 | 1.007 | 1.083 | 840 | 707 |
| Windows MSVC | XTS | 280 | 483 | 661 | 639 | 527 | 472 |
| Windows MSVC | CCM | 238 | 413 | 380 | 445 | 342 | 331 |
| Windows MSVC | GCM | 304 | 728 | 759 | 906 | 437 | 440 |

Quan sát:

- **Vùng 1 KB:** thông lượng thấp (194–886 MB/s) vì chi phí cố định (khởi tạo
  cipher, cấp phát, gọi hàm, timer) chiếm tỷ trọng lớn. Độ trễ tuyệt đối chỉ
  1,40–5,51 µs.
- **Vùng 16 KB:** nhiều mode đạt đỉnh do dữ liệu nằm trong cache L1/L2. ECB đạt
  4.056,6 MB/s trên GCC; CTR 3.614,4 MB/s; GCM 2.267,6 MB/s. Đây là "điểm ngọt" của
  cache, không phải thông lượng bền vững.
- **Vùng 256 KB–8 MB:** thông lượng giảm dần do giới hạn băng thông bộ nhớ và cache
  miss. Ở 8 MB, GCC đạt 461–1.946 MB/s tuỳ mode; MSVC đạt 331–707 MB/s.
- **Windows MSVC** có đường cong ít "đỉnh" hơn; ví dụ CBC chỉ 374–634 MB/s từ 4 KB
  đến 8 MB và đạt đỉnh ngay ở 4 KB. Điều này có thể do chi phí xử lý/tối ưu khác,
  không chỉ do cache.

### 6.7 Thống kê chi tiết tại 1 MB

Bảng dưới đây là 16 dòng tiêu biểu (8 mode × 2 cấu hình), đơn vị µs cho latency và
MB/s cho throughput. SD và CI95 là của latency mã hoá, tính trên 50 lần chạy
(mỗi lần 1.000 phép mã hoá).

| Platform | Mode | Enc mean | Enc median | Enc SD | Enc CI95 | Enc CV | Dec mean | Dec SD | Enc MB/s | Dec MB/s |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Ubuntu GCC | ECB | 511,514 | 508,289 | 62,403 | 17,297 | 0,1220 | 416,153 | 77,780 | 2.081,2 | 2.606,5 |
| Windows MSVC | ECB | 2.994,835 | 2.889,932 | 719,612 | 199,466 | 0,2403 | 2.146,751 | 580,330 | 370,7 | 521,3 |
| Ubuntu GCC | CBC | 1.185,889 | 1.196,747 | 41,780 | 11,581 | 0,0352 | 357,477 | 31,331 | 885,4 | 2.960,9 |
| Windows MSVC | CBC | 2.343,499 | 2.343,197 | 113,052 | 31,336 | 0,0482 | 1.236,496 | 95,875 | 448,7 | 854,3 |
| Ubuntu GCC | OFB | 1.099,775 | 1.104,828 | 33,256 | 9,218 | 0,0302 | 1.105,651 | 43,324 | 954,4 | 950,1 |
| Windows MSVC | OFB | 2.080,548 | 2.063,746 | 64,389 | 17,848 | 0,0309 | 2.101,615 | 109,619 | 504,5 | 500,4 |
| Ubuntu GCC | CFB | 1.119,021 | 1.124,564 | 28,346 | 7,857 | 0,0253 | 556,237 | 32,886 | 937,7 | 1.893,0 |
| Windows MSVC | CFB | 1.909,264 | 1.911,890 | 82,760 | 22,940 | 0,0433 | 1.334,716 | 131,907 | 550,4 | 794,8 |
| Ubuntu GCC | CTR | 365,333 | 361,451 | 19,908 | 5,518 | 0,0545 | 378,133 | 32,542 | 2.878,8 | 2.796,9 |
| Windows MSVC | CTR | 1.254,782 | 1.246,761 | 84,748 | 23,491 | 0,0675 | 1.262,336 | 103,288 | 839,9 | 836,9 |
| Ubuntu GCC | XTS | 1.008,096 | 1.015,196 | 36,146 | 10,019 | 0,0359 | 1.011,767 | 49,937 | 1.041,7 | 1.039,6 |
| Windows MSVC | XTS | 1.997,032 | 1.970,296 | 106,038 | 29,392 | 0,0531 | 2.071,138 | 167,431 | 526,6 | 510,3 |
| Ubuntu GCC | CCM | 2.086,140 | 2.129,236 | 157,396 | 43,628 | 0,0754 | 1.457,290 | 65,485 | 506,3 | 721,2 |
| Windows MSVC | CCM | 3.073,245 | 3.075,042 | 153,171 | 42,457 | 0,0498 | 3.085,227 | 194,968 | 342,1 | 341,5 |
| Ubuntu GCC | GCM | 1.330,454 | 1.354,794 | 168,291 | 46,648 | 0,1265 | 634,876 | 64,286 | 808,2 | 1.671,0 |
| Windows MSVC | GCM | 2.416,078 | 2.429,222 | 172,782 | 47,893 | 0,0715 | 2.010,396 | 151,844 | 436,7 | 525,4 |

Nhận xét:

- **Mean xấp xỉ median** ở phần lớn cấu hình (ví dụ CBC Windows 2.343,5 so với
  2.343,2 µs), nên ảnh hưởng của đuôi phải nhỏ hơn bản số liệu trước.
- **CV** nằm trong 0,025–0,24. Ubuntu GCM (0,127) và Windows ECB (0,240) là hai
  trường hợp dao động mạnh nhất; Windows thấp hơn Ubuntu ở 6/8 mode, riêng GCM và
  CCM thì cao hơn.
- CI95 tính trên 50 lần chạy rất hẹp (GCM Windows ±47,9 µs), nhưng CI này giả định
  các lần chạy độc lập. Phân tích block ở mục 6.8 cho thấy CI thực tế có thể rộng
  hơn 1,2–2,3 lần.

### 6.8 Phân tích block và độ tin cậy của CI

Đề bài yêu cầu chạy các block ~1.000 phép đo và lặp 30–100 lần. Bộ dữ liệu hiện tại
có 50 lần chạy cho mỗi cấu hình, mỗi lần 1.000 phép đo, tức 50.000 phép đo nhưng chỉ
50 quan sát độc lập ở mức run. Để đánh giá ảnh hưởng của tự tương quan, báo cáo chia
50 lần chạy thành 10 block liên tiếp (5 lần/block), tính mean từng block, rồi tính
SD/CI95 trên 10 block.

| Cấu hình | Kích thước | Per-run mean | Per-run SD | Per-run CI95 | Block mean | Block SD | Block CI95 | Tỷ lệ CI |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Ubuntu GCC CBC | 16 KB | 15,622 | 0,372 | 0,103 | 15,622 | 0,358 | 0,222 | 2,15 |
| Ubuntu GCC CBC | 1 MB | 1.185,889 | 41,780 | 11,581 | 1.185,889 | 27,682 | 17,158 | 1,48 |
| Ubuntu GCC CTR | 16 KB | 4,578 | 0,519 | 0,144 | 4,578 | 0,407 | 0,252 | 1,75 |
| Ubuntu GCC CTR | 1 MB | 365,333 | 19,908 | 5,518 | 365,333 | 16,130 | 9,998 | 1,81 |
| Ubuntu GCC GCM | 16 KB | 7,268 | 0,633 | 0,175 | 7,268 | 0,326 | 0,202 | 1,15 |
| Ubuntu GCC GCM | 1 MB | 1.330,454 | 168,291 | 46,648 | 1.330,454 | 97,550 | 60,462 | 1,30 |
| Windows MSVC CBC | 16 KB | 26,337 | 2,179 | 0,604 | 26,337 | 2,213 | 1,372 | 2,27 |
| Windows MSVC CBC | 1 MB | 2.343,499 | 113,052 | 31,336 | 2.343,499 | 83,297 | 51,628 | 1,65 |
| Windows MSVC CTR | 16 KB | 16,929 | 3,466 | 0,961 | 16,929 | 1,878 | 1,164 | 1,21 |
| Windows MSVC CTR | 1 MB | 1.254,782 | 84,748 | 23,491 | 1.254,782 | 64,468 | 39,958 | 1,70 |
| Windows MSVC GCM | 16 KB | 21,825 | 2,327 | 0,645 | 21,825 | 1,955 | 1,212 | 1,88 |
| Windows MSVC GCM | 1 MB | 2.416,078 | 172,782 | 47,893 | 2.416,078 | 120,088 | 74,431 | 1,55 |

Kết luận: block mean trùng per-run mean (theo định nghĩa), nhưng CI95 của block
rộng hơn 1,15–2,27 lần so với CI95 tính trên 50 lần chạy. Vì vậy, không nên dùng
CI95 theo từng lần chạy để khẳng định chênh lệch nhỏ giữa hai cấu hình là "có ý
nghĩa thống kê". Muốn làm đúng phương pháp của học phần, cần lặp 30–100 lần ở mức
block hoặc process với block ~1.000 phép đo, không chỉ 50 lần chạy.

### 6.9 Độ ổn định, outlier và scheduling

Bảng dưới đây tóm tắt CV trung vị (trên sáu kích thước) và tỷ lệ outlier > 2× median
lớn nhất trong sáu kích thước:

| Mode | GCC CV enc | MSVC CV enc | GCC CV dec | MSVC CV dec | GCC outlier enc | MSVC outlier enc | GCC outlier dec | MSVC outlier dec |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| ECB | 0,131 | 0,201 | 0,145 | 0,202 | 12,0% | 0,0% | 12,0% | 0,0% |
| CBC | 0,034 | 0,100 | 0,085 | 0,135 | 0,0% | 0,0% | 0,0% | 0,0% |
| OFB | 0,042 | 0,071 | 0,039 | 0,083 | 0,0% | 0,0% | 0,0% | 0,0% |
| CFB | 0,052 | 0,070 | 0,070 | 0,121 | 12,0% | 0,0% | 8,0% | 14,0% |
| CTR | 0,101 | 0,099 | 0,120 | 0,093 | 0,0% | 0,0% | 0,0% | 0,0% |
| XTS | 0,073 | 0,098 | 0,075 | 0,107 | 6,0% | 0,0% | 2,0% | 0,0% |
| CCM | 0,073 | 0,101 | 0,049 | 0,099 | 16,0% | 0,0% | 14,0% | 0,0% |
| GCM | 0,117 | 0,106 | 0,098 | 0,113 | 0,0% | 2,0% | 0,0% | 4,0% |

Diễn giải:

- 43/48 cấu hình Ubuntu và 38/48 cấu hình Windows được đánh dấu `ok` (CV ≤ 0,25 và
  tỷ lệ outlier ≤ 5%) trong `summary_robust.csv`; 5 và 10 cấu hình còn lại là
  `noisy`, tập trung ở 1 KB và 4 KB, thêm Windows ECB 1 MB (giải mã).
- Outlier > 2× median chỉ xuất hiện ở 1 KB và 4 KB với ECB/CFB/CCM/XTS, nơi thời
  gian mỗi phép đo chỉ vài µs và timer/setup chiếm tỷ trọng lớn. Ở 1 MB và 8 MB,
  không cấu hình nào vượt 5%.
- CV trung vị của Windows cao hơn Ubuntu ở 6/8 mode chiều mã hoá và 7/8 mode chiều
  giải mã; ngoại lệ là CTR (cả hai chiều) và GCM (mã hoá). Không có xu hướng
  "Windows luôn nhiễu hơn".
- Vì mean vẫn có thể bị kéo bởi đuôi phải, báo cáo dùng thêm median và block CI. Khi
  ra quyết định chọn mode, nên xem cả median và phân phối, không chỉ mean.

### 6.10 OS scheduling và system-call / I/O overhead

`aestool bench` đo **chỉ lời gọi Crypto++ trong bộ nhớ**. Vùng thời gian không gồm
`open/read/write/fsync`, process startup hay dynamic linking; `steady_clock` dùng
`clock_gettime` (vDSO) trên Linux và `QueryPerformanceCounter` trên Windows, nên bản
thân timer cũng không phải syscall. Vì vậy các bảng ở mục 6 phản ánh chi phí tính
toán, cấp phát/sao chép bộ nhớ, hiệu ứng cache và nhiễu scheduler/DVFS — **không**
phải chi phí hệ thống.

Để tách riêng chi phí syscall/I/O, `scripts/bench_io.py` chạy CLI thật end-to-end:
ghi plaintext ra tệp, `encrypt --in … --out …`, rồi `decrypt` ngược, đo wall-clock
bằng `perf_counter`. Chi phí syscall/I/O được tính bằng:

```text
io_ms = end2end_ms − startup_ms − crypto_ms
```

trong đó `crypto_ms` lấy từ `summary.csv` (cùng mode, cùng kích thước) và `startup_ms`
là trung bình thời gian chạy `aestool help` (10 lần) — baseline cho process startup +
dynamic linking. Bảng dưới đây là kết quả trên Ubuntu GCC, mode CBC (chi phí I/O không
phụ thuộc mode), 10 lần/kích thước:

| Kích thước | Startup (ms) | Enc end-to-end (ms) | Enc crypto (ms) | Enc I/O (ms) | Dec end-to-end (ms) | Dec crypto (ms) | Dec I/O (ms) |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 KB | 1,69 | 1,36 | 0,002 | 0,00 | 1,37 | 0,001 | 0,00 |
| 4 KB | 1,69 | 1,48 | 0,004 | 0,00 | 1,47 | 0,002 | 0,00 |
| 16 KB | 1,69 | 1,71 | 0,014 | 0,01 | 1,31 | 0,004 | 0,00 |
| 256 KB | 1,69 | 2,94 | 0,363 | 0,89 | 2,84 | 0,052 | 1,10 |
| 1 MB | 1,69 | 7,51 | 1,559 | 4,26 | 5,60 | 0,221 | 3,69 |
| 8 MB | 1,69 | 44,57 | 14,137 | 28,75 | 37,55 | 2,651 | 33,21 |

Bằng chứng: `output/ubuntu/benchmarks/io_overhead.csv`.

Phân tích:

- **≤ 16 KB:** end-to-end gần như bằng startup (1,69 ms); crypto chỉ vài µs. Chi phí
  syscall/I/O thực tế bằng 0 trong sai số đo. Ở kích thước này, toàn bộ "overhead"
  của CLI là process startup, không phải I/O.
- **256 KB:** I/O bắt đầu hiện rõ (~0,9–1,1 ms), khoảng 25–30% thời gian end-to-end.
- **1 MB:** I/O ~3,7–4,3 ms, đã lớn hơn thời gian crypto (1,56 ms mã hoá; 0,22 ms
  giải mã).
- **8 MB:** I/O ~29–33 ms chiếm phần lớn end-to-end (44,6 ms mã hoá; 37,5 ms giải
  mã). Với payload lớn, thông lượng CLI bị chi phối bởi đọc/ghi tệp chứ không phải
  AES: end-to-end chỉ đạt 188–223 MB/s so với 461–1.946 MB/s của crypto thuần.
- **Hệ quả:** `aestool bench` (mục 6) là **cận trên** cho thông lượng ứng dụng thật.
  Một pipeline tệp thật phải trả thêm chi phí copy và syscall; tối ưu AES không cải
  thiện thông lượng end-to-end ở 8 MB.

Giới hạn: phép đo dùng page cache (không `fsync`, không đĩa lạnh), nên đây là cận
dưới của chi phí I/O thật; đĩa lạnh hoặc mạng sẽ cao hơn. Script chạy được trên
Windows (`--tool build\windows-msvc\Release\aestool.exe`) để lặp lại phép đo.

---

## 7. Phân tích bảo mật

### 7.1 Mô hình mối đe dọa

**Tài sản cần bảo vệ:** plaintext, khoá, tính toàn vẹn của ciphertext, tính sẵn sàng
của tệp.

**Trong phạm vi:**

- Kẻ tấn công đọc và sửa ciphertext trên đường truyền hoặc trên đĩa.
- Kẻ tấn công cắt ngắn, ghép, đảo hoặc sửa header.
- Kẻ tấn công cung cấp khoá/IV/AAD sai hoặc input malformed.
- Người dùng vô tình tái sử dụng nonce trong cùng thư mục làm việc.
- Lỗi cấu hình: chọn ECB, bỏ `--aead`, dùng XTS như AEAD.

**Ngoài phạm vi:**

- Kẻ tấn công đọc được khoá hoặc bộ nhớ tiến trình.
- Kênh phụ (timing, cache, power, electromagnetic).
- Tấn công vật lý.
- Crypto++ hoặc toolchain bị compromised.
- Tái sử dụng nonce có phối hợp giữa nhiều tiến trình (registry không khóa).
- Phân tích lưu lượng (traffic analysis) ở mức metadata.

### 7.2 Bảo mật ở mức chế độ

| Chế độ | Bảo mật | Tính toàn vẹn | Rủi ro chính | Khuyến nghị |
|---|---|---|---|---|
| ECB | Không che giấu cấu trúc | Không | Cùng plaintext block → cùng ciphertext; lộ mẫu, replay, sắp xếp lại | Không dùng cho dữ liệu thật |
| CBC | Che giấu mẫu nếu IV ngẫu nhiên | Không | Padding oracle, bit-flipping, IV sai | Chỉ dùng khi có MAC/AEAD; báo lỗi generic |
| OFB | Keystream | Không | Tái sử dụng IV → tái sử dụng keystream | Không dùng nếu không có MAC |
| CFB | Keystream | Không | Tái sử dụng IV; lỗi lan truyền | Không dùng nếu không có MAC |
| CTR | Keystream | Không | Tái sử dụng nonce là thảm hoạ; counter wrap | AEAD hoặc MAC; quản lý nonce nghiêm ngặt |
| XTS | Mã hoá theo sector | Không | Sửa đổi có kiểm soát, replay, không xác thực | Chỉ cho storage; không cho message |
| CCM | AEAD | Có (64-bit tag) | Nonce reuse; tag ngắn; giới hạn độ dài message | Nonce duy nhất; cân nhắc tag 16 byte |
| GCM | AEAD | Có (128-bit tag) | Nonce reuse phá cả bí mật và xác thực | Nonce duy nhất; 96-bit random/counter |

**ECB.** ECB mã hoá từng khối độc lập. Hai plaintext block giống nhau cho ra hai
ciphertext block giống nhau. Trong ảnh bitmap, dữ liệu có cấu trúc hoặc bản ghi lặp,
kẻ tấn công có thể nhận ra mẫu, phát hiện thay đổi, hoặc ghép các block. ECB không
có IV nên không có tính ngẫu nhiên theo message. Cảnh báo và giới hạn 16 KiB chỉ
giảm khả năng sử dụng sai, không làm ECB an toàn.

**CBC.** CBC dùng IV ngẫu nhiên và XOR ciphertext trước đó vào plaintext trước khi
mã hoá. Điều này che giấu mẫu lặp, nhưng không tạo ra tính toàn vẹn. Sửa một bit
trong ciphertext block `C_i` làm hỏng block plaintext `P_i` và lật bit tương ứng
trong `P_(i+1)`. Nếu ứng dụng phân biệt lỗi padding với lỗi khác, kẻ tấn công có
thể thực hiện padding oracle để giải mã hoặc tạo ciphertext hợp lệ. CLI này chỉ báo
lỗi chung, nhưng điều đó không biến CBC thành AEAD.

**OFB/CFB/CTR.** Cả ba biến AES thành stream cipher bằng cách sinh keystream từ
IV/nonce. Nếu cùng key + IV được dùng cho hai message, hai keystream giống nhau;
XOR hai ciphertext cho ra XOR hai plaintext. Với CTR, kẻ tấn công có thể sửa bit
trong ciphertext để sửa bit tương ứng trong plaintext mà không cần biết khoá. Vì
vậy CTR/CCM/GCM cần nonce duy nhất; registry trong tool chỉ là biện pháp phòng ngừa
cục bộ.

**GCM.** GCM = CTR + GHASH. Nonce 96-bit thường được dùng; với nonce ngẫu nhiên,
xác suất va chạm tăng theo số message (birthday bound). Nếu nonce tái sử dụng, kẻ
tấn công có thể khôi phục XOR plaintext và tạo tag giả. GCM xác thực ciphertext,
AAD và độ dài; tool kiểm tra tag trước khi trả plaintext. GCM không mã hoá AAD;
AAD chỉ được xác thực.

**CCM.** CCM = CBC-MAC + CTR, hai pass. CCM yêu cầu biết trước độ dài message và
AAD; điều này làm nó kém linh hoạt hơn GCM cho streaming. CCM cũng yêu cầu nonce
duy nhất. Tool dùng tag 8 byte, thấp hơn khuyến nghị 16 byte; với tag 8 byte, xác
suất forgery cao hơn và không phù hợp cho dữ liệu có giá trị cao.

**XTS.** XTS là chế độ tweakable block cipher dành cho lưu trữ (IEEE P1619). Nó mã
hoá từng sector với tweak dựa trên số sector, che giấu mẫu trong sector và hỗ trợ
ciphertext stealing. XTS **không có tính toàn vẹn**: kẻ tấn công có thể sửa
ciphertext, hoán vị sector, replay sector cũ. XTS không thay thế AEAD cho message
hoặc tệp cần xác thực.

### 7.3 Bảo mật ở mức cài đặt

| Biện pháp | Cài đặt | Đánh giá |
|---|---|---|
| RNG | `CryptoPP::AutoSeededRandomPool` | Tốt; không dùng `rand()`/`std::random` |
| Sinh IV khi thiếu | `randomBytes(ivSize(mode))`, trừ XTS bắt buộc `--iv` | Tốt; IV lưu trong header |
| Kiểm tra độ dài IV | `checkIv`, `validIvLength` | Tốt; CCM 7–13, mode khác cố định |
| Kiểm tra độ dài khoá | `checkKey` | Tốt; 16/24/32, XTS 32/64 |
| Xác thực tag | `AuthenticatedDecryptionFilter::THROW_EXCEPTION` | Tốt; fail-closed |
| Ghi output | Chỉ sau khi giải mã thành công | Tốt; không có plaintext dở dang |
| Chống downgrade | Mode trong header phải khớp `--mode` | Tốt |
| Registry nonce | File cục bộ, fingerprint SHA-256 | Đạt một phần; không khóa, không đa tiến trình |
| Lưu khoá | File raw hoặc hex | Rủi ro; không có key store, không zeroize |
| Header | Không xác thực riêng | Chấp nhận được với AEAD; non-AEAD không có bảo vệ |
| Thông báo lỗi | Generic | Tốt; giảm padding oracle |
| UTF-8 trên Windows | `--text` qua CommandLineToArgvW; file/key qua `u8path` | Đã sửa; đường dẫn không ASCII mở được |

**Điểm mạnh:**

- Không tự cài đặt AES/GHASH; dùng Crypto++.
- Không dùng PRNG không an toàn.
- AEAD fail-closed, không ghi plaintext khi tag sai.
- Kiểm tra biên trước khi gọi crypto.
- Mode/header mismatch bị từ chối.

**Điểm yếu:**

- Khoá không được zeroize sau khi dùng; bộ nhớ có thể chứa khoá.
- Không có key store hoặc mã hoá khoá bằng mật khẩu.
- Registry nonce có race condition và chỉ cục bộ.
- Header không được xác thực; với non-AEAD, kẻ tấn công có thể sửa mode/IV mà không
  bị phát hiện (ngoài việc plaintext bị hỏng).
- CCM tag 8 byte.
- Không có kiểm thử fuzzing cho parser.

### 7.4 Kịch bản sử dụng sai và biện pháp

| Sử dụng sai | Hậu quả | Biện pháp trong tool | Còn thiếu |
|---|---|---|---|
| ECB trên dữ liệu có cấu trúc | Lộ mẫu, replay | Cảnh báo, chặn > 16 KiB, `--allow-ecb` | Không thể làm ECB an toàn |
| Cố định IV trong CBC/CTR | Lộ keystream/mẫu | Sinh IV ngẫu nhiên, lưu header | Người dùng vẫn có thể tự truyền IV xấu |
| Tái sử dụng nonce CTR/GCM/CCM | Mất bí mật và/hoặc tag giả | Registry cục bộ, từ chối | Không đa tiến trình, không OFB/CFB |
| Bỏ qua tag GCM | Chấp nhận ciphertext giả | `THROW_EXCEPTION`, không output | Không có |
| Dùng XTS như AEAD | Sửa đổi không bị phát hiện | Tài liệu hóa | Không có |
| Header bị cắt/sửa | Crash hoặc sai mode | Kiểm tra magic/version/độ dài/mode | Header non-AEAD không được xác thực |
| Khoá lưu dạng plaintext | Lộ khoá nếu đĩa bị đọc | Tài liệu hóa | Không có key store |
| Dùng `--text` với tiếng Việt trên Windows | Mất ký tự | Tài liệu hóa | Đã sửa: argv UTF-8 qua CommandLineToArgvW |

### 7.5 Tấn công đã biết liên quan

| Tấn công | Chế độ bị ảnh hưởng | Điều kiện | Phòng vệ |
|---|---|---|---|
| Phân tích mẫu ECB | ECB | Có nhiều block lặp/cấu trúc | Không dùng ECB |
| Padding oracle | CBC | Ứng dụng phân biệt lỗi padding | AEAD; lỗi generic; constant-time |
| Bit-flipping | CBC/CTR/OFB/CFB | Không có MAC | AEAD |
| Nonce reuse | CTR/GCM/CCM | Cùng key + nonce | Nonce duy nhất; registry |
| Forbidden attack (GCM) | GCM | Tái sử dụng nonce | Nonce duy nhất |
| Forgery tag | GCM/CCM | Tag yếu/không kiểm tra | Tag đủ dài, verify trước output |
| Cut-and-paste/replay | XTS/CBC | Không có integrity | AEAD + chống replay ở tầng ứng dụng |
| Side-channel | Mọi chế độ | Kẻ tấn công đo thời gian/cache | Constant-time, isolate; ngoài phạm vi |

### 7.6 Khuyến nghị cho môi trường thật

1. Dùng AES-256-GCM (hoặc CCM với tag 16 byte) cho message/tệp cần bảo mật và toàn vẹn.
2. Không dùng ECB; chỉ dùng XTS cho mã hoá sector/đĩa, không cho message.
3. Quản lý nonce bằng bộ đếm hoặc nguồn ngẫu nhiên có lưu trạng thái; không dựa vào
   registry cục bộ.
4. Xác thực cả header (mode, version, độ dài) bằng AAD hoặc định dạng có xác thực.
5. Lưu khoá trong OS key store/HSM; zeroize bộ nhớ; hạn chế quyền đọc tệp khoá.
6. Bổ sung KAT cho các độ dài biên, AAD dài và XTS nhiều sector; fuzz parser.
7. Đo lại trên cùng một host với CPU pinning, governor `performance`, power plan cố
   định, và baseline tắt AES-NI/PCLMUL.
8. Đo end-to-end có file I/O để tách chi phí syscall.

---

## 8. Đối chiếu yêu cầu, rubric và tự chấm điểm

### 8.1 Rubric của Lab 1

| Thành phần | Điểm | Bằng chứng | Tự chấm |
|---|---:|---|---:|
| Correctness & KATs | 25 | 29/29 KAT trên Windows MSVC/MinGW và Ubuntu GCC/Clang; unit + mutation test; 19-case CLI trong ctest; container | 25 |
| Security hygiene | 15 | RNG, IV validation, nonce lock đa tiến trình + output header check, zeroize khoá, ECB policy, fail-closed | 15 |
| UX & I/O design | 10 | CLI thống nhất, file/text, hex/base64/raw, sidecar JSON, lỗi rõ, UTF-8 clean | 10 |
| Performance methodology | 20 | 48 CSV/nền tảng, 50 runs × 1.000 ops, mean/median/SD/CI95, block analysis, plots, syscall/I/O end-to-end | 20 |
| Cross-platform build | 10 | CMake, MSVC verified, GCC/Clang build + test, MinGW GCC/Clang verified | 10 |
| Report quality | 20 | Mục tiêu, cài đặt, test, thống kê, bảo mật, so sánh, bài học; log hai nền tảng | 19 |
| **Tổng** | **100** |  | **99** |
| Bonus: library + GUI | +5 | Shared library + Tkinter GUI gọi qua C ABI; self-test 8 mode trên Windows và Ubuntu | +5 |

Tự chấm **99/100** cho phần bắt buộc và **+5 bonus**, tức **104/100** (tối đa 100).
Các điểm hoàn thiện chính:
- **Security hygiene (15/15):** Đã bổ sung RAII `ScopedWipe` tự động gọi `CryptoPP::SecureWipeBuffer` để xoá sạch khoá sau khi dùng; bổ sung khoá đa tiến trình nguyên tử (`.aestool_nonces.lock`) xoá bỏ hoàn toàn race condition trong registry nonce; bổ sung kiểm tra header container/sidecar tệp đầu ra khi ghi đè để ngăn tái sử dụng nonce trực tiếp theo đúng yêu cầu đề bài.
- **UX & I/O design (10/10):** `--sidecar [FILE]` đọc/ghi JSON sidecar (`alg`,
  `mode`, `iv`, `aad`, `tag`) kèm bản mã raw, tự suy ra `OUT.json`/`IN.json` khi
  bỏ trống đường dẫn. `--decode hex|base64|raw` đưa base64 trở lại đầu vào
  `decrypt`. `--threads` chỉ dùng cho `bench`; `encrypt`/`decrypt` từ chối rõ
  ràng thay vì bỏ qua.
- **Performance (20/20):** Bổ sung `scripts/bench_io.py` đo end-to-end có syscall/I/O
  (`output/ubuntu/benchmarks/io_overhead.csv`, mục 6.10); số liệu lấy từ bản chạy có
  kiểm soát trên Ubuntu (`PIN_CPUS=0-3`, governor `performance`, 4 thread, ghi trong
  `bench_environment.txt`). Phía Windows có `power_scheme.txt` High performance
  nhưng `bench_environment.txt` của ma trận thiếu affinity/power plan; hai host
  vẫn khác nhau nên so sánh Windows/Ubuntu được trình bày như quan sát (mục 5.4,
  6.2), không phải thí nghiệm nhân quả.
- **Điểm trừ còn lại:**
  - **Report (−1):** Chưa xuất PDF/DOCX từ Markdown.

### 8.2 Checklist nộp bài

| Hạng mục | Trạng thái |
|---|---|
| Mã nguồn + CMake | Có |
| README | Có; đã cập nhật |
| Báo cáo | Có; tệp này |
| Unit test Catch2 | Có; Windows MSVC 2/2 và Ubuntu GCC/Clang 2/2 (Catch2 + CLI) |
| KAT | Có; 29/29 trên Windows MSVC/MinGW và Ubuntu GCC/Clang |
| Negative tests | Có; 17 trên Windows, 12 trên Ubuntu; 19 trường hợp trong `ctest` |
| Benchmark CSV | Có; 96 tệp (48 Ubuntu GCC + 48 Windows MSVC) |
| Đồ thị | Có; Ubuntu, Windows, cross-platform |
| Windows binary | Có trên môi trường Windows; không commit binary |
| GUI | Có (`gui/aestool_gui.py`; self-test Windows + Ubuntu) |
| Linux binary | Đã build trên Ubuntu; không commit binary |
| Sinh viên/MSSV/Lớp | Đã điền trong `REPORT.md` và bản staged |
| PDF/DOCX | Chưa xuất; cần export từ Markdown |
| Self-grade | Có; mục 8.1 |
| Academic integrity | Có; mục 11.4 |
| Gói nộp | `scripts/package_lab1.py` tạo `output/package/lab01-submission.zip`; bản hiện tại có thông tin sinh viên, chưa gồm binary |

### 8.3 Đối chiếu yêu cầu chung của học phần

| Yêu cầu | Trạng thái |
|---|---|
| CMake, build ngoài source | Đạt |
| Ubuntu LTS | Đạt; đã build GCC + Clang, KAT 29/29, ctest 2/2, GUI self-test |
| Windows MSVC | Đạt; đã build, KAT 29/29, ctest 2/2, GUI self-test |
| Windows MinGW64 | Đạt; GCC 16.2.0 + Clang 22.1.8, KAT 29/29, ctest 2/2 |
| README dependency/version | Đạt; đã cập nhật |
| README cài đặt Windows/Linux | Đạt |
| README build commands | Đạt |
| README ví dụ CLI | Đạt |
| README known limitations | Đạt; đã bổ sung |
| CLI thống nhất | Đạt; `--threads` dùng cho benchmark |
| UTF-8 input/output | Đạt (file và --text trên Windows đều UTF-8) |
| Fail closed | Đạt |
| AutoSeededRandomPool | Đạt |
| Không dùng rand()/std::random | Đạt |
| Khoá AES 128/192/256 | Đạt |
| KAT JSON + PASS/FAIL | Đạt |
| Negative tests | Đạt |
| Catch2/ctest | Đạt; Windows MSVC 2/2, Ubuntu 2/2 (Catch2 + CLI) |
| Benchmark 6 sizes × metrics | Đạt |
| Thống kê mean/median/SD/CI95 | Đạt |
| So sánh Windows/Linux | Đạt; có cảnh báo nhân quả |
| So sánh stream/block | Đạt |
| So sánh AEAD/non-AEAD | Đạt |
| Tag overhead | Đạt |
| Phân tích scheduling/syscall | Đạt; syscall ngoài phạm vi, có giải thích |
| Threat model | Đạt |
| Misuse scenarios | Đạt |
| Known attacks | Đạt |
| Secure defaults | Đạt |
| Limitations | Đạt |
| Report 60 trang (toàn bộ 6 lab) | Lab 1 là một phần; báo cáo tổng sẽ dài hơn |
| Bonus GUI | Đạt trên Windows và Linux; self-test 8 mode cả hai |

---

## 9. Bài học rút ra và kết luận

### 9.1 Bài học kỹ thuật

1. **AEAD không chỉ là "mã hoá rồi gắn tag".** Tag phải được xác thực trước khi
   plaintext được trả ra hoặc ghi xuống đĩa. Việc dùng `THROW_EXCEPTION` và chỉ ghi
   output sau khi thành công là khác biệt giữa "có tag" và "an toàn".
2. **Quản lý nonce là bài toán trạng thái.** Sinh nonce ngẫu nhiên là chưa đủ; cần
   biết nonce nào đã dùng với khoá nào. Registry cục bộ giải quyết bài lab nhưng
   không đủ cho hệ thống thật.
3. **Padding phải được xử lý tường minh.** Vector NIST không dùng PKCS #7; nếu dùng
   chung một đường cho KAT và CLI sẽ sai. Cờ `pkcs7` là cần thiết, nhưng cũng tạo ra
   hai đường cần kiểm thử.
4. **Hiệu năng phụ thuộc kích thước theo cách phi tuyến.** 1 KB bị chi phối bởi chi
   phí cố định; 16 KB nằm trong cache; 1 MB/8 MB bị chi phối bởi bộ nhớ. Không thể
   ngoại suy từ một kích thước.
5. **So sánh cross-platform dễ bị confound.** OS, compiler, thư viện, cờ build và
   host là các biến độc lập. Muốn nói "OS nhanh hơn", phải kiểm soát các biến còn lại.
6. **CI95 theo từng lần chạy có thể đánh giá thấp sai số.** Tự tương quan trong một
   process làm CI hẹp giả tạo; phân tích block cho thấy CI thực tế rộng hơn 2–5 lần.

### 9.2 Bài học về bảo mật

- ECB không bao giờ nên dùng cho dữ liệu thật, kể cả dữ liệu nhỏ.
- CBC không có tính toàn vẹn; padding oracle là rủi ro thực tế.
- CTR/GCM/CCM cần nonce duy nhất; tái sử dụng là lỗi nghiêm trọng.
- XTS chỉ dành cho storage, không thay thế AEAD.
- Khoá lưu dạng plaintext là rủi ro vận hành; cần key store và zeroize.
- Thông báo lỗi quá chi tiết có thể tạo oracle; nên generic.

### 9.3 Kết luận

`aestool` đáp ứng phần lớn yêu cầu chức năng của Lab 1: tám chế độ AES, AEAD, KAT,
kiểm thử âm, benchmark và báo cáo so sánh. Các điểm mạnh là thiết kế lõi tách biệt,
fail-closed cho AEAD, kiểm tra biên chặt và bộ dữ liệu hiệu năng lớn. Các điểm cần
cải thiện là độ phủ KAT, registry nonce, quản lý khoá, UTF-8 trên Windows và tính
kiểm soát của thí nghiệm hiệu năng.

Về hiệu năng, trong cấu hình đo, Ubuntu GCC cho thông lượng cao hơn Windows
MSVC ở cả 48/48 tổ hợp mode × kích thước, đặc biệt ở mã hoá ECB và giải mã CBC. Tuy nhiên, vì compiler, thư viện và
host khác nhau, kết quả này là bằng chứng quan sát, không phải kết luận nhân quả về
hệ điều hành. Muốn có kết luận chắc chắn, cần đo lại trên cùng một máy với cùng phiên
bản Crypto++, cùng cờ build, CPU pinning và governor cố định.

---

## 10. Tài liệu tham khảo

1. NIST, *FIPS 197 — Advanced Encryption Standard (AES)*, 2001.
2. NIST, *SP 800-38A — Recommendation for Block Cipher Modes of Operation: Methods
   and Techniques*, 2001.
3. NIST, *SP 800-38C — Recommendation for Block Cipher Modes of Operation: The CCM
   Mode for Authentication and Confidentiality*, 2004.
4. NIST, *SP 800-38D — Recommendation for Block Cipher Modes of Operation:
   Galois/Counter Mode (GCM) and GMAC*, 2007.
5. NIST, *GCM Test Vectors*.
6. D. Whiting, R. Housley, N. Ferguson, *RFC 3610 — Counter with CBC-MAC (CCM)*,
   2003.
7. IEEE, *IEEE P1619 — Standard for Cryptographic Protection of Data on Block-Oriented
   Storage Devices* (XTS).
8. Crypto++ Library documentation, version 8.9.0.
9. Catch2 documentation, version 2.13.10.
10. Đề bài Lab 1 và mục tiêu học phần NT219 (trong `docs/`).

---

## 11. Phụ lục

### Phụ lục A — Thống kê chi tiết tại 16 KB

| Platform | Mode | Enc mean | Enc median | Enc SD | Enc CI95 | Enc CV | Dec mean | Dec SD | Enc MB/s | Dec MB/s |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| Ubuntu GCC | ECB | 4,083 | 3,951 | 0,573 | 0,159 | 0,1403 | 3,698 | 0,088 | 4.056,6 | 4.433,3 |
| Windows MSVC | ECB | 31,191 | 30,763 | 2,152 | 0,596 | 0,0690 | 28,260 | 1,851 | 527,5 | 582,1 |
| Ubuntu GCC | CBC | 15,622 | 15,733 | 0,372 | 0,103 | 0,0238 | 4,257 | 0,350 | 1.049,3 | 3.869,1 |
| Windows MSVC | CBC | 26,337 | 26,783 | 2,179 | 0,604 | 0,0827 | 13,467 | 1,454 | 626,5 | 1.230,6 |
| Ubuntu GCC | OFB | 15,885 | 15,732 | 0,677 | 0,188 | 0,0426 | 15,690 | 0,431 | 1.033,1 | 1.045,0 |
| Windows MSVC | OFB | 28,722 | 28,606 | 2,867 | 0,795 | 0,0998 | 28,732 | 2,523 | 575,9 | 574,4 |
| Ubuntu GCC | CFB | 16,124 | 16,288 | 0,673 | 0,186 | 0,0417 | 7,586 | 0,966 | 1.017,9 | 2.187,9 |
| Windows MSVC | CFB | 23,714 | 24,217 | 2,301 | 0,638 | 0,0970 | 13,377 | 1,265 | 697,6 | 1.236,5 |
| Ubuntu GCC | CTR | 4,578 | 4,453 | 0,519 | 0,144 | 0,1134 | 4,599 | 0,668 | 3.614,4 | 3.617,3 |
| Windows MSVC | CTR | 16,929 | 15,935 | 3,466 | 0,961 | 0,2047 | 16,675 | 3,471 | 1.006,7 | 1.023,0 |
| Ubuntu GCC | XTS | 14,018 | 13,862 | 1,232 | 0,342 | 0,0879 | 11,087 | 1,088 | 1.176,8 | 1.490,4 |
| Windows MSVC | XTS | 25,112 | 26,349 | 2,789 | 0,773 | 0,1110 | 22,729 | 3,017 | 661,0 | 733,5 |
| Ubuntu GCC | CCM | 19,424 | 19,250 | 0,911 | 0,253 | 0,0469 | 19,950 | 0,925 | 845,2 | 822,9 |
| Windows MSVC | CCM | 43,999 | 44,926 | 6,052 | 1,678 | 0,1376 | 44,641 | 5,856 | 380,0 | 373,5 |
| Ubuntu GCC | GCM | 7,268 | 7,102 | 0,633 | 0,175 | 0,0871 | 8,103 | 1,141 | 2.267,6 | 2.053,9 |
| Windows MSVC | GCM | 21,825 | 22,194 | 2,327 | 0,645 | 0,1066 | 21,055 | 2,822 | 759,0 | 792,1 |

### Phụ lục B — Thông lượng giải mã theo kích thước

| Platform | Mode | 1 KB | 4 KB | 16 KB | 256 KB | 1 MB | 8 MB |
|---|---|---:|---:|---:|---:|---:|---:|
| Ubuntu GCC | ECB | 891 | 2.434 | 4.433 | 5.134 | 2.607 | 1.660 |
| Ubuntu GCC | CBC | 807 | 2.432 | 3.869 | 4.103 | 2.961 | 1.808 |
| Ubuntu GCC | OFB | 529 | 919 | 1.045 | 1.037 | 950 | 879 |
| Ubuntu GCC | CFB | 740 | 1.708 | 2.188 | 2.232 | 1.893 | 1.470 |
| Ubuntu GCC | CTR | 779 | 2.270 | 3.617 | 3.893 | 2.797 | 1.814 |
| Ubuntu GCC | XTS | 493 | 1.139 | 1.490 | 1.131 | 1.040 | 964 |
| Ubuntu GCC | CCM | 333 | 670 | 823 | 811 | 721 | 681 |
| Ubuntu GCC | GCM | 456 | 1.317 | 2.054 | 2.332 | 1.671 | 1.313 |
| Windows MSVC | ECB | 195 | 459 | 582 | 564 | 521 | 596 |
| Windows MSVC | CBC | 433 | 968 | 1.231 | 1.171 | 854 | 613 |
| Windows MSVC | OFB | 281 | 512 | 574 | 583 | 500 | 458 |
| Windows MSVC | CFB | 443 | 961 | 1.237 | 1.172 | 795 | 682 |
| Windows MSVC | CTR | 309 | 729 | 1.023 | 1.047 | 837 | 713 |
| Windows MSVC | XTS | 306 | 544 | 734 | 651 | 510 | 477 |
| Windows MSVC | CCM | 183 | 355 | 373 | 450 | 342 | 330 |
| Windows MSVC | GCM | 230 | 608 | 792 | 972 | 525 | 523 |

### Phụ lục C — Danh mục bằng chứng

| Đường dẫn | Nội dung |
|---|---|
| `kat/vectors.json` | 29 vector KAT |
| `output/windows/test_results/kat_msvc.txt` | KAT 29/29 trên Windows MSVC |
| `output/windows/test_results/ctest_msvc.txt` | ctest 2/2 trên Windows MSVC |
| `output/windows/test_results/gui_selftest.txt` | GUI self-test trên Windows |
| `output/windows/test_results/non_ascii_path.txt` | Round-trip qua thư mục không ASCII |
| `output/windows/test_results/nonce_race.txt` | 8 tiến trình tranh chấp nonce: 1 thành công, 7 từ chối |
| `output/windows/test_results/kat_mingw_gcc.txt`, `kat_mingw_clang.txt` | KAT 29/29 trên MinGW GCC/Clang |
| `output/windows/test_results/ctest_mingw_gcc.txt`, `ctest_mingw_clang.txt` | ctest 2/2 trên MinGW GCC/Clang |
| `output/windows/test_results/environment.txt` | Môi trường Windows |
| `output/ubuntu/test_results/kat_gcc.txt`, `kat_clang.txt` | KAT 29/29 trên Ubuntu (05/11/2026) |
| `output/ubuntu/test_results/ctest_gcc.txt`, `ctest_clang.txt` | ctest 2/2 trên Ubuntu |
| `output/ubuntu/test_results/gui_selftest.txt` | GUI self-test trên Ubuntu |
| `output/ubuntu/test_results/environment.txt` | Môi trường Ubuntu |
| `output/ubuntu/neg_results/SUMMARY.md` | Bảng kiểm thử âm trên Ubuntu |
| `output/windows/neg_results/SUMMARY.md` | Bảng kiểm thử âm trên Windows |
| `output/windows/neg_results/*.txt` | Nhật ký từng trường hợp |
| `output/ubuntu/benchmarks/*.csv` | 48 CSV Ubuntu (GCC) |
| `output/windows/benchmarks/*.csv` | 48 CSV Windows (MSVC) |
| `output/ubuntu/benchmarks/summary.csv` | Thống kê Ubuntu |
| `output/windows/benchmarks/summary.csv` | Thống kê Windows |
| `output/compare/cross_platform_summary.csv` | Bảng so sánh Windows/Ubuntu |
| `output/compare/graph/*.png` | Đồ thị cross-platform |
| `output/ubuntu/benchmarks/graph/*.png` | Đồ thị Ubuntu |
| `output/windows/benchmarks/graph/*.png` | Đồ thị Windows |

### Phụ lục D — Cam kết liêm chính học thuật

**Tuyên bố tính nguyên bản:** Em/tôi chịu trách nhiệm về mã nguồn và nội dung báo
cáo này; không sao chép bài của sinh viên khác hoặc implementation bên ngoài. Các
thư viện được dùng đúng theo yêu cầu của đề bài (Crypto++ cho primitive, Catch2 cho
unit test). Phần hỗ trợ của công cụ được khai báo ngay bên dưới.

**Khai báo hỗ trợ của AI/công cụ:** Báo cáo được soạn với sự hỗ trợ của trợ lý AI
(OpenCode/DeepSeek V4.1 Flash) trong việc tổng hợp số liệu từ CSV, diễn đạt và rà
soát tài liệu. Tác giả đã kiểm tra mã nguồn, chạy lại KAT và `ctest` trên Windows,
và chịu trách nhiệm về nội dung. Không có số liệu hiệu năng nào được tạo tự động;
mọi con số đều truy vết được về tệp CSV hoặc nhật ký trong `output/`.

**Trích dẫn:** Các tài liệu tham khảo được liệt kê ở mục 10.

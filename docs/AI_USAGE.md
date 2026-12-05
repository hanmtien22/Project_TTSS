# Nhật ký sử dụng AI

## Lịch sử

### 1
- Thời gian: 15-16/11/2026
- Người sử dụng: Ming
- Công cụ/mô hình: Claude 
- Mục đích: Cài môi trường lập trình trên Windows
- Prompt hoặc tóm tắt prompt: "Hướng dẫn cài đặt những gì cần"
- Kết quả: Các bước cài MSYS2 + g++
- Phần đã sử dụng: Toàn bộ hướng dẫn cài đặt
- Chỉnh sửa của nhóm: Chọn chạy trên Windows (thay vì WSL) để cùng môi trường 
- Kiểm chứng: g++ --version (16.2.0), git --version, code --version đều chạy được
- Commit/issue liên quan: Không có

### 2
- Thời gian: 16/11/2026
- Người sử dụng: Ming
- Công cụ/mô hình: Claude 
- Mục đích: Tạo giao diện kernel dùng chung
- Prompt hoặc tóm tắt prompt: "Ý nghĩa của đoạn code kernels.h"
- Kết quả: Giải thích từng dòng của giao diện block_matmul_add và parse_kernel
- Phần đã sử dụng: Giữ nguyên giao diện đã chốt trong kế hoạch nhóm
- Chỉnh sửa của nhóm: Không sửa giao diện
- Kiểm chứng: Biên dịch thành công cùng các file kernel
- Commit/issue liên quan: e0ed908

### 3
- Thời gian: 20/11/2026
- Người sử dụng: Ming
- Công cụ/mô hình: Claude 
- Mục đích: Viết kernel naive và chương trình kiểm thử
- Prompt hoặc tóm tắt prompt: "Tiếp tục hướng dẫn, giải thích và xây dựng kernel naive đơn giản"; "Hướng dẫn test cho kernel"
- Kết quả: Khung naive.cpp (thứ tự i-k-j, cộng dồn C += A*B), dispatch.cpp, kernels_internal.h, test ma trận 2x2
- Phần đã sử dụng: Khung code các file, ý tưởng tổ chức test và kiểm tra kết quả tính toán
- Chỉnh sửa của nhóm: "Không sửa logic"
- Kiểm chứng: Tính tay A*B = [19 22; 43 50], chương trình in OK; gọi 2 lần thì C gấp đôi (đúng tính cộng dồn)
- Commit/issue liên quan: 8c15ce8, 93dc54e

### 4
- Thời gian: 21/11/2026
- Người sử dụng: Ming
- Công cụ/mô hình: Claude 
- Mục đích: Viết chương trình đo thời gian và GFLOPS
- Prompt hoặc tóm tắt prompt: "Hướng dẫn từng bước viết file đo tốc độ"
- Kết quả: Khung bench_kernel.cpp; cách ghim CPU 0 trên Windows
- Phần đã sử dụng: Khung code bench_kernel.cpp, lệnh ghim CPU
- Chỉnh sửa của nhóm: 
- Kiểm chứng: Chạy n=256 ra dòng CSV hợp lệ; checksum xấp xỉ n^3/4 đúng ước lượng lý thuyết; checksum giống nhau giữa hai cấu hình biên dịch
- Commit/issue liên quan: fd99fb1

### 5
- Thời gian: 21-22/11/2026
- Người sử dụng: Ming
- Công cụ/mô hình: Claude 
- Mục đích: Đọc hiểu số liệu baseline
- Prompt hoặc tóm tắt prompt: "Giải thích kết quả đo baseline naive"
- Kết quả: Nhận xét O2 và O2_novec gần bằng nhau (trình biên dịch không tự vector hóa); GFLOPS giảm ở n=2048 do ma trận vượt cache L3
- Phần đã sử dụng: Phần nhận xét
- Chỉnh sửa của nhóm: Không
- Kiểm chứng: Mọi số liệu do tự đo trên máy i9-13900H, lưu nguyên trong results/baseline_naive.csv, không sửa tay; độ lệch chuẩn dưới 5%
- Commit/issue liên quan: a228c35

### Mạnh · Tích hợp A2

- Thời gian: 24/11/2026
- Người sử dụng: Mạnh
- Công cụ: Codex
- Mục đích và tóm tắt prompt: Giải thích kế hoạch đến 06/12, kiểm tra phần kernel
  của Ming, rồi viết phần chương trình nhân ma trận của Mạnh.
- Kết quả và phần sử dụng: Bốn chương trình gọi kernel chung, kiểm thử tích hợp,
  đầu ra CSV và hướng dẫn build/chạy. Dùng `Naive` hiện có của Ming.
- Kiểm chứng: Build bằng GCC/MSYS2 và MS-MPI, chạy test đối chiếu với seq naive
  cho cả bốn bản, gồm lưới 1/4/9 rank và hai ca `n=1000`. Đo số liệu `naive`
  trực tiếp từ chương trình và lưu các lần đo thô. Xem README để chạy lại.
- Chỉnh sửa và review của nhóm: Chưa ghi nhận.
- Nhánh: `feature/manh-matmul-seq` và `feature/manh-matmul-parallel`.
  Tham chiếu [PR #6](https://github.com/hanmtien22/Project_TTSS/pull/6) và
  [PR #8](https://github.com/hanmtien22/Project_TTSS/pull/8).

### Mạnh · Thực nghiệm và Chương 3

- Thời gian: 05/12/2026.
- Người sử dụng: Mạnh.
- Công cụ: Codex.
- Prompt chính: Đối chiếu hai phần thuyết trình với code, xác định chỗ
  tạo biểu đồ và hoàn thành phần việc của Mạnh trong kế hoạch.
- Phần sử dụng: Tích hợp kernel đã merge của Ming, viết lệnh đo và tổng
  hợp A2, test đóng gói/ghép khối và soạn Chương 3 từ CSV.
- Kiểm chứng: Đã build bốn executable bằng GCC và MS-MPI. Bộ test
  `tests/test_matmul.py --mpi --large --kernels naive tiled simd tiled_simd`
  và test đóng gói/ghép khối đã chạy đạt. Kịch bản 4 ghi hai bộ dữ
  liệu đo trực tiếp từ executable và kiểm từng cấu hình với tuần tự
  `naive`. Tái chạy script tạo bảng, hình và đối chiếu các file sinh ra
  giống nhau theo byte. Hồ sơ máy, build và nguồn tại
  `results/matmul_s4_environment.md`.
- Tham chiếu: [PR #3](https://github.com/hanmtien22/Project_TTSS/pull/3) và
  [PR #5](https://github.com/hanmtien22/Project_TTSS/pull/5) cho kernel.
  Phần báo cáo và số đo mới nằm trong các thay đổi cục bộ của nhánh A2.
- Trailer dùng khi ghi commit phần này: `AI-assisted: Codex - tich hop A2, do kich ban 4 va tong hop bao cao`.

### Mạnh · Kiểm bản tích hợp và bàn giao A2

- Thời gian: 05/12/2026.
- Người sử dụng: Mạnh.
- Công cụ: Codex.
- Mục đích: Kiểm tra lại A2 từ bản sao sạch, biên dịch Chương 3, chuẩn bị
  hình cho Ming và PR nháp để Long duyệt.
- Kết quả và phần sử dụng: Sửa cách liên kết mã OpenMP của A2 trong
  `Makefile` và `build.bat`, bổ sung bản PDF và [ghi chú bàn giao](ban-giao-a2.md).
- Kiểm chứng: Build trên Windows bằng cả hai công cụ, chạy test A2
  với bốn kernel và chạy bộ test tích vô hướng. Đã chạy lại 63 ca
  kiểm kernel từ `main`. Các bảng và hình tái tạo đúng từ CSV.
- Bản sao của nhánh PR trên Windows cho thấy Git đổi dấu kết thúc dòng
  trong CSV, làm khác SHA-256 dù các trường dữ liệu giữ nguyên. Bổ sung
  quy tắc LF và xác minh lại SHA-256 cùng 9 tệp báo cáo từ checkout mới.
- Minh chứng: [PR #9](https://github.com/hanmtien22/Project_TTSS/pull/9),
  các commit `5eb988d`, `067b8cb`, `a57fa0f` trên nhánh bàn giao A2.

## Tuyên bố
Nhóm chịu trách nhiệm về tính đúng đắn, bản quyền, số liệu thực nghiệm và mọi nội dung đã nộp.

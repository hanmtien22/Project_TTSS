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
- Kết quả: Khung naive.cpp (thứ tự i-k-j, cộng dồn C += A\*B), dispatch.cpp, kernels_internal.h, test ma trận 2x2
- Phần đã sử dụng: Khung code các file, ý tưởng tổ chức test và kiểm tra kết quả tính toán
- Chỉnh sửa của nhóm: "Không sửa logic"
- Kiểm chứng: Tính tay A\*B = [19 22; 43 50], chương trình in OK; gọi 2 lần thì C gấp đôi (đúng tính cộng dồn)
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

### 6

- Thời gian: 25/11/2026
- Người sử dụng: Chu Tiến Mạnh
- Công cụ/mô hình: ChatGPT
- Mục đích: Xử lý các khối ở biên khi kích thước ma trận không chia hết cho kích thước khối.
- Prompt hoặc tóm tắt prompt: Làm thế nào để lấy một khối vuông, đệm 0 cho phần vượt biên và ghi kết quả về đúng vị trí?
- Kết quả: Xác định số hàng và cột hợp lệ trước khi sao chép từng hàng.
- Phần đã sử dụng: Cách đóng gói và ghi khối trong `include/matrix_utils.h`.
- Chỉnh sửa của nhóm: Viết `pack_block` và `store_block`, hỗ trợ cả ghi đè và cộng dồn khi trả kết quả về ma trận.
- Kiểm chứng: Bản OpenMP chia theo khối cạnh 4 cho kết quả khớp bản tuần tự với n = 1, 5 và 17.
- Commit/issue liên quan: 5cf28da

### 7

- Thời gian: 30/11/2026
- Người sử dụng: Chu Tiến Mạnh
- Công cụ/mô hình: ChatGPT
- Mục đích: Xây dựng bản nhân ma trận tuần tự làm chuẩn đối chiếu cho các bản song song.
- Prompt hoặc tóm tắt prompt: Tổ chức chương trình đọc hai ma trận, tính tích, đo thời gian và kiểm tra kết quả như thế nào?
- Kết quả: Tách phần xử lý đầu vào và báo cáo kết quả khỏi vòng lặp nhân ma trận.
- Phần đã sử dụng: Cấu trúc chương trình `matmul_seq.cpp` và các hàm dùng chung trong `matmul_common.cpp`.
- Chỉnh sửa của nhóm: Tích hợp định dạng CSV của nhóm và thêm dữ liệu mẫu `tests/data/matmul_2x2.txt`.
- Kiểm chứng: Mẫu 2×2 cho kết quả `[19 22; 43 50]`, checksum bằng 134, khớp với phép tính tay.
- Commit/issue liên quan: b794abb

### 8

- Thời gian: 01/12/2026
- Người sử dụng: Chu Tiến Mạnh
- Công cụ/mô hình: ChatGPT
- Mục đích: Song song hóa phép nhân ma trận bằng OpenMP, MPI và Hybrid.
- Prompt hoặc tóm tắt prompt: Chia việc theo hàng hoặc khối với OpenMP, phân phối các khối theo thuật toán Cannon với MPI và kiểm tra kết quả từng phiên bản như thế nào?
- Kết quả: Phân chia công việc giữa các tiến trình MPI và dùng OpenMP để nhân các khối cục bộ trong bản Hybrid.
- Phần đã sử dụng: Cách chia việc trong `matmul_parallel.cpp`, trao đổi khối trong `matmul_cannon.cpp` và đối chiếu kết quả với bản tuần tự.
- Chỉnh sửa của nhóm: Bổ sung kiểm tra số tiến trình, kích thước sau khi đệm và số luồng thực tế trong `tests/test_matmul.py`.
- Kiểm chứng: Chạy `python tests/test_matmul.py --bin-dir bin --mpi` với các tệp thực thi có sẵn trong `bin`. Kết quả: `OK: seq, omp, mpi, hybrid (naive)`.
- Commit/issue liên quan: 7a006bf

## Tuyên bố

Nhóm chịu trách nhiệm về tính đúng đắn, bản quyền, số liệu thực nghiệm và mọi nội dung đã nộp.

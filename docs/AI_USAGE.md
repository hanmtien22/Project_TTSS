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
### 7
- Thời gian: 25/11/2026 - 27/11/2026
- Người sử dụng: Ming
- Công cụ/mô hình: Claude 
- Mục đích: Viết kernel tiled và kiểm thử
- Prompt hoặc tóm tắt prompt: "Hướng dẫn triển khai kernel tiled và test so sánh tiled với naive"
- Kết quả: Khung tiled.cpp (3 tầng ii-kk-jj, xử lý biên bằng std::min), test_kernels.cpp so với naive ở nhiều kích thước và tile
- Phần đã sử dụng: Tham khảo hướng triển khai thuật toán tiled, cách tổ chức kiểm thử và phương pháp so sánh kết quả với kernel naive.
- Chỉnh sửa của nhóm: Không
- Kiểm chứng: 28 trường hợp (b = 1, 7, 33, 64, 100, 129, 1000 x tile 16, 32, 64, 128) sai số bằng 0; checksum khớp naive. Chạy 1 luồng nên không có race condition/deadlock; dùng std::vector nên không rò rỉ bộ nhớ
- Commit/issue liên quan: 0bab74c, 9292d5b, dfea257

### 8
- Thời gian: 27/11/2026 - 28/11/2026
- Người sử dụng: Ming
- Công cụ/mô hình: Claude 
- Mục đích: Viết kernel simd và tiled_simd, chọn cờ biên dịch
- Prompt hoặc tóm tắt prompt: "Bắt đầu kernel simd và tiled_simd"; "Hướng dẫn biên dịch file SIMD"
- Kết quả: simd.cpp, tiled_simd.cpp dùng __restrict và #pragma omp simd; cờ -mavx2 -mfma -ffp-contract=fast -fopenmp-simd chỉ cho 2 file này
- Phần đã sử dụng: Nguyên tắc triển khai SIMD, cách kết hợp SIMD với tiling và các tùy chọn biên dịch liên quan.
- Chỉnh sửa của nhóm: Chỉ bật AVX2 cho file SIMD để so sánh công bằng với naive; bỏ phần intrinsics viết tay do thiếu thời gian
- Kiểm chứng: 35 trường hợp test đều đạt; sai số 4e-16 đến 3.6e-14 (do FMA làm tròn khác), dưới ngưỡng 1e-9 x b. Sai số khác 0 xác nhận FMA đang hoạt động
- Commit/issue liên quan: d720e36, 09fc5cb, e0aec7a, 1e2bfc9

### 9
- Thời gian: 28/11/2026
- Người sử dụng: Ming
- Công cụ/mô hình: Claude 
- Mục đích: Thiết kế cách đo kịch bản 3 và đọc kết quả
- Prompt hoặc tóm tắt prompt: "Hướng dẫn đo chính thức, quét tile"; "Giải thích kết quả"
- Kết quả: Vòng lệnh đo 4 kernel và quét tile; nhận xét tiled_simd nhanh nhất, SIMD bị nghẽn bộ nhớ khi n lớn, tile 64 tốt nhất; đề xuất thí nghiệm n = 2000 để kiểm tra giả thuyết xung đột cache
- Phần đã sử dụng: Tham khảo quy trình đo, cách tổ chức các lượt chạy thử nghiệm và các hướng giải thích kết quả để phục vụ quá trình thực nghiệm.
- Chỉnh sửa của nhóm: Đo lại naive n = 2048 bằng 7 lần do độ lệch chuẩn 10.7%
- Kiểm chứng: Mọi số liệu tự đo trên i9-13900H (cắm sạc, Best Performance, ghim CPU 0), lưu nguyên trong results/, không sửa tay; điều kiện đo ghi trong results/README_may.md. Giải thích xung đột cache là giả thuyết phù hợp số liệu, chưa đo trực tiếp số lần trượt cache
- Commit/issue liên quan: 2cf9457, 018fdda

## Tuyên bố
Nhóm chịu trách nhiệm về tính đúng đắn, bản quyền, số liệu thực nghiệm và mọi nội dung đã nộp.
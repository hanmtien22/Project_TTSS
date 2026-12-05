# Đóng góp

## Mạnh · A2, nhân ma trận

- Tích hợp giao diện kernel của Ming vào bốn executable. Triển khai hai cách
  chia việc OpenMP, MPI Cannon có đệm biên và Hybrid dùng lại đường chạy Cannon.
- Bổ sung đầu ra CSV từng lần chạy và `--verify` đối chiếu với `seq naive`.
  Thêm bộ test tích hợp, dữ liệu mẫu 2×2 và lệnh tái lập trong README.
- Lưu số đo `naive` cho kịch bản 1, kịch bản 2 và so sánh `rows`/`blocks`.
- Phần tuần tự vào nhóm qua [PR #6](https://github.com/hanmtien22/Project_TTSS/pull/6).
  Các bản OpenMP, MPI và Hybrid vào nhóm qua
  [PR #8](https://github.com/hanmtien22/Project_TTSS/pull/8), với commit
  `7a006bf` trên `feature/manh-matmul-parallel`.
- Tích hợp các kernel tối ưu đã hợp nhất của Ming vào bốn chương trình.
  Kiểm thử bốn kernel ở các ca OpenMP và MPI/Hybrid, gồm cạnh lẻ, tile
  không chia hết, pad/unpad và kiểm tra số rank không hợp lệ.
- Đo kịch bản 4 từ bản tích hợp và đo lại 7 lượt mỗi cấu hình.
  Lưu hai đợt trong `results/matmul_s4.csv` và `results/matmul_s4_repeat.csv`.
  Bổ sung lệnh tái lập A2, Chương 3 và script tạo bảng, biểu đồ từ CSV.
- Bàn giao code, hai đợt đo và báo cáo qua
  [PR #9](https://github.com/hanmtien22/Project_TTSS/pull/9). Từ checkout sạch
  trên Windows, đã kiểm SHA-256 của hai CSV kịch bản 4, build và chạy test A2,
  rồi tái tạo 9 tệp bảng, hình và CSV tổng hợp từ dữ liệu gốc.

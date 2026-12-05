# Bàn giao phần nhân ma trận A2

## Cho Long kiểm bản tích hợp

- [README](../README.md) có lệnh build và kiểm đúng bốn phiên bản. Mẫu
  `2×2` cho `C=[[19,22],[43,50]]`, tổng kiểm `134`. Bộ kiểm thử
  bao gồm các kernel của Ming, hai cách chia việc OpenMP, lưới MPI
  `1/4/9` rank, từ chối `2` rank, Hybrid `4×1/4×2` và thử
  `n=1000`. Test riêng kiểm thứ tự khối và việc đệm, ghép lại ma trận.
- `python bench/plot_matmul.py` tái tạo bảng, hình và CSV tổng hợp từ
  dữ liệu thô. Mỗi dòng nằm trong một cấu hình đầy đủ gồm kích thước,
  kernel, rank, luồng và kiểu phân hoạch. Chuẩn speedup lấy từ trung
  vị `total_s` của bản tuần tự trong cùng kịch bản.
- Môi trường và cách kiểm đầu ra ghi riêng cho [kịch bản 1, 2 và phân hoạch](../results/matmul_environment.md)
  và [hai đợt của kịch bản 4](../results/matmul_s4_environment.md).

## Hình và kết luận cho Ming

- **Đổi kích thước.** Ở `n=2048` với `naive`, speedup của OpenMP
  4 luồng, MPI 4 rank và Hybrid `4×2` lần lượt là **4,78**, **1,22**
  và **5,50** trên i5-1235U. [Biểu đồ kịch bản 1](../report/generated/matmul_s1.png)
- **Đổi số luồng.** Kịch bản `n=1024` mới có dãy OpenMP 1/2/4/8 luồng.
  Speedup đi từ 2,92 ở 4 luồng lên 3,78 ở 8 luồng. Hiệu suất tương ứng
  giảm từ 0,73 xuống 0,47. Ví dụ Cannon 9 rank dùng để giải thích thuật
  toán. Các biểu đồ đo thời gian của Cannon dùng 4 rank. [Biểu đồ kịch bản 2](../report/generated/matmul_s2.png)
- **Chia việc OpenMP.** `rows` có trung vị thấp hơn ở `n=256`.
  Hai cách gần nhau ở `n=512` và `n=1024`, trong đó độ phân tán
  của `rows` tại `n=1024` lớn hơn chênh lệch hai trung vị.
  [Biểu đồ phân hoạch](../report/generated/matmul_partition.png)
- **Tối ưu kernel.** `tiled_simd` giảm trung vị thời gian ở 11/12 cặp
  trong đợt đầu và 12/12 cặp trong đợt đo lại. Thứ hạng OpenMP, MPI và
  Hybrid thay đổi giữa hai đợt. Với MPI 4 rank ở `n=1024`, tỷ lệ
  trung vị thời gian giao tiếp trên trung vị thời gian tính tăng từ
  0,37 lên 0,81 khi đổi kernel ở đợt đầu. Điểm chính là tối ưu phần
  tính có thể làm phần giao tiếp chiếm tỷ trọng lớn hơn.
  [Biểu đồ kịch bản 4](../report/generated/matmul_s4.png)

## Đối chiếu kernel của Ming

- Đã chạy lại bộ test kernel từ `main` với cách build A2. Cả 63 ca
  đạt, sai số tuyệt đối lớn nhất là `3,553 × 10⁻¹⁴`. Bộ test dùng
  `C` ban đầu khác 0 để kiểm phép cộng dồn, có cạnh lẻ và tile
  không chia hết. Góp ý khi hoàn thiện harness là kiểm hữu hạn bằng
  `std::isfinite` trước khi lấy sai số lớn nhất, vì `std::max`
  có thể bỏ qua NaN ở toán hạng thứ hai. A2 kiểm hữu hạn trong
  `--verify`. [Test kernel trên main](https://github.com/hanmtien22/Project_TTSS/blob/3568a1bf5e337dbf16ca48cfdb45996082ca0978/tests/test_kernels.cpp)
- Dữ liệu quét của Ming cho `tiled_simd` ở `n=1024` lần lượt đạt
  12,520, 18,404, 21,697 và 23,514 GFLOP/s với `T=16/32/64/128`.
  Ở `n=2048` trong lần kiểm chứng, `T=64` đạt 19,700 GFLOP/s
  còn `T=128` đạt 11,232. Chọn `T=64` cho A2 là một lựa
  chọn chung theo các kích thước đã đo. Các giá trị này đo riêng
  kernel trên i9-13900H, còn các hình A2 tính GFLOP/s từ thời gian
  toàn chương trình trên i5-1235U. [Quét tile](https://github.com/hanmtien22/Project_TTSS/blob/3568a1bf5e337dbf16ca48cfdb45996082ca0978/results/tile_sweep.csv) · [Đo kiểm chứng](https://github.com/hanmtien22/Project_TTSS/blob/3568a1bf5e337dbf16ca48cfdb45996082ca0978/results/tile_kiem_chung.csv)

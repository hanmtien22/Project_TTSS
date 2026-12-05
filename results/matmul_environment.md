# Môi trường đo A2 · `naive`

- Ngày đo: 24/11/2026.
- CPU: Intel Core i5-1235U, 10 lõi vật lý, 12 bộ xử lý logic.
- RAM hệ điều hành thấy: xấp xỉ 7,7 GiB. Hệ điều hành: Windows 11 Home Single
  Language, build `10.0.26300`. Phép tính chỉ dùng CPU.
- Trình biên dịch: GCC 16.2.0 (MSYS2 UCRT64 Rev6), C++17, `-O2 -Wall -Wextra`.
  OpenMP dùng `-fopenmp` và runtime `libgomp` đi cùng GCC. Hybrid dùng thêm
  `-DMATMUL_WITH_OPENMP`. MPI dùng MS-MPI 10.1.2 (`10.1.12498.18`).
- Các lần chạy thực hiện tuần tự theo cấu hình. Không ghim affinity thủ công,
  dùng thiết lập mặc định của runtime. Số rank và số thread thực tế ở CSV.
- Nguồn code: commit nền `2ced228fcdda54b01818cfd02037ccde33cdd96c` cộng với
  thay đổi triển khai A2 trên nhánh `feature/manh-matmul-seq`.
  Dấu vân tay nguồn A2: `70676c03c1ff076e3054c48e8806f5edc09ffc09a1ae2858f6569e00b2beaa1c`
  (SHA-256 của danh sách SHA-256 viết thường của các file mới trong `include/`
  và `src/matmul/`, sắp theo đường dẫn, nối bằng LF).

## Cấu hình và quy trình

Mọi cấu hình dùng `--kernel naive --seed 42 --tile 64`. OpenMP và Hybrid dùng
`--block 64`. Mỗi cấu hình được kiểm trước một lần với `--verify`, sau đó ghi
5 lần đo riêng. Checksum của mỗi lần đo được đối chiếu với lần đã kiểm đúng.
Cột `rep` đánh số từ 1 đến 5 trong mỗi cấu hình. Xem README để biết lệnh build,
phạm vi thời gian và cách xuất CSV.

| File | Cấu hình |
|---|---|
| `matmul_s1.csv` | `n=256,512,1024,2048`, mỗi kích thước chạy `seq`, `omp` 4 thread `rows`, `mpi` 4 rank và `hybrid` 4 rank × 2 thread. |
| `matmul_s2.csv` | `n=1024`, chạy `seq`, `omp` 1/2/4/8 thread `rows` và `mpi` 4 rank. |
| `matmul_partition.csv` | `n=256,512,1024`, mỗi kích thước chạy `rows` và `blocks` với 4 thread. |

`n=2048` là kích thước lớn nhất trong kịch bản 1. Mỗi ma trận `double` ở kích
thước này chiếm 32 MiB và các cấu hình đều chạy được trong RAM của máy đo.
So sánh giữa các phiên bản tại cùng `n` dùng median của `total_s` từ cùng kịch
bản. Kịch bản 4 dùng một đợt đo riêng. Xem [hồ sơ kịch bản 4](matmul_s4_environment.md)
để biết mã nguồn và cờ build của đợt đó.

# Project_TTSS

## A2 · Nhân ma trận

Bốn chương trình dùng chung giao diện `include/kernels.h`. Bản OpenMP hỗ trợ
`--partition rows` (dải hàng khối) và `--partition blocks` (từng khối đầu ra).
Bản MPI dùng Cannon trên lưới vuông có 1, 4, 9, … rank. Hybrid dùng lại Cannon
và chia phép tính trong mỗi rank cho các thread OpenMP.

### Build trên Windows

Chạy trong PowerShell tại thư mục repo, với `g++` từ MSYS2 UCRT64 trên `PATH`.
Hai lệnh MPI cần thêm MS-MPI SDK (`MSMPI_INC`, `MSMPI_LIB64`) và runtime
(`mpiexec` trên `PATH`). [Tài liệu MS-MPI của Microsoft](https://learn.microsoft.com/en-us/message-passing-interface/microsoft-mpi).

```powershell
New-Item -ItemType Directory -Force build | Out-Null
$common = @('-std=c++17', '-O2', '-Iinclude', 'src/matmul/matmul_common.cpp', 'src/kernels/dispatch.cpp', 'src/kernels/naive.cpp')
$common += 'src/kernels/tiled.cpp'
g++ -std=c++17 -O2 -Iinclude -fopenmp-simd -mavx2 -mfma -c src/kernels/simd.cpp -o build/simd.o
g++ -std=c++17 -O2 -Iinclude -fopenmp-simd -mavx2 -mfma -c src/kernels/tiled_simd.cpp -o build/tiled_simd.o
$common += @('build/simd.o', 'build/tiled_simd.o')
g++ @common src/matmul/matmul_seq.cpp -o build/matmul_seq.exe
g++ @common -fopenmp src/matmul/matmul_parallel.cpp src/matmul/matmul_omp.cpp -o build/matmul_omp.exe
$mpiInclude = $env:MSMPI_INC.TrimEnd('\')
$mpi = @('-isystem', $mpiInclude)
$mpiLib = Join-Path $env:MSMPI_LIB64 'msmpi.lib'
g++ @common @mpi -fopenmp src/matmul/matmul_parallel.cpp src/matmul/matmul_mpi.cpp $mpiLib -o build/matmul_mpi.exe
g++ @common @mpi -fopenmp src/matmul/matmul_parallel.cpp src/matmul/matmul_hybrid.cpp $mpiLib -o build/matmul_hybrid.exe
```

Hai file SIMD dùng AVX2/FMA và trình biên dịch vector hóa vòng lặp qua
`#pragma omp simd`. Cần CPU hỗ trợ AVX2 và FMA để chạy `simd`, `tiled_simd`.
Các file còn lại biên dịch mà không cần hai cờ đó.

### Chạy và kiểm đúng

```powershell
.\build\matmul_seq.exe --input tests/data/matmul_2x2.txt --verify --print
.\build\matmul_omp.exe --n 512 --threads 4 --block 64 --partition rows --verify
.\build\matmul_omp.exe --n 512 --threads 4 --block 64 --partition blocks --verify
mpiexec -n 4 .\build\matmul_mpi.exe --n 5 --verify
mpiexec -n 4 .\build\matmul_hybrid.exe --n 5 --threads 2 --verify
g++ -std=c++17 -O2 -Iinclude tests/test_matrix_utils.cpp -o build/test_matrix_utils.exe
.\build\test_matrix_utils.exe
python tests/test_matmul.py --mpi --large --kernels naive tiled simd tiled_simd
```

`--input` đọc `n`, rồi `n²` số của A và `n²` số của B theo hàng. Mẫu 2×2 có
đáp án `[[19,22],[43,50]]` và checksum `134`. Khi sinh ma trận, mặc định dùng
`n=512` và `seed=42`. OpenMP và Hybrid dùng `--threads` hoặc thiết lập OpenMP
của môi trường. `--block` là cạnh khối đóng gói khi chia việc và `--tile` là
cạnh ô tính bên trong kernel. Cannon suy ra cạnh khối MPI từ `n` và số rank.
Hybrid giới hạn cạnh khối tính cục bộ để có đủ việc cho các thread khi có thể.

`--verify` đối chiếu từng ô và checksum với `seq naive`. Với checksum chuẩn
bằng 0, kiểm độ lệch tuyệt đối nhỏ hơn `1e-12`. `--print` ghi các hàng `C:` ra
stderr. Chạy `python tests/test_matmul.py` để chỉ kiểm `seq` và `omp`.

### Đo hiệu năng

Mỗi lần chạy xuất một dòng CSV trên stdout, chỉ rank 0 ghi trong MPI và Hybrid.
`--header` xuất tên cột. `--verify` và `--print` thực hiện sau khi dừng timer.

- `total_s` đo từ lúc chuẩn bị dữ liệu đến khi có ma trận kết quả. Nó bao gồm
  đọc đầu vào nếu có và chi phí packing, nhưng kết thúc trước khi tính checksum,
  kiểm đúng, in ma trận và xuất CSV. Với MPI, vùng đo bắt đầu sau barrier và
  kết thúc trước các phép tổng hợp số đo và `MPI_Finalize`.
- `init_s` gồm tạo/cấp phát dữ liệu và phần ghép kết quả trên rank 0. `compute_s`
  gồm nhân và đóng gói khối trong OpenMP/Hybrid. `comm_s` đo các lệnh trao đổi
  dữ liệu MPI. `io_s` đo đọc đầu vào từ file. Các cột MPI lấy giá trị lớn nhất
  giữa các rank theo từng cột, nên tổng các cột thành phần có thể khác `total_s`.
- `gflops_total` dùng (2n^3 / (10^9\,\text{total\_s})) với `n` gốc. Cột
  `max_abs_error` và `checksum_rel_error` chỉ có giá trị khi bật `--verify`.
  Sai số tương đối checksum để trống khi checksum chuẩn bằng 0.

### Tái lập thực nghiệm và Chương 3

Mỗi cấu hình chạy nóng một lần rồi ghi 5 lần đo tuần tự. Mỗi lần đều kiểm
`--verify` sau khi dừng timer. Dùng đường dẫn mới để giữ nguyên dữ liệu đã đo.

```powershell
python bench/run_matmul.py s1 --out build/new-results/matmul_s1.csv
python bench/run_matmul.py s2 --out build/new-results/matmul_s2.csv
python bench/run_matmul.py partition --out build/new-results/matmul_partition.csv
python bench/run_matmul.py s4 --out build/new-results/matmul_s4.csv
```

| Kịch bản | Kích thước và cấu hình |
|---|---|
| `s1` | n = 256, 512, 1024 và 2048 với `naive`, tuần tự, OpenMP 4 luồng `rows`, MPI 4 rank và Hybrid 4×2. |
| `s2` | n = 1024 với `naive`, tuần tự, OpenMP 1/2/4/8 luồng `rows` và MPI 4 rank. |
| `partition` | n = 256, 512 và 1024 với `naive`, OpenMP 4 luồng với `rows` và `blocks`. |
| `s4` | n = 512, 1024 và 2048 với `naive` và `tiled_simd` trên bốn cấu hình của `s1`. |

Các lần đo trong [results/](results/) đã lưu thông tin riêng cho
[kịch bản 1, 2 và phân hoạch](results/matmul_environment.md) và
[kịch bản 4](results/matmul_s4_environment.md). Khi đo lại, ghi thêm phiên bản
code, CPU, cờ biên dịch, runtime, chế độ nguồn và affinity cho đợt đo mới.
Để đo 7 lần sau một lần kiểm đúng, thêm `--reps 7 --verify-once`.
Chế độ này lưu dòng xác minh với `rep=0`, so checksum của các lượt sau
với dòng đó và loại dòng làm nóng khi tính thống kê.

Từ thư mục gốc repo, dùng Python có Matplotlib để tạo các bảng và bốn hình từ
CSV đã lưu. Truyền `--data-dir build/new-results` để tổng hợp đợt đo mới.

```powershell
python -m pip install matplotlib
python bench/plot_matmul.py
xelatex -output-directory=build report/ch3_preview.tex
xelatex -output-directory=build report/ch3_preview.tex
```

[Chương 3](report/ch3.tex) dùng các bảng và hình trong `report/generated/`. Khi
ghép vào báo cáo nhóm, dùng `\input{report/ch3}` từ thư mục gốc repo và nạp
`amsmath`, `amsfonts`, `booktabs`, `graphicx` cùng bộ font Unicode ở phần đầu tài liệu.
[PDF Chương 3](output/pdf/chuong-3-a2.pdf) là bản dựng riêng để đọc và duyệt.
Xem [bàn giao A2](docs/ban-giao-a2.md) để lấy hình theo từng kịch bản.
Tệp `matmul_summary.csv` lưu trung vị từng cột thời gian, trung bình và độ
lệch chuẩn mẫu của `total_s`, GFLOP/s, speedup và hiệu suất theo từng baseline.

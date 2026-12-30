# Tính toán song song · Nhóm 18

Dự án so sánh thời gian tính **tích vô hướng của hai vector** và **nhân hai ma trận vuông** bằng C++17. Mỗi bài toán có một bản tuần tự làm mốc và ba bản song song.

| Mô hình | Tích vô hướng | Nhân ma trận |
|---|---|---|
| Tuần tự | `dot_seq` | `matmul_seq` |
| OpenMP | `dot_omp` | `matmul_omp` |
| MPI | `dot_mpi` | `matmul_mpi` |
| MPI + OpenMP | `dot_hybrid` | `matmul_hybrid` |

[Báo cáo PDF](report/main.pdf) · [Dữ liệu thực nghiệm](results/) · [Cấu hình máy đo](results/README_may.md)

## Biên dịch trên Windows x64

Cần g++ của MSYS2 UCRT64 có OpenMP, CPU hỗ trợ AVX2 và FMA, Microsoft MPI Runtime và MS-MPI SDK. Mở PowerShell mới sau khi cài SDK để nhận hai biến môi trường `MSMPI_INC` và `MSMPI_LIB64`.

```powershell
git clone https://github.com/hanmtien22/Project_TTSS.git
cd Project_TTSS
```

Chạy đoạn sau từ thư mục gốc để tạo tám chương trình trong `bin/`. Đoạn lệnh này liên kết trực tiếp các tệp hỗ trợ `matmul_parallel.cpp` và `matmul_cannon.cpp`. Hiện cả `build.bat` và `Makefile` đều liệt kê hai tệp này như chương trình độc lập nên có thể gặp lỗi liên kết khi build toàn bộ.

```powershell
$env:Path = "C:\msys64\ucrt64\bin;$env:Path"
New-Item -ItemType Directory -Force bin | Out-Null
$flags = @('-O2','-std=c++17','-fopenmp','-Iinclude')
$mpi = @(('-I' + $env:MSMPI_INC.TrimEnd('\')), (Join-Path $env:MSMPI_LIB64 'msmpi.lib'))
$kernels = (Get-ChildItem src/kernels/*.cpp).FullName
foreach ($v in 'seq','omp','mpi','hybrid') {
    $libs = @()
    $extra = @()
    if ($v -in 'mpi','hybrid') {
        $libs = $mpi
        $extra += 'src/matmul/matmul_cannon.cpp'
    }
    if ($v -in 'omp','hybrid') { $extra += 'src/matmul/matmul_parallel.cpp' }
    if ($v -eq 'hybrid') { $extra += '-DMATMUL_WITH_OPENMP' }
    g++ @flags "src/dot/dot_$v.cpp" @libs -o "bin/dot_$v.exe"
    if ($LASTEXITCODE) { throw "dot_$v" }
    g++ @flags -mavx2 -mfma "src/matmul/matmul_$v.cpp" src/matmul/matmul_common.cpp @extra @kernels @libs -o "bin/matmul_$v.exe"
    if ($LASTEXITCODE) { throw "matmul_$v" }
}
```

## Chạy thử

### Tích vô hướng

Đối số đầu tiên sau tên chương trình là số phần tử của mỗi vector. Với OpenMP và Hybrid, đối số thứ hai là số luồng trên mỗi tiến trình. Ví dụ cuối dùng hai tiến trình, mỗi tiến trình có bốn luồng.

```powershell
.\bin\dot_seq.exe 1000000
.\bin\dot_omp.exe 1000000 4
mpiexec -n 4 .\bin\dot_mpi.exe 1000000
mpiexec -n 2 .\bin\dot_hybrid.exe 1000000 4
```

### Nhân ma trận

Kiểm tra trước với [dữ liệu 2 × 2](tests/data/matmul_2x2.txt). Hai hàng kết quả lần lượt là `19 22` và `43 50`.

```powershell
.\bin\matmul_seq.exe --input tests/data/matmul_2x2.txt --verify --print
.\bin\matmul_omp.exe --n 256 --seed 42 --threads 4 --kernel tiled_simd --tile 64 --verify
mpiexec -n 4 .\bin\matmul_mpi.exe --n 256 --seed 42 --verify
mpiexec -n 4 .\bin\matmul_hybrid.exe --n 256 --seed 42 --threads 2 --verify
```

- `--n` đặt số hàng và số cột. Giữ nguyên `--seed` để các lần chạy dùng cùng dữ liệu.
- `--kernel` chọn cách nhân khối. `naive` dùng vòng lặp cơ bản, `tiled` chia ô để tận dụng cache, `simd` dùng lệnh vector và `tiled_simd` kết hợp cả hai. `--tile` đặt kích thước ô.
- MPI và Hybrid dùng thuật toán Cannon trên lưới tiến trình vuông. Chọn số tiến trình là số chính phương như 1, 4 hoặc 9. Chương trình đệm ma trận khi cần và ghi kích thước sau đệm vào `padded_n`.

## Kiểm thử

Dùng Python 3 từ thư mục gốc sau khi biên dịch. Bộ kiểm thử tích vô hướng tự bỏ qua các bản MPI khi thiếu trình chạy hoặc tệp thực thi. Với nhân ma trận, thêm `--mpi` để kiểm tra cả MPI và Hybrid.

```powershell
python tests/test_dot.py
python tests/test_matmul.py --bin-dir bin --kernels naive tiled simd tiled_simd
python tests/test_matmul.py --bin-dir bin --mpi
```

## Đo hiệu năng

[run_all.py](bench/run_all.py) đo tích vô hướng, chạy khởi động một lần cho mỗi cấu hình rồi ghi từng lần đo vào CSV. Dùng tên tệp riêng để giữ nguyên dữ liệu đã công bố.

```powershell
python -m pip install pandas matplotlib
python bench/run_all.py --n 1000000 10000000 --workers 1 2 4 --reps 5 --out results/dot_local.csv
python bench/plot.py results/dot_local.csv --out build/figs
```

[plot.py](bench/plot.py) lấy trung vị các lần đo. Khi so sánh cùng kích thước đầu vào, `speedup_comp` chia thời gian tính tuần tự cho thời gian tính song song. Với `speedup_comm`, mẫu số tính thêm thời gian truyền thông.

Xem [kết quả tích vô hướng](results/dot.csv), [kết quả nhân ma trận](results/matrix.csv) và [thử nghiệm kích thước ô](results/tile_sweep.csv). Các cột `compute_s`, `comm_s` và `total_s` lần lượt ghi thời gian tính toán, truyền thông và tổng thời gian theo giây.

## Mã nguồn

- [src/dot](src/dot/) và [src/matmul](src/matmul/) chứa các phiên bản của hai bài toán.
- [src/kernels](src/kernels/) chứa các hàm nhân khối và mã chọn kernel.
- [include](include/) chứa khai báo dùng chung, tiện ích ma trận và định dạng kết quả.
- [tests](tests/) chứa kiểm thử và dữ liệu mẫu. [bench](bench/) chứa công cụ đo và tổng hợp kết quả.

[Hướng dẫn đóng góp](docs/CONTRIBUTING.md) · [Sử dụng AI trong dự án](docs/AI_USAGE.md)

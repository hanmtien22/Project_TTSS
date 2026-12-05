# Môi trường đo A2 · Kịch bản 4

- Ngày đo 05/12/2026 (UTC+07).
- Intel Core i5-1235U, 10 lõi vật lý (2 P và 8 E), 12 bộ xử lý logic.
  RAM hệ điều hành thấy khoảng 7,69 GiB. Windows 11 build 10.0.26300.
  Phép tính chỉ dùng CPU.
- GCC 16.2.0 (MSYS2 UCRT64 Rev6), C++17, `-O2`. File `simd.cpp` và
  `tiled_simd.cpp` dùng thêm `-fopenmp-simd -mavx2 -mfma`. Các bản
  OpenMP, MPI và Hybrid biên dịch với `-fopenmp` và dùng runtime
  `libgomp` từ cùng GNU toolchain. MPI dùng MS-MPI; `mpiexec.exe`
  báo phiên bản `10.1.12498.52`.
- Chế độ nguồn Balanced. Chạy các cấu hình tuần tự. Các đợt dùng cùng
  máy và tệp thực thi. Cách đặt affinity của từng đợt được ghi bên dưới.
- Mã nền nhánh Mạnh là `7a006bf594dd2943ffb501def3b2e4c750644596` cùng
  các thay đổi cục bộ của A2. Năm file điều phối và triển khai kernel
  tối ưu lấy từ `main`, gồm [kernel tiled của Ming](https://github.com/hanmtien22/Project_TTSS/pull/3)
  và [SIMD/tiled SIMD](https://github.com/hanmtien22/Project_TTSS/pull/5).
  Dấu vân tay theo byte của nguồn A2 trên máy đo là
  `526bbf1bc9643e0d4b6137c0285efd0b56fc60fdcace951711ff5a052967dc9a`.
  Để đối chiếu nguồn trên Windows hoặc Linux, dùng dấu vân tay chuẩn hóa
  `ec36830344b5147ea152a595e29c00ac68b948262d9569bdfe6ee72abdf1d27f`.
  Tập nguồn gồm ba header `include/bench_io.h`, `include/kernels.h`,
  `include/matrix_utils.h` và các file `.cpp`, `.h` trực tiếp trong
  `src/kernels/`, `src/matmul/`. Với dấu vân tay chuẩn hóa, đổi CRLF
  thành LF và giữ đúng một LF ở cuối mỗi file trước khi băm. Với cả hai
  cách, ghép các dòng `đường/dẫn<TAB>sha256<LF>` theo thứ tự đường dẫn
  tương đối dùng dấu `/`, rồi tính SHA-256 của chuỗi UTF-8 thu được.

## Quy trình

Đo `n=512,1024,2048` lần lượt với `naive` và `tiled_simd`, trên
tuần tự, OpenMP 4 luồng `rows`, MPI 4 rank, Hybrid 4 rank × 2 luồng.
Dùng `--seed 42 --tile 64` và `--block 64` cho OpenMP và Hybrid.
Mỗi cấu hình chạy nóng một lần trước các lần đưa vào thống kê.

| Bộ dữ liệu | Lần đo mỗi cấu hình | Kiểm kết quả và affinity |
|---|---:|---|
| `matmul_s4.csv` | 5 | Kiểm `--verify` mọi lần sau khi dừng timer. Thiết lập affinity mặc định của runtime. |
| `matmul_s4_repeat.csv` | 7 | Đặt `OMP_PROC_BIND=close`. Kiểm đủ từng ô ở dòng làm nóng `rep=0`, rồi đối chiếu checksum ở từng lượt đo. |

Đợt đầu có 120 lượt đo, với 8 trong 24 cấu hình có hệ số biến thiên
(độ lệch chuẩn chia trung bình) trên 10%. Đợt đo lại có 168 lượt đo và
24 lượt kiểm, với 18 trong 24 cấu hình trên ngưỡng đó. Sai số tuyệt
đối lớn nhất ở các lượt kiểm của mỗi đợt là khoảng `4.43e-12`.
Hai đợt được lưu riêng vì dùng chế độ affinity và cách kiểm khác nhau.
Các bảng và hình mặc định dùng đợt đầu để giữ cách đặt affinity giống
kịch bản 1 và 2. Chương 3 đối chiếu thêm với đợt đo lại.

Git giữ đuôi dòng LF cho các CSV `matmul_*.csv` để mã băm dưới đây
có thể kiểm tra trực tiếp sau khi checkout.

| File | SHA-256 |
|---|---|
| `matmul_s4.csv` | `d65143681c048ad070eb236c77610156ce704ac17e6854c5af53e53296f8f945` |
| `matmul_s4_repeat.csv` | `d198a3b31fadc4b15134c58c2b55c4dee06c0fcf821ea8779e2bb92d9332019b` |

Build theo [README](../README.md#build-trên-windows). Đo tại thư mục gốc
repo với bốn tệp thực thi đã build vào `build/matmul-integrated/`.

```powershell
Remove-Item Env:OMP_PROC_BIND -ErrorAction SilentlyContinue
python bench/run_matmul.py s4 --bin-dir build/matmul-integrated --out build/new-results/matmul_s4.csv
$env:OMP_PROC_BIND = 'close'
python bench/run_matmul.py s4 --bin-dir build/matmul-integrated --reps 7 --verify-once --out build/new-results/matmul_s4_repeat.csv
Remove-Item Env:OMP_PROC_BIND
python bench/plot_matmul.py
python bench/plot_matmul.py --s4-file results/matmul_s4_repeat.csv --out build/matmul-repeat-report
```

Hai mốc speedup là trung vị `total_s` thấp nhất của bản tuần tự và
trung vị của bản tuần tự `naive`, ở cùng `n` và trong cùng đợt đo.

#pragma once

#include "bench_io.h"
#include "kernels.h"
#include "matrix_utils.h"

#include <stdint.h>
#include <string>

using namespace std;

// Bốn phiên bản nhân ma trận.
enum Variant
{
    SEQ,
    OMP,
    MPI_ONLY,
    HYBRID
};

// Cách chia việc cho các luồng OpenMP.
enum Partition
{
    BY_ROWS,
    BY_BLOCKS
};

// Các giá trị mặc định trước khi đọc dòng lệnh.
struct Options
{
    int n = 0; // 0 nghĩa là chưa nhập --n.
    uint32_t seed = 42;
    string input;

    string kernel_name = "naive";
    Kernel kernel = parse_kernel("naive");
    int tile = 64;

    int block = 64;  // Cạnh khối dùng để chia việc bằng OpenMP.
    int threads = 0; // 0 nghĩa là dùng số luồng mặc định của OpenMP.
    Partition partition = BY_ROWS;

    bool verify = false;
    bool print = false;
    bool pretty = false;
    bool header = false;
    bool help = false;
};

// Hai ma trận n x n. Ô (row, col) nằm ở chỉ số row * n + col.
struct Inputs
{
    int n = 0;
    Matrix a;
    Matrix b;
};

// Đọc tùy chọn từ dòng lệnh. Trả về false nếu gặp lỗi.
bool parse_options(int argc, char **argv, Variant variant, Options &options);

// Trả về true sau khi in --help hoặc --header.
bool print_info(const Options &options, Variant variant);

// Đọc A, B từ file hoặc sinh theo seed. Trả về false nếu gặp lỗi.
bool load_inputs(const Options &options, Inputs &inputs, BenchTimes &times);

// Kiểm tra C khi có --verify rồi in báo cáo. Trả về 0 khi thành công.
int report_result(Variant variant, const Options &options, const Inputs &inputs,
                  const Matrix &result, int padded_n, int ranks, int threads,
                  int block_size, const BenchTimes &times);

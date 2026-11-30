#pragma once

#include "bench_io.h"
#include "kernels.h"
#include "matrix_utils.h"

#include <cstdint>
#include <string>

enum class Variant {
    Seq,
    Omp,
    Mpi,
    Hybrid
};

enum class Partition {
    Rows,
    Blocks
};

struct Options {
    // n bằng 0 khi người dùng chưa nhập --n.
    int n = 0;
    std::uint32_t seed = 42;
    std::string input;

    std::string kernel_name = "naive";
    Kernel kernel = Kernel::Naive;
    int tile = 64;

    int block = 64;
    int threads = 0;
    Partition partition = Partition::Rows;

    bool verify = false;
    bool print = false;
    bool pretty = false;
    bool header = false;
    bool help = false;
};

struct Inputs {
    int n = 0;
    Matrix a;
    Matrix b;
};

Options parse_options(int argc, char** argv, Variant variant);

// Trả về true sau khi in --help hoặc --header.
bool print_info(const Options& options, Variant variant);

// Đọc A và B từ file hoặc sinh dữ liệu theo seed.
Inputs load_inputs(const Options& options, BenchTimes& times);

// Kiểm tra kết quả nếu có --verify rồi in báo cáo.
int report_result(Variant variant, const Options& options, const Inputs& inputs,
                  const Matrix& result, int padded_n, int ranks, int threads,
                  int block_size, const BenchTimes& times);

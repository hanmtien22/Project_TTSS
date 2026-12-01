#pragma once

#include "matmul_common.h"

// Lấy số thread được yêu cầu, trong giới hạn mà OpenMP cho phép.
int thread_count(const Options& options);

// Tính C += A * B với A, B và C có kích thước n x n.
// block_size là cạnh một khối con. Hàm trả về số thread đã chạy.
int add_parallel_product(const double* a, const double* b, double* c, int n,
                         int block_size, const Options& options, Partition partition);

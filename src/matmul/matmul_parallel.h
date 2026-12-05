#pragma once

#include "matmul_common.h"

// Tính số luồng yêu cầu dựa vào --threads và giới hạn của OpenMP.
int thread_count(const Options &options);

// Chia C thành các khối cạnh block_size và dùng OpenMP để cộng A * B vào C.
// A, B, C đều có n hàng và n cột. Hàm trả về số luồng thực tế.
int add_parallel_product(const Matrix &a, const Matrix &b, Matrix &c, int n,
                         int block_size, const Options &options, Partition partition);

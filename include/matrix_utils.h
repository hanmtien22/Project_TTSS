#pragma once

#include <cstddef>
#include <limits>
#include <vector>

using Matrix = std::vector<double>;

// Tong so phan tu cua ma tran vuong n x n.
inline std::size_t matrix_elements(int n)
{
    return static_cast<std::size_t>(n) * n;
}

// Kiem tra n co hop le de tao ma tran vuong n x n (khong tran kieu int).
inline bool is_valid_matrix_size(int n)
{
    return n >= 1 && n <= std::numeric_limits<int>::max() / n;
}

// Chia lay tran cho so duong: ceil(n / d).
inline int ceil_div(int n, int d)
{
    return (n + d - 1) / d;
}

// Sao chep khoi vuong (block_size x block_size) tu vi tri (start_row, start_col).
// Cac o nam ngoai ma tran n x n duoc dien bang 0.0.
inline void pack_block(const double* matrix, int n, int start_row, int start_col,
                       double* block, int block_size)
{
    for (int i = 0; i < block_size; i++) {
        int r = start_row + i;
        for (int j = 0; j < block_size; j++) {
            int c = start_col + j;
            if (r < n && c < n) {
                block[i * block_size + j] = matrix[r * n + c];
            } else {
                block[i * block_size + j] = 0.0;
            }
        }
    }
}

// Ghi khoi vuong (block_size x block_size) vao ma tran n x n tai (start_row, start_col).
// Cac o nam ngoai ma tran n x n duoc bo qua. Neu add = true thi cong don (+=).
inline void store_block(const double* block, int block_size, double* matrix, int n,
                        int start_row, int start_col, bool add = false)
{
    for (int i = 0; i < block_size; i++) {
        int r = start_row + i;
        if (r >= n) {
            break;
        }
        for (int j = 0; j < block_size; j++) {
            int c = start_col + j;
            if (c >= n) {
                break;
            }
            if (add) {
                matrix[r * n + c] += block[i * block_size + j];
            } else {
                matrix[r * n + c] = block[i * block_size + j];
            }
        }
    }
}

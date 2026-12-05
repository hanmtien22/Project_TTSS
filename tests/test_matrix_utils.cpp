#include "matrix_utils.h"

#include <iostream>
#include <numeric>

static bool check_round_trip(int n, int block_side, const Matrix& expected_packed)
{
    Matrix source(matrix_elements(n));
    std::iota(source.begin(), source.end(), 1.0);
    Matrix restored(matrix_elements(n), -1.0);
    Matrix packed(matrix_elements(block_side));
    auto expected = expected_packed.begin();

    for (int row = 0; row < n; row += block_side)
    {
        for (int col = 0; col < n; col += block_side)
        {
            pack_block(source.data(), n, row, col, packed.data(), block_side);
            for (double element : packed)
            {
                if (expected == expected_packed.end() || element != *expected++)
                {
                    std::cerr << "Wrong packing at block (" << row << ", " << col << ")\n";
                    return false;
                }
            }
            store_block(packed.data(), block_side, restored.data(), n, row, col);
        }
    }
    return expected == expected_packed.end() && restored == source;
}

int main()
{
    // Expected blocks in the row-major order used by Scatter and Gather.
    bool even = check_round_trip(4, 2, {1, 2, 5, 6,   3, 4, 7, 8,
                                        9, 10, 13, 14, 11, 12, 15, 16});
    bool padded = check_round_trip(5, 3, {
        1, 2, 3,    6, 7, 8,    11, 12, 13,
        4, 5, 0,    9, 10, 0,   14, 15, 0,
        16, 17, 18, 21, 22, 23,  0, 0, 0,
        19, 20, 0,  24, 25, 0,   0, 0, 0,
    });
    if (!even || !padded)
    {
        std::cerr << "Matrix packing/assembly failed\n";
        return 1;
    }
    std::cout << "OK: 4x4 block layout and 5x5 -> 6x6 -> 5x5\n";
}

#include "matmul_parallel.h"

#include <omp.h>

using namespace std;

namespace {

struct BlockBuffers {
    Matrix a;
    Matrix b;
    Matrix c;
};

void add_output_block(const double* a, const double* b, double* c, int n,
                      int row, int col, int side, const Options& options, BlockBuffers& buffer)
{
    for (int i = 0; i < side * side; i++) {
        buffer.c[i] = 0.0;
    }
    // Ghép từng cặp khối A[row, k] và B[k, col] để tính một khối C.
    for (int k = 0; k < n; k += side) {
        pack_block(a, n, row, k, buffer.a.data(), side);
        pack_block(b, n, k, col, buffer.b.data(), side);
        block_matmul_add(buffer.a.data(), buffer.b.data(), buffer.c.data(),
                         side, options.kernel, options.tile);
    }
    store_block(buffer.c.data(), side, c, n, row, col, true);
}

} // namespace

int thread_count(const Options& options)
{
    int requested = options.threads;
    if (requested == 0) {
        requested = omp_get_max_threads();
    }
    int limit = omp_get_thread_limit();
    if (requested > limit) {
        return limit;
    }
    return requested;
}

int add_parallel_product(const double* a, const double* b, double* c, int n,
                         int side, const Options& options, Partition partition)
{
    const int blocks_per_side = ceil_div(n, side);
    int jobs = blocks_per_side;
    if (partition == BY_BLOCKS) {
        jobs = blocks_per_side * blocks_per_side;
    }
    omp_set_dynamic(0);
    const int threads = thread_count(options);
    const size_t elements = matrix_elements(side);
    int buffer_count = threads;
    if (jobs < buffer_count) {
        buffer_count = jobs;
    }
    vector<BlockBuffers> buffers(buffer_count);
    for (int i = 0; i < buffer_count; i++) {
        buffers[i].a.resize(elements);
        buffers[i].b.resize(elements);
        buffers[i].c.resize(elements);
    }

    int actual_threads = 1;
    #pragma omp parallel num_threads(threads)
    {
        const int thread = omp_get_thread_num();
        const int team_size = omp_get_num_threads();
        if (thread == 0) {
            actual_threads = team_size;
        }

        // Với 4 luồng, luồng 0 nhận việc 0, 4, 8, ...
        for (long long job = thread; job < jobs; job += team_size) {
            if (partition == BY_ROWS) {
                // Một việc là cả một hàng khối.
                const int row = job * side;
                for (int col = 0; col < n; col += side) {
                    add_output_block(a, b, c, n, row, col, side, options, buffers[thread]);
                }
            } else {
                // Một việc là một khối. Chia và lấy dư để tìm hàng, cột.
                const int row = (job / blocks_per_side) * side;
                const int col = (job % blocks_per_side) * side;
                add_output_block(a, b, c, n, row, col, side, options, buffers[thread]);
            }
        }
    }
    return actual_threads;
}

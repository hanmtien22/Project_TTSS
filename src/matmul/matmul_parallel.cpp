#include "matmul_parallel.h"

#include <omp.h>

struct BlockBuffers
{
    Matrix a;
    Matrix b;
    Matrix c;
};

// Tính một khối C có góc trên bên trái tại ô (row, col).
static void compute_one_block(const Matrix &a, const Matrix &b, Matrix &c, int n,
                              int row, int col, int block_size, const Options &options,
                              BlockBuffers &buffers)
{
    for (size_t i = 0; i < buffers.c.size(); i++)
    {
        buffers.c[i] = 0.0;
    }

    // Cố định hàng của A và cột của B. Duyệt k để lấy từng cặp khối cần nhân.
    for (int k = 0; k < n; k += block_size)
    {
        pack_block(a.data(), n, row, k, buffers.a.data(), block_size);
        pack_block(b.data(), n, k, col, buffers.b.data(), block_size);
        block_matmul_add(buffers.a.data(), buffers.b.data(), buffers.c.data(),
                         block_size, options.kernel, options.tile);
    }

    // true yêu cầu cộng khối vừa tính vào C. Hybrid gọi hàm này ở mỗi lượt Cannon.
    store_block(buffers.c.data(), block_size, c.data(), n, row, col, true);
}

int thread_count(const Options &options)
{
    int threads = options.threads;
    if (threads == 0)
    {
        threads = omp_get_max_threads();
    }
    int limit = omp_get_thread_limit();
    if (threads > limit)
    {
        threads = limit;
    }
    return threads;
}

int add_parallel_product(const Matrix &a, const Matrix &b, Matrix &c, int n,
                         int block_size, const Options &options, Partition partition)
{
    omp_set_dynamic(0); // Tắt khả năng thay đổi số luồng động của OpenMP. Khi dynamic được đặt thành 0, OpenMP sẽ không tự động điều chỉnh số lượng luồng dựa trên tải công việc hoặc tài nguyên hệ thống. Điều này giúp đảm bảo rằng số lượng luồng được chỉ định bởi người dùng (thông qua biến môi trường OMP_NUM_THREADS hoặc các tùy chọn khác) sẽ được sử dụng cố định trong suốt quá trình thực thi của chương trình.
    int threads = thread_count(options);
    int blocks_per_side = ceil_div(n, block_size);
    int jobs = blocks_per_side;
    if (partition == BY_BLOCKS)
    {
        jobs = blocks_per_side * blocks_per_side;
    }
    // BY_BLOCKS: Chia công việc theo từng khối C. Mỗi lượt tính một khối C. BY_ROWS: Chia công việc theo từng hàng khối của C. Mỗi lượt tính cả một hàng khối của C.
    // VD: n = 4, block_size = 2, BY_BLOCKS có 4 khối C: (0,0), (0,1), (1,0), (1,1). BY_ROWS có 2 hàng khối C: hàng 0 gồm (0,0) và (0,1), hàng 1 gồm (1,0) và (1,1).
    // chia theo BY_BLOCKS => jobs = 2*2 = 4
    // Chỉ các luồng được giao việc cần bộ đệm. Cấp phát trước khi chạy song song.
    int workers = threads;
    if (jobs < workers)
    {
        workers = jobs;
    }
    // workers: số luồng thực sự được giao việc, workers = min(threads, jobs). Nếu jobs < threads, một số luồng sẽ không được giao việc.
    vector<BlockBuffers> all_buffers(workers);
    size_t block_elements = matrix_elements(block_size);
    for (int worker = 0; worker < workers; worker++)
    {
        all_buffers[worker].a.resize(block_elements);
        all_buffers[worker].b.resize(block_elements);
        all_buffers[worker].c.resize(block_elements);
    }

    int actual_threads = 1;
#pragma omp parallel num_threads(threads)
    {
        int thread_id = omp_get_thread_num();
        if (thread_id == 0)
        {
            actual_threads = omp_get_num_threads();
        }

        // Với static, 1, OpenMP giao từng lượt cho các luồng theo thứ tự rồi quay vòng.
        if (partition == BY_ROWS)
        {
// Mỗi lượt tính cả một hàng khối của C.
#pragma omp for schedule(static, 1)
            for (int row = 0; row < n; row += block_size)
            {
                for (int col = 0; col < n; col += block_size)
                {
                    compute_one_block(a, b, c, n, row, col, block_size, options,
                                      all_buffers[thread_id]);
                }
            }
        }
        else
        {
// Đánh số các khối C theo hàng. Ví dụ lưới 2 x 2 có các hàng [0, 1] và [2, 3].
#pragma omp for schedule(static, 1)
            for (int job = 0; job < jobs; job++)
            {
                int block_row = job / blocks_per_side;
                int block_col = job % blocks_per_side;
                int row = block_row * block_size;
                int col = block_col * block_size;
                compute_one_block(a, b, c, n, row, col, block_size, options,
                                  all_buffers[thread_id]);
            }
        }
    }
    return actual_threads;
}

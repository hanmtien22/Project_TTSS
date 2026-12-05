#include "matmul_parallel.h"

int main(int argc, char** argv)
{
    Options options;
    if (!parse_options(argc, argv, OMP, options)) {
        return 1;
    }
    if (print_info(options, OMP)) {
        return 0;
    }

    BenchTimes times;
    BenchTime total_start = start_timer();

    Inputs inputs;
    if (!load_inputs(options, inputs, times)) {
        return 1;
    }
    int n = inputs.n;

    // Giới hạn cạnh khối bằng n vì bản này chia việc trong một ma trận.
    int block_size = options.block;
    if (block_size > n) {
        block_size = n;
    }
    Matrix result(matrix_elements(n), 0.0);
    times.init = elapsed(total_start) - times.io;

    // add_parallel_product cộng A * B vào C và trả về số luồng thực tế.
    BenchTime compute_start = start_timer();
    int actual_threads = add_parallel_product(inputs.a, inputs.b, result, n,
                                              block_size, options, options.partition);
    times.compute = elapsed(compute_start);
    times.total = elapsed(total_start);

    return report_result(OMP, options, inputs, result, n, 1, actual_threads, block_size, times);
}

#include "matmul_parallel.h"

using namespace std;

int main(int argc, char** argv)
{
    try {
        const Options options = parse_options(argc, argv, OMP);
        if (print_info(options, OMP)) {
            return 0;
        }

        BenchTimes times;
        const BenchTime start = start_timer();
        const Inputs inputs = load_inputs(options, times);
        const int n = inputs.n;
        int block_size = options.block;
        if (block_size > n) {
            block_size = n;
        }
        Matrix result(matrix_elements(n), 0.0);
        times.init = elapsed(start) - times.io;

        const BenchTime compute_start = start_timer();
        const int threads = add_parallel_product(inputs.a.data(), inputs.b.data(),
                                                 result.data(), n, block_size, options,
                                                 options.partition);
        times.compute = elapsed(compute_start);
        times.total = elapsed(start);

        const int ranks = 1;
        return report_result(OMP, options, inputs, result, n, ranks, threads,
                             block_size, times);
    } catch (const exception& error) {
        cerr << "matmul_omp: " << error.what() << '\n';
        return 1;
    }
}

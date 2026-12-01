#include "matmul_common.h"

using namespace std;

int main(int argc, char** argv)
{
    try {
        const Variant variant = SEQ;
        const Options options = parse_options(argc, argv, variant);
        if (print_info(options, variant)) {
            return 0;
        }

        BenchTimes times;
        const BenchTime total_start = start_timer();
        const Inputs inputs = load_inputs(options, times);
        const int n = inputs.n;
        const size_t elements = matrix_elements(n);
        Matrix result(elements, 0.0);
        times.init = elapsed(total_start) - times.io;

        const Kernel naive = parse_kernel("naive");
        const BenchTime compute_start = start_timer();
        if (options.kernel == naive) {
            // Ma trận lưu theo hàng. Ô (row, col) nằm ở vị trí row * n + col.
            for (int row = 0; row < n; row++) {
                for (int k = 0; k < n; k++) {
                    double a_value = inputs.a[row * n + k];
                    for (int col = 0; col < n; col++) {
                        double b_value = inputs.b[k * n + col];
                        result[row * n + col] += a_value * b_value;
                    }
                }
            }
        } else {
            block_matmul_add(inputs.a.data(), inputs.b.data(), result.data(), n,
                             options.kernel, options.tile);
        }
        times.compute = elapsed(compute_start);
        times.total = elapsed(total_start);

        const int ranks = 1;
        const int threads = 1;
        const int block_size = n;
        return report_result(variant, options, inputs, result, n, ranks, threads, block_size, times);
    } catch (const exception& error) {
        cerr << "matmul_seq: " << error.what() << '\n';
        return 1;
    }
}

#include "matmul_common.h"

int main(int argc, char** argv)
{
    Options options;
    if (!parse_options(argc, argv, SEQ, options)) {
        return 1;
    }
    if (print_info(options, SEQ)) {
        return 0;
    }

    BenchTimes times;
    BenchTime total_start = start_timer();

    Inputs inputs;
    if (!load_inputs(options, inputs, times)) {
        return 1;
    }
    int n = inputs.n;
    Matrix result(matrix_elements(n), 0.0);
    times.init = elapsed(total_start) - times.io;

    BenchTime compute_start = start_timer();
    block_matmul_add(inputs.a.data(), inputs.b.data(), result.data(),
                     n, options.kernel, options.tile);
    times.compute = elapsed(compute_start);
    times.total = elapsed(total_start);

    // Báo cáo bản tuần tự với 1 tiến trình, 1 luồng và cạnh khối n.
    return report_result(SEQ, options, inputs, result, n, 1, 1, n, times);
}

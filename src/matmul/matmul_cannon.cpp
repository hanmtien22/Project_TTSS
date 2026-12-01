#include "matmul_cannon.h"

#ifdef MATMUL_WITH_OPENMP
#include "matmul_parallel.h"
#endif

#include <mpi.h>

#include <cmath>

using namespace std;

namespace {

const int root = 0;

// Rank tại hàng r, cột c có số thứ tự r * grid_side + c.
void shift_blocks(Matrix& a, Matrix& b, int count, int grid_side,
                  int row, int col, int left, int up)
{
    if (left > 0) {
        const int send_col = (col + grid_side - left) % grid_side;
        const int recv_col = (col + left) % grid_side;
        const int send_rank = row * grid_side + send_col;
        const int recv_rank = row * grid_side + recv_col;
        MPI_Sendrecv_replace(a.data(), count, MPI_DOUBLE,
                             send_rank, 0, recv_rank, 0,
                             MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    }
    if (up > 0) {
        const int send_row = (row + grid_side - up) % grid_side;
        const int recv_row = (row + up) % grid_side;
        const int send_rank = send_row * grid_side + col;
        const int recv_rank = recv_row * grid_side + col;
        MPI_Sendrecv_replace(b.data(), count, MPI_DOUBLE,
                             send_rank, 1, recv_rank, 1,
                             MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    }
}

// Các phép tổng hợp số đo nằm ngoài vùng đo của thuật toán.
int report_on_root(int rank, int ranks, Variant variant,
                   const Options& options, const Inputs& inputs, const Matrix& result,
                   int padded_n, int threads, int local_side, const BenchTimes& times)
{
    const double local_times[] = {times.total, times.init, times.compute, times.comm, times.io};
    double max_times[5]{};
    MPI_Reduce(local_times, max_times, 5, MPI_DOUBLE, MPI_MAX, root, MPI_COMM_WORLD);
    // Mọi rank phải dùng cùng số thread và cùng cạnh khối con.
    const int settings[] = {threads, local_side};
    int smallest[2]{};
    int largest[2]{};
    MPI_Reduce(settings, smallest, 2, MPI_INT, MPI_MIN, root, MPI_COMM_WORLD);
    MPI_Reduce(settings, largest, 2, MPI_INT, MPI_MAX, root, MPI_COMM_WORLD);

    int status = 0;
    if (rank == root) {
        if (smallest[0] != largest[0] || smallest[1] != largest[1]) {
            cerr << "inconsistent OpenMP thread count or block size across ranks\n";
            status = 1;
        } else {
            BenchTimes measured;
            measured.total = max_times[0];
            measured.init = max_times[1];
            measured.compute = max_times[2];
            measured.comm = max_times[3];
            measured.io = max_times[4];
            status = report_result(variant, options, inputs, result, padded_n, ranks,
                                   threads, local_side, measured);
        }
    }
    MPI_Bcast(&status, 1, MPI_INT, root, MPI_COMM_WORLD);
    return status;
}

int multiply(int rank, int ranks, int grid_side, const Options& options,
             Variant variant)
{
    BenchTimes times;
    // Đồng bộ trước khi bấm giờ để các rank bắt đầu cùng một mốc.
    MPI_Barrier(MPI_COMM_WORLD);
    const BenchTime start = start_timer();

    // 1. Rank 0 đọc A, B rồi báo kích thước cho mọi rank.
    Inputs inputs;
    if (rank == root) {
        try {
            inputs = load_inputs(options, times);
        } catch (const exception& error) {
            cerr << error.what() << '\n';
        }
    }
    BenchTime comm_start = start_timer();
    MPI_Bcast(&inputs.n, 1, MPI_INT, root, MPI_COMM_WORLD);
    times.comm += elapsed(comm_start);
    if (inputs.n == 0) {
        return 1;
    }

    // 2. Mỗi rank giữ một khối vuông. Rank 0 đóng gói các khối theo thứ tự rank.
    const int n = inputs.n;
    const int rank_block_side = ceil_div(n, grid_side);
    const int padded_n = rank_block_side * grid_side;
    const size_t packed_size = matrix_elements(padded_n);
    const int elements_per_block = rank_block_side * rank_block_side;
    Matrix block_a(elements_per_block);
    Matrix block_b(elements_per_block);
    Matrix block_c(elements_per_block, 0.0);
    Matrix packed_a;
    Matrix packed_b;
    int local_side = rank_block_side;
#ifdef MATMUL_WITH_OPENMP
    int copy_threads = 1;
    if (variant == HYBRID) {
        const int threads = thread_count(options);
        copy_threads = threads;
        if (copy_threads > ranks) {
            copy_threads = ranks;
        }
        local_side = ceil_div(rank_block_side, threads);
        if (local_side > options.block) {
            local_side = options.block;
        }
    }
#endif
    if (rank == root) {
        packed_a.resize(packed_size);
        packed_b.resize(packed_size);
#ifdef MATMUL_WITH_OPENMP
        #pragma omp parallel for num_threads(copy_threads) if(copy_threads > 1) schedule(static)
#endif
        for (int process = 0; process < ranks; ++process) {
            const int offset = process * elements_per_block;
            const int first_row = (process / grid_side) * rank_block_side;
            const int first_col = (process % grid_side) * rank_block_side;
            pack_block(inputs.a.data(), n, first_row, first_col,
                       packed_a.data() + offset, rank_block_side);
            pack_block(inputs.b.data(), n, first_row, first_col,
                       packed_b.data() + offset, rank_block_side);
        }
    }
    const int row = rank / grid_side;
    const int col = rank % grid_side;
    times.init = elapsed(start) - times.io - times.comm;

    comm_start = start_timer();
    // 3. Phát các khối. Căn chỉnh A sang trái theo hàng, B lên trên theo cột.
    MPI_Scatter(packed_a.data(), elements_per_block, MPI_DOUBLE,
                block_a.data(), elements_per_block, MPI_DOUBLE, root, MPI_COMM_WORLD);
    MPI_Scatter(packed_b.data(), elements_per_block, MPI_DOUBLE,
                block_b.data(), elements_per_block, MPI_DOUBLE, root, MPI_COMM_WORLD);
    shift_blocks(block_a, block_b, elements_per_block, grid_side, row, col, row, col);
    times.comm += elapsed(comm_start);

    // 4. Khối C ở nguyên trên rank này. Mỗi lượt cộng thêm một tích A × B.
    int threads = 1;
    for (int step = 0; step < grid_side; ++step) {
        const BenchTime compute_start = start_timer();
#ifdef MATMUL_WITH_OPENMP
        if (variant == HYBRID) {
            threads = add_parallel_product(block_a.data(), block_b.data(), block_c.data(),
                                           rank_block_side, local_side, options, BY_BLOCKS);
        } else
#endif
        {
            block_matmul_add(block_a.data(), block_b.data(), block_c.data(),
                             rank_block_side, options.kernel, options.tile);
        }
        times.compute += elapsed(compute_start);
        if (step + 1 < grid_side) {
            comm_start = start_timer();
            shift_blocks(block_a, block_b, elements_per_block, grid_side, row, col, 1, 1);
            times.comm += elapsed(comm_start);
        }
    }

    // 5. Thu C vào vùng nhớ trước đó chứa A. Chỉ ghép các ô thuộc ma trận n × n.
    comm_start = start_timer();
    MPI_Gather(block_c.data(), elements_per_block, MPI_DOUBLE,
               packed_a.data(), elements_per_block, MPI_DOUBLE, root, MPI_COMM_WORLD);
    times.comm += elapsed(comm_start);
    const BenchTime assemble_start = start_timer();
    Matrix result;
    if (rank == root) {
        result.resize(matrix_elements(n));
#ifdef MATMUL_WITH_OPENMP
        #pragma omp parallel for num_threads(copy_threads) if(copy_threads > 1) schedule(static)
#endif
        for (int process = 0; process < ranks; ++process) {
            const int first_row = (process / grid_side) * rank_block_side;
            const int first_col = (process % grid_side) * rank_block_side;
            const int offset = process * elements_per_block;
            store_block(packed_a.data() + offset, rank_block_side, result.data(), n,
                        first_row, first_col);
        }
    }
    times.init += elapsed(assemble_start);
    times.total = elapsed(start);

    return report_on_root(rank, ranks, variant, options, inputs, result,
                          padded_n, threads, local_side, times);
}

} // namespace

int run_cannon(int argc, char** argv, Variant variant)
{
    int required = MPI_THREAD_SINGLE;
    if (variant == HYBRID) {
        required = MPI_THREAD_FUNNELED;
    }
    int provided = MPI_THREAD_SINGLE;
    if (MPI_Init_thread(&argc, &argv, required, &provided) != MPI_SUCCESS) {
        cerr << "MPI_Init_thread failed\n";
        return 1;
    }
    int rank = 0;
    int ranks = 0;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &ranks);

    Options options;
    try {
        options = parse_options(argc, argv, variant);
    } catch (const exception& error) {
        if (rank == root) {
            cerr << error.what() << '\n';
        }
        MPI_Finalize();
        return 1;
    }
    if (options.help || options.header) {
        if (rank == root) {
            print_info(options, variant);
        }
        MPI_Finalize();
        return 0;
    }

    int supports_threads = 0;
    if (provided >= required) {
        supports_threads = 1;
    }
    int all_support_threads = 0;
    MPI_Allreduce(&supports_threads, &all_support_threads, 1, MPI_INT, MPI_MIN, MPI_COMM_WORLD);
    const int grid_side = static_cast<int>(sqrt(ranks));
    if (!all_support_threads || grid_side * grid_side != ranks) {
        if (rank == root) {
            if (!all_support_threads) {
                cerr << "MPI did not provide MPI_THREAD_FUNNELED\n";
            } else {
                cerr << "Cannon requires a square rank count (1, 4, 9, ...)\n";
            }
        }
        MPI_Finalize();
        return 1;
    }

    int status = 1;
    try {
        status = multiply(rank, ranks, grid_side, options, variant);
    } catch (const exception& error) {
        cerr << "rank " << rank << ": " << error.what() << '\n';
        MPI_Abort(MPI_COMM_WORLD, 1);
    }
    MPI_Finalize();
    return status;
}

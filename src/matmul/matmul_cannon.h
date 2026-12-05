#pragma once

#include "matmul_common.h"
#include "matmul_parallel.h"

#include <mpi.h>
#include <cmath>
#include <exception>

static const int ROOT = 0;

// Gửi A sang trái và nhận A từ bên phải trong cùng hàng.
static void shift_a_left(Matrix &block_a, int row, int col, int grid_size, int steps)
{
    if (steps == 0)
    {
        return;
    }
    // Cộng grid_size trước khi lấy dư để vị trí quay vòng qua mép lưới.
    int left_col = (col - steps + grid_size) % grid_size;
    int right_col = (col + steps) % grid_size;
    int send_to = row * grid_size + left_col;       // Doi toa do (row, left_col) thanh so hieu rank nhan khoi minh gui
    int receive_from = row * grid_size + right_col; // Doi toa do (row, right_col) thanh so hieu rank gui khoi cho minh
    int count = static_cast<int>(block_a.size());   // lay so phan tu double trong khoi A va chuyen sang int de truyen cho ham MPI

    MPI_Sendrecv_replace(block_a.data(), count, MPI_DOUBLE,
                         send_to, 0, receive_from, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
}

// Gửi B lên trên và nhận B từ bên dưới trong cùng cột.
static void shift_b_up(Matrix &block_b, int row, int col, int grid_size, int steps)
{
    if (steps == 0)
    {
        return;
    }
    int upper_row = (row - steps + grid_size) % grid_size;
    int lower_row = (row + steps) % grid_size;
    int send_to = upper_row * grid_size + col;
    int receive_from = lower_row * grid_size + col;
    int count = static_cast<int>(block_b.size());

    MPI_Sendrecv_replace(block_b.data(), count, MPI_DOUBLE,
                         send_to, 1, receive_from, 1, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    // MPI_Sendrecv_replace là một hàm trong thư viện MPI (Message Passing Interface) dùng để gửi và nhận dữ liệu đồng thời giữa các tiến trình. Cụ thể, nó thay thế nội dung của buffer (ở đây là block_b.data()) bằng dữ liệu nhận được từ tiến trình khác. Các tham số của hàm bao gồm:
    // - block_b.data(): con trỏ đến buffer dữ liệu cần gửi và nhận.
    // - count: số lượng phần tử cần gửi/nhận.
    // - MPI_DOUBLE: kiểu dữ liệu của các phần tử trong buffer (ở đây là double).
    // - send_to: rank của tiến trình nhận dữ liệu.
    // - 1: tag của thông điệp gửi.
    // - receive_from: rank của tiến trình gửi dữ liệu.
    // - 1: tag của thông điệp nhận.
    // - MPI_COMM_WORLD: communicator dùng để xác định nhóm các tiến trình tham gia giao tiếp.
    // - MPI_STATUS_IGNORE: bỏ qua thông tin trạng thái của quá trình nhận dữ
}

// Mỗi tiến trình tính block_c += block_a * block_b rồi báo số luồng đã dùng.
static int multiply_local(const Matrix &block_a, const Matrix &block_b, Matrix &block_c,
                          int block_side, int local_block_side,
                          const Options &options, Variant variant)
{
    if (variant == HYBRID)
    {
        return add_parallel_product(block_a, block_b, block_c, block_side,
                                    local_block_side, options, BY_BLOCKS);
        // add_parallel_product là một hàm trong chương trình, được định nghĩa trong tệp matmul_parallel.h. Nó thực hiện phép nhân ma trận song song (parallel matrix multiplication) và cộng kết quả vào ma trận kết quả block_c. Các tham số của hàm bao gồm:
        // - block_a: ma trận khối A.
        // - block_b: ma trận khối B.
        // - block_c: ma trận khối C, nơi kết quả sẽ được cộng vào.
        // - block_side: kích thước của mỗi khối (số hàng và số cột).
        // - local_block_side: kích thước của khối con (sub-block) được xử lý bởi mỗi tiến trình.
        // - options: các tùy chọn cấu hình cho phép nhân ma trận (ví dụ: kiểu kernel, kích thước tile).
        // - BY_BLOCKS: chỉ định cách phân chia công việc giữa các tiến trình (ở đây là theo
    }
    block_matmul_add(block_a.data(), block_b.data(), block_c.data(),
                     block_side, options.kernel, options.tile);
    // block_matmul_add là một hàm trong chương trình, được định nghĩa trong tệp kernels.h. Nó thực hiện phép nhân ma trận khối (block matrix multiplication) và cộng kết quả vào ma trận kết quả block_c. Các tham số của hàm bao gồm:
    // - block_a.data(): con trỏ đến dữ liệu của ma trận khối A.
    // - block_b.data(): con trỏ đến dữ liệu của ma trận khối B.
    // - block_c.data(): con trỏ đến dữ liệu của ma trận khối C, nơi kết quả sẽ được cộng vào.
    // - block_side: kích thước của mỗi khối (số hàng và số cột).
    // - options.kernel: kiểu kernel được sử dụng để thực hiện phép nhân ma trận (ví dụ: naive, tiled, SIMD).
    // - options.tile: kích thước của tile (nếu sử dụng kernel tiled).
    return 1;
}

// Sau khi đo xong, lấy thời gian lớn nhất giữa các tiến trình cho từng cột CSV.
static int report_on_root(int rank, int ranks, Variant variant, const Options &options,
                          const Inputs &inputs, const Matrix &result, int padded_n,
                          int threads, int local_block_side, const BenchTimes &times)
{
    double local_times[5] = {times.total, times.init, times.compute, times.comm, times.io};
    double max_times[5] = {0};
    MPI_Reduce(local_times, max_times, 5, MPI_DOUBLE, MPI_MAX, ROOT, MPI_COMM_WORLD);

    int settings[2] = {threads, local_block_side};
    int min_settings[2] = {0};
    int max_settings[2] = {0};
    MPI_Reduce(settings, min_settings, 2, MPI_INT, MPI_MIN, ROOT, MPI_COMM_WORLD);
    MPI_Reduce(settings, max_settings, 2, MPI_INT, MPI_MAX, ROOT, MPI_COMM_WORLD);
    // MPI_Reduce là một hàm trong thư viện MPI (Message Passing Interface) dùng để thực hiện phép giảm (reduction) dữ liệu từ tất cả các tiến trình trong một communicator. Cụ thể, nó thực hiện các phép toán như tổng, giá trị lớn nhất, giá trị nhỏ nhất, v.v., trên dữ liệu từ tất cả các tiến trình và gửi kết quả về tiến trình gốc (root process). Các tham số của hàm bao gồm:
    // - local_times: con trỏ đến mảng dữ liệu cục bộ của tiến trình hiện tại (ở đây là các thời gian đo được).
    // - max_times: con trỏ đến mảng nơi kết quả giảm sẽ được lưu trữ trên tiến trình gốc.
    int status = 0;
    if (rank == ROOT)
    {
        if (min_settings[0] != max_settings[0] || min_settings[1] != max_settings[1])
        {
            cerr << "inconsistent OpenMP thread count or block size across ranks\n";
            status = 1;
        }
        else
        {
            BenchTimes measured;
            measured.total = max_times[0];
            measured.init = max_times[1];
            measured.compute = max_times[2];
            measured.comm = max_times[3];
            measured.io = max_times[4];
            status = report_result(variant, options, inputs, result, padded_n, ranks,
                                   threads, local_block_side, measured);
        }
    }
    MPI_Bcast(&status, 1, MPI_INT, ROOT, MPI_COMM_WORLD);
    return status;
}

// Mỗi tiến trình giữ một khối C tại một vị trí cố định trên lưới vuông.
static int run_cannon_multiply(int rank, int ranks, int grid_size,
                               const Options &options, Variant variant)
{
    BenchTimes times;
    MPI_Barrier(MPI_COMM_WORLD);
    BenchTime total_start = start_timer();

    // 1. Rank 0 chuẩn bị A và B rồi gửi n cho mọi tiến trình. n = 0 báo lỗi đầu vào.
    Inputs inputs;
    if (rank == ROOT)
    {
        if (!load_inputs(options, inputs, times))
        {
            inputs.n = 0;
        }
    }
    BenchTime comm_start = start_timer();
    MPI_Bcast(&inputs.n, 1, MPI_INT, ROOT, MPI_COMM_WORLD);
    times.comm += elapsed(comm_start);
    if (inputs.n == 0)
    {
        return 1;
    }

    // 2. Chia mỗi chiều thành grid_size phần. Ví dụ n = 5 trên lưới 2 x 2
    //    thì cạnh khối bằng 3 và ma trận sau khi đệm có cạnh bằng 6.
    int n = inputs.n;
    int block_side = ceil_div(n, grid_size); // Cạnh khối = ceil(n / grid_size)
    int padded_n = block_side * grid_size;   // Cạnh ma trận sau khi đệm = block_side * grid_size
    if (!is_valid_matrix_size(padded_n))
    {
        if (rank == ROOT)
        {
            cerr << "padded matrix size exceeds the supported range\n";
        }
        return 1;
    }

    int local_block_side = block_side;
    int copy_threads = 1;
    if (variant == HYBRID)
    {
        int requested_threads = thread_count(options);
        copy_threads = requested_threads;
        if (copy_threads > ranks)
        {
            copy_threads = ranks;
        }
        // Chọn cạnh khối con để tính trong mỗi rank
        int rows_per_thread = (block_side - 1) / requested_threads + 1;
        local_block_side = options.block;
        if (local_block_side > rows_per_thread)
        {
            local_block_side = rows_per_thread;
        }
    }

    int elements_per_block = block_side * block_side; // kích thước của mỗi khối = block_side * block_side
    Matrix block_a(elements_per_block);
    Matrix block_b(elements_per_block);
    Matrix block_c(elements_per_block, 0.0);
    Matrix packed_a;
    Matrix packed_b;
    if (rank == ROOT)
    {
        packed_a.resize(matrix_elements(padded_n)); // kích thước của ma trận sau khi đệm = padded_n * padded_n
        packed_b.resize(matrix_elements(padded_n));
// Xếp các khối theo thứ tự rank. &packed_a[offset] là địa chỉ ô đầu khối.
// pack_block đệm số 0 ở phần vượt biên.
// pragma này chỉ dùng khi là hybrid
#pragma omp parallel for num_threads(copy_threads) if (copy_threads > 1)
        for (int process = 0; process < ranks; process++)
        {
            int offset = process * elements_per_block;
            int start_row = (process / grid_size) * block_side;
            int start_col = (process % grid_size) * block_side;
            pack_block(inputs.a.data(), n, start_row, start_col, &packed_a[offset], block_side);
            pack_block(inputs.b.data(), n, start_row, start_col, &packed_b[offset], block_side);
            // pack_block là một hàm trong chương trình, được định nghĩa trong tệp matrix_utils.h. Nó thực hiện việc đóng gói (packing) một khối con của ma trận vào một mảng liên tục. Các tham số của hàm bao gồm:
            // - inputs.a.data(): con trỏ đến dữ liệu của ma trận A.
            // - n: kích thước của ma trận A (số hàng và số cột).
            // - start_row: chỉ số hàng bắt đầu của khối con cần đóng gói.
            // - start_col: chỉ số cột bắt đầu của khối con cần đóng gói.
            // - &packed_a[offset]: con trỏ đến vị trí trong mảng packed_a nơi khối con sẽ được lưu trữ.
            // - block_side: kích thước của khối con (số hàng và số cột).
        }
    }
    times.init = elapsed(total_start) - times.io - times.comm;

    // 3. Phát A, B. Dịch A sang trái row bước và B lên trên col bước.
    //    Sau khi dịch, hai khối trên cùng tiến trình có cùng chỉ số k.
    //    Ví dụ trên lưới 2 x 2, rank 1 ở (0, 1) bắt đầu với A[0, 1] và B[1, 1].
    int row = rank / grid_size;
    int col = rank % grid_size;
    comm_start = start_timer();
    MPI_Scatter(packed_a.data(), elements_per_block, MPI_DOUBLE,
                block_a.data(), elements_per_block, MPI_DOUBLE, ROOT, MPI_COMM_WORLD);
    MPI_Scatter(packed_b.data(), elements_per_block, MPI_DOUBLE,
                block_b.data(), elements_per_block, MPI_DOUBLE, ROOT, MPI_COMM_WORLD);
    // MPI_Scatter là một hàm trong thư viện MPI (Message Passing Interface) dùng để phân phối dữ liệu từ tiến trình gốc (root process) đến tất cả các tiến trình trong một communicator. Cụ thể, nó chia mảng dữ liệu của tiến trình gốc thành các phần bằng nhau và gửi mỗi phần đến một tiến trình khác. Các tham số của hàm bao gồm:
    // - packed_a.data(): con trỏ đến mảng dữ liệu cần phân phối từ tiến trình gốc (ở đây là ma trận A đã được đóng gói).
    // - elements_per_block: số lượng phần tử trong mỗi phần dữ liệu được gửi đến từng tiến trình.
    // - MPI_DOUBLE: kiểu dữ liệu của các phần tử.
    // - ROOT: chỉ số của tiến trình gốc.
    // - MPI_COMM_WORLD: communicator chứa tất cả các tiến trình.
    shift_a_left(block_a, row, col, grid_size, row);
    shift_b_up(block_b, row, col, grid_size, col);
    times.comm += elapsed(comm_start);

    // 4. Cộng tích của cặp A, B hiện tại vào C. Mỗi lần dịch lấy cặp k kế tiếp.
    int threads = 1;
    for (int step = 0; step < grid_size; step++)
    {
        BenchTime compute_start = start_timer();
        threads = multiply_local(block_a, block_b, block_c, block_side,
                                 local_block_side, options, variant);
        times.compute += elapsed(compute_start);

        if (step + 1 < grid_size)
        {
            comm_start = start_timer();
            shift_a_left(block_a, row, col, grid_size, 1);
            shift_b_up(block_b, row, col, grid_size, 1);
            times.comm += elapsed(comm_start);
        }
    }

    // 5. Thu các khối C về rank 0. Dùng lại vùng nhớ đã cấp cho các khối A.
    comm_start = start_timer();
    MPI_Gather(block_c.data(), elements_per_block, MPI_DOUBLE,
               packed_a.data(), elements_per_block, MPI_DOUBLE, ROOT, MPI_COMM_WORLD);
    // MPI_gather: Hàm trong thư viện MPI dùng để thu thập dữ liệu từ tất cả các tiến trình trong một communicator về tiến trình gốc.
    times.comm += elapsed(comm_start);

    BenchTime assemble_start = start_timer();
    Matrix result;
    if (rank == ROOT)
    {
        result.resize(matrix_elements(n));
// Ghép mỗi khối về vị trí gốc. store_block chỉ ghi các ô trong n x n.
#pragma omp parallel for num_threads(copy_threads) if (copy_threads > 1)
        for (int process = 0; process < ranks; process++)
        {
            int offset = process * elements_per_block;
            int start_row = (process / grid_size) * block_side;
            int start_col = (process % grid_size) * block_side;
            store_block(&packed_a[offset], block_side, result.data(), n,
                        start_row, start_col);
            // store_block: Hàm trong chương trình dùng để lưu dữ liệu từ một khối con vào ma trận kết quả. Nó chỉ ghi các ô nằm trong kích thước n x n của ma trận kết quả, bỏ qua các phần đệm.
        }
    }
    times.init += elapsed(assemble_start);
    times.total = elapsed(total_start);

    return report_on_root(rank, ranks, variant, options, inputs, result,
                          padded_n, threads, local_block_side, times);
}

// kiểm tra các điều kiện cần thiết trước khi thực hiện phép nhân Cannon
//  Khi hàm này được gọi, run_cannon() đã khởi tạo MPI và lấy số hiệu rank cùng tổng số tiến trình ranks. Mọi rank đều chạy run_started_mpi()
static int run_started_mpi(int argc, char **argv, Variant variant, int rank, int ranks,
                           int required, int provided)
{
    Options options;
    if (!parse_options(argc, argv, variant, options)) // đọc các tùy chọn như --n, --tile, --block, --threads, --verify, --print, --pretty, --header, --help từ dòng lệnh và lưu vào cấu trúc options. Nếu có lỗi trong quá trình đọc tùy chọn, hàm trả về false.
    {
        return 1;
    }
    if (options.help || options.header)
    {
        if (rank == ROOT)
        {
            print_info(options, variant);
        }
        return 0;
    }

    int min_provided = MPI_THREAD_SINGLE;
    MPI_Allreduce(&provided, &min_provided, 1, MPI_INT, MPI_MIN, MPI_COMM_WORLD);
    // MPI_Allreduce là một hàm trong thư viện MPI (Message Passing Interface) dùng để thực hiện phép giảm (reduction) dữ liệu từ tất cả các tiến trình trong một communicator và gửi kết quả về tất cả các tiến trình. Cụ thể, nó thực hiện các phép toán như tổng, giá trị lớn nhất, giá trị nhỏ nhất, v.v., trên dữ liệu từ tất cả các tiến trình và gửi kết quả về tất cả các tiến trình. Các tham số của hàm bao gồm:
    // - &provided: con trỏ đến dữ liệu cục bộ của tiến trình hiện tại (ở đây là mức độ hỗ trợ luồng mà MPI cung cấp).
    // - &min_provided: con trỏ đến nơi lưu trữ kết quả giảm (ở đây là mức độ hỗ trợ luồng tối thiểu mà tất cả các tiến trình cung cấp).
    // - 1: số lượng phần tử cần giảm (ở đây là 1).
    // - MPI_INT: kiểu dữ liệu của các phần tử (ở đây là int).
    // - MPI_MIN: phép toán giảm (ở đây là lấy giá trị nhỏ nhất).
    // - MPI_COMM_WORLD: communicator chứa tất cả các tiến trình.
    if (min_provided < required)
    {
        if (rank == ROOT)
        {
            cerr << "MPI did not provide MPI_THREAD_FUNNELED\n";
        }
        return 1;
    }

    int grid_size = static_cast<int>(sqrt(ranks));
    if (grid_size * grid_size != ranks)
    {
        if (rank == ROOT)
        {
            cerr << "Cannon requires a square rank count (1, 4, 9, ...)\n";
        }
        return 1;
    }

    return run_cannon_multiply(rank, ranks, grid_size, options, variant);
}

// run_cannon: Hàm này thực hiện các bước sau:
// 1. Khởi tạo MPI với mức độ hỗ trợ luồng yêu cầu.
// 2. Lấy số hiệu rank và tổng số tiến trình ranks.
// 3. Gọi run_started_mpi() để thực hiện các bước tiếp theo của thuật toán Cannon, bao gồm đọc tùy chọn, kiểm tra điều kiện, phân phối dữ liệu, thực hiện phép nhân ma trận và thu thập kết quả.
// 4. Bắt các ngoại trong quá trình thực hiện và gọi MPI_Abort nếu có lỗi xảy ra.
// 5. Kết thúc MPI và trả về mã trạng thái.
static int run_cannon(int argc, char **argv, Variant variant)
{
    int required = MPI_THREAD_SINGLE;
    if (variant == HYBRID)
    {
        // Hybrid có nhiều luồng. Chỉ luồng khởi tạo thực hiện các lời gọi MPI.
        required = MPI_THREAD_FUNNELED;
    }
    int provided = MPI_THREAD_SINGLE;
    if (MPI_Init_thread(&argc, &argv, required, &provided) != MPI_SUCCESS)
    {
        cerr << "MPI_Init_thread failed\n";
        return 1;
    }

    int rank = 0;
    int ranks = 0;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &ranks);

    int status = 1;
    try
    {
        status = run_started_mpi(argc, argv, variant, rank, ranks, required, provided);
    }
    catch (const exception &error)
    {
        // Dừng toàn bộ nếu một tiến trình lỗi, để các tiến trình khác không chờ mãi.
        cerr << "rank " << rank << ": " << error.what() << '\n';
        MPI_Abort(MPI_COMM_WORLD, 1);
    }
    MPI_Finalize();
    return status;
}

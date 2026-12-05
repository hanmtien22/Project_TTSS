#include "matmul_common.h"

#include <cfloat>
#include <climits>
#include <cmath>
#include <fstream>
#include <random>

using namespace std;

// Tên phiên bản ở cột đầu tiên của CSV.
static const char *variant_name(Variant variant)
{
    if (variant == SEQ)
    {
        return "seq";
    }
    if (variant == OMP)
    {
        return "omp";
    }
    if (variant == MPI_ONLY)
    {
        return "mpi";
    }
    if (variant == HYBRID)
    {
        return "hybrid";
    }
    return "unknown";
}

// Chuyển sang đối số tiếp theo để đọc giá trị của cờ.
static bool read_flag_value(int argc, char **argv, int &index, const string &flag, string &out)
{
    index++;
    if (index >= argc)
    {
        cerr << "missing value for " << flag << '\n';
        return false;
    }
    string value = argv[index];
    if (value.size() >= 2 && value[0] == '-' && value[1] == '-')
    {
        cerr << "missing value for " << flag << '\n';
        return false;
    }
    out = value;
    return true;
}

// Đọc từng chữ số và kiểm tra giới hạn ngay sau mỗi bước.
static bool parse_uint_range(const string &text, const string &flag,
                             unsigned long long min_val, unsigned long long max_val,
                             unsigned long long &out)
{
    if (text.empty())
    {
        cerr << "invalid value for " << flag << '\n';
        return false;
    }
    unsigned long long number = 0;
    for (size_t i = 0; i < text.size(); i++)
    {
        char ch = text[i];
        if (ch < '0' || ch > '9')
        {
            cerr << "invalid value for " << flag << '\n';
            return false;
        }
        number = number * 10 + (ch - '0');
        if (number > max_val)
        {
            cerr << "invalid value for " << flag << '\n';
            return false;
        }
    }
    if (number < min_val)
    {
        cerr << "invalid value for " << flag << '\n';
        return false;
    }
    out = number;
    return true;
}

// Các cờ --n, --tile, --block và --threads đều nhận một số nguyên dương.
static bool read_positive_int(int argc, char **argv, int &index, const string &flag, int &out)
{
    string value;
    if (!read_flag_value(argc, argv, index, flag, value))
    {
        return false;
    }
    unsigned long long number = 0;
    if (!parse_uint_range(value, flag, 1, INT_MAX, number))
    {
        return false;
    }
    out = static_cast<int>(number);
    return true;
}

// Đọc lần lượt các phần tử của một ma trận.
static bool read_matrix_from_file(ifstream &file, Matrix &matrix, const string &path)
{
    for (size_t i = 0; i < matrix.size(); i++)
    {
        file >> matrix[i];
        if (!file || !isfinite(matrix[i]))
        {
            cerr << "missing or invalid matrix value in " << path << '\n';
            return false;
        }
    }
    return true;
}

// Cộng tất cả phần tử để lấy checksum.
static double matrix_sum(const Matrix &matrix)
{
    long double total = 0;
    for (size_t i = 0; i < matrix.size(); i++)
    {
        total += matrix[i];
    }
    return static_cast<double>(total);
}

// In ma trận theo hàng. row_prefix là phần đầu mỗi dòng.
static void print_matrix(ostream &out, const Matrix &matrix, int n, const char *row_prefix)
{
    for (int row = 0; row < n; row++)
    {
        out << row_prefix;
        for (int col = 0; col < n; col++)
        {
            out << ' ' << matrix[row * n + col];
        }
        out << '\n';
    }
}

// Tính lại C bằng kernel naive rồi so sai số từng ô và sai số của checksum.
static bool verify_with_naive(const Inputs &inputs, const Matrix &c, double checksum,
                              double &max_error, double &checksum_error,
                              double &expected_checksum)
{
    int n = inputs.n;
    Matrix expected(c.size(), 0.0);
    Kernel naive_kernel = parse_kernel("naive");
    block_matmul_add(inputs.a.data(), inputs.b.data(), expected.data(), n, naive_kernel);

    max_error = 0.0;
    for (size_t i = 0; i < c.size(); i++)
    {
        double err = fabs(c[i] - expected[i]);
        if (err > max_error)
        {
            max_error = err;
        }
    }

    expected_checksum = matrix_sum(expected);
    checksum_error = fabs(checksum - expected_checksum);
    if (expected_checksum != 0.0)
    {
        checksum_error /= fabs(expected_checksum);
    }

    double error_limit = 1e-9 * n;
    if (!isfinite(expected_checksum) || max_error >= error_limit || checksum_error >= 1e-12)
    {
        cerr << "verification failed: max_abs_error=" << max_error
             << ", checksum_error=" << checksum_error << '\n';
        return false;
    }
    return true;
}

// In bao cao dang bang de doc khi nguoi dung truyen co --pretty.
static void print_pretty_report(Variant variant, const Options &options, const Matrix &c,
                                int n, int padded_n, double checksum, double max_error,
                                const BenchTimes &times)
{
    const char *mode = variant_name(variant);
    if (variant == SEQ)
    {
        mode = "Tuan tu (seq)";
    }
    cout << "Ket qua nhan ma tran C = A x B\n"
         << "Che do: " << mode << " | Kernel: " << options.kernel_name << '\n'
         << "Kich thuoc: " << n << " x " << n << '\n';
    if (padded_n != n)
    {
        cout << "Kich thuoc sau khi dem: " << padded_n << " x " << padded_n << '\n';
    }
    if (options.print)
    {
        cout << "\nMa tran C\n"
             << setprecision(8);
        print_matrix(cout, c, n, " ");
    }

    cout << "\nTong cac phan tu cua C: " << checksum << '\n';
    if (options.verify)
    {
        cout << "Kiem tra: DAT (sai so tuyet doi lon nhat: " << max_error << ")\n";
    }
    else
    {
        cout << "Kiem tra: Chua chay (--verify)\n";
    }
    cout << "\nThoi gian (ms)\n"
         << fixed << setprecision(4)
         << "  Doc du lieu: " << times.io * 1000 << '\n'
         << "  Chuan bi:    " << times.init * 1000 << '\n'
         << "  Nhan ma tran:" << ' ' << times.compute * 1000 << '\n';
    if (times.comm > 0)
    {
        cout << "  Trao doi MPI: " << times.comm * 1000 << '\n';
    }
    cout << "  Tong cong:   " << times.total * 1000 << '\n';
}

// In mot dong CSV chua thong so chay va thoi gian do duoc.
static void print_csv_report(Variant variant, const Options &options, int n, int padded_n,
                             int ranks, int threads, int block, const BenchTimes &times,
                             double checksum, double max_error, double checksum_error,
                             double expected_checksum)
{
    const char *partition = "none";
    if (variant == HYBRID)
    {
        partition = "blocks";
    }
    else if (variant == OMP && options.partition == BY_BLOCKS)
    {
        partition = "blocks";
    }
    else if (variant == OMP)
    {
        partition = "rows";
    }

    cout << variant_name(variant) << ',' << options.kernel_name << ','
         << n << ',' << padded_n << ',';
    if (options.input.empty())
    {
        cout << options.seed;
    }
    cout << ',' << options.tile << ',' << block << ',' << partition << ','
         << ranks << ',' << threads << ',';
    print_bench_values(times, checksum);
    cout << ',';
    if (options.verify)
    {
        cout << max_error;
    }
    cout << ',';
    if (options.verify && expected_checksum != 0.0)
    {
        cout << checksum_error;
    }
    double gflops = 0.0;
    if (times.total > 0.0)
    {
        gflops = 2.0 * n * n * n / (times.total * 1e9);
    }
    cout << ',' << gflops << '\n';
}

bool parse_options(int argc, char **argv, Variant variant, Options &options)
{
    options = Options();
    bool has_openmp = (variant == OMP || variant == HYBRID);

    for (int i = 1; i < argc; i++)
    {
        string flag = argv[i];
        if (flag == "--verify")
        {
            options.verify = true;
        }
        else if (flag == "--print")
        {
            options.print = true;
        }
        else if (flag == "--pretty")
        {
            options.pretty = true;
        }
        else if (flag == "--header")
        {
            options.header = true;
        }
        else if (flag == "--help")
        {
            options.help = true;
        }
        else if (flag == "--n")
        {
            if (!read_positive_int(argc, argv, i, flag, options.n))
            {
                return false;
            }
            if (!is_valid_matrix_size(options.n))
            {
                cerr << "invalid value for --n\n";
                return false;
            }
        }
        else if (flag == "--input")
        {
            if (!read_flag_value(argc, argv, i, flag, options.input))
            {
                return false;
            }
        }
        else if (flag == "--seed")
        {
            string value;
            if (!read_flag_value(argc, argv, i, flag, value))
            {
                return false;
            }
            unsigned long long seed = 0;
            if (!parse_uint_range(value, flag, 0, UINT32_MAX, seed))
            {
                return false;
            }
            options.seed = static_cast<uint32_t>(seed);
        }
        else if (flag == "--kernel")
        {
            if (!read_flag_value(argc, argv, i, flag, options.kernel_name))
            {
                return false;
            }
        }
        else if (flag == "--tile")
        {
            if (!read_positive_int(argc, argv, i, flag, options.tile))
            {
                return false;
            }
        }
        else if (has_openmp && flag == "--threads")
        {
            if (!read_positive_int(argc, argv, i, flag, options.threads))
            {
                return false;
            }
        }
        else if (has_openmp && flag == "--block")
        {
            if (!read_positive_int(argc, argv, i, flag, options.block))
            {
                return false;
            }
        }
        else if (variant == OMP && flag == "--partition")
        {
            string value;
            if (!read_flag_value(argc, argv, i, flag, value))
            {
                return false;
            }
            if (value == "rows")
            {
                options.partition = BY_ROWS;
            }
            else if (value == "blocks")
            {
                options.partition = BY_BLOCKS;
            }
            else
            {
                cerr << "--partition must be rows or blocks\n";
                return false;
            }
        }
        else
        {
            cerr << "unknown option: " << flag << '\n';
            return false;
        }
    }

    string name = options.kernel_name;
    if (name != "naive" && name != "tiled" && name != "simd" && name != "tiled_simd")
    {
        cerr << "unknown kernel: " << name << '\n';
        return false;
    }
    options.kernel = parse_kernel(name.c_str());
    return true;
}

bool print_info(const Options &options, Variant variant)
{
    if (options.help)
    {
        cout << "matmul_" << variant_name(variant)
             << " [--n N] [--seed S] [--input FILE] [--kernel NAME] [--tile T]";
        if (variant == OMP || variant == HYBRID)
        {
            cout << " [--threads T] [--block B]";
        }
        if (variant == OMP)
        {
            cout << " [--partition rows|blocks]";
        }
        cout << " [--verify] [--print] [--pretty] [--header]\n";
        cout << "  --pretty  Show a readable report. Add --print to show matrix C.\n";
        return true;
    }
    if (options.header)
    {
        print_bench_header();
        return true;
    }
    return false;
}

bool load_inputs(const Options &options, Inputs &inputs, BenchTimes &times)
{
    inputs = Inputs();

    // Không có file đầu vào thì sinh A và B từ seed.
    if (options.input.empty())
    {
        inputs.n = options.n;
        if (inputs.n == 0)
        {
            inputs.n = 512;
        }
        size_t size = matrix_elements(inputs.n);
        inputs.a.resize(size);
        inputs.b.resize(size);

        mt19937 gen(options.seed);
        uniform_real_distribution<double> dist(0.0, 1.0);
        for (size_t i = 0; i < size; i++)
        {
            inputs.a[i] = dist(gen);
            inputs.b[i] = dist(gen);
        }
        return true;
    }

    // File chứa n, sau đó là n * n số của A và n * n số của B.
    BenchTime io_start = start_timer();
    ifstream file(options.input);
    file >> inputs.n;
    if (!file)
    {
        cerr << "cannot read matrix size from " << options.input << '\n';
        return false;
    }
    if (options.n != 0 && options.n != inputs.n)
    {
        cerr << "--n does not match the input file\n";
        return false;
    }
    if (!is_valid_matrix_size(inputs.n))
    {
        cerr << "invalid matrix size in " << options.input << '\n';
        return false;
    }

    size_t size = matrix_elements(inputs.n);
    inputs.a.resize(size);
    inputs.b.resize(size);
    if (!read_matrix_from_file(file, inputs.a, options.input) ||
        !read_matrix_from_file(file, inputs.b, options.input))
    {
        inputs = Inputs();
        return false;
    }

    file >> ws;
    if (file && !file.eof())
    {
        cerr << "unexpected data after matrices A and B\n";
        inputs = Inputs();
        return false;
    }
    times.io = elapsed(io_start);
    return true;
}

int report_result(Variant variant, const Options &options, const Inputs &inputs,
                  const Matrix &c, int padded_n, int ranks, int threads,
                  int block, const BenchTimes &times)
{
    int n = inputs.n;
    double checksum = matrix_sum(c);
    if (!isfinite(checksum))
    {
        cerr << "non-finite result checksum\n";
        return 1;
    }

    double max_error = 0.0;
    double checksum_error = 0.0;
    double expected_checksum = 0.0;
    if (options.verify)
    {
        if (!verify_with_naive(inputs, c, checksum, max_error, checksum_error, expected_checksum))
        {
            return 1;
        }
    }

    if (options.pretty)
    {
        print_pretty_report(variant, options, c, n, padded_n, checksum, max_error, times);
        return 0;
    }

    print_csv_report(variant, options, n, padded_n, ranks, threads, block, times,
                     checksum, max_error, checksum_error, expected_checksum);

    if (options.print)
    {
        cerr << setprecision(DBL_DECIMAL_DIG);
        print_matrix(cerr, c, n, "C:");
    }
    return 0;
}

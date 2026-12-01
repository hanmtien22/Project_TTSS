#include "matmul_common.h"

#include <cfloat>
#include <climits>
#include <cmath>
#include <fstream>
#include <random>
#include <string>

using namespace std;

namespace {

const char* variant_name(Variant variant)
{
    if (variant == SEQ) {
        return "seq";
    }
    if (variant == OMP) {
        return "omp";
    }
    if (variant == MPI_ONLY) {
        return "mpi";
    }
    if (variant == HYBRID) {
        return "hybrid";
    }
    return "unknown";
}

const char* read_option_value(int argc, char** argv, int index, const string& flag)
{
    if (index == argc) {
        throw invalid_argument("missing value for " + flag);
    }
    const char* value = argv[index];
    if (value[0] == '-' && value[1] == '-') {
        throw invalid_argument("missing value for " + flag);
    }
    return value;
}

uint32_t parse_number(const string& text, const string& flag,
                           uint32_t minimum, uint32_t maximum)
{
    unsigned long long number = 0;
    for (size_t i = 0; i < text.size(); i++) {
        char digit = text[i];
        if (digit < '0' || digit > '9') {
            throw invalid_argument("invalid value for " + flag);
        }
        int digit_value = digit - '0';
        number = number * 10 + digit_value;
        if (number > maximum) {
            throw invalid_argument("invalid value for " + flag);
        }
    }
    if (text.empty() || number < minimum) {
        throw invalid_argument("invalid value for " + flag);
    }
    return static_cast<uint32_t>(number);
}

void read_matrix(ifstream& file, Matrix& matrix, const string& path)
{
    for (size_t i = 0; i < matrix.size(); i++) {
        file >> matrix[i];
        if (!file || !isfinite(matrix[i])) {
            throw runtime_error("missing or invalid matrix value in " + path);
        }
    }
}

double matrix_sum(const Matrix& matrix)
{
    long double total = 0;
    for (size_t i = 0; i < matrix.size(); i++) {
        total += matrix[i];
    }
    return static_cast<double>(total);
}

void print_matrix(ostream& out, const Matrix& matrix, int n, const char* row_prefix)
{
    for (int row = 0; row < n; row++) {
        out << row_prefix;
        for (int col = 0; col < n; col++) {
            out << ' ' << matrix[row * n + col];
        }
        out << '\n';
    }
}

} // namespace

Options parse_options(int argc, char** argv, Variant variant)
{
    Options options;
    const bool has_openmp = variant == OMP || variant == HYBRID;
    for (int i = 1; i < argc; i++) {
        const string flag = argv[i];
        // Các cờ này đứng một mình, không có giá trị phía sau.
        if (flag == "--verify") {
            options.verify = true;
            continue;
        }
        if (flag == "--print") {
            options.print = true;
            continue;
        }
        if (flag == "--pretty") {
            options.pretty = true;
            continue;
        }
        if (flag == "--header") {
            options.header = true;
            continue;
        }
        if (flag == "--help") {
            options.help = true;
            continue;
        }

        // Kiểm tra cờ trước khi lấy đối số kế tiếp.
        bool valid_flag = flag == "--n" || flag == "--seed" || flag == "--input"
                          || flag == "--kernel" || flag == "--tile";
        if (has_openmp && (flag == "--block" || flag == "--threads")) {
            valid_flag = true;
        }
        if (variant == OMP && flag == "--partition") {
            valid_flag = true;
        }
        if (!valid_flag) {
            throw invalid_argument("unknown option: " + flag);
        }

        i++;
        const char* argument = read_option_value(argc, argv, i, flag);
        const string value = argument;
        if (flag == "--n") {
            options.n = parse_number(value, flag, 1, INT_MAX);
        } else if (flag == "--seed") {
            options.seed = parse_number(value, flag, 0, UINT32_MAX);
        } else if (flag == "--input") {
            options.input = argument;
        } else if (flag == "--kernel") {
            options.kernel_name = argument;
        } else if (flag == "--tile") {
            options.tile = parse_number(value, flag, 1, INT_MAX);
        } else if (flag == "--block") {
            options.block = parse_number(value, flag, 1, INT_MAX);
        } else if (flag == "--threads") {
            options.threads = parse_number(value, flag, 1, INT_MAX);
        } else if (flag == "--partition") {
            if (value == "rows") {
                options.partition = BY_ROWS;
            } else if (value == "blocks") {
                options.partition = BY_BLOCKS;
            } else {
                throw invalid_argument("--partition must be rows or blocks");
            }
        }
    }

    // Kiểm tra tên trước vì parse_kernel sẽ thoát nếu tên sai.
    const string name = options.kernel_name;
    if (name != "naive" && name != "tiled" && name != "simd" && name != "tiled_simd") {
        throw invalid_argument("unknown kernel: " + name);
    }
    options.kernel = parse_kernel(name.c_str());
    return options;
}

bool print_info(const Options& options, Variant variant)
{
    if (options.help) {
        cout << "matmul_" << variant_name(variant)
                  << " [--n N] [--seed S] [--input FILE] [--kernel NAME] [--tile T]";
        if (variant == OMP || variant == HYBRID) {
            cout << " [--threads T] [--block B]";
        }
        if (variant == OMP) {
            cout << " [--partition rows|blocks]";
        }
        cout << " [--verify] [--print] [--pretty] [--header]\n";
        cout << "  --pretty  Show a readable report. Add --print to show matrix C.\n";
    } else if (options.header) {
        print_bench_header();
    }
    return options.help || options.header;
}

Inputs load_inputs(const Options& options, BenchTimes& times)
{
    if (options.input[0] == '\0') {
        Inputs inputs;
        inputs.n = options.n;
        if (inputs.n == 0) {
            inputs.n = 512;
        }
        const size_t size = matrix_elements(inputs.n);
        inputs.a.resize(size);
        inputs.b.resize(size);
        mt19937 generator(options.seed);
        uniform_real_distribution<double> distribution(0.0, 1.0);
        for (size_t i = 0; i < size; ++i) {
            inputs.a[i] = distribution(generator);
            inputs.b[i] = distribution(generator);
        }
        return inputs;
    }

    const BenchTime start = start_timer();
    const string input_path = options.input;
    ifstream file(input_path);
    Inputs inputs;
    file >> inputs.n;
    if (!file) {
        throw runtime_error("cannot read matrix size from " + input_path);
    }
    if (options.n != 0 && options.n != inputs.n) {
        throw invalid_argument("--n does not match the input file");
    }
    const size_t size = matrix_elements(inputs.n);
    inputs.a.resize(size);
    inputs.b.resize(size);
    read_matrix(file, inputs.a, input_path);
    read_matrix(file, inputs.b, input_path);
    file >> ws;
    if (file && !file.eof()) {
        throw runtime_error("unexpected data after matrices A and B");
    }
    times.io = elapsed(start);
    return inputs;
}

int report_result(Variant variant, const Options& options, const Inputs& inputs,
                  const Matrix& c, int padded_n, int ranks, int threads,
                  int block, const BenchTimes& times)
{
    const int n = inputs.n;
    const double checksum = matrix_sum(c);
    if (!isfinite(checksum)) {
        throw runtime_error("non-finite result checksum");
    }

    double max_error = 0;
    double checksum_error = 0;
    double expected_checksum = 0;
    if (options.verify) {
        Matrix expected(c.size(), 0);
        block_matmul_add(inputs.a.data(), inputs.b.data(), expected.data(), n, parse_kernel("naive"));
        for (size_t i = 0; i < c.size(); ++i) {
            const double error = abs(c[i] - expected[i]);
            if (error > max_error) {
                max_error = error;
            }
        }
        expected_checksum = matrix_sum(expected);
        checksum_error = abs(checksum - expected_checksum);
        if (expected_checksum != 0) {
            checksum_error /= abs(expected_checksum);
        }
        const double error_limit = 1e-9 * n;
        if (!isfinite(expected_checksum) || max_error >= error_limit || checksum_error >= 1e-12) {
            cerr << "verification failed: max_abs_error=" << max_error
                      << ", checksum_error=" << checksum_error << '\n';
            return 1;
        }
    }

    if (options.pretty) {
        const char* mode = variant_name(variant);
        if (variant == SEQ) {
            mode = "Tuan tu (seq)";
        }
        cout << "Ket qua nhan ma tran C = A x B\n"
                  << "Che do: " << mode << " | Kernel: " << options.kernel_name << '\n'
                  << "Kich thuoc: " << n << " x " << n << '\n';
        if (padded_n != n) {
            cout << "Kich thuoc sau khi dem: " << padded_n << " x " << padded_n << '\n';
        }
        if (options.print) {
            cout << "\nMa tran C\n" << setprecision(8);
            print_matrix(cout, c, n, " ");
        }

        cout << "\nTong cac phan tu cua C: " << checksum << '\n';
        if (options.verify) {
            cout << "Kiem tra: DAT (sai so tuyet doi lon nhat: " << max_error << ")\n";
        } else {
            cout << "Kiem tra: Chua chay (--verify)\n";
        }
        cout << "\nThoi gian (ms)\n" << fixed << setprecision(4)
                  << "  Doc du lieu: " << times.io * 1000 << '\n'
                  << "  Chuan bi:    " << times.init * 1000 << '\n'
                  << "  Nhan ma tran:" << ' ' << times.compute * 1000 << '\n';
        if (times.comm > 0) {
            cout << "  Trao doi MPI: " << times.comm * 1000 << '\n';
        }
        cout << "  Tong cong:   " << times.total * 1000 << '\n';
        return 0;
    }

    const char* partition = "none";
    if (variant == HYBRID) {
        partition = "blocks";
    } else if (variant == OMP && options.partition == BY_BLOCKS) {
        partition = "blocks";
    } else if (variant == OMP) {
        partition = "rows";
    }
    cout << variant_name(variant) << ',' << options.kernel_name << ',' << n
              << ',' << padded_n << ',';
    if (options.input[0] == '\0') {
        cout << options.seed;
    }
    cout << ',' << options.tile << ',' << block << ',' << partition << ','
              << ranks << ',' << threads << ',';
    print_bench_values(times, checksum);
    cout << ',';
    if (options.verify) {
        cout << max_error;
    }
    cout << ',';
    if (options.verify && expected_checksum != 0) {
        cout << checksum_error;
    }
    double gflops = 0;
    if (times.total > 0) {
        gflops = 2.0 * n * n * n / (times.total * 1e9);
    }
    cout << ',' << gflops << '\n';

    if (options.print) {
        cerr << setprecision(DBL_DECIMAL_DIG);
        print_matrix(cerr, c, n, "C:");
    }
    return 0;
}

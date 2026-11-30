#include "matmul_common.h"

#include <climits>
#include <cmath>
#include <fstream>
#include <random>

namespace {

const char* variant_name(Variant variant)
{
    if (variant == Variant::Seq) {
        return "seq";
    }
    if (variant == Variant::Omp) {
        return "omp";
    }
    if (variant == Variant::Mpi) {
        return "mpi";
    }
    if (variant == Variant::Hybrid) {
        return "hybrid";
    }
    return "unknown";
}

std::string read_option_value(int argc, char** argv, int index, const std::string& flag)
{
    if (index == argc) {
        throw std::invalid_argument("missing value for " + flag);
    }
    std::string value = argv[index];
    if (value.size() >= 2 && value[0] == '-' && value[1] == '-') {
        throw std::invalid_argument("missing value for " + flag);
    }
    return value;
}

std::uint32_t parse_number(const std::string& text, const std::string& flag,
                           std::uint32_t minimum, std::uint32_t maximum)
{
    unsigned long long number = 0;
    for (std::size_t i = 0; i < text.size(); i++) {
        char digit = text[i];
        if (digit < '0' || digit > '9') {
            throw std::invalid_argument("invalid value for " + flag);
        }
        int digit_value = digit - '0';
        number = number * 10 + digit_value;
        if (number > maximum) {
            throw std::invalid_argument("invalid value for " + flag);
        }
    }
    if (text.empty() || number < minimum) {
        throw std::invalid_argument("invalid value for " + flag);
    }
    return static_cast<std::uint32_t>(number);
}

void read_matrix(std::ifstream& file, Matrix& matrix, const std::string& path)
{
    for (std::size_t i = 0; i < matrix.size(); i++) {
        file >> matrix[i];
        if (!file || !std::isfinite(matrix[i])) {
            throw std::runtime_error("missing or invalid matrix value in " + path);
        }
    }
}

double matrix_sum(const Matrix& matrix)
{
    long double total = 0;
    for (std::size_t i = 0; i < matrix.size(); i++) {
        total += matrix[i];
    }
    return static_cast<double>(total);
}

void print_matrix(std::ostream& out, const Matrix& matrix, int n, const char* row_prefix)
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
    const bool has_openmp = variant == Variant::Omp || variant == Variant::Hybrid;
    for (int i = 1; i < argc; i++) {
        const std::string flag = argv[i];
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
        if (variant == Variant::Omp && flag == "--partition") {
            valid_flag = true;
        }
        if (!valid_flag) {
            throw std::invalid_argument("unknown option: " + flag);
        }

        i++;
        const std::string value = read_option_value(argc, argv, i, flag);
        if (flag == "--n") {
            options.n = parse_number(value, flag, 1, INT_MAX);
        } else if (flag == "--seed") {
            options.seed = parse_number(value, flag, 0, UINT32_MAX);
        } else if (flag == "--input") {
            options.input = value;
        } else if (flag == "--kernel") {
            options.kernel_name = value;
        } else if (flag == "--tile") {
            options.tile = parse_number(value, flag, 1, INT_MAX);
        } else if (flag == "--block") {
            options.block = parse_number(value, flag, 1, INT_MAX);
        } else if (flag == "--threads") {
            options.threads = parse_number(value, flag, 1, INT_MAX);
        } else if (flag == "--partition") {
            if (value == "rows") {
                options.partition = Partition::Rows;
            } else if (value == "blocks") {
                options.partition = Partition::Blocks;
            } else {
                throw std::invalid_argument("--partition must be rows or blocks");
            }
        }
    }

    // Kiểm tra tên trước vì parse_kernel sẽ thoát nếu tên sai.
    const std::string& name = options.kernel_name;
    if (name != "naive" && name != "tiled" && name != "simd" && name != "tiled_simd") {
        throw std::invalid_argument("unknown kernel: " + name);
    }
    options.kernel = parse_kernel(name.c_str());
    return options;
}

bool print_info(const Options& options, Variant variant)
{
    if (options.help) {
        std::cout << "matmul_" << variant_name(variant)
                  << " [--n N] [--seed S] [--input FILE] [--kernel NAME] [--tile T]";
        if (variant == Variant::Omp || variant == Variant::Hybrid) {
            std::cout << " [--threads T] [--block B]";
        }
        if (variant == Variant::Omp) {
            std::cout << " [--partition rows|blocks]";
        }
        std::cout << " [--verify] [--print] [--pretty] [--header]\n";
        std::cout << "  --pretty  Show a readable report. Add --print to show matrix C.\n";
    } else if (options.header) {
        print_bench_header();
    }
    return options.help || options.header;
}

Inputs load_inputs(const Options& options, BenchTimes& times)
{
    if (options.input.empty()) {
        Inputs inputs;
        inputs.n = options.n;
        if (inputs.n == 0) {
            inputs.n = 512;
        }
        const std::size_t size = matrix_elements(inputs.n);
        inputs.a.resize(size);
        inputs.b.resize(size);
        std::mt19937 generator(options.seed);
        std::uniform_real_distribution<double> distribution(0.0, 1.0);
        for (std::size_t i = 0; i < size; ++i) {
            inputs.a[i] = distribution(generator);
            inputs.b[i] = distribution(generator);
        }
        return inputs;
    }

    const BenchClock::time_point start = BenchClock::now();
    std::ifstream file(options.input);
    Inputs inputs;
    file >> inputs.n;
    if (!file) {
        throw std::runtime_error("cannot read matrix size from " + options.input);
    }
    if (options.n != 0 && options.n != inputs.n) {
        throw std::invalid_argument("--n does not match the input file");
    }
    const std::size_t size = matrix_elements(inputs.n);
    inputs.a.resize(size);
    inputs.b.resize(size);
    read_matrix(file, inputs.a, options.input);
    read_matrix(file, inputs.b, options.input);
    file >> std::ws;
    if (file && !file.eof()) {
        throw std::runtime_error("unexpected data after matrices A and B");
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
    if (!std::isfinite(checksum)) {
        throw std::runtime_error("non-finite result checksum");
    }

    double max_error = 0;
    double checksum_error = 0;
    double expected_checksum = 0;
    if (options.verify) {
        Matrix expected(c.size(), 0);
        block_matmul_add(inputs.a.data(), inputs.b.data(), expected.data(), n, Kernel::Naive);
        for (std::size_t i = 0; i < c.size(); ++i) {
            const double error = std::abs(c[i] - expected[i]);
            if (error > max_error) {
                max_error = error;
            }
        }
        expected_checksum = matrix_sum(expected);
        checksum_error = std::abs(checksum - expected_checksum);
        if (expected_checksum != 0) {
            checksum_error /= std::abs(expected_checksum);
        }
        const double error_limit = 1e-9 * n;
        if (!std::isfinite(expected_checksum) || max_error >= error_limit || checksum_error >= 1e-12) {
            std::cerr << "verification failed: max_abs_error=" << max_error
                      << ", checksum_error=" << checksum_error << '\n';
            return 1;
        }
    }

    if (options.pretty) {
        const char* mode = variant_name(variant);
        if (variant == Variant::Seq) {
            mode = "Tuan tu (seq)";
        }
        std::cout << "Ket qua nhan ma tran C = A x B\n"
                  << "Che do: " << mode << " | Kernel: " << options.kernel_name << '\n'
                  << "Kich thuoc: " << n << " x " << n << '\n';
        if (padded_n != n) {
            std::cout << "Kich thuoc sau khi dem: " << padded_n << " x " << padded_n << '\n';
        }
        if (options.print) {
            std::cout << "\nMa tran C\n" << std::setprecision(8);
            print_matrix(std::cout, c, n, " ");
        }

        std::cout << "\nTong cac phan tu cua C: " << checksum << '\n';
        if (options.verify) {
            std::cout << "Kiem tra: DAT (sai so tuyet doi lon nhat: " << max_error << ")\n";
        } else {
            std::cout << "Kiem tra: Chua chay (--verify)\n";
        }
        std::cout << "\nThoi gian (ms)\n" << std::fixed << std::setprecision(4)
                  << "  Doc du lieu: " << times.io * 1000 << '\n'
                  << "  Chuan bi:    " << times.init * 1000 << '\n'
                  << "  Nhan ma tran:" << ' ' << times.compute * 1000 << '\n';
        if (times.comm > 0) {
            std::cout << "  Trao doi MPI: " << times.comm * 1000 << '\n';
        }
        std::cout << "  Tong cong:   " << times.total * 1000 << '\n';
        return 0;
    }

    const char* partition = "none";
    if (variant == Variant::Hybrid) {
        partition = "blocks";
    } else if (variant == Variant::Omp && options.partition == Partition::Blocks) {
        partition = "blocks";
    } else if (variant == Variant::Omp) {
        partition = "rows";
    }
    std::cout << variant_name(variant) << ',' << options.kernel_name << ',' << n
              << ',' << padded_n << ',';
    if (options.input.empty()) {
        std::cout << options.seed;
    }
    std::cout << ',' << options.tile << ',' << block << ',' << partition << ','
              << ranks << ',' << threads << ',';
    print_bench_values(times, checksum);
    std::cout << ',';
    if (options.verify) {
        std::cout << max_error;
    }
    std::cout << ',';
    if (options.verify && expected_checksum != 0) {
        std::cout << checksum_error;
    }
    double gflops = 0;
    if (times.total > 0) {
        gflops = 2.0 * n * n * n / (times.total * 1e9);
    }
    std::cout << ',' << gflops << '\n';

    if (options.print) {
        std::cerr << std::setprecision(std::numeric_limits<double>::max_digits10);
        print_matrix(std::cerr, c, n, "C:");
    }
    return 0;
}

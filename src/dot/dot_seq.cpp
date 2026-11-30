// Tich vo huong tuan tu: s = sum(a[i] * b[i]), i = 0..n-1
// Cach chay: dot_seq [n] [--csv] [--header]   (mac dinh n = 10^7)
//   --csv     in mot dong CSV theo dinh dang bench_io.h thay vi ban de doc
//   --header  chi in dong tieu de CSV roi thoat
#include "dot_common.h"

#include <cstdio>
#include <cstdlib>
#include <vector>

static double dot(const std::vector<double>& a, const std::vector<double>& b) {
    double s = 0.0;
    for (std::size_t i = 0; i < a.size(); ++i)
        s += a[i] * b[i];
    return s;
}

int main(int argc, char** argv) {
    if (has_flag(argc, argv, "--header")) {
        print_bench_header();
        return 0;
    }
    const bool csv = has_flag(argc, argv, "--csv");

    long long n = 10000000;
    if (argc > 1 && argv[1][0] != '-') n = std::atoll(argv[1]);
    if (n <= 0) {
        std::fprintf(stderr, "n phai > 0\n");
        return 1;
    }

    BenchTimes times;
    const BenchClock::time_point total_start = BenchClock::now();
    std::vector<double> a(n), b(n);
    init_vectors(a, b);
    times.init = elapsed(total_start);

    // Chi do phan tinh toan, khong tinh thoi gian khoi tao
    const BenchClock::time_point compute_start = BenchClock::now();
    double s = dot(a, b);
    times.compute = elapsed(compute_start);
    times.total = elapsed(total_start);

    if (csv) {
        print_dot_csv("seq", n, 1, 1, times, s);
        return 0;
    }
    std::printf("n = %lld\n", n);
    std::printf("ket qua = %.6f\n", s);
    std::printf("thoi gian = %.6f s\n", times.compute);
    return 0;
}

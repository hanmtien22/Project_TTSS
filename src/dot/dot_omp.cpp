// Tich vo huong song song bang OpenMP
// Cach chay: dot_omp [n] [so_luong] [--csv] [--header]
//   mac dinh n = 10^7, so luong = OMP_NUM_THREADS
//   --csv / --header giong dot_seq
#include "dot_common.h"

#include <cstdio>
#include <cstdlib>
#include <vector>
#include <omp.h>

// Moi luong cong mot doan, reduction(+:s) gop tong rieng cua cac luong
// lai o cuoi, nen khong can critical/atomic.
static double dot(const std::vector<double>& a, const std::vector<double>& b) {
    const long long n = (long long)a.size();
    double s = 0.0;
    #pragma omp parallel for reduction(+:s) schedule(static)
    for (long long i = 0; i < n; ++i)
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
    if (argc > 2 && argv[2][0] != '-') {
        int p = std::atoi(argv[2]);
        if (p <= 0) {
            std::fprintf(stderr, "so luong phai > 0\n");
            return 1;
        }
        omp_set_num_threads(p);
    }

    BenchTimes times;
    const BenchClock::time_point total_start = BenchClock::now();
    std::vector<double> a(n), b(n);
    init_vectors(a, b);
    times.init = elapsed(total_start);

    // Dung steady_clock (BenchClock) giong dot_seq: omp_get_wtime cua MinGW
    // chi chinh xac den ~1 ms, qua tho voi n nho.
    const BenchClock::time_point compute_start = BenchClock::now();
    double s = dot(a, b);
    times.compute = elapsed(compute_start);
    times.total = elapsed(total_start);

    if (csv) {
        print_dot_csv("omp", n, 1, omp_get_max_threads(), times, s);
        return 0;
    }
    std::printf("n = %lld\n", n);
    std::printf("so luong = %d\n", omp_get_max_threads());
    std::printf("ket qua = %.6f\n", s);
    std::printf("thoi gian = %.6f s\n", times.compute);
    return 0;
}

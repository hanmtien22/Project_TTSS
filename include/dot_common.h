#pragma once
// Phan dung chung cua cac ban tich vo huong (seq/omp/mpi/hybrid).

#include "bench_io.h"

#include <cstddef>
#include <cstring>
#include <iostream>
#include <vector>

// Gia tri la boi cua 0.5 va 0.25 nen moi tich, moi tong deu bieu dien
// chinh xac bang double -> ban nao cong theo thu tu nao cung ra cung mot
// ket qua, de so sanh.
inline void init_vectors(std::vector<double>& a, std::vector<double>& b,
                         long long offset = 0) {
    for (std::size_t i = 0; i < a.size(); ++i) {
        const long long g = offset + (long long)i;  // chi so toan cuc
        a[i] = 1.0 + (g % 7) * 0.5;
        b[i] = 2.0 - (g % 5) * 0.25;
    }
}

// Tim co dang "--ten" trong danh sach tham so.
inline bool has_flag(int argc, char** argv, const char* name) {
    for (int i = 1; i < argc; ++i)
        if (std::strcmp(argv[i], name) == 0) return true;
    return false;
}

// In mot dong CSV cung dinh dang voi bench_io.h de bench/run_all.py gop
// chung voi so lieu matmul. Cot kernel ghi "dot"; seed, tile, block,
// max_abs_error, checksum_rel_error khong dung cho tich vo huong nen de trong.
// gflops_total = 2n phep tinh (n nhan + n cong) / total_s, giong matmul.
// Voi dot, khoi tao chiem phan lon total_s nen khi phan tich nen tinh lai
// GFLOPS tu cot compute_s.
inline void print_dot_csv(const char* variant, long long n, int ranks,
                          int threads, const BenchTimes& times, double s) {
    std::cout << variant << ",dot," << n << ',' << n << ",,,,none," << ranks
              << ',' << threads << ',';
    print_bench_values(times, s);
    double gflops = 0;
    if (times.total > 0) gflops = 2.0 * n / (times.total * 1e9);
    std::cout << ",,," << gflops << '\n';
}

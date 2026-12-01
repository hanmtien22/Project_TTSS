#pragma once

#include <chrono>
#include <iomanip>
#include <iostream>
#include <limits>

using BenchClock = std::chrono::steady_clock;
using BenchTime = BenchClock::time_point;

inline BenchTime start_timer()
{
    return BenchClock::now();
}

inline double elapsed(BenchTime start)
{
    return std::chrono::duration<double>(start_timer() - start).count();
}

struct BenchTimes {
    double total = 0;
    double init = 0;
    double compute = 0;
    double comm = 0;
    double io = 0;
};

inline void print_bench_header()
{
    std::cout << "variant,kernel,n,padded_n,seed,tile,block,partition,ranks,threads,"
                 "total_s,init_s,compute_s,comm_s,io_s,checksum,"
                 "max_abs_error,checksum_rel_error,gflops_total\n";
}

inline void print_bench_values(const BenchTimes& times, double checksum)
{
    std::cout << std::setprecision(std::numeric_limits<double>::max_digits10)
              << times.total << ',' << times.init << ',' << times.compute << ','
              << times.comm << ',' << times.io << ',' << checksum;
}

// Tich vo huong lai MPI + OpenMP: chia du lieu giua cac rank giong dot_mpi
// (Scatterv + Reduce), trong moi rank dung OpenMP reduction nhu dot_omp.
// Cach chay: mpiexec -n P dot_hybrid [n] [so_luong] [--csv] [--header]
//   mac dinh n = 10^7, so luong moi rank = OMP_NUM_THREADS
#include "dot_common.h"

#include <cstdio>
#include <cstdlib>
#include <vector>
#include <mpi.h>
#include <omp.h>

// Chia n phan tu cho p rank giong dot_mpi: chenh lech toi da 1 phan tu.
static void split(long long n, int p, std::vector<int>& counts,
                  std::vector<int>& displs) {
    counts.assign(p, 0);
    displs.assign(p, 0);
    const long long q = n / p, r = n % p;
    long long off = 0;
    for (int i = 0; i < p; ++i) {
        counts[i] = (int)(q + (i >= p - r ? 1 : 0));
        displs[i] = (int)off;
        off += counts[i];
    }
}

int main(int argc, char** argv) {
    // Chi luong chinh goi MPI (ngoai vung song song) -> FUNNELED la du
    int provided = 0;
    MPI_Init_thread(&argc, &argv, MPI_THREAD_FUNNELED, &provided);
    int rank = 0, size = 1;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (has_flag(argc, argv, "--header")) {
        if (rank == 0) print_bench_header();
        MPI_Finalize();
        return 0;
    }
    const bool csv = has_flag(argc, argv, "--csv");

    // Rank 0 doc n va so luong roi phat cho cac rank khac
    long long n = 10000000;
    int threads = 0;
    if (rank == 0 && argc > 1 && argv[1][0] != '-') n = std::atoll(argv[1]);
    if (rank == 0 && argc > 2 && argv[2][0] != '-') threads = std::atoi(argv[2]);
    MPI_Bcast(&n, 1, MPI_LONG_LONG, 0, MPI_COMM_WORLD);
    MPI_Bcast(&threads, 1, MPI_INT, 0, MPI_COMM_WORLD);
    if (n <= 0 || n > 2000000000LL) {
        if (rank == 0) std::fprintf(stderr, "n phai trong khoang 1..2e9\n");
        MPI_Finalize();
        return 1;
    }
    if (threads > 0) omp_set_num_threads(threads);
    if (provided < MPI_THREAD_FUNNELED && rank == 0)
        std::fprintf(stderr, "canh bao: MPI khong ho tro MPI_THREAD_FUNNELED\n");

    std::vector<int> counts, displs;
    split(n, size, counts, displs);

    MPI_Barrier(MPI_COMM_WORLD);
    BenchTimes times;
    const BenchClock::time_point total_start = BenchClock::now();

    std::vector<double> a, b;
    if (rank == 0) {
        a.resize(n);
        b.resize(n);
        init_vectors(a, b);
    }
    std::vector<double> la(counts[rank]), lb(counts[rank]);
    // Cho rank 0 khoi tao xong de khong tinh nham vao truyen thong
    MPI_Barrier(MPI_COMM_WORLD);
    times.init = elapsed(total_start);

    BenchClock::time_point t = BenchClock::now();
    MPI_Scatterv(a.data(), counts.data(), displs.data(), MPI_DOUBLE, la.data(),
                 counts[rank], MPI_DOUBLE, 0, MPI_COMM_WORLD);
    MPI_Scatterv(b.data(), counts.data(), displs.data(), MPI_DOUBLE, lb.data(),
                 counts[rank], MPI_DOUBLE, 0, MPI_COMM_WORLD);
    times.comm = elapsed(t);

    // Phan khac dot_mpi: vong lap cuc bo chia tiep cho cac luong OpenMP
    t = BenchClock::now();
    double local = 0.0;
    const int m = counts[rank];
    #pragma omp parallel for reduction(+:local) schedule(static)
    for (int i = 0; i < m; ++i)
        local += la[i] * lb[i];
    times.compute = elapsed(t);

    t = BenchClock::now();
    double s = 0.0;
    MPI_Reduce(&local, &s, 1, MPI_DOUBLE, MPI_SUM, 0, MPI_COMM_WORLD);
    times.comm += elapsed(t);
    times.total = elapsed(total_start);

    // Bao cao thoi gian cua rank cham nhat
    BenchTimes worst;
    MPI_Reduce(&times.compute, &worst.compute, 1, MPI_DOUBLE, MPI_MAX, 0,
               MPI_COMM_WORLD);
    MPI_Reduce(&times.comm, &worst.comm, 1, MPI_DOUBLE, MPI_MAX, 0,
               MPI_COMM_WORLD);
    MPI_Reduce(&times.total, &worst.total, 1, MPI_DOUBLE, MPI_MAX, 0,
               MPI_COMM_WORLD);
    worst.init = times.init;

    if (rank == 0) {
        const int nt = omp_get_max_threads();
        if (csv) {
            print_dot_csv("hybrid", n, size, nt, worst, s);
        } else {
            std::printf("n = %lld\n", n);
            std::printf("so tien trinh = %d\n", size);
            std::printf("so luong moi tien trinh = %d\n", nt);
            std::printf("ket qua = %.6f\n", s);
            std::printf("thoi gian = %.6f s\n", worst.compute);
            std::printf("truyen thong = %.6f s\n", worst.comm);
        }
    }

    MPI_Finalize();
    return 0;
}

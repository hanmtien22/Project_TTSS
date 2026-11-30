// Tich vo huong bang MPI: rank 0 tao vector, chia cho cac rank bang
// MPI_Scatterv, moi rank tinh tong rieng, MPI_Reduce cong ve rank 0.
// Cach chay: mpiexec -n P dot_mpi [n] [--csv] [--header]   (mac dinh n = 10^7)
#include "dot_common.h"

#include <cstdio>
#include <cstdlib>
#include <vector>
#include <mpi.h>

// Chia n phan tu cho p rank: p - r rank dau nhan q, r rank cuoi nhan q + 1
// (q = n / p, r = n % p) -> chenh lech toi da 1 phan tu, dung ca khi n < p.
// counts/displs dung kieu int vi MPI_Scatterv nhan int.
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
    MPI_Init(&argc, &argv);
    int rank = 0, size = 1;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (has_flag(argc, argv, "--header")) {
        if (rank == 0) print_bench_header();
        MPI_Finalize();
        return 0;
    }
    const bool csv = has_flag(argc, argv, "--csv");

    // Chi rank 0 doc tham so roi phat cho cac rank khac, tranh truong hop
    // moi rank doc ra mot gia tri khac nhau.
    long long n = 10000000;
    if (rank == 0 && argc > 1 && argv[1][0] != '-') n = std::atoll(argv[1]);
    MPI_Bcast(&n, 1, MPI_LONG_LONG, 0, MPI_COMM_WORLD);
    if (n <= 0 || n > 2000000000LL) {
        if (rank == 0) std::fprintf(stderr, "n phai trong khoang 1..2e9\n");
        MPI_Finalize();
        return 1;
    }

    std::vector<int> counts, displs;
    split(n, size, counts, displs);

    // Dong bo truoc khi do de moi rank bat dau cung luc
    MPI_Barrier(MPI_COMM_WORLD);
    BenchTimes times;
    const BenchClock::time_point total_start = BenchClock::now();

    // Chi rank 0 giu toan bo vector (du lieu nam o mot noi roi moi phan
    // phoi), cac rank khac chi cap phat phan cua minh.
    std::vector<double> a, b;
    if (rank == 0) {
        a.resize(n);
        b.resize(n);
        init_vectors(a, b);
    }
    std::vector<double> la(counts[rank]), lb(counts[rank]);
    // Cho rank 0 khoi tao xong, neu khong thoi gian cac rank khac ngoi cho
    // o Scatterv bi tinh nham vao truyen thong.
    MPI_Barrier(MPI_COMM_WORLD);
    times.init = elapsed(total_start);

    // Scatterv thay vi Scatter vi n co the khong chia het cho so rank
    BenchClock::time_point t = BenchClock::now();
    MPI_Scatterv(a.data(), counts.data(), displs.data(), MPI_DOUBLE, la.data(),
                 counts[rank], MPI_DOUBLE, 0, MPI_COMM_WORLD);
    MPI_Scatterv(b.data(), counts.data(), displs.data(), MPI_DOUBLE, lb.data(),
                 counts[rank], MPI_DOUBLE, 0, MPI_COMM_WORLD);
    times.comm = elapsed(t);

    t = BenchClock::now();
    double local = 0.0;
    for (int i = 0; i < counts[rank]; ++i)
        local += la[i] * lb[i];
    times.compute = elapsed(t);

    t = BenchClock::now();
    double s = 0.0;
    MPI_Reduce(&local, &s, 1, MPI_DOUBLE, MPI_SUM, 0, MPI_COMM_WORLD);
    times.comm += elapsed(t);
    times.total = elapsed(total_start);

    // Bao cao thoi gian cua rank cham nhat, vi rank cham quyet dinh toc do
    BenchTimes worst;
    MPI_Reduce(&times.compute, &worst.compute, 1, MPI_DOUBLE, MPI_MAX, 0,
               MPI_COMM_WORLD);
    MPI_Reduce(&times.comm, &worst.comm, 1, MPI_DOUBLE, MPI_MAX, 0,
               MPI_COMM_WORLD);
    MPI_Reduce(&times.total, &worst.total, 1, MPI_DOUBLE, MPI_MAX, 0,
               MPI_COMM_WORLD);
    worst.init = times.init;  // chi rank 0 khoi tao

    if (rank == 0) {
        if (csv) {
            print_dot_csv("mpi", n, size, 1, worst, s);
        } else {
            std::printf("n = %lld\n", n);
            std::printf("so tien trinh = %d\n", size);
            std::printf("ket qua = %.6f\n", s);
            std::printf("thoi gian = %.6f s\n", worst.compute);
            std::printf("truyen thong = %.6f s\n", worst.comm);
        }
    }

    MPI_Finalize();
    return 0;
}

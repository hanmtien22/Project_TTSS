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

    if (rank == 0) {
        std::printf("n = %lld\n", n);
        std::printf("so tien trinh = %d\n", size);
        for (int i = 0; i < size; ++i)
            std::printf("  rank %d: %d phan tu tu vi tri %d\n", i, counts[i],
                        displs[i]);
    }

    MPI_Finalize();
    return 0;
}

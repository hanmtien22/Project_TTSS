#include "matmul_cannon.h"

int main(int argc, char** argv)
{
    // Mỗi tiến trình MPI dùng OpenMP để chia phép nhân khối cho các thread.
    return run_cannon(argc, argv, HYBRID);
}

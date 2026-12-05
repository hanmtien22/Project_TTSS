#include "matmul_cannon.h"

int main(int argc, char** argv)
{
    // MPI trao đổi khối giữa các tiến trình. OpenMP chia phép nhân trong mỗi tiến trình.
    return run_cannon(argc, argv, HYBRID);
}

#include "matmul_cannon.h"

int main(int argc, char** argv)
{
    // Mỗi tiến trình MPI tự nhân các khối được giao.
    return run_cannon(argc, argv, MPI_ONLY);
}

#include "matmul_cannon.h"

int main(int argc, char** argv)
{
    // Mỗi tiến trình nhận các khối A, B rồi tự tính khối C của mình.
    return run_cannon(argc, argv, MPI_ONLY);
}

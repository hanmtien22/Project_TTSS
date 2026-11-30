"""Kiem tra cac ban tich vo huong cho cung ket qua voi ban tuan tu.

Cach chay (sau khi build):  python tests/test_dot.py
Gia tri khoi tao la boi cua 0.5 va 0.25 nen ket qua phai trung khop
chinh xac, khong phu thuoc thu tu cong.
Ban MPI/hybrid chi duoc kiem tra khi tim thay mpiexec va file chay.
"""
import os
import re
import shutil
import subprocess
import sys

BIN = os.path.join(os.path.dirname(__file__), "..", "bin")
EXE = ".exe" if os.name == "nt" else ""
# MS-MPI cai mpiexec vao day nhung khong phai luc nao cung co trong PATH
MSMPI_BIN = r"C:\Program Files\Microsoft MPI\Bin"


def exe(prog):
    return os.path.join(BIN, prog + EXE)


def find_mpiexec():
    path = shutil.which("mpiexec")
    if path is None and os.name == "nt":
        path = shutil.which("mpiexec", path=MSMPI_BIN)
    return path


def result(cmd):
    """Chay lenh, tra ve gia tri 'ket qua'."""
    out = subprocess.run(cmd, capture_output=True, text=True,
                         check=True).stdout
    return float(re.search(r"ket qua = (\S+)", out).group(1))


def main():
    sizes = [1, 3, 1000, 1001, 999983, 10_000_000]
    counts = [1, 2, 3, 4, 8]
    mpiexec = find_mpiexec()
    has_mpi = mpiexec is not None and os.path.exists(exe("dot_mpi"))
    if not has_mpi:
        print("Bo qua dot_mpi: khong tim thay mpiexec hoac bin/dot_mpi")
    has_hybrid = mpiexec is not None and os.path.exists(exe("dot_hybrid"))
    # (so rank, so luong moi rank)
    hybrid_configs = [(1, 1), (2, 2), (2, 4), (3, 3), (4, 2)]

    loi = 0
    # n le, n khong chia het so luong/so rank, n nho hon so luong/so rank
    for n in sizes:
        ref = result([exe("dot_seq"), str(n)])
        cases = [(f"dot_omp p={p}", [exe("dot_omp"), str(n), str(p)])
                 for p in counts]
        if has_mpi:
            cases += [(f"dot_mpi np={p}",
                       [mpiexec, "-n", str(p), exe("dot_mpi"), str(n)])
                      for p in counts]
        if has_hybrid:
            cases += [(f"dot_hybrid {p}x{t}",
                       [mpiexec, "-n", str(p), exe("dot_hybrid"), str(n),
                        str(t)])
                      for p, t in hybrid_configs]
        for name, cmd in cases:
            got = result(cmd)
            ok = got == ref
            loi += not ok
            print(f"{'OK ' if ok else 'SAI'} n={n:<9} {name:<12}: "
                  f"{got} (seq {ref})")
    print("Tat ca dung" if loi == 0 else f"{loi} truong hop sai")
    return 1 if loi else 0


if __name__ == "__main__":
    sys.exit(main())

"""Chay cac ban tich vo huong voi nhieu cau hinh, gop ket qua vao mot file CSV.

Cach chay (sau khi build):
    python bench/run_all.py                         # cau hinh mac dinh
    python bench/run_all.py --n 10000000 100000000 --reps 5 --out results/dot.csv

Moi cau hinh chay --reps lan (bo 1 lan chay nong may truoc), ghi tung lan
vao CSV theo dinh dang bench_io.h. Ban MPI/hybrid bi bo qua neu khong tim
thay mpiexec. Hien moi ho tro dot; matmul se them sau.
"""
import argparse
import os
import shutil
import subprocess
import sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
BIN = os.path.join(ROOT, "bin")
EXE = ".exe" if os.name == "nt" else ""
MSMPI_BIN = r"C:\Program Files\Microsoft MPI\Bin"


def exe(prog):
    return os.path.join(BIN, prog + EXE)


def find_mpiexec():
    path = shutil.which("mpiexec")
    if path is None and os.name == "nt":
        path = shutil.which("mpiexec", path=MSMPI_BIN)
    return path


def dot_configs(n, workers, mpiexec):
    """Tra ve danh sach (ten, lenh) cho mot kich thuoc n."""
    cfgs = [("seq", [exe("dot_seq"), str(n), "--csv"])]
    for p in workers:
        cfgs.append((f"omp p={p}", [exe("dot_omp"), str(n), str(p), "--csv"]))
    if mpiexec:
        for p in workers:
            cfgs.append((f"mpi np={p}", [mpiexec, "-n", str(p),
                                         exe("dot_mpi"), str(n), "--csv"]))
        # Giu tong so luong = max(workers), doi ti le rank x luong
        total = max(workers)
        for p in workers:
            if total % p == 0 and 1 < p < total:
                t = total // p
                cfgs.append((f"hybrid {p}x{t}",
                             [mpiexec, "-n", str(p), exe("dot_hybrid"),
                              str(n), str(t), "--csv"]))
    return cfgs


def run_csv(cmd):
    out = subprocess.run(cmd, capture_output=True, text=True, check=True)
    return out.stdout.strip()


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--n", type=int, nargs="+",
                    default=[1_000_000, 10_000_000, 100_000_000])
    ap.add_argument("--workers", type=int, nargs="+", default=[1, 2, 4, 8],
                    help="so luong (omp) / so rank (mpi)")
    ap.add_argument("--reps", type=int, default=5)
    ap.add_argument("--out", default=os.path.join(ROOT, "results", "dot.csv"))
    args = ap.parse_args()

    mpiexec = find_mpiexec()
    if mpiexec is None:
        print("Khong tim thay mpiexec, bo qua mpi/hybrid", file=sys.stderr)

    rows = [run_csv([exe("dot_seq"), "--header"])]
    for n in args.n:
        for name, cmd in dot_configs(n, args.workers, mpiexec):
            run_csv(cmd)  # chay nong may, khong ghi
            for r in range(args.reps):
                rows.append(run_csv(cmd))
            print(f"xong n={n} {name} ({args.reps} lan)", file=sys.stderr)

    os.makedirs(os.path.dirname(args.out), exist_ok=True)
    with open(args.out, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(rows) + "\n")
    print(f"Da ghi {len(rows) - 1} dong vao {args.out}", file=sys.stderr)
    return 0


if __name__ == "__main__":
    sys.exit(main())

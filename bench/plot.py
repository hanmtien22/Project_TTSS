"""Doc CSV do bench/run_all.py ghi ra, tong hop va ve bieu do.

Cach chay:
    python bench/plot.py results/dot.csv              # in bang tong hop
    python bench/plot.py results/dot.csv --out figs   # ghi bang ra figs/

Moi cau hinh (variant, n, ranks, threads) chay nhieu lan; lay trung vi de
it bi anh huong boi lan chay le. Speedup so voi compute_s cua seq cung n:
  speedup_comp = seq / compute_s
  speedup_comm = seq / (compute_s + comm_s)
"""
import argparse
import os
import sys

import pandas as pd

KEY = ["variant", "n", "ranks", "threads"]
TIMES = ["total_s", "init_s", "compute_s", "comm_s"]
ORDER = {"seq": 0, "omp": 1, "mpi": 2, "hybrid": 3}


def load(path):
    df = pd.read_csv(path)
    df["workers"] = df["ranks"] * df["threads"]  # tong so luong thuc thi
    return df


def summarize(df):
    """Trung vi theo tung cau hinh, kem speedup va so lan chay."""
    g = df.groupby(KEY + ["workers"], as_index=False)
    med = g[TIMES].median()
    med["reps"] = g.size()["size"].values
    seq = med[med["variant"] == "seq"].set_index("n")["compute_s"]
    # speedup_comp chi tinh phan tinh toan; speedup_comm tinh ca truyen
    # thong (Scatterv/Reduce) - con so nay moi cong bang khi so voi MPI.
    med["speedup_comp"] = med["n"].map(seq) / med["compute_s"]
    med["speedup_comm"] = med["n"].map(seq) / (med["compute_s"] + med["comm_s"])
    med["order"] = med["variant"].map(ORDER)
    med = med.sort_values(["n", "order", "ranks", "threads"])
    return med.drop(columns="order").reset_index(drop=True)


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("csv")
    ap.add_argument("--out", help="thu muc ghi bang tong hop (va bieu do)")
    args = ap.parse_args()

    summary = summarize(load(args.csv))
    with pd.option_context("display.width", 120, "display.max_rows", None):
        print(summary.to_string(index=False, float_format="%.4g"))

    if args.out:
        os.makedirs(args.out, exist_ok=True)
        path = os.path.join(args.out, "dot_summary.csv")
        summary.to_csv(path, index=False, float_format="%.6g")
        print(f"Da ghi {path}", file=sys.stderr)
    return 0


if __name__ == "__main__":
    sys.exit(main())

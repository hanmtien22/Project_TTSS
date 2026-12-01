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


# Mau theo thu tu co dinh (xanh duong, cam) - da kiem tra phan biet duoc voi
# nguoi mu mau. Chu va truc dung mau xam, khong dung mau cua duong.
SERIES = {"omp": "#257de0", "mpi": "#f47230"}
INK, INK2, GRID, AXIS = "#191919", "#666666", "#e7e7e7", "#c2c2c2"


def style(ax):
    ax.set_facecolor("white")
    ax.grid(True, color=GRID, linewidth=0.8)
    ax.set_axisbelow(True)
    for side in ("top", "right"):
        ax.spines[side].set_visible(False)
    for side in ("left", "bottom"):
        ax.spines[side].set_color(AXIS)
    ax.tick_params(colors=INK2, labelsize=9)
    ax.xaxis.label.set_color(INK2)
    ax.yaxis.label.set_color(INK2)


def plot_speedup(summary, n, path):
    """Speedup theo so luong/so rank tai mot n, hai panel: chi tinh toan
    va tinh ca truyen thong (cung truc y de so sanh)."""
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt

    d = summary[summary["n"] == n]
    fig, axes = plt.subplots(1, 2, figsize=(9, 3.8), sharey=True)
    panels = [("speedup_comp", "Chỉ phần tính toán"),
              ("speedup_comm", "Tính cả truyền thông")]
    xmax = int(d["workers"].max())
    for ax, (col, title) in zip(axes, panels):
        style(ax)
        ax.plot([1, xmax], [1, xmax], color=AXIS, linewidth=1.5,
                linestyle="--", zorder=1)
        ax.text(xmax, xmax, " lý tưởng", color=INK2, fontsize=8,
                va="center", ha="left")
        for v, color in SERIES.items():
            s = d[d["variant"] == v].sort_values("workers")
            if s.empty:
                continue
            ax.plot(s["workers"], s[col], color=color, linewidth=2,
                    marker="o", markersize=7, markeredgecolor="white",
                    markeredgewidth=1.5, label=v, zorder=3)
            # Nhan truc tiep o diem cuoi (ten + gia tri)
            last = s.iloc[-1]
            ax.annotate(f"{v} {last[col]:.2f}x",
                        (last["workers"], last[col]), xytext=(6, 0),
                        textcoords="offset points", va="center",
                        fontsize=9, color=INK)
        ax.set_title(title, color=INK, fontsize=10, loc="left")
        ax.set_xlabel("Số luồng (omp) / số rank (mpi)")
        ax.set_xticks(sorted(d["workers"].unique()))
        ax.set_xlim(0.5, xmax + 2.5)
    axes[0].set_ylabel("Speedup so với seq")
    axes[0].legend(frameon=False, fontsize=9, labelcolor=INK2, loc="upper left")
    fig.suptitle(f"Tích vô hướng, n = {n:,}", color=INK, fontsize=11,
                 x=0.06, ha="left")
    fig.tight_layout()
    fig.savefig(path, dpi=150, facecolor="white")
    plt.close(fig)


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
        n = int(summary["n"].max())  # n lon nhat: it nhieu do do nhat
        path = os.path.join(args.out, "dot_speedup.png")
        plot_speedup(summary, n, path)
        print(f"Da ghi {path}", file=sys.stderr)
    return 0


if __name__ == "__main__":
    sys.exit(main())

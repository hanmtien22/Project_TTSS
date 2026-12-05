"""Summarize A2 benchmark CSVs and generate the Chapter 3 tables and figures."""

import argparse
import csv
import math
from collections import defaultdict
from pathlib import Path
from statistics import mean, median, stdev

from run_matmul import configurations


SCENARIOS = ("s1", "s2", "partition", "s4")
TIMES = ("total_s", "init_s", "compute_s", "comm_s", "io_s")
NAMES = {"seq": "Tuần tự", "omp": "OpenMP", "mpi": "MPI", "hybrid": "Hybrid"}
COLORS = {"seq": "#667085", "omp": "#246db5", "mpi": "#ba6125", "hybrid": "#16836c"}


def summarize(path, scenario):
    groups = defaultdict(list)
    with path.open(encoding="utf-8-sig", newline="") as source:
        for row in csv.DictReader(source):
            key = (int(row["n"]), row["kernel"], row["variant"], int(row["ranks"]),
                   int(row["threads"]), row["partition"])
            groups[key].append(row)
    expected = tuple(configurations(scenario))
    if groups.keys() != set(expected):
        raise ValueError(f"{path}: configurations differ from {scenario}")

    summary = []
    for n, kernel, variant, ranks, threads, partition in expected:
        records = groups[n, kernel, variant, ranks, threads, partition]
        warmups = [row for row in records if row["rep"] == "0"]
        if warmups and (len(warmups) != 1
                        or not 0 <= float(warmups[0]["max_abs_error"]) < 1e-9 * n):
            raise ValueError(f"{path}: invalid verification run at n={n}/{kernel}/{variant}")
        records = [row for row in records if row["rep"] != "0"]
        reps = sorted(int(row["rep"]) for row in records)
        if len(reps) < 5 or reps != list(range(1, len(reps) + 1)):
            raise ValueError(f"{path}: missing or duplicate runs at n={n}/{kernel}/{variant}")
        grid = math.isqrt(ranks)
        mpi_block = (n + grid - 1) // grid
        block = {"seq": n, "omp": min(64, n), "mpi": mpi_block,
                 "hybrid": min(64, (mpi_block + threads - 1) // threads)}[variant]
        settings = {"padded_n": mpi_block * grid, "seed": 42, "tile": 64, "block": block}
        for column, value in settings.items():
            if any(int(row[column]) != value for row in records):
                raise ValueError(f"{path}: unexpected {column} at n={n}/{kernel}/{variant}")
        medians = {}
        for column in TIMES:
            values = [float(row[column]) for row in records]
            if any(not math.isfinite(value) or value < 0 for value in values):
                raise ValueError(f"{path}: invalid {column} at n={n}/{kernel}/{variant}")
            medians[f"median_{column}"] = median(values)
        totals = [float(row["total_s"]) for row in records]
        if min(totals) <= 0:
            raise ValueError(f"{path}: total_s must be positive")
        summary.append({
            "scenario": scenario, "n": n, "kernel": kernel, "variant": variant,
            "ranks": ranks, "threads": threads, "partition": partition,
            **settings, "reps": len(records), **medians,
            "mean_total_s": mean(totals), "stdev_total_s": stdev(totals),
            "gflops_total": 2 * n ** 3 / (1e9 * medians["median_total_s"]),
        })

    seq_naive = {row["n"]: row["median_total_s"] for row in summary
                 if row["variant"] == "seq" and row["kernel"] == "naive"}
    for row in summary:
        n = row["n"]
        seq = [s["median_total_s"] for s in summary if s["variant"] == "seq" and s["n"] == n]
        total = row["median_total_s"]
        workers = row["ranks"] * row["threads"]
        comparisons = (("naive", seq_naive.get(n)), ("best", min(seq, default=None)))
        for baseline, reference in comparisons:
            row[f"speedup_{baseline}"] = reference / total if reference else None
            row[f"efficiency_{baseline}"] = reference / (total * workers) if reference else None
    return summary


def label(row):
    variant = row["variant"]
    if variant == "seq":
        return NAMES[variant]
    if variant == "omp":
        return f'OpenMP {row["threads"]}'
    if variant == "mpi":
        return f'MPI {row["ranks"]}'
    return f'Hybrid {row["ranks"]}×{row["threads"]}'


def latex_table(out, name, heading, rows):
    header = " & ".join(heading) + r" \\"
    body = [" & ".join(str(value) for value in row) + r" \\" for row in rows]
    lines = [r"\begin{tabular}{ll" + "r" * (len(heading) - 2) + "}",
             r"\toprule", header, r"\midrule", *body, r"\bottomrule", r"\end{tabular}"]
    (out / f"{name}.tex").write_text("\n".join(lines) + "\n", encoding="utf-8", newline="\n")


def write_tables(out, summaries):
    for scenario in SCENARIOS:
        rows = summaries[scenario]
        if scenario == "partition":
            columns = ["$n$", "Phân hoạch", "Median (ms)", "TB (ms)", "ĐLC (ms)"]
            values = [(r["n"], r["partition"], f'{1e3 * r["median_total_s"]:.2f}',
                       f'{1e3 * r["mean_total_s"]:.2f}', f'{1e3 * r["stdev_total_s"]:.2f}')
                      for r in rows]
        elif scenario == "s4":
            columns = ["$n$", "Cấu hình", "Kernel", "Median (s)", "TB (s)",
                       "ĐLC (s)", "GFLOP/s",
                       r"$S_{\mathrm{naive}}$", r"$S_{\mathrm{best}}$"]
            values = [(r["n"], label(r), r["kernel"].replace("_", r"\_"),
                       f'{r["median_total_s"]:.3f}', f'{r["mean_total_s"]:.3f}',
                       f'{r["stdev_total_s"]:.3f}', f'{r["gflops_total"]:.2f}',
                       f'{r["speedup_naive"]:.2f}', f'{r["speedup_best"]:.2f}') for r in rows]
        else:
            columns = ["$n$", "Cấu hình", "Median (s)", "TB (s)", "ĐLC (s)", "$S$", "$E$"]
            values = [(r["n"], label(r), f'{r["median_total_s"]:.4f}',
                       f'{r["mean_total_s"]:.4f}', f'{r["stdev_total_s"]:.4f}',
                       f'{r["speedup_naive"]:.2f}', f'{r["efficiency_naive"]:.2f}') for r in rows]
        latex_table(out, f"matmul_{scenario}", columns, values)


def write_figures(plt, out, summaries):
    def save(figure, name, axes):
        for axis in axes:
            axis.grid(axis="y", color="#e2e6ea")
            axis.set_axisbelow(True)
            for side in ("top", "right"):
                axis.spines[side].set_visible(False)
        figure.savefig(out / f"matmul_{name}.png", dpi=180, facecolor="white")
        plt.close(figure)

    figure, axes = plt.subplots(1, 2, figsize=(9, 3.4), layout="constrained")
    s1 = summaries["s1"]
    for variant, color in COLORS.items():
        rows = [r for r in s1 if r["variant"] == variant]
        ns = [r["n"] for r in rows]
        for axis, column in zip(axes, ("median_total_s", "speedup_naive")):
            axis.plot(ns, [r[column] for r in rows], "o-", label=label(rows[0]), color=color)
            axis.set_xscale("log", base=2)
            axis.set_xticks(ns, labels=ns)
            axis.set_xlabel("Kích thước n")
    axes[0].set_yscale("log")
    axes[0].set_ylabel("Trung vị thời gian tổng (s)")
    axes[1].set_ylabel("Speedup so với tuần tự (lần)")
    axes[1].legend(frameon=False, loc="upper left")
    save(figure, "s1", axes)

    figure, axes = plt.subplots(1, 2, figsize=(9, 3.4), layout="constrained")
    for axis, column, ylabel in zip(axes, ("speedup_naive", "efficiency_naive"),
                                     ("Speedup (lần)", "Hiệu suất song song")):
        for variant in ("omp", "mpi"):
            rows = [r for r in summaries["s2"] if r["variant"] == variant]
            axis.plot([r["ranks"] * r["threads"] for r in rows], [r[column] for r in rows],
                      "o-", label=NAMES[variant], color=COLORS[variant])
        axis.set_xticks([1, 2, 4, 8])
        axis.set_xlabel("Số luồng OpenMP hoặc số rank MPI")
        axis.set_ylabel(ylabel)
    axes[0].legend(frameon=False)
    save(figure, "s2", axes)

    figure, axis = plt.subplots(figsize=(6.8, 3.4), layout="constrained")
    rows = summaries["partition"]
    sizes = sorted({r["n"] for r in rows})
    for partition, marker, color in (("rows", "o-", "#246db5"),
                                     ("blocks", "s--", "#16836c")):
        times = [r["median_total_s"] * 1e3 for r in rows if r["partition"] == partition]
        axis.plot(range(len(sizes)), times, marker, color=color, label=partition)
    axis.set_yscale("log")
    axis.set_xticks(range(len(sizes)), labels=sizes)
    axis.set_xlabel("Kích thước n")
    axis.set_ylabel("Trung vị thời gian tổng (ms)")
    axis.legend(frameon=False)
    save(figure, "partition", (axis,))

    figure, axes = plt.subplots(1, 3, figsize=(11, 3.4), sharey=True, layout="constrained")
    complete = summaries["s4"]
    for axis, n in zip(axes, sorted({r["n"] for r in complete})):
        for kernel, offset, color in (("naive", -0.18, "#667085"),
                                      ("tiled_simd", 0.18, "#16836c")):
            rows = [r for r in complete if r["n"] == n and r["kernel"] == kernel]
            axis.bar([i + offset for i in range(len(rows))], [r["gflops_total"] for r in rows],
                     width=0.34, color=color, label=kernel)
        axis.set_title(f"n = {n}")
        axis.set_xticks(range(len(rows)), labels=[label(r) for r in rows], rotation=20)
    axes[0].set_ylabel("GFLOP/s theo thời gian tổng")
    axes[-1].legend(frameon=False)
    save(figure, "s4", axes)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--data-dir", type=Path, default=Path("results"))
    parser.add_argument("--s4-file", type=Path, help="use an alternative S4 measurement")
    parser.add_argument("--out", type=Path, default=Path("report/generated"))
    args = parser.parse_args()

    try:
        sources = {s: args.data_dir / f"matmul_{s}.csv" for s in SCENARIOS}
        if args.s4_file:
            sources["s4"] = args.s4_file
        summaries = {s: summarize(path, s) for s, path in sources.items()}
    except (OSError, ValueError, KeyError) as exc:
        parser.exit(1, f"{exc}\n")
    import matplotlib
    matplotlib.use("Agg")
    from matplotlib import pyplot as plt

    args.out.mkdir(parents=True, exist_ok=True)
    rows = [r for group in summaries.values() for r in group]
    with (args.out / "matmul_summary.csv").open("w", encoding="utf-8", newline="") as output:
        writer = csv.DictWriter(output, fieldnames=list(rows[0]), lineterminator="\n")
        writer.writeheader()
        writer.writerows(rows)
    write_tables(args.out, summaries)
    write_figures(plt, args.out, summaries)
    print(f"{len(rows)} configurations summarized in {args.out}")


if __name__ == "__main__":
    main()

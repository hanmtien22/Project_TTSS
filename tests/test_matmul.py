import argparse
import csv
import io
import math
import os
from pathlib import Path
import subprocess


HERE = Path(__file__).resolve().parent
SAMPLE = HERE / "data" / "matmul_2x2.txt"
EXPECTED = [19.0, 22.0, 43.0, 50.0]


def require(condition, message):
    if not condition:
        raise RuntimeError(message)


def run(args, variant, options=(), ranks=1, error=None):
    exe = f"matmul_{variant}" + (".exe" if os.name == "nt" else "")
    binary = args.bin_dir.resolve() / exe
    command = [str(binary), *options]
    if variant in ("mpi", "hybrid"):
        command = [args.mpiexec, *args.mpiexec_arg, "-n", str(ranks), *command]
    result = subprocess.run(command, capture_output=True, text=True, timeout=args.timeout)
    context = f"{subprocess.list2cmdline(command)}\n{result.stdout}{result.stderr}"
    if error is not None:
        require(result.returncode != 0 and error in result.stderr, context)
        return None, None

    require(result.returncode == 0, context)
    rows = list(csv.reader(io.StringIO(result.stdout)))
    require(len(rows) == 1 and len(rows[0]) == len(args.fields), context)
    record = dict(zip(args.fields, rows[0]))
    require(record["variant"] == variant and int(record["ranks"]) == ranks, context)
    values = [float(value) for line in result.stderr.splitlines() if line.startswith("C:")
              for value in line[2:].split()]
    return record, values


def check(actual, expected, n, label):
    require(len(actual) == n * n == len(expected), f"{label}: wrong matrix size")
    require(all(map(math.isfinite, actual)), f"{label}: non-finite output")
    maximum = max(abs(left - right) for left, right in zip(actual, expected))
    require(maximum < 1e-9 * n, f"{label}: max_abs_error={maximum}")


def test_local(args, kernel):
    flags = ["--kernel", kernel, "--tile", "3", "--verify", "--print"]
    record, actual = run(args, "seq", [*flags, "--input", str(SAMPLE)])
    check(actual, EXPECTED, 2, f"seq/{kernel}/sample")
    require(float(record["checksum"]) == 134, "sample checksum differs")

    sample_flags = [*flags, "--input", str(SAMPLE), "--threads", "4", "--block", "1"]
    for mode in ("rows", "blocks"):
        _, actual = run(args, "omp", [*sample_flags, "--partition", mode])
        check(actual, EXPECTED, 2, f"omp/{kernel}/{mode}/sample")

    for n in (1, 5, 17):
        data = [*flags, "--n", str(n), "--seed", "123"]
        _, expected = run(args, "seq", [*data, "--kernel", "naive"])
        _, actual = run(args, "seq", data)
        check(actual, expected, n, f"seq/{kernel}/n={n}")
        for mode in ("rows", "blocks"):
            for count in (1, 2, 4):
                label = f"omp/{kernel}/{mode}/n={n}/threads={count}"
                record, actual = run(args, "omp", [*data, "--partition", mode, "--block", "4",
                                                   "--threads", str(count)])
                require(int(record["threads"]) == count, f"{label}: wrong team size")
                require(record["partition"] == mode, f"{label}: wrong partition")
                check(actual, expected, n, label)


def test_mpi(args, kernel):
    flags = ["--kernel", kernel, "--tile", "3", "--verify", "--print"]
    for n, ranks in ((1, 4), (5, 1), (5, 4), (5, 9), (17, 9)):
        data = [*flags, "--n", str(n), "--seed", "123"]
        _, expected = run(args, "seq", [*data, "--kernel", "naive"])
        q = math.isqrt(ranks)
        padded = ((n + q - 1) // q) * q
        variants = [("mpi", 1, [])]
        if ranks == 4:
            variants.extend(("hybrid", threads, ["--threads", str(threads), "--block", "2"])
                            for threads in (1, 2, 2))
        for variant, threads, options in variants:
            label = f"{variant}/{kernel}/n={n}/ranks={ranks}/threads={threads}"
            record, actual = run(args, variant, [*data, *options], ranks=ranks)
            require(int(record["padded_n"]) == padded, f"{label}: wrong padding")
            require(int(record["threads"]) == threads, f"{label}: wrong team size")
            check(actual, expected, n, label)


def main():
    parser = argparse.ArgumentParser(description="Validate A2 executables against sequential naive.")
    parser.add_argument("--bin-dir", type=Path, default=Path("build"))
    parser.add_argument("--mpi", action="store_true", help="also require MPI and Hybrid tests")
    parser.add_argument("--mpiexec", default="mpiexec")
    parser.add_argument("--mpiexec-arg", action="append", default=[])
    parser.add_argument("--large", action="store_true", help="also test the n=1000 MPI cases")
    parser.add_argument("--kernels", nargs="+", default=["naive"],
                        choices=["naive", "tiled", "simd", "tiled_simd"])
    parser.add_argument("--timeout", type=float, default=60)
    args = parser.parse_args()
    if args.large and not args.mpi:
        parser.error("--large requires --mpi")
    exe = "matmul_seq.exe" if os.name == "nt" else "matmul_seq"
    header = subprocess.check_output([str(args.bin_dir.resolve() / exe), "--header"],
                                     text=True, timeout=args.timeout)
    args.fields = next(csv.reader(io.StringIO(header)))
    for kernel in args.kernels:
        test_local(args, kernel)
        if args.mpi:
            test_mpi(args, kernel)
    run(args, "seq", ["--n"], error="missing value for --n")
    run(args, "omp", ["--threads", "0"], error="invalid value for --threads")
    run(args, "seq", ["--n", "3", "--input", str(SAMPLE)], error="does not match")
    if args.mpi:
        for variant in ("mpi", "hybrid"):
            run(args, variant, ["--n", "5"], ranks=2, error="square rank count")
        run(args, "mpi", ["--input", str(HERE / "missing_input.txt")], ranks=4,
            error="cannot read matrix size")
    if args.large:
        for ranks in (4, 9):
            run(args, "mpi", ["--n", "1000", "--verify"], ranks=ranks)
    variants = "seq, omp, mpi, hybrid" if args.mpi else "seq, omp"
    print(f"OK: {variants} ({', '.join(args.kernels)})")


if __name__ == "__main__":
    main()

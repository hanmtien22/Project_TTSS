"""Measure the A2 configurations and save one verified CSV row per run."""

import argparse
import csv
import math
import os
import shlex
import subprocess
import tempfile
from pathlib import Path


STANDARD = (("seq", 1, 1, "none"), ("omp", 1, 4, "rows"),
            ("mpi", 4, 1, "none"), ("hybrid", 4, 2, "blocks"))


def configurations(scenario):
    if scenario == "s1":
        sizes, kernels, variants = (256, 512, 1024, 2048), ("naive",), STANDARD
    elif scenario == "s2":
        sizes, kernels = (1024,), ("naive",)
        variants = (STANDARD[0], *(("omp", 1, t, "rows") for t in (1, 2, 4, 8)),
                    STANDARD[2])
    elif scenario == "partition":
        sizes, kernels = (256, 512, 1024), ("naive",)
        variants = (STANDARD[1], ("omp", 1, 4, "blocks"))
    else:
        sizes, kernels, variants = (512, 1024, 2048), ("naive", "tiled_simd"), STANDARD
    for n in sizes:
        for kernel in kernels:
            for variant, ranks, threads, partition in variants:
                yield n, kernel, variant, ranks, threads, partition


def measure(args, writer):
    suffix = ".exe" if os.name == "nt" else ""
    bin_dir = args.bin_dir.resolve()
    header = [str(bin_dir / f"matmul_seq{suffix}"), "--header"]
    header_result = subprocess.run(
        header, check=True, capture_output=True, text=True, timeout=args.timeout
    )
    (columns,) = csv.reader(header_result.stdout.splitlines())
    writer.writerow(["rep", *columns])

    for n, kernel, variant, ranks, threads, partition in configurations(args.scenario):
        command = [str(bin_dir / f"matmul_{variant}{suffix}"),
                   "--n", str(n), "--kernel", kernel, "--seed", "42",
                   "--tile", "64"]
        if variant in ("omp", "hybrid"):
            command += ["--threads", str(threads), "--block", "64"]
        if variant == "omp":
            command += ["--partition", partition]
        if variant in ("mpi", "hybrid"):
            command = [args.mpiexec, "-n", str(ranks), *command]

        expected = {
            "n": str(n), "kernel": kernel, "variant": variant, "ranks": str(ranks),
            "threads": str(threads), "partition": partition, "seed": "42", "tile": "64",
        }
        # rep=0 checks and warms up the configuration without saving a measurement.
        reference_checksum = None
        for rep in range(args.reps + 1):
            verify = rep == 0 or not args.verify_once
            run_command = [*command, "--verify"] if verify else command
            try:
                run = subprocess.run(
                    run_command, check=True, capture_output=True, text=True, timeout=args.timeout
                )
                (row,) = csv.reader(run.stdout.splitlines())
                record = dict(zip(columns, row, strict=True))
                if any(record[key] != value for key, value in expected.items()):
                    raise ValueError(f"configuration differs from requested: {record}")
                total = float(record["total_s"])
                checksum = float(record["checksum"])
                if not (math.isfinite(total) and total > 0 and math.isfinite(checksum)):
                    raise ValueError(f"invalid measurement: {record}")
                if verify and not 0 <= float(record["max_abs_error"]) < 1e-9 * n:
                    raise ValueError(f"verification failed: {record}")
                if rep == 0:
                    reference_checksum = checksum
                elif not math.isclose(checksum, reference_checksum, rel_tol=1e-12, abs_tol=1e-12):
                    raise ValueError(f"checksum differs from verified warm-up: {record}")
            except (OSError, ValueError, KeyError, subprocess.SubprocessError) as exc:
                detail = getattr(exc, "stderr", None) or str(exc)
                raise RuntimeError(f"{shlex.join(run_command)} (rep {rep}): {detail}") from exc
            if rep or args.verify_once:
                writer.writerow([rep, *row])
        print(f"n={n} {kernel}/{variant} {ranks}x{threads} {partition}: "
              f"{args.reps} runs", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("scenario", choices=("s1", "s2", "partition", "s4"))
    parser.add_argument("--bin-dir", type=Path, default=Path("build"))
    parser.add_argument("--mpiexec", default="mpiexec")
    parser.add_argument("--reps", type=int, default=5)
    parser.add_argument("--timeout", type=float, default=180)
    parser.add_argument("--verify-once", action="store_true",
                        help="save the verified warm-up (rep=0) and check each timed checksum")
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    if args.reps < 5 or args.timeout <= 0:
        parser.error("use at least 5 runs and a positive timeout")
    if args.out.exists():
        parser.error(f"{args.out} already exists; choose a new output path")
    args.out.parent.mkdir(parents=True, exist_ok=True)

    # A timed-out or failed run must never leave an apparently complete dataset.
    temporary = None
    try:
        with tempfile.NamedTemporaryFile(mode="w", encoding="utf-8", newline="",
                                         dir=args.out.parent, delete=False) as stream:
            temporary = Path(stream.name)
            measure(args, csv.writer(stream, lineterminator="\n"))
        temporary.rename(args.out)
    except (OSError, RuntimeError, ValueError, subprocess.SubprocessError) as exc:
        parser.exit(1, f"{exc}\n")
    finally:
        if temporary is not None:
            temporary.unlink(missing_ok=True)


if __name__ == "__main__":
    main()

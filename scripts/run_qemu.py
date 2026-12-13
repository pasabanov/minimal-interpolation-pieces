#!/usr/bin/env python3
"""Build the C benchmark for RISC-V Linux, run it with qemu-riscv64, save text results."""

from __future__ import annotations

import argparse
import shlex
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PIECES = ROOT / "src" / "pieces"
BENCH = ROOT / "src" / "bench.c"


def run(command: list[str], *, capture: bool = False) -> str:
	print("+", shlex.join(command), flush=True)
	result = subprocess.run(
		command,
		cwd=ROOT,
		check=True,
		text=True,
		stdout=subprocess.PIPE if capture else None,
		stderr=subprocess.STDOUT if capture else None,
	)
	return result.stdout if capture else ""


def main() -> int:
	parser = argparse.ArgumentParser(description=__doc__)
	parser.add_argument("--compilers", nargs="+", choices=["gcc", "clang"], default=["gcc", "clang"])
	parser.add_argument("--opt", nargs="+", choices=["O0", "O2", "O3"], default=["O2", "O3"])
	parser.add_argument("--gcc", default="riscv64-linux-gnu-gcc")
	parser.add_argument("--clang", default="clang")
	parser.add_argument("--qemu", default="qemu-riscv64")
	parser.add_argument("--sysroot", type=Path, default=Path("/usr/riscv64-linux-gnu"))
	parser.add_argument("--march", default="rv64imafdcbv")
	parser.add_argument("--mabi", default="lp64d")
	parser.add_argument("--iterations", type=int, default=100000)
	parser.add_argument("--repeats", type=int, default=5,
						help="number of separate benchmark process runs per configuration")
	parser.add_argument("--gcc-flags", default="")
	parser.add_argument("--clang-flags", default="",
						help="extra Clang flags; defaults include Linux target, sysroot and GCC toolchain")
	parser.add_argument("--output", type=Path, default=ROOT / "build-qemu")
	parser.add_argument("--results", type=Path, default=ROOT / "results-qemu")
	args = parser.parse_args()

	if args.iterations < 1 or args.repeats < 1:
		parser.error("--iterations and --repeats must be positive")

	qemu = shutil.which(args.qemu)
	if qemu is None:
		parser.error(f"QEMU executable not found: {args.qemu}")
	if not args.sysroot.is_dir():
		parser.error(f"sysroot directory not found: {args.sysroot}")

	pieces = sorted(PIECES.glob("*.c"))
	rvv_pieces = sorted((PIECES / "rvv").glob("*.c"))
	use_rvv = "v" in args.march.lower()
	if use_rvv and not rvv_pieces:
		parser.error("RVV requested by --march, but no RVV source files were found")
	result_files: list[Path] = []
	args.output.mkdir(parents=True, exist_ok=True)
	args.results.mkdir(parents=True, exist_ok=True)

	for compiler_name in args.compilers:
		compiler_name_path = args.gcc if compiler_name == "gcc" else args.clang
		compiler = shutil.which(compiler_name_path)
		if compiler is None:
			parser.error(f"{compiler_name} compiler not found: {compiler_name_path}")

		for opt in args.opt:
			build_dir = args.output / compiler_name / opt
			build_dir.mkdir(parents=True, exist_ok=True)
			flags = [f"-{opt}", f"-march={args.march}", f"-mabi={args.mabi}", "-fno-lto"]
			if compiler_name == "clang":
				clang_flags = args.clang_flags.strip()
				if not clang_flags:
					clang_flags = "--target=riscv64-linux-gnu"
				flags += shlex.split(clang_flags)
			else:
				flags += shlex.split(args.gcc_flags)

			objects = []
			for source in pieces + (rvv_pieces if use_rvv else []):
				obj = build_dir / f"{source.stem}.o"
				run([compiler, "-std=c11", *flags, "-c", str(source), "-o", str(obj)])
				objects.append(str(obj))

			bench_obj = build_dir / "bench.o"
			run([compiler, "-std=c11", *flags, "-Isrc", "-c", str(BENCH), "-o", str(bench_obj)])
			executable = build_dir / "bench"
			run([compiler, *objects, str(bench_obj), *flags, "-lm", "-o", str(executable)])

			result_file = args.results / f"{compiler_name}-{args.march}-{opt}.txt"
			result_files.append(result_file)
			with result_file.open("w", encoding="utf-8") as output:
				output.write(f"compiler={compiler_name_path}\noptimization={opt}\n")
				output.write(f"march={args.march}\nmabi={args.mabi}\n")
				output.write(f"iterations={args.iterations}\nprocess_repeats={args.repeats}\n")
				output.write(f"qemu={args.qemu}\nsysroot={args.sysroot}\n\n")
				for repeat in range(1, args.repeats + 1):
					output.write(f"===== RUN {repeat}/{args.repeats} =====\n")
					text = run([qemu, "-L", str(args.sysroot), str(executable), str(args.iterations)], capture=True)
					output.write(text)
					if not text.endswith("\n"):
						output.write("\n")
			print(f"Saved: {result_file}")

	aggregate = args.results / "all-results.txt"
	with aggregate.open("w", encoding="utf-8") as output:
		for result_file in result_files:
			output.write(result_file.read_text(encoding="utf-8"))
			output.write("\n" + "=" * 72 + "\n\n")
	print(f"\nExecutables: {args.output}")
	print(f"Text results: {args.results}")
	print(f"Combined results: {aggregate}")
	return 0


if __name__ == "__main__":
	try:
		raise SystemExit(main())
	except subprocess.CalledProcessError as exc:
		print(f"command failed ({exc.returncode}): {shlex.join(exc.cmd)}", file=sys.stderr)
		raise SystemExit(exc.returncode)
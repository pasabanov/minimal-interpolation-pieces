#!/usr/bin/env python3
"""Compile RISC-V C kernels independently and save assembly and symbol information."""

from __future__ import annotations

import argparse
import json
import shlex
import shutil
import subprocess
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
PIECES = ROOT / "src" / "pieces"
BENCH = ROOT / "src" / "bench.c"

DEFAULT_FLAGS = [
	"-std=c11",
	"-ffreestanding",
	"-fno-stack-protector",
	"-fno-asynchronous-unwind-tables",
	"-fno-unwind-tables",
	"-fno-ident",
	"-fno-pic",
	"-fno-pie",
	"-fno-lto",
]


def run(command: list[str], *, capture: bool = False) -> subprocess.CompletedProcess[str]:
	print("+", shlex.join(command), flush=True)

	return subprocess.run(
		command,
		cwd=ROOT,
		check=True,
		text=True,
		stdout=subprocess.PIPE if capture else None,
		stderr=subprocess.STDOUT if capture else None,
	)


def main() -> int:
	parser = argparse.ArgumentParser(description=__doc__)

	parser.add_argument(
		"--compilers",
		nargs="+",
		choices=["gcc", "clang"],
		default=["gcc", "clang"],
	)

	parser.add_argument(
		"--opt",
		nargs="+",
		choices=["O0", "O2", "O3"],
		default=["O0", "O2", "O3"],
	)

	parser.add_argument("--gcc", default="riscv64-linux-gnu-gcc")
	parser.add_argument("--clang", default="clang")

	parser.add_argument("--objdump", default="riscv64-linux-gnu-objdump")
	parser.add_argument("--nm", default="riscv64-linux-gnu-nm")

	parser.add_argument("--qemu", default="qemu-riscv64")
	parser.add_argument(
		"--sysroot",
		type=Path,
		default=Path("/usr/riscv64-linux-gnu"),
	)

	parser.add_argument("--march", default="rv64imafdcbv")
	parser.add_argument("--mabi", default="lp64d")

	parser.add_argument("--target-flags", default="")
	parser.add_argument("--gcc-flags", default="")
	parser.add_argument("--clang-flags", default="")
	parser.add_argument("--include-flags", default="")

	parser.add_argument(
		"--output",
		type=Path,
		default=ROOT / "build-analysis",
	)

	parser.add_argument(
		"--no-bench",
		action="store_true",
		help="Do not build the benchmark executable",
	)

	parser.add_argument(
		"--run-bench",
		action="store_true",
		help="Run benchmark executables using QEMU",
	)

	parser.add_argument("--iterations", type=int, default=100000)

	args = parser.parse_args()

	if args.iterations < 1:
		parser.error("--iterations must be positive")

	if not args.sysroot.is_dir():
		parser.error(f"sysroot directory not found: {args.sysroot}")

	pieces = sorted(PIECES.glob("*.c"))

	rvv_pieces = sorted((PIECES / "rvv").glob("*.c"))

	if not pieces:
		parser.error(f"no C pieces found in {PIECES}")

	use_rvv = "v" in args.march.lower()

	if use_rvv and not rvv_pieces:
		parser.error("RVV requested by --march, but no RVV source files were found")

	sources = pieces + (rvv_pieces if use_rvv else [])

	compiler_paths = {
		"gcc": args.gcc,
		"clang": args.clang,
	}

	compiler_flags = {
		"gcc": shlex.split(args.gcc_flags),
		"clang": shlex.split(args.clang_flags),
	}

	if not compiler_flags["clang"]:
		compiler_flags["clang"] = [
			"--target=riscv64-linux-gnu",
			f"--sysroot={args.sysroot}",
		]

	common_flags = (
		shlex.split(args.target_flags)
		+ shlex.split(args.include_flags)
	)

	objdump = shutil.which(args.objdump)
	nm = shutil.which(args.nm)

	if objdump is None:
		parser.error(f"objdump not found: {args.objdump}")

	if nm is None:
		parser.error(f"nm not found: {args.nm}")

	qemu = None

	if args.run_bench:
		qemu = shutil.which(args.qemu)

		if qemu is None:
			parser.error(f"QEMU executable not found: {args.qemu}")

	gcc_linker = shutil.which(args.gcc)

	if gcc_linker is None:
		parser.error(f"RISC-V GCC linker not found: {args.gcc}")

	args.output.mkdir(parents=True, exist_ok=True)

	report: dict[str, object] = {
		"architecture": "riscv64",
		"march": args.march,
		"mabi": args.mabi,
		"sysroot": str(args.sysroot),
		"pieces": [p.stem for p in sources],
		"builds": [],
	}

	for compiler_name in args.compilers:
		compiler_path = compiler_paths[compiler_name]
		compiler = shutil.which(compiler_path)

		if compiler is None:
			parser.error(f"{compiler_name} compiler not found: {compiler_path}")

		for opt in args.opt:
			out_dir = args.output / compiler_name / opt
			out_dir.mkdir(parents=True, exist_ok=True)

			flags = (
				DEFAULT_FLAGS
				+ [f"-{opt}", f"-march={args.march}", f"-mabi={args.mabi}"]
				+ common_flags
				+ compiler_flags[compiler_name]
			)

			print(f"\n=== {compiler_name} / RISC-V / {opt} ===")

			for source in sources:
				stem = source.stem

				obj = out_dir / f"{stem}.o"
				asm = out_dir / f"{stem}.s"
				disasm = out_dir / f"{stem}.objdump.txt"
				symbols = out_dir / f"{stem}.symbols.txt"

				# Generate compiler assembly.
				run([
					compiler,
					*flags,
					"-S",
					str(source),
					"-o",
					str(asm),
				])

				# Generate an independent RISC-V object file.
				run([
					compiler,
					*flags,
					"-c",
					str(source),
					"-o",
					str(obj),
				])

				# Disassemble the actual object file.
				disassembly = run([
					objdump,
					"-d",
					f"--disassemble=piece_{stem}",
					str(obj),
				], capture=True)

				disasm.write_text(
					disassembly.stdout,
					encoding="utf-8",
				)

				# Extract all defined symbols.
				symbol_table = run([
					nm,
					"--defined-only",
					str(obj),
				], capture=True)

				symbols.write_text(
					symbol_table.stdout,
					encoding="utf-8",
				)

				defined = [
					line.split()[-1]
					for line in symbol_table.stdout.splitlines()
					if line.split()
				]

				# Verify global symbol definitions.
				global_symbols = run([
					nm,
					"-g",
					"--defined-only",
					str(obj),
				], capture=True)

				global_defined = [
					line.split()[-1]
					for line in global_symbols.stdout.splitlines()
					if line.split()
				]

				if global_defined != [f"piece_{stem}"]:
					print(
						f"[warning] {obj.name}: "
						f"expected one global definition, "
						f"found {global_defined}"
					)

				report["builds"].append({
					"architecture": "riscv64",
					"compiler": compiler_name,
					"compiler_path": compiler,
					"optimization": opt,
					"piece": stem,
					"object": str(obj.relative_to(args.output)),
					"source_assembly": str(asm.relative_to(args.output)),
					"object_disassembly": str(disasm.relative_to(args.output)),
					"defined_symbols": defined,
					"global_defined_symbols": global_defined,
					"flags": flags,
				})

			if args.no_bench:
				continue

			# Compile benchmark separately.
			bench_obj = out_dir / "bench.o"
			executable = out_dir / "bench"

			bench_flags = [
				"-std=c11",
				f"-{opt}",
				f"-march={args.march}",
				f"-mabi={args.mabi}",
				"-fno-pic",
				"-fno-pie",
				"-fno-lto",
				*common_flags,
				*compiler_flags[compiler_name],
			]

			run([
				compiler,
				*bench_flags,
				"-Isrc",
				"-c",
				str(BENCH),
				"-o",
				str(bench_obj),
			])

			objects = [
				str(out_dir / f"{source.stem}.o")
				for source in sources
			]

			# Always use the RISC-V GCC driver for linking.
			# This avoids Clang's GCC runtime discovery problems.
			run([
				gcc_linker,
				*objects,
				str(bench_obj),
				f"-march={args.march}",
				f"-mabi={args.mabi}",
				"-no-pie",
				"-fno-lto",
				"-lm",
				"-o",
				str(executable),
			])

			if args.run_bench:
				run([
					qemu,
					"-L",
					str(args.sysroot),
					str(executable),
					str(args.iterations),
				])

	(args.output / "report.json").write_text(
		json.dumps(report, ensure_ascii=False, indent=2),
		encoding="utf-8",
	)

	print(f"\nAnalysis files: {args.output}")
	print(f"Architecture: RISC-V ({args.march}, {args.mabi})")

	return 0


if __name__ == "__main__":
	try:
		raise SystemExit(main())
	except subprocess.CalledProcessError as exc:
		print(
			f"command failed ({exc.returncode}): "
			f"{shlex.join(exc.cmd)}",
			file=sys.stderr,
		)
		raise SystemExit(exc.returncode)
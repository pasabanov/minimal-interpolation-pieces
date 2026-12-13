#!/usr/bin/env python3

import argparse
import json
import sys
import urllib.request
import webbrowser
from pathlib import Path


API = "https://godbolt.org/api"


def request_json(url, data=None):
	req = urllib.request.Request(
		url,
		data=json.dumps(data).encode() if data is not None else None,
		headers={"Content-Type": "application/json"}
	)

	with urllib.request.urlopen(req, timeout=30) as response:
		return json.loads(response.read())


def list_compilers():
	compilers = request_json(f"{API}/compilers/c")

	for compiler in compilers:
		print(
			f"{compiler['id']:24} "
			f"{compiler.get('name', '')}"
		)


def create_link(source, compiler, options):
	state = {
		"sessions": [{
			"id": 1,
			"language": "c",
			"source": source,
			"compilers": [{
				"id": compiler,
				"options": options,
				"filters": {
					"binary": False,
					"binaryObject": False,
					"commentOnly": False,
					"demangle": True,
					"directives": False,
					"execute": False,
					"intel": True,
					"labels": True,
					"libraryCode": False,
					"trim": True
				}
			}]
		}]
	}

	result = request_json(
		f"{API}/shortener",
		state
	)

	return result["url"]


def main():
	parser = argparse.ArgumentParser(
		description="Open a C piece in Compiler Explorer"
	)

	parser.add_argument(
		"piece",
		nargs="?",
		help="Piece name or path to .c file"
	)

	parser.add_argument(
		"-c", "--compiler",
		help="Compiler Explorer compiler ID"
	)

	parser.add_argument(
		"-O", "--optimization",
		default="-O2",
		help="Optimization flags (default: -O2)"
	)

	parser.add_argument(
		"-f", "--flags",
		default="",
		help="Additional compiler flags"
	)

	parser.add_argument(
		"--list-compilers",
		action="store_true",
		help="List available C compilers"
	)

	args = parser.parse_args()

	if args.list_compilers:
		list_compilers()
		return

	if not args.piece or not args.compiler:
		parser.error("piece and --compiler are required")

	path = Path(args.piece)

	if not path.exists():
		path = Path("src/pieces") / f"{args.piece}.c"

	if not path.is_file():
		parser.error(f"File not found: {path}")

	source = path.read_text(encoding="utf-8")

	options = f"{args.optimization} {args.flags}".strip()

	url = create_link(
		source,
		args.compiler,
		options
	)

	print(f"Godbolt: {url}")

	webbrowser.open(url)


if __name__ == "__main__":
	try:
		main()
	except Exception as error:
		print(f"Error: {error}", file=sys.stderr)
		sys.exit(1)
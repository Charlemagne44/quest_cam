#!/usr/bin/env python3
"""Build the filesystem web assets from web/index.html.

Outputs (committed, so CI and `pio run -t uploadfs` need no toolchain):
  data/www/index.html      identity copy
  data/www/index.html.gz   pre-gzipped copy served to browsers

Run with --check in CI to fail when the generated files are stale.
"""

from __future__ import annotations

import argparse
import gzip
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
SOURCE = ROOT / "web" / "index.html"
OUTPUT_DIR = ROOT / "data" / "www"


def build() -> dict[pathlib.Path, bytes]:
    data = SOURCE.read_bytes()
    return {
        OUTPUT_DIR / "index.html": data,
        # mtime=0 removes the timestamp, but the compressed bytes still vary
        # between zlib builds, so --check compares decompressed content.
        OUTPUT_DIR / "index.html.gz": gzip.compress(data, compresslevel=9, mtime=0),
    }


def is_current(path: pathlib.Path, data: bytes) -> bool:
    if not path.exists():
        return False
    if path.suffix == ".gz":
        try:
            return gzip.decompress(path.read_bytes()) == gzip.decompress(data)
        except (OSError, EOFError):
            return False
    return path.read_bytes() == data


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true",
                        help="verify generated assets are current")
    args = parser.parse_args()

    if not SOURCE.exists():
        print(f"missing source: {SOURCE}", file=sys.stderr)
        return 1

    files = build()
    if args.check:
        stale = [path for path, data in files.items()
                 if not is_current(path, data)]
        if stale:
            for path in stale:
                print(f"stale: {path.relative_to(ROOT)}", file=sys.stderr)
            print("run: python3 tools/build_web.py", file=sys.stderr)
            return 1
        print(f"web assets up to date ({len(files)} files)")
        return 0

    OUTPUT_DIR.mkdir(parents=True, exist_ok=True)
    for path, data in files.items():
        path.write_bytes(data)
        print(f"wrote {path.relative_to(ROOT)} ({len(data)} bytes)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

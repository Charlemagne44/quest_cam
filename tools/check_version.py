#!/usr/bin/env python3
"""Validate the firmware version and build in include/config.h.

The OTA contract requires:

  QC_FW_VERSION "MAJOR.MINOR[.PATCH]"
  QC_FW_BUILD   MAJOR*10000 + MINOR*100 + PATCH

MINOR and PATCH must stay in 0-99 so the mapping is unique and increases
strictly with the human-readable version.
"""

from __future__ import annotations

import argparse
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
CONFIG = ROOT / "include" / "config.h"
VERSION_RE = re.compile(r"^([0-9]+)\.([0-9]+)(?:\.([0-9]+))?$")


def read_config(path: pathlib.Path = CONFIG) -> tuple[str, int]:
    text = path.read_text(encoding="utf-8")
    version = re.search(r'^\s*#define\s+QC_FW_VERSION\s+"([^"]+)"', text, re.M)
    build = re.search(r"^\s*#define\s+QC_FW_BUILD\s+([0-9]+)\b", text, re.M)
    if version is None or build is None:
        raise ValueError(f"{path} is missing QC_FW_VERSION or QC_FW_BUILD")
    return version.group(1), int(build.group(1))


def build_for_version(version: str) -> int:
    match = VERSION_RE.fullmatch(version)
    if match is None:
        raise ValueError(f"invalid firmware version {version!r}; expected X.Y or X.Y.Z")
    major = int(match.group(1))
    minor = int(match.group(2))
    patch = int(match.group(3) or 0)
    if minor > 99 or patch > 99:
        raise ValueError("MINOR and PATCH must be 0-99")
    build = major * 10000 + minor * 100 + patch
    if not 1 <= build <= 0xFFFFFFFF:
        raise ValueError("QC_FW_BUILD must fit in an unsigned 32-bit integer")
    return build


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--build",
        action="store_true",
        help="print only the validated build integer",
    )
    args = parser.parse_args()

    try:
        version, build = read_config()
        expected = build_for_version(version)
    except (OSError, ValueError) as error:
        print(f"version check failed: {error}", file=sys.stderr)
        return 1

    if build != expected:
        print(
            f"version check failed: QC_FW_VERSION {version!r} maps to "
            f"{expected}, but QC_FW_BUILD is {build}",
            file=sys.stderr,
        )
        return 1

    if args.build:
        print(build)
    else:
        print(f"firmware version {version} (build {build}) OK")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

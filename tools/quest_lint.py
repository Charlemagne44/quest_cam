#!/usr/bin/env python3
"""Validate the quest bank before it ships to the camera.

The device only needs `id` and `prompt`; `bias` is optional and is a soft
seasonal lean, never a hard rule. This tool enforces the mechanical rules so
editorial review can focus on whether the prompt is any good.

Usage:
    python3 tools/quest_lint.py
    python3 tools/quest_lint.py data/quests/quests.json --strict
"""

from __future__ import annotations

import argparse
import json
import re
import sys
from collections import Counter
from pathlib import Path

BIASES = ("spring", "summer", "autumn", "winter")
TARGET = {"any": 246, "spring": 30, "summer": 30, "autumn": 30, "winter": 30}
TARGET_TOTAL = sum(TARGET.values())  # 366: 365 days plus one leap-day spare
MAX_PROMPT_CHARS = 63
MIN_WORDS = 2
MAX_WORDS = 6
MAX_BANK_BYTES = 64 * 1024
ID_RE = re.compile(r"^[a-z0-9][a-z0-9_-]*$")

# Named holidays, months, and date-anchored words are never allowed: the
# prompt must be shootable on any day, and the season is only a bias.
HARD_BANNED = (
    "halloween",
    "christmas",
    "thanksgiving",
    "easter",
    "valentine",
    "new year",
    "new years",
    "holiday",
    "birthday",
    "january",
    "february",
    "april",
    "june",
    "july",
    "september",
    "october",
    "november",
    "december",
    "monday",
    "tuesday",
    "wednesday",
    "thursday",
    "friday",
    "saturday",
    "sunday",
)

# Weather- and flora-dependent words are warnings, not failures. They can be
# legitimate ("heat without sun") but usually fail the grey-day test.
SOFT_BANNED = (
    "snow",
    "rain",
    "raining",
    "fog",
    "storm",
    "frost",
    "ice",
    "wind",
    "autumn leaves",
    "fallen leaves",
    "blossom",
    "flower",
    "pumpkin",
    "sunset",
    "sunrise",
)


class Report:
    def __init__(self) -> None:
        self.errors: list[str] = []
        self.warnings: list[str] = []

    def error(self, message: str) -> None:
        self.errors.append(message)

    def warn(self, message: str) -> None:
        self.warnings.append(message)


def normalized(prompt: str) -> str:
    return " ".join(prompt.lower().split())


def check_prompt(quest_id: str, prompt: str, report: Report) -> None:
    label = quest_id or "<missing id>"
    if not prompt:
        report.error(f"{label}: empty prompt")
        return
    if prompt != prompt.strip():
        report.error(f"{label}: leading or trailing whitespace")
    if "  " in prompt:
        report.error(f"{label}: repeated spaces")
    if not prompt.isascii():
        report.error(f"{label}: non-ASCII characters are not safe on the OLED font")
    words = prompt.split()
    if not MIN_WORDS <= len(words) <= MAX_WORDS:
        report.error(
            f"{label}: {len(words)} words (expected {MIN_WORDS}-{MAX_WORDS})"
        )
    if len(prompt) > MAX_PROMPT_CHARS:
        report.error(
            f"{label}: {len(prompt)} chars (max {MAX_PROMPT_CHARS})"
        )
    first = next((ch for ch in prompt if ch.isalpha()), "")
    if first and not first.isupper():
        report.error(f"{label}: prompt should start with a capital letter")
    if prompt.endswith((".", ",", ";", ":")):
        report.error(f"{label}: prompt should not end with punctuation")
    if prompt.count("!") > 1:
        report.error(f"{label}: at most one exclamation mark")
    if "!" in prompt and not prompt.endswith("!"):
        report.error(f"{label}: exclamation mark should only end the prompt")

    lowered = normalized(prompt)
    for term in HARD_BANNED:
        if re.search(rf"\b{re.escape(term)}\b", lowered):
            report.error(f"{label}: date-anchored word '{term}'")
    for term in SOFT_BANNED:
        if re.search(rf"\b{re.escape(term)}\b", lowered):
            report.warn(f"{label}: weather/flora word '{term}' - grey-day test?")


def run(path: Path, strict: bool) -> int:
    report = Report()
    raw = path.read_text(encoding="utf-8")
    if len(raw.encode("utf-8")) > MAX_BANK_BYTES:
        report.error(
            f"bank is {len(raw.encode('utf-8'))} bytes (max {MAX_BANK_BYTES})"
        )

    try:
        data = json.loads(raw)
    except json.JSONDecodeError as exc:
        print(f"{path}: invalid JSON: {exc}", file=sys.stderr)
        return 1

    if not isinstance(data, list):
        report.error("top-level JSON must be an array (the device schema)")
        data = []
    if not data:
        report.error("bank is empty")

    seen_ids: dict[str, int] = {}
    seen_prompts: dict[str, str] = {}
    counts: Counter[str] = Counter()

    for index, entry in enumerate(data):
        where = f"entry {index + 1}"
        if not isinstance(entry, dict):
            report.error(f"{where}: expected an object")
            continue
        quest_id = entry.get("id")
        prompt = entry.get("prompt")
        bias = entry.get("bias", "any")

        if not isinstance(quest_id, str) or not quest_id:
            report.error(f"{where}: missing or non-string id")
            quest_id = ""
        elif not ID_RE.match(quest_id):
            report.error(f"{quest_id}: id must match {ID_RE.pattern}")
        elif quest_id in seen_ids:
            report.error(f"{quest_id}: duplicate id (first at entry {seen_ids[quest_id]})")
        else:
            seen_ids[quest_id] = index + 1

        if not isinstance(prompt, str):
            report.error(f"{where}: missing or non-string prompt")
            prompt = ""
        else:
            check_prompt(quest_id, prompt, report)
            key = normalized(prompt)
            if key and key in seen_prompts:
                report.error(
                    f"{quest_id}: duplicate prompt (also {seen_prompts[key]})"
                )
            elif key:
                seen_prompts[key] = quest_id

        if bias not in BIASES and bias != "any":
            report.error(
                f"{quest_id or where}: bias '{bias}' is not one of "
                f"{', '.join(BIASES)} or any"
            )
        elif bias == "any":
            counts["any"] += 1
        else:
            counts[bias] += 1

    total = len(data)
    if total < TARGET_TOTAL:
        message = f"only {total} prompts; {TARGET_TOTAL} keeps a leap year repeat-free"
        if strict:
            report.error(message)
        else:
            report.warn(message)

    if strict:
        for bias, expected in TARGET.items():
            if counts[bias] != expected:
                report.error(f"{bias}: {counts[bias]} prompts (expected {expected})")
    else:
        for bias in ("any",) + BIASES:
            if counts[bias] != TARGET[bias]:
                report.warn(f"{bias}: {counts[bias]} prompts (target {TARGET[bias]})")

    if total >= TARGET_TOTAL and counts["any"] and all(counts[b] for b in BIASES):
        share = sum(counts[b] for b in BIASES) / total
        print(
            f"{path}: {total} prompts - {counts['any']} any, "
            f"{counts['spring']} spring, {counts['summer']} summer, "
            f"{counts['autumn']} autumn, {counts['winter']} winter "
            f"({share:.0%} seasonal)"
        )
        longest = max(data, key=lambda q: len(str(q.get("prompt", ""))))
        print(
            f"  longest: {len(str(longest.get('prompt', '')))} chars - "
            f"{longest.get('id')}: {longest.get('prompt')}"
        )

    for warning in report.warnings:
        print(f"warning: {warning}", file=sys.stderr)
    for error in report.errors:
        print(f"error: {error}", file=sys.stderr)

    if report.errors:
        print(f"FAILED: {len(report.errors)} error(s)", file=sys.stderr)
        return 1
    print("OK")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "path",
        nargs="?",
        type=Path,
        default=Path("data/quests/quests.json"),
        help="quest bank JSON (default: data/quests/quests.json)",
    )
    parser.add_argument(
        "--strict",
        action="store_true",
        help="also enforce the exact 246/30/30/30/30 deck composition",
    )
    args = parser.parse_args()
    if not args.path.exists():
        print(f"{args.path}: file not found", file=sys.stderr)
        return 1
    return run(args.path, args.strict)


if __name__ == "__main__":
    raise SystemExit(main())

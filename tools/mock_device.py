#!/usr/bin/env python3
"""In-process contract mock for the Quest Camera onboard server.

It serves the committed ``data/www`` UI and implements the JSON API in
``docs/api-sketch.md`` with a synthetic gallery. It is deliberately stdlib-only
so CI can run the browser suite without a board or extra web framework.

    python3 tools/mock_device.py --port 8000 --captures 100

The ``MockDevice`` class is also imported by the pytest UI suite.
"""

from __future__ import annotations

import argparse
import base64
import datetime as dt
import json
import mimetypes
import re
import threading
import time
from dataclasses import dataclass, field
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import parse_qs, unquote, urlsplit

ROOT = Path(__file__).resolve().parent.parent
WEB_ROOT = ROOT / "data" / "www"
QUEST_FILE = ROOT / "data" / "quests" / "quests.json"


def _firmware_version() -> tuple[str, int]:
    """Read the canonical default version/build from include/config.h."""
    config = (ROOT / "include" / "config.h").read_text(encoding="utf-8")
    version = re.search(r'^\s*#define\s+QC_FW_VERSION\s+"([^"]+)"', config, re.M)
    build = re.search(r"^\s*#define\s+QC_FW_BUILD\s+([0-9]+)\b", config, re.M)
    if version is None or build is None:
        raise RuntimeError("include/config.h is missing QC_FW_VERSION or QC_FW_BUILD")
    return version.group(1), int(build.group(1))


def _next_release(version: str) -> tuple[str, int]:
    """The mock OTA host advertises the next minor release."""
    match = re.fullmatch(r"([0-9]+)\.([0-9]+)(?:\.([0-9]+))?", version)
    if match is None:
        raise RuntimeError(f"expected a X.Y or X.Y.Z firmware version, got {version!r}")
    major, minor = int(match.group(1)), int(match.group(2))
    patch = int(match.group(3) or 0)
    if patch:
        patch += 1
    else:
        minor, patch = minor + 1, 0
    if minor > 99:
        major, minor = major + 1, 0
    label = f"{major}.{minor}" if match.group(3) is None else f"{major}.{minor}.{patch}"
    return label, major * 10000 + minor * 100 + patch


FIRMWARE_VERSION, FIRMWARE_BUILD = _firmware_version()
NEXT_VERSION, NEXT_BUILD = _next_release(FIRMWARE_VERSION)

# A real 4x3 JPEG, base64 encoded so the mock has no image deps and
# every thumbnail in the browser test decodes successfully.
TINY_JPEG = base64.b64decode(
    "/9j/4AAQSkZJRgABAQAASABIAAD/4QBARXhpZgAATU0AKgAAAAgAAYdpAAQAAAABAAAAGgAAAAAAAqACAAQAAAAB"
    "AAAABKADAAQAAAABAAAAAwAAAAD/7QA4UGhvdG9zaG9wIDMuMAA4QklNBAQAAAAAAAA4QklNBCUAAAAAABDUHYzZ"
    "jwCyBOmACZjs+EJ+/+IRrElDQ19QUk9GSUxFAAEBAAARnGFwcGwCAAAAbW50ckdSQVlYWVogB9wACAAXAA8ALgAP"
    "YWNzcEFQUEwAAAAAbm9uZQAAAAAAAAAAAAAAAAAAAAAAAPbWAAEAAAAA0y1hcHBsAAAAAAAAAAAAAAAAAAAAAAAA"
    "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAFZGVzYwAAAMAAAAB5ZHNjbQAAATwAAAgaY3BydAAACVgAAAAj"
    "d3RwdAAACXwAAAAUa1RSQwAACZAAAAgMZGVzYwAAAAAAAAAfR2VuZXJpYyBHcmF5IEdhbW1hIDIuMiBQcm9maWxl"
    "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"
    "AAAAAAAAAAAAAAAAAAAAAG1sdWMAAAAAAAAAHwAAAAxza1NLAAAALgAAAYRkYURLAAAAOgAAAbJjYUVTAAAAOAAA"
    "Aex2aVZOAAAAQAAAAiRwdEJSAAAASgAAAmR1a1VBAAAALAAAAq5mckZVAAAAPgAAAtpodUhVAAAANAAAAxh6aFRX"
    "AAAAGgAAA0xrb0tSAAAAIgAAA2ZuYk5PAAAAOgAAA4hjc0NaAAAAKAAAA8JoZUlMAAAAJAAAA+pyb1JPAAAAKgAA"
    "BA5kZURFAAAATgAABDhpdElUAAAATgAABIZzdlNFAAAAOAAABNR6aENOAAAAGgAABQxqYUpQAAAAJgAABSZlbEdS"
    "AAAAKgAABUxwdFBPAAAAUgAABXZubE5MAAAAQAAABchlc0VTAAAATAAABgh0aFRIAAAAMgAABlR0clRSAAAAJAAA"
    "BoZmaUZJAAAARgAABqpockhSAAAAPgAABvBwbFBMAAAASgAABy5hckVHAAAALAAAB3hydVJVAAAAOgAAB6RlblVT"
    "AAAAPAAAB94AVgFhAGUAbwBiAGUAYwBuAOEAIABzAGkAdgDhACAAZwBhAG0AYQAgADIALAAyAEcAZQBuAGUAcgBp"
    "AHMAawAgAGcAcgDlACAAMgAsADIAIABnAGEAbQBtAGEALQBwAHIAbwBmAGkAbABHAGEAbQBtAGEAIABkAGUAIABn"
    "AHIAaQBzAG8AcwAgAGcAZQBuAOgAcgBpAGMAYQAgADIALgAyAEMepQB1ACAAaADsAG4AaAAgAE0A4AB1ACAAeADh"
    "AG0AIABDAGgAdQBuAGcAIABHAGEAbQBtAGEAIAAyAC4AMgBQAGUAcgBmAGkAbAAgAEcAZQBuAOkAcgBpAGMAbwAg"
    "AGQAYQAgAEcAYQBtAGEAIABkAGUAIABDAGkAbgB6AGEAcwAgADIALAAyBBcEMAQzBDAEOwRMBD0EMAAgAEcAcgBh"
    "AHkALQQzBDAEPAQwACAAMgAuADIAUAByAG8AZgBpAGwAIABnAOkAbgDpAHIAaQBxAHUAZQAgAGcAcgBpAHMAIABn"
    "AGEAbQBtAGEAIAAyACwAMgDBAGwAdABhAGwA4QBuAG8AcwAgAHMAegD8AHIAawBlACAAZwBhAG0AbQBhACAAMgAu"
    "ADKQGnUocHCWjlFJXqYAMgAuADKCcl9pY8+P8Md8vBgAINaMwMkAIKwQucgAIAAyAC4AMgAg1QS4XNMMx3wARwBl"
    "AG4AZQByAGkAcwBrACAAZwByAOUAIABnAGEAbQBtAGEAIAAyACwAMgAtAHAAcgBvAGYAaQBsAE8AYgBlAGMAbgDh"
    "ACABYQBlAGQA4QAgAGcAYQBtAGEAIAAyAC4AMgXSBdAF3gXUACAF0AXkBdUF6AAgBdsF3AXcBdkAIAAyAC4AMgBH"
    "AGEAbQBhACAAZwByAGkAIABnAGUAbgBlAHIAaQBjAQMAIAAyACwAMgBBAGwAbABnAGUAbQBlAGkAbgBlAHMAIABH"
    "AHIAYQB1AHMAdAB1AGYAZQBuAC0AUAByAG8AZgBpAGwAIABHAGEAbQBtAGEAIAAyACwAMgBQAHIAbwBmAGkAbABv"
    "ACAAZwByAGkAZwBpAG8AIABnAGUAbgBlAHIAaQBjAG8AIABkAGUAbABsAGEAIABnAGEAbQBtAGEAIAAyACwAMgBH"
    "AGUAbgBlAHIAaQBzAGsAIABnAHIA5QAgADIALAAyACAAZwBhAG0AbQBhAHAAcgBvAGYAaQBsZm6QGnBwXqZ8+2Vw"
    "ADIALgAyY8+P8GWHTvZOAIIsMLAw7DCkMKww8zDeACAAMgAuADIAIDDXMO0w1TChMKQw6wOTA7UDvQO5A7oDzAAg"
    "A5MDugPBA7kAIAOTA6wDvAO8A7EAIAAyAC4AMgBQAGUAcgBmAGkAbAAgAGcAZQBuAOkAcgBpAGMAbwAgAGQAZQAg"
    "AGMAaQBuAHoAZQBuAHQAbwBzACAAZABhACAARwBhAG0AbQBhACAAMgAsADIAQQBsAGcAZQBtAGUAZQBuACAAZwBy"
    "AGkAagBzACAAZwBhAG0AbQBhACAAMgAsADIALQBwAHIAbwBmAGkAZQBsAFAAZQByAGYAaQBsACAAZwBlAG4A6QBy"
    "AGkAYwBvACAAZABlACAAZwBhAG0AbQBhACAAZABlACAAZwByAGkAcwBlAHMAIAAyACwAMg4jDjEOBw4qDjUOQQ4B"
    "DiEOIQ4yDkAOAQ4jDiIOTA4XDjEOSA4nDkQOGwAgADIALgAyAEcAZQBuAGUAbAAgAEcAcgBpACAARwBhAG0AYQAg"
    "ADIALAAyAFkAbABlAGkAbgBlAG4AIABoAGEAcgBtAGEAYQBuACAAZwBhAG0AbQBhACAAMgAsADIAIAAtAHAAcgBv"
    "AGYAaQBpAGwAaQBHAGUAbgBlAHIAaQENAGsAaQAgAEcAcgBhAHkAIABHAGEAbQBtAGEAIAAyAC4AMgAgAHAAcgBv"
    "AGYAaQBsAFUAbgBpAHcAZQByAHMAYQBsAG4AeQAgAHAAcgBvAGYAaQBsACAAcwB6AGEAcgBvAVsAYwBpACAAZwBh"
    "AG0AbQBhACAAMgAsADIGOgYnBkUGJwAgADIALgAyACAGRAZIBkYAIAYxBkUGJwYvBkoAIAY5BicGRQQeBDEESQQw"
    "BE8AIARBBDUEQAQwBE8AIAQzBDAEPAQ8BDAAIAAyACwAMgAtBD8EQAQ+BEQEOAQ7BEwARwBlAG4AZQByAGkAYwAg"
    "AEcAcgBhAHkAIABHAGEAbQBtAGEAIAAyAC4AMgAgAFAAcgBvAGYAaQBsAGUAAHRleHQAAAAAQ29weXJpZ2h0IEFw"
    "cGxlIEluYy4sIDIwMTIAAFhZWiAAAAAAAADzUQABAAAAARbMY3VydgAAAAAAAAQAAAAABQAKAA8AFAAZAB4AIwAo"
    "AC0AMgA3ADsAQABFAEoATwBUAFkAXgBjAGgAbQByAHcAfACBAIYAiwCQAJUAmgCfAKQAqQCuALIAtwC8AMEAxgDL"
    "ANAA1QDbAOAA5QDrAPAA9gD7AQEBBwENARMBGQEfASUBKwEyATgBPgFFAUwBUgFZAWABZwFuAXUBfAGDAYsBkgGa"
    "AaEBqQGxAbkBwQHJAdEB2QHhAekB8gH6AgMCDAIUAh0CJgIvAjgCQQJLAlQCXQJnAnECegKEAo4CmAKiAqwCtgLB"
    "AssC1QLgAusC9QMAAwsDFgMhAy0DOANDA08DWgNmA3IDfgOKA5YDogOuA7oDxwPTA+AD7AP5BAYEEwQgBC0EOwRI"
    "BFUEYwRxBH4EjASaBKgEtgTEBNME4QTwBP4FDQUcBSsFOgVJBVgFZwV3BYYFlgWmBbUFxQXVBeUF9gYGBhYGJwY3"
    "BkgGWQZqBnsGjAadBq8GwAbRBuMG9QcHBxkHKwc9B08HYQd0B4YHmQesB78H0gflB/gICwgfCDIIRghaCG4IggiW"
    "CKoIvgjSCOcI+wkQCSUJOglPCWQJeQmPCaQJugnPCeUJ+woRCicKPQpUCmoKgQqYCq4KxQrcCvMLCwsiCzkLUQtp"
    "C4ALmAuwC8gL4Qv5DBIMKgxDDFwMdQyODKcMwAzZDPMNDQ0mDUANWg10DY4NqQ3DDd4N+A4TDi4OSQ5kDn8Omw62"
    "DtIO7g8JDyUPQQ9eD3oPlg+zD88P7BAJECYQQxBhEH4QmxC5ENcQ9RETETERTxFtEYwRqhHJEegSBxImEkUSZBKE"
    "EqMSwxLjEwMTIxNDE2MTgxOkE8UT5RQGFCcUSRRqFIsUrRTOFPAVEhU0FVYVeBWbFb0V4BYDFiYWSRZsFo8WshbW"
    "FvoXHRdBF2UXiReuF9IX9xgbGEAYZRiKGK8Y1Rj6GSAZRRlrGZEZtxndGgQaKhpRGncanhrFGuwbFBs7G2Mbihuy"
    "G9ocAhwqHFIcexyjHMwc9R0eHUcdcB2ZHcMd7B4WHkAeah6UHr4e6R8THz4faR+UH78f6iAVIEEgbCCYIMQg8CEc"
    "IUghdSGhIc4h+yInIlUigiKvIt0jCiM4I2YjlCPCI/AkHyRNJHwkqyTaJQklOCVoJZclxyX3JicmVyaHJrcm6CcY"
    "J0kneierJ9woDSg/KHEooijUKQYpOClrKZ0p0CoCKjUqaCqbKs8rAis2K2krnSvRLAUsOSxuLKIs1y0MLUEtdi2r"
    "LeEuFi5MLoIuty7uLyQvWi+RL8cv/jA1MGwwpDDbMRIxSjGCMbox8jIqMmMymzLUMw0zRjN/M7gz8TQrNGU0njTY"
    "NRM1TTWHNcI1/TY3NnI2rjbpNyQ3YDecN9c4FDhQOIw4yDkFOUI5fzm8Ofk6Njp0OrI67zstO2s7qjvoPCc8ZTyk"
    "POM9Ij1hPaE94D4gPmA+oD7gPyE/YT+iP+JAI0BkQKZA50EpQWpBrEHuQjBCckK1QvdDOkN9Q8BEA0RHRIpEzkUS"
    "RVVFmkXeRiJGZ0arRvBHNUd7R8BIBUhLSJFI10kdSWNJqUnwSjdKfUrESwxLU0uaS+JMKkxyTLpNAk1KTZNN3E4l"
    "Tm5Ot08AT0lPk0/dUCdQcVC7UQZRUFGbUeZSMVJ8UsdTE1NfU6pT9lRCVI9U21UoVXVVwlYPVlxWqVb3V0RXklfg"
    "WC9YfVjLWRpZaVm4WgdaVlqmWvVbRVuVW+VcNVyGXNZdJ114XcleGl5sXr1fD19hX7NgBWBXYKpg/GFPYaJh9WJJ"
    "Ypxi8GNDY5dj62RAZJRk6WU9ZZJl52Y9ZpJm6Gc9Z5Nn6Wg/aJZo7GlDaZpp8WpIap9q92tPa6dr/2xXbK9tCG1g"
    "bbluEm5rbsRvHm94b9FwK3CGcOBxOnGVcfByS3KmcwFzXXO4dBR0cHTMdSh1hXXhdj52m3b4d1Z3s3gReG54zHkq"
    "eYl553pGeqV7BHtje8J8IXyBfOF9QX2hfgF+Yn7CfyN/hH/lgEeAqIEKgWuBzYIwgpKC9INXg7qEHYSAhOOFR4Wr"
    "hg6GcobXhzuHn4gEiGmIzokziZmJ/opkisqLMIuWi/yMY4zKjTGNmI3/jmaOzo82j56QBpBukNaRP5GokhGSepLj"
    "k02TtpQglIqU9JVflcmWNJaflwqXdZfgmEyYuJkkmZCZ/JpomtWbQpuvnByciZz3nWSd0p5Anq6fHZ+Ln/qgaaDY"
    "oUehtqImopajBqN2o+akVqTHpTilqaYapoum/adup+CoUqjEqTepqaocqo+rAqt1q+msXKzQrUStuK4trqGvFq+L"
    "sACwdbDqsWCx1rJLssKzOLOutCW0nLUTtYq2AbZ5tvC3aLfguFm40blKucK6O7q1uy67p7whvJu9Fb2Pvgq+hL7/"
    "v3q/9cBwwOzBZ8Hjwl/C28NYw9TEUcTOxUvFyMZGxsPHQce/yD3IvMk6ybnKOMq3yzbLtsw1zLXNNc21zjbOts83"
    "z7jQOdC60TzRvtI/0sHTRNPG1EnUy9VO1dHWVdbY11zX4Nhk2OjZbNnx2nba+9uA3AXcit0Q3ZbeHN6i3ynfr+A2"
    "4L3hROHM4lPi2+Nj4+vkc+T85YTmDeaW5x/nqegy6LzpRunQ6lvq5etw6/vshu0R7ZzuKO6070DvzPBY8OXxcvH/"
    "8ozzGfOn9DT0wvVQ9d72bfb794r4Gfio+Tj5x/pX+uf7d/wH/Jj9Kf26/kv+3P9t////wAALCAADAAQBAREA/8QA"
    "HwAAAQUBAQEBAQEAAAAAAAAAAAECAwQFBgcICQoL/8QAtRAAAgEDAwIEAwUFBAQAAAF9AQIDAAQRBRIhMUEGE1Fh"
    "ByJxFDKBkaEII0KxwRVS0fAkM2JyggkKFhcYGRolJicoKSo0NTY3ODk6Q0RFRkdISUpTVFVWV1hZWmNkZWZnaGlq"
    "c3R1dnd4eXqDhIWGh4iJipKTlJWWl5iZmqKjpKWmp6ipqrKztLW2t7i5usLDxMXGx8jJytLT1NXW19jZ2uHi4+Tl"
    "5ufo6erx8vP09fb3+Pn6/9sAQwAWFhYWFhYmFhYmNiYmJjZJNjY2NklcSUlJSUlcb1xcXFxcXG9vb29vb29vhoaG"
    "hoaGnJycnJyvr6+vr6+vr6+v/90ABAAB/9oACAEBAAA/AOur/9k="
)
JPEG_MAGIC = b"\xff\xd8\xff"

DEFAULT_QUESTS = [
    {"id": "q01", "prompt": "Find a strong shadow"},
    {"id": "q02", "prompt": "Shoot something blue"},
    {"id": "q03", "prompt": "Look for a reflection"},
]
DEFAULT_PROFILES = [
    {"ssid": "HomeBase", "pass": "hunter22", "prio": 0, "hidden": False},
    {"ssid": "Phone", "pass": "hotspot1", "prio": 1, "hidden": False},
]
RECOVERY_PAGE = b"""<!doctype html><html><body><h1>Quest Camera</h1>
<p>The device is running, but it could not find the web UI.</p></body></html>"""
BASE_EPOCH = 1791829445  # 2026-10-12T18:24:05Z
# The seeded gallery was "shot" in US Eastern standard time, like the real
# camera, so captured_at carries an offset rather than a trailing Z.
MOCK_CAPTURE_OFFSET = -5 * 3600
# Every fifth seeded capture is a free shot: no quest id and no prompt.
FREE_SHOT_EVERY = 5


@dataclass
class Capture:
    id: str
    quest_id: str
    prompt: str
    captured_at: str
    time_source: str
    data: bytes

    @property
    def url(self) -> str:
        return f"/captures/{self.id}.jpg"

    @property
    def bytes(self) -> int:
        return len(self.data)

    def item(self) -> dict:
        return {
            "id": self.id,
            "quest_id": self.quest_id,
            "prompt": self.prompt,
            "captured_at": self.captured_at,
            "time_source": self.time_source,
            "bytes": self.bytes,
            "url": self.url,
        }


def _iso(epoch: int, offset_seconds: int = 0) -> str:
    """Local time with a numeric offset, e.g. 2026-10-12T13:24:05-05:00."""
    local = dt.datetime.fromtimestamp(epoch + offset_seconds, dt.timezone.utc)
    sign = "-" if offset_seconds < 0 else "+"
    minutes = abs(offset_seconds) // 60
    return f"{local:%Y-%m-%dT%H:%M:%S}{sign}{minutes // 60:02d}:{minutes % 60:02d}"


_TZ_NAME = r"(?:<[A-Za-z0-9+-]+>|[A-Za-z]{3,})"
_TZ_HMS = r"[+-]?\d{1,2}(?::\d{2}){0,2}"
_TZ_RULE = r"(?:M(?:1[0-2]|[1-9])\.[1-5]\.[0-6]|J\d{1,3}|\d{1,3})(?:/[+-]?\d{1,3}(?::\d{2}){0,2})?"
_TZ_PATTERN = re.compile(
    rf"({_TZ_NAME})({_TZ_HMS})(?:{_TZ_NAME}(?:{_TZ_HMS})?,{_TZ_RULE},{_TZ_RULE})?"
)


def valid_posix_tz(tz: object) -> bool:
    """A structural check that mirrors the firmware's isValidPosixTz()."""
    return isinstance(tz, str) and 0 < len(tz) <= 47 and _TZ_PATTERN.fullmatch(tz) is not None


def tz_offset_seconds(tz: str) -> int:
    """Standard-time offset east of UTC. The mock ignores daylight saving."""
    match = _TZ_PATTERN.fullmatch(tz)
    if match is None:
        return 0
    parts = re.fullmatch(r"([+-]?)(\d{1,2})(?::(\d{2}))?(?::\d{2})?", match.group(2))
    if parts is None:
        return 0
    seconds = int(parts.group(2)) * 3600 + int(parts.group(3) or 0) * 60
    # POSIX offsets count west of UTC, so "EST5" is UTC-5.
    return seconds if parts.group(1) == "-" else -seconds


def _load_quests() -> list[dict]:
    try:
        data = json.loads(QUEST_FILE.read_text())
        if isinstance(data, list) and data:
            return [{"id": str(q["id"]), "prompt": str(q["prompt"])} for q in data]
    except (OSError, ValueError, KeyError, TypeError):
        pass
    return [dict(q) for q in DEFAULT_QUESTS]


@dataclass
class MockState:
    capture_count: int = 100
    ap: bool = False
    started: float = field(default_factory=time.monotonic)
    epoch: int = BASE_EPOCH
    time_source: str = "ntp"
    quests: list[dict] = field(default_factory=_load_quests)
    profiles: list[dict] = field(default_factory=lambda: [dict(p) for p in DEFAULT_PROFILES])
    captures: list[Capture] = field(init=False)
    mode: str = "online"
    ssid: str = "HomeBase"
    ip: str = "192.168.1.42"
    ap_ssid: str = "QuestCam-TEST"
    failure: str = "none"
    failure_ssid: str = ""
    index_ready: bool = True
    index_error: str = ""
    camera: bool = True
    requests: int = 0
    tz: str = "UTC0"
    capture_mode: str = "quest"
    update_url: str = ""
    update_state: str = "idle"
    update_error: str = ""
    update_pending: dict | None = None

    def __post_init__(self) -> None:
        self.captures = self._make_captures(self.capture_count)
        if self.ap:
            self.mode = "ap"
            self.ssid = self.ap_ssid
            self.ip = "192.168.4.1"

    @staticmethod
    def _make_captures(count: int) -> list[Capture]:
        captures: list[Capture] = []
        for index in range(count):
            timestamp = BASE_EPOCH - index * 60
            quest = DEFAULT_QUESTS[index % len(DEFAULT_QUESTS)]
            sequence = count - index
            free = index % FREE_SHOT_EVERY == FREE_SHOT_EVERY - 1
            local = dt.datetime.fromtimestamp(timestamp + MOCK_CAPTURE_OFFSET, dt.timezone.utc)
            captures.append(
                Capture(
                    id=f"capture_{local:%Y%m%d}_{sequence:06d}",
                    quest_id="" if free else quest["id"],
                    prompt="" if free else quest["prompt"],
                    captured_at=_iso(timestamp, MOCK_CAPTURE_OFFSET),
                    time_source="ntp",
                    data=TINY_JPEG,
                )
            )
        return captures

    @property
    def offset_seconds(self) -> int:
        return tz_offset_seconds(self.tz)

    def update_payload(self) -> dict:
        payload = {
            "url": self.update_url,
            "state": self.update_state,
            "current_version": FIRMWARE_VERSION,
            "current_build": FIRMWARE_BUILD,
            "last_error": self.update_error,
        }
        if self.update_pending is not None:
            payload["pending"] = dict(self.update_pending)
        return payload

    def status(self) -> dict:
        now = dt.datetime.fromtimestamp(self.epoch + self.offset_seconds, dt.timezone.utc)
        quest = self.quests[0] if self.quests else {"id": "", "prompt": ""}
        return {
            "device_id": "qc-TEST01",
            "fw": FIRMWARE_VERSION,
            "fw_build": FIRMWARE_BUILD,
            "hostname": "questcam",
            "mode": self.mode,
            "ssid": self.ssid,
            "ip": self.ip,
            "rssi": -51,
            "ap_active": self.mode == "ap",
            "failure": self.failure,
            "failure_ssid": self.failure_ssid,
            "date": now.strftime("%Y-%m-%d"),
            "time": _iso(self.epoch, self.offset_seconds),
            "time_source": self.time_source,
            "tz": self.tz,
            "utc_offset": self.offset_seconds,
            "capture_mode": self.capture_mode,
            "quest": {"id": quest["id"], "prompt": quest["prompt"]},
            "captures": len(self.captures),
            "index_ready": self.index_ready,
            "index_error": self.index_error,
            "card": {"mounted": True, "total": 31914983424, "used": 1835008},
            "camera": self.camera,
            "uptime": int(time.monotonic() - self.started),
        }

    def capture_page(self, limit_text: str | None, before: str) -> dict:
        try:
            limit = int(limit_text or 24)
        except ValueError:
            limit = 24
        limit = max(1, min(limit, 24))
        start = 0
        if before:
            ids = [capture.id for capture in self.captures]
            if before not in ids:
                return {"items": [], "next": "", "total": len(self.captures)}
            start = ids.index(before) + 1
        chunk = self.captures[start : start + limit]
        more = start + len(chunk) < len(self.captures)
        return {
            "items": [capture.item() for capture in chunk],
            "next": chunk[-1].id if more and chunk else "",
            "total": len(self.captures),
        }

    def networks(self) -> dict:
        nets = []
        for profile in sorted(self.profiles, key=lambda item: item["prio"]):
            nets.append(
                {
                    "ssid": profile["ssid"],
                    "prio": profile["prio"],
                    "hidden": bool(profile.get("hidden", False)),
                    "connected": self.mode == "online" and profile["ssid"] == self.ssid,
                }
            )
        return {
            "nets": nets,
            "mode": self.mode,
            "ssid": self.ssid,
            "ip": self.ip,
            "failure": self.failure,
            "failure_ssid": self.failure_ssid,
            "ap_ssid": self.ap_ssid,
        }

    def scan(self) -> dict:
        networks = [
            {"ssid": "HomeBase", "rssi": -51, "auth": "wpa2", "known": True},
            {"ssid": "Phone", "rssi": -64, "auth": "wpa2", "known": True},
            {"ssid": "Cafe Guest", "rssi": -78, "auth": "open", "known": False},
        ]
        return {"nets": networks, "count": len(networks)}


class _MockServer(ThreadingHTTPServer):
    daemon_threads = True
    allow_reuse_address = True

    def __init__(self, address, state: MockState):
        self.state = state
        super().__init__(address, _Handler)


def _json_bytes(payload: dict) -> bytes:
    return json.dumps(payload, separators=(",", ":")).encode("utf-8")


def _safe_static_path(uri: str) -> str | None:
    if not uri.startswith("/") or "\\" in uri or ":" in uri or "\x00" in uri:
        return None
    decoded = unquote(uri)
    if "\\" in decoded or ":" in decoded or "\x00" in decoded:
        return None
    if any(part in ("..", ".") for part in decoded.split("/")):
        return None
    if any(ord(char) < 32 or char == " " for char in decoded):
        return None
    logical = re.sub(r"/+", "/", decoded)
    if logical == "/":
        logical = "/index.html"
    elif logical.endswith("/"):
        logical = logical + "index.html"
    return logical


class _Handler(BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"
    server: _MockServer

    def log_message(self, format: str, *args) -> None:  # noqa: A002
        pass

    @property
    def state(self) -> MockState:
        return self.server.state

    def _read_body(self) -> bytes:
        length = int(self.headers.get("Content-Length") or 0)
        return self.rfile.read(length) if length > 0 else b""

    def _send(self, status: int, body: bytes, content_type: str, headers: dict | None = None) -> None:
        self.send_response(status)
        self.send_header("Content-Type", content_type)
        self.send_header("Content-Length", str(len(body)))
        for key, value in (headers or {}).items():
            self.send_header(key, value)
        self.end_headers()
        if self.command != "HEAD":
            self.wfile.write(body)

    def _json(self, payload: dict, status: int = 200) -> None:
        self._send(status, _json_bytes(payload), "application/json", {"Cache-Control": "no-store"})

    def _error(self, status: int, message: str) -> None:
        self._json({"error": message}, status)

    def do_HEAD(self) -> None:  # noqa: N802
        self.do_GET()

    def do_GET(self) -> None:  # noqa: N802
        self.state.requests += 1
        parsed = urlsplit(self.path)
        path = parsed.path
        query = parse_qs(parsed.query)

        if path == "/api/status":
            self._json(self.state.status())
        elif path == "/api/config":
            self._json(
                {
                    "device_id": "qc-TEST01",
                    "hostname": "questcam",
                    "fw": FIRMWARE_VERSION,
                    "fw_build": FIRMWARE_BUILD,
                    "ap_ssid": self.state.ap_ssid,
                    "profiles": len(self.state.profiles),
                }
            )
        elif path == "/api/captures":
            self._json(
                self.state.capture_page(
                    (query.get("limit") or [None])[0], (query.get("before") or [""])[0]
                )
            )
        elif path.startswith("/captures/") and path.endswith(".jpg"):
            stem = path[len("/captures/") : -len(".jpg")]
            if not re.fullmatch(r"[A-Za-z0-9_-]{1,48}", stem):
                self._error(400, "bad capture id")
                return
            capture = next((item for item in self.state.captures if item.id == stem), None)
            if capture is None:
                self._error(404, "not found")
                return
            self._send(
                200,
                capture.data,
                "image/jpeg",
                {"Cache-Control": "public, max-age=31536000, immutable"},
            )
        elif path == "/api/quests":
            self._json({"items": self.state.quests, "count": len(self.state.quests)})
        elif path == "/api/networks":
            self._json(self.state.networks())
        elif path == "/api/networks/scan":
            self._json(self.state.scan())
        elif path == "/api/update":
            self._json(self.state.update_payload())
        elif path in ("/generate_204", "/hotspot-detect.html", "/connecttest.txt", "/ncsi.txt"):
            if self.state.mode == "ap":
                self._send(302, b"", "text/plain", {"Location": "http://192.168.4.1/"})
            else:
                self._error(404, "not found")
        else:
            self._serve_static(path)

    def do_POST(self) -> None:  # noqa: N802
        self.state.requests += 1
        parsed = urlsplit(self.path)
        path = parsed.path
        body = self._read_body()

        if path == "/api/time":
            try:
                payload = json.loads(body)
                if not isinstance(payload, dict):
                    raise ValueError("not an object")
            except (ValueError, TypeError):
                self._error(400, "invalid JSON body")
                return
            # `tz` is optional; a body with only `tz` leaves the clock alone,
            # and a body with neither is the old "bad epoch" error.
            tz = payload.get("tz")
            if tz is not None:
                if not valid_posix_tz(tz):
                    self._error(400, "invalid time zone")
                    return
                self.state.tz = tz
            if tz is None or payload.get("epoch") is not None:
                try:
                    epoch = int(payload.get("epoch") or 0)
                except (ValueError, TypeError):
                    epoch = 0
                if not 1577836800 <= epoch <= 4133980799 or epoch < self.state.epoch - 86400:
                    self._error(400, "implausible epoch")
                    return
                self.state.epoch = epoch
                self.state.time_source = "browser"
            self._json(
                {
                    "ok": True,
                    "time": _iso(self.state.epoch, self.state.offset_seconds),
                    "epoch": self.state.epoch,
                    "source": self.state.time_source,
                    "tz": self.state.tz,
                }
            )
        elif path == "/api/mode":
            try:
                mode = json.loads(body)["mode"]
            except (ValueError, TypeError, KeyError):
                self._error(400, "invalid JSON body")
                return
            if mode not in ("quest", "free"):
                self._error(400, 'mode must be "quest" or "free"')
                return
            self.state.capture_mode = mode
            self._json({"ok": True, "mode": mode})
        elif path == "/api/quests":
            if not body or len(body) > 16 * 1024:
                self._error(413, "quest bank missing or too large")
                return
            try:
                quests = json.loads(body)
            except ValueError:
                self._error(400, "invalid JSON")
                return
            if not isinstance(quests, list) or not quests:
                self._error(400, "quest bank must be a non-empty array")
                return
            validated = []
            for quest in quests:
                if not isinstance(quest, dict) or not quest.get("id") or not quest.get("prompt"):
                    self._error(400, "quest needs id and prompt")
                    return
                validated.append({"id": str(quest["id"]), "prompt": str(quest["prompt"])})
            self.state.quests = validated
            self._json({"ok": True, "count": len(validated)})
        elif path == "/api/networks":
            try:
                payload = json.loads(body)
                ssid = str(payload.get("ssid") or "")
                passphrase = str(payload.get("pass") or "")
                hidden = bool(payload.get("hidden", False))
            except (ValueError, TypeError):
                self._error(400, "invalid JSON body")
                return
            if not ssid:
                self._error(400, "ssid required")
                return
            if len(ssid.encode()) > 32 or len(passphrase.encode()) > 64:
                self._error(400, "profile rejected (bad length or list full)")
                return
            existing = next((item for item in self.state.profiles if item["ssid"] == ssid), None)
            if existing:
                existing.update({"pass": passphrase, "hidden": hidden})
            else:
                self.state.profiles.append(
                    {"ssid": ssid, "pass": passphrase, "prio": len(self.state.profiles), "hidden": hidden}
                )
            self._json({"ok": True, "ssid": ssid}, 201)
        elif path == "/api/networks/reorder":
            try:
                order = json.loads(body)["order"]
            except (ValueError, TypeError, KeyError):
                self._error(400, "order array required")
                return
            if not isinstance(order, list) or sorted(order) != sorted(item["ssid"] for item in self.state.profiles):
                self._error(400, "order must list every saved network exactly once")
                return
            by_ssid = {item["ssid"]: item for item in self.state.profiles}
            self.state.profiles = []
            for priority, ssid in enumerate(order):
                profile = by_ssid[ssid]
                profile["prio"] = priority
                self.state.profiles.append(profile)
            self._json({"ok": True})
        elif path == "/api/networks/connect":
            try:
                ssid = str(json.loads(body)["ssid"])
            except (ValueError, TypeError, KeyError):
                self._error(400, "invalid JSON body")
                return
            if not any(item["ssid"] == ssid for item in self.state.profiles):
                self._error(404, "unknown network")
                return
            self.state.ssid = ssid
            self._json({"ok": True, "connecting": ssid}, 202)
        elif path == "/api/index/rebuild":
            self.state.index_ready = True
            self.state.index_error = ""
            self._json({"ok": True, "count": len(self.state.captures)})
        elif path == "/api/update":
            try:
                payload = json.loads(body) if body else {}
                url = str(payload.get("url") or "").strip()
            except (ValueError, TypeError):
                self._error(400, "invalid JSON body")
                return
            if url and not (url.startswith("http://") or url.startswith("https://")):
                self._error(400, "invalid update URL")
                return
            self.state.update_url = url.rstrip("/")
            self.state.update_state = "idle"
            self.state.update_error = ""
            self.state.update_pending = None
            self._json({"ok": True, "url": self.state.update_url})
        elif path == "/api/update/check":
            if self.state.mode != "online":
                self._error(409, "Wi-Fi not connected")
                return
            check_url = self.state.update_url
            if body:
                try:
                    payload = json.loads(body)
                    requested = str(payload.get("url") or "").strip()
                except (ValueError, TypeError, AttributeError):
                    self._error(400, "invalid JSON body")
                    return
                if requested:
                    if not (requested.startswith("http://") or requested.startswith("https://")):
                        self._error(400, "invalid update URL")
                        return
                    check_url = requested.rstrip("/")
            if not check_url:
                self.state.update_state = "error"
                self.state.update_error = "no update URL configured"
                self.state.update_pending = None
                self._json({**self.state.update_payload(), "ok": False})
                return
            self.state.update_state = "available"
            self.state.update_error = ""
            self.state.update_pending = {
                "version": NEXT_VERSION,
                "build": NEXT_BUILD,
                "size": 1234567,
            }
            self._json({**self.state.update_payload(), "ok": True})
        elif path == "/api/update/apply":
            if self.state.update_state != "available" or self.state.update_pending is None:
                self._error(409, "no update available")
                return
            if self.state.mode != "online":
                self._error(409, "Wi-Fi not connected")
                return
            self.state.update_state = "applying"
            self._json({"ok": True, "state": "applying"}, 202)
        else:
            self._error(404, "not found")

    def do_DELETE(self) -> None:  # noqa: N802
        self.state.requests += 1
        parsed = urlsplit(self.path)
        path = parsed.path
        query = parse_qs(parsed.query)

        if path.startswith("/api/captures/"):
            stem = path[len("/api/captures/") :]
            if not re.fullmatch(r"[A-Za-z0-9_-]{1,48}", stem):
                self._error(400, "bad capture id")
                return
            before = len(self.state.captures)
            self.state.captures = [item for item in self.state.captures if item.id != stem]
            if len(self.state.captures) == before:
                self._error(404, "not found")
                return
            self._json({"ok": True, "removed_files": True, "removed_index": True})
        elif path == "/api/networks":
            ssid = (query.get("ssid") or [""])[0]
            if not ssid:
                self._error(400, "ssid required")
                return
            before = len(self.state.profiles)
            self.state.profiles = [item for item in self.state.profiles if item["ssid"] != ssid]
            if len(self.state.profiles) == before:
                self._error(404, "not found")
                return
            self._json({"ok": True})
        else:
            self._error(404, "not found")

    def _serve_static(self, uri: str) -> None:
        logical = _safe_static_path(uri)
        if logical is None:
            self._error(400, "bad path")
            return

        if logical == "/index.html":
            candidates = [WEB_ROOT / "index.html"]
        else:
            candidates = [WEB_ROOT / logical.lstrip("/")]

        accepts_gzip = "gzip" in (self.headers.get("Accept-Encoding") or "")
        for candidate in candidates:
            if accepts_gzip and candidate.with_suffix(candidate.suffix + ".gz").is_file():
                path = candidate.with_suffix(candidate.suffix + ".gz")
                data = path.read_bytes()
                self._send(
                    200,
                    data,
                    mimetypes.guess_type(str(candidate))[0] or "application/octet-stream",
                    {"Content-Encoding": "gzip", "Cache-Control": "no-cache"},
                )
                return
            if candidate.is_file():
                self._send(
                    200,
                    candidate.read_bytes(),
                    mimetypes.guess_type(str(candidate))[0] or "application/octet-stream",
                    {"Cache-Control": "no-cache"},
                )
                return

        if logical == "/favicon.ico":
            self._send(204, b"", "image/x-icon")
            return
        if logical == "/index.html":
            self._send(200, RECOVERY_PAGE, "text/html", {"Cache-Control": "no-cache"})
            return
        self._error(404, "not found")


class MockDevice:
    """Start and stop a mock camera server in a background thread."""

    def __init__(
        self,
        host: str = "127.0.0.1",
        port: int = 0,
        captures: int = 100,
        ap: bool = False,
    ) -> None:
        self.state = MockState(capture_count=captures, ap=ap)
        self._server = _MockServer((host, port), self.state)
        self._thread: threading.Thread | None = None

    @property
    def url(self) -> str:
        host, port = self._server.server_address[:2]
        return f"http://{host}:{port}"

    def start(self) -> "MockDevice":
        self._thread = threading.Thread(target=self._server.serve_forever, daemon=True)
        self._thread.start()
        return self

    def stop(self) -> None:
        self._server.shutdown()
        self._server.server_close()
        if self._thread is not None:
            self._thread.join(timeout=5)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--host", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=8000)
    parser.add_argument("--captures", type=int, default=100)
    parser.add_argument("--ap", action="store_true", help="pretend to be in access-point mode")
    args = parser.parse_args()

    mock = MockDevice(args.host, args.port, args.captures, args.ap).start()
    print(f"Mock Quest Camera: {mock.url}  ({args.captures} captures)", flush=True)
    try:
        while True:
            time.sleep(3600)
    except KeyboardInterrupt:
        pass
    finally:
        mock.stop()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

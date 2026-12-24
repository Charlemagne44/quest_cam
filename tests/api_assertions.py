"""Assertions shared by the device contract tests and the mock contract tests."""

from __future__ import annotations

import datetime as dt
import json
import re

JPEG_MAGIC = b"\xff\xd8\xff"
STATUS_KEYS = {
    "device_id",
    "fw",
    "hostname",
    "mode",
    "ssid",
    "ip",
    "rssi",
    "ap_active",
    "failure",
    "failure_ssid",
    "date",
    "time",
    "time_source",
    "tz",
    "utc_offset",
    "capture_mode",
    "quest",
    "captures",
    "index_ready",
    "index_error",
    "card",
    "camera",
    "uptime",
}
CAPTURE_KEYS = {
    "id",
    "quest_id",
    "prompt",
    "captured_at",
    "time_source",
    "bytes",
    "url",
}
TIME_SOURCES = {"ntp", "browser", "virtual"}
CAPTURE_MODES = {"quest", "free"}
NETWORK_MODES = {"boot", "scanning", "connecting", "online", "ap"}


def json_body(response) -> dict:
    response.raise_for_status()
    return response.json()


def assert_iso_time(value: str) -> None:
    """Local time with an offset ("...-05:00"); old captures may end in "Z"."""
    if value.endswith("Z"):
        parsed = dt.datetime.fromisoformat(value.replace("Z", "+00:00"))
    else:
        assert re.search(r"[+-]\d\d:\d\d$", value), f"missing UTC offset: {value}"
        parsed = dt.datetime.fromisoformat(value)
    assert parsed.tzinfo is not None


def assert_free_shot(item: dict) -> None:
    """A free shot carries no quest tag: empty id and empty prompt."""
    assert item["quest_id"] == ""
    assert item["prompt"] == ""


def assert_status_shape(status: dict) -> None:
    missing = STATUS_KEYS - status.keys()
    assert not missing, f"status missing keys: {sorted(missing)}"
    assert status["device_id"].startswith("qc-")
    assert status["mode"] in NETWORK_MODES
    assert status["time_source"] in TIME_SOURCES
    assert status["capture_mode"] in CAPTURE_MODES
    assert isinstance(status["tz"], str) and status["tz"]
    assert isinstance(status["utc_offset"], int)
    assert isinstance(status["captures"], int)
    assert status["captures"] >= 0
    assert isinstance(status["uptime"], int)
    assert isinstance(status["index_ready"], bool)
    assert isinstance(status["card"], dict)
    assert {"mounted", "total", "used"} <= status["card"].keys()
    assert isinstance(status["quest"], dict)
    assert {"id", "prompt"} <= status["quest"].keys()
    assert_iso_time(status["time"])
    assert status["time"].startswith(status["date"])
    dt.date.fromisoformat(status["date"])


def assert_capture_page(page: dict, *, limit: int, total: int | None = None) -> None:
    assert isinstance(page.get("items"), list)
    assert 0 <= len(page["items"]) <= limit
    assert isinstance(page.get("next"), str)
    assert isinstance(page.get("total"), int)
    if total is not None:
        assert page["total"] == total
    for item in page["items"]:
        missing = CAPTURE_KEYS - item.keys()
        assert not missing, f"capture missing keys: {sorted(missing)}"
        assert item["id"]
        assert item["url"] == f"/captures/{item['id']}.jpg"
        assert isinstance(item["bytes"], int)
        assert_iso_time(item["captured_at"])
        assert item["time_source"] in TIME_SOURCES


def assert_jpeg_response(response) -> None:
    response.raise_for_status()
    assert response.headers["Content-Type"].split(";")[0] == "image/jpeg"
    assert JPEG_MAGIC == response.content[:3]
    assert len(response.content) == int(response.headers["Content-Length"])


def assert_no_passwords(payload: dict) -> None:
    serialized = json.dumps(payload)
    for forbidden in ('"pass"', '"passphrase"', '"password"'):
        assert forbidden not in serialized

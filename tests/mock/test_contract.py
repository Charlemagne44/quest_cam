"""The mock must implement the same contract the device tests assert."""

from __future__ import annotations

import datetime as dt
import gzip

import pytest
import requests

from tests.api_assertions import (
    assert_capture_page,
    assert_free_shot,
    assert_jpeg_response,
    assert_no_passwords,
    assert_status_shape,
)
from tools.mock_device import MockDevice

pytestmark = pytest.mark.mock


def test_status_and_config(mock: MockDevice) -> None:
    status = requests.get(f"{mock.url}/api/status", timeout=5).json()
    assert_status_shape(status)
    config = requests.get(f"{mock.url}/api/config", timeout=5).json()
    assert config["device_id"] == "qc-TEST01"
    assert config["profiles"] == 2


def test_static_ui_is_gzipped(mock: MockDevice) -> None:
    response = requests.get(
        f"{mock.url}/", headers={"Accept-Encoding": "gzip"}, timeout=5, stream=True
    )
    assert response.status_code == 200
    assert response.headers["Content-Encoding"] == "gzip"
    body = response.raw.read(decode_content=False)
    assert int(response.headers["Content-Length"]) == len(body)
    response.close()
    assert b"Quest Camera" in gzip.decompress(body)


def test_capture_paging(mock: MockDevice) -> None:
    first = requests.get(f"{mock.url}/api/captures?limit=2", timeout=5).json()
    assert_capture_page(first, limit=2, total=30)
    assert first["next"]
    second = requests.get(
        f"{mock.url}/api/captures?limit=2&before={first['next']}", timeout=5
    ).json()
    assert_capture_page(second, limit=2, total=30)
    assert {item["id"] for item in first["items"]}.isdisjoint(
        item["id"] for item in second["items"]
    )


def test_each_capture_keeps_its_quest(mock: MockDevice) -> None:
    page = requests.get(f"{mock.url}/api/captures?limit=24", timeout=5).json()
    assert page["items"]
    tagged = [item for item in page["items"] if item["quest_id"]]
    free = [item for item in page["items"] if not item["quest_id"]]
    # The seeded gallery mixes quest photos and free shots.
    assert tagged and free
    for item in tagged:
        assert item["prompt"]
        assert item["captured_at"]
    for item in free:
        assert_free_shot(item)
        assert item["captured_at"]


def test_capture_timestamps_carry_the_local_offset(mock: MockDevice) -> None:
    page = requests.get(f"{mock.url}/api/captures?limit=24", timeout=5).json()
    for item in page["items"]:
        assert not item["captured_at"].endswith("Z")
        assert item["captured_at"].endswith("-05:00")


def test_jpeg_and_delete(mock: MockDevice) -> None:
    page = requests.get(f"{mock.url}/api/captures?limit=1", timeout=5).json()
    item = page["items"][0]
    response = requests.get(f"{mock.url}{item['url']}", timeout=5)
    assert_jpeg_response(response)
    assert response.headers["Cache-Control"].endswith("immutable")

    deleted = requests.delete(f"{mock.url}/api/captures/{item['id']}", timeout=5)
    assert deleted.status_code == 200
    assert requests.get(f"{mock.url}{item['url']}", timeout=5).status_code == 404
    assert requests.delete(f"{mock.url}/api/captures/{item['id']}", timeout=5).status_code == 404
    assert requests.get(f"{mock.url}/api/captures?limit=1", timeout=5).json()["total"] == 29


def test_time_and_quests(mock: MockDevice) -> None:
    status = requests.get(f"{mock.url}/api/status", timeout=5).json()
    status_time = dt.datetime.fromisoformat(status["time"])
    epoch = int(status_time.timestamp()) + 60
    response = requests.post(f"{mock.url}/api/time", json={"epoch": epoch}, timeout=5)
    assert response.status_code == 200
    assert response.json()["source"] == "browser"

    before = requests.get(f"{mock.url}/api/quests", timeout=5).json()
    bad = requests.post(f"{mock.url}/api/quests", data="[{\"id\":\"x\"}]", timeout=5)
    assert bad.status_code == 400
    assert requests.get(f"{mock.url}/api/quests", timeout=5).json() == before

    good = requests.post(
        f"{mock.url}/api/quests",
        data='[{"id":"a","prompt":"A"},{"id":"b","prompt":"B"}]',
        headers={"Content-Type": "application/json"},
        timeout=5,
    )
    assert good.status_code == 200
    assert good.json()["count"] == 2


def test_time_zone_sets_local_time_and_date(mock: MockDevice) -> None:
    default = requests.get(f"{mock.url}/api/status", timeout=5).json()
    assert default["tz"] == "UTC0"
    assert default["utc_offset"] == 0
    assert default["time"].endswith("+00:00")

    eastern = "EST5EDT,M3.2.0,M11.1.0"
    response = requests.post(f"{mock.url}/api/time", json={"tz": eastern}, timeout=5)
    assert response.status_code == 200
    assert response.json()["tz"] == eastern

    status = requests.get(f"{mock.url}/api/status", timeout=5).json()
    assert_status_shape(status)
    assert status["tz"] == eastern
    assert status["utc_offset"] == -5 * 3600
    assert status["time"].endswith("-05:00")
    # Only the zone changed, so the instant is the same and the date follows it.
    before = dt.datetime.fromisoformat(default["time"])
    after = dt.datetime.fromisoformat(status["time"])
    assert abs((before - after).total_seconds()) < 5


def test_time_zone_and_epoch_in_one_request(mock: MockDevice) -> None:
    status = requests.get(f"{mock.url}/api/status", timeout=5).json()
    epoch = int(dt.datetime.fromisoformat(status["time"]).timestamp()) + 60
    response = requests.post(
        f"{mock.url}/api/time",
        json={"epoch": epoch, "tz": "IST-5:30"},
        timeout=5,
    )
    assert response.status_code == 200
    body = response.json()
    assert body["tz"] == "IST-5:30"
    assert body["source"] == "browser"
    assert body["time"].endswith("+05:30")


@pytest.mark.parametrize("tz", ["", "Mars/Olympus", "EST5EDT", "EST5EDT,M13.1.0,M1.1.0"])
def test_invalid_time_zone_is_rejected(mock: MockDevice, tz: str) -> None:
    response = requests.post(f"{mock.url}/api/time", json={"tz": tz}, timeout=5)
    assert response.status_code == 400
    assert requests.get(f"{mock.url}/api/status", timeout=5).json()["tz"] == "UTC0"


def test_capture_mode_toggles(mock: MockDevice) -> None:
    status = requests.get(f"{mock.url}/api/status", timeout=5).json()
    assert status["capture_mode"] == "quest"

    response = requests.post(f"{mock.url}/api/mode", json={"mode": "free"}, timeout=5)
    assert response.status_code == 200
    assert response.json()["mode"] == "free"
    status = requests.get(f"{mock.url}/api/status", timeout=5).json()
    assert status["capture_mode"] == "free"
    # The network mode is a separate field and is not clobbered.
    assert status["mode"] == "online"
    # Today's quest is still reported, so the page can offer the way back.
    assert status["quest"]["id"]

    response = requests.post(f"{mock.url}/api/mode", json={"mode": "quest"}, timeout=5)
    assert response.status_code == 200
    assert (
        requests.get(f"{mock.url}/api/status", timeout=5).json()["capture_mode"] == "quest"
    )


@pytest.mark.parametrize("body", [{"mode": "bogus"}, {"mode": ""}, {}])
def test_capture_mode_rejects_bad_values(mock: MockDevice, body: dict) -> None:
    response = requests.post(f"{mock.url}/api/mode", json=body, timeout=5)
    assert response.status_code == 400


def test_update_check_can_probe_an_unsaved_url(mock: MockDevice) -> None:
    before = requests.get(f"{mock.url}/api/update", timeout=5).json()
    assert before["url"] == ""

    checked = requests.post(
        f"{mock.url}/api/update/check",
        json={"url": "https://firmware.example/questcam"},
        timeout=5,
    ).json()
    assert checked["ok"] is True
    assert checked["state"] == "available"
    assert checked["pending"]["version"] == "3.6"

    after = requests.get(f"{mock.url}/api/update", timeout=5).json()
    assert after["url"] == ""
    assert after["state"] == "available"


def test_networks_never_include_passwords(mock: MockDevice) -> None:
    data = requests.get(f"{mock.url}/api/networks", timeout=5).json()
    assert_no_passwords(data)
    assert len(data["nets"]) == 2
    assert data["nets"][0]["connected"] is True


def test_access_point_mode_and_captive_portal() -> None:
    from tools.mock_device import MockDevice

    server = MockDevice(captures=0, ap=True).start()
    try:
        status = requests.get(f"{server.url}/api/status", timeout=5).json()
        assert status["mode"] == "ap"
        assert status["ap_active"] is True
        for probe in ("/generate_204", "/hotspot-detect.html", "/connecttest.txt", "/ncsi.txt"):
            response = requests.get(f"{server.url}{probe}", timeout=5, allow_redirects=False)
            assert response.status_code == 302
            assert response.headers["Location"] == "http://192.168.4.1/"
    finally:
        server.stop()

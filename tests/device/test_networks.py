"""Wi-Fi read paths and safe validation. Mutating profile tests are opt-in."""

from __future__ import annotations

import pytest

from tests.api_assertions import assert_no_passwords
from tests.device.client import Device

pytestmark = pytest.mark.device


def test_network_list_never_leaks_passwords(device: Device) -> None:
    data = device.json("/api/networks")
    assert_no_passwords(data)
    assert data["mode"] in {"boot", "scanning", "connecting", "online", "ap"}
    assert data["ap_ssid"]
    for network in data["nets"]:
        assert {"ssid", "prio", "hidden", "connected"} <= network.keys()
        assert isinstance(network["prio"], int)
        assert isinstance(network["hidden"], bool)
        assert isinstance(network["connected"], bool)


def test_network_validation_does_not_mutate(device: Device) -> None:
    before = device.json("/api/networks")
    assert device.post_json("/api/networks", {"ssid": ""}).status_code == 400
    assert device.delete("/api/networks").status_code == 400
    assert device.delete("/api/networks?ssid=no-such-network").status_code == 404
    after = device.json("/api/networks")
    assert after["nets"] == before["nets"]


def test_captive_portal_probes(device: Device) -> None:
    if "192.168.4.1" not in device.base_url:
        pytest.skip("only meaningful while the access point is active")
    for probe in ("/generate_204", "/hotspot-detect.html", "/connecttest.txt", "/ncsi.txt"):
        response = device.get(probe, allow_redirects=False)
        assert response.status_code == 302
        assert response.headers["Location"] == "http://192.168.4.1/"


def test_scan_returns_usable_rows(device: Device) -> None:
    data = device.json("/api/networks/scan")
    assert isinstance(data["nets"], list)
    assert data["count"] == len(data["nets"])
    for network in data["nets"]:
        assert {"ssid", "rssi", "auth", "known"} <= network.keys()
        assert isinstance(network["rssi"], int)
        assert isinstance(network["known"], bool)

"""Status and config contract used by every tab of the UI."""

from __future__ import annotations

import pytest

from tests.api_assertions import assert_status_shape
from tests.device.client import Device

pytestmark = pytest.mark.device


def test_status_shape(device: Device) -> None:
    status = device.json("/api/status")
    assert_status_shape(status)
    assert status["ip"] or status["mode"] == "boot"


def test_config_shape(device: Device) -> None:
    config = device.json("/api/config")
    assert config["device_id"].startswith("qc-")
    assert config["hostname"]
    assert config["fw"]
    assert config["ap_ssid"]
    assert isinstance(config["profiles"], int)


def test_index_is_ready_or_has_an_error(device: Device) -> None:
    status = device.json("/api/status")
    if not status["index_ready"]:
        assert status["index_error"]

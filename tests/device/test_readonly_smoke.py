"""A five-request smoke test for flashing day."""

from __future__ import annotations

import pytest

from tests.api_assertions import assert_capture_page, assert_status_shape
from tests.device.client import Device

pytestmark = pytest.mark.device


def test_smoke(device: Device) -> None:
    assert device.get("/").status_code == 200
    assert_status_shape(device.json("/api/status"))
    assert_capture_page(device.json("/api/captures?limit=1"), limit=1)
    assert device.get("/api/config").status_code == 200
    assert device.get("/api/quests").status_code == 200

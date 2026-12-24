"""Clock and quest-bank mutations, with state restored where practical."""

from __future__ import annotations

import datetime as dt
import json

import pytest

from tests.device.client import Device

pytestmark = pytest.mark.device


def _epoch_from_status(status: dict) -> int:
    value = status["time"].replace("Z", "+00:00")
    return int(dt.datetime.fromisoformat(value).timestamp())


@pytest.mark.destructive
def test_browser_time_is_accepted(device: Device, allow_destructive: bool) -> None:
    if not allow_destructive:
        pytest.skip("needs --allow-destructive")
    status = device.json("/api/status")
    epoch = max(int(dt.datetime.now(dt.timezone.utc).timestamp()), _epoch_from_status(status)) + 60
    response = device.post_json("/api/time", {"epoch": epoch})
    assert response.status_code == 200
    payload = response.json()
    assert payload["ok"] is True
    assert payload["source"] == "browser"
    assert payload["epoch"] == epoch

    updated = device.json("/api/status")
    assert updated["time_source"] == "browser"
    assert _epoch_from_status(updated) >= epoch


@pytest.mark.parametrize("epoch", [0, 1, 1577836799, 4133980800])
def test_implausible_time_is_rejected(device: Device, epoch: int) -> None:
    response = device.post_json("/api/time", {"epoch": epoch})
    assert response.status_code == 400
    assert "epoch" in response.json()["error"]


def test_time_rejects_bad_body(device: Device) -> None:
    response = device.request("POST", "/api/time", data="not json")
    assert response.status_code == 400


def test_quest_bank_get(device: Device) -> None:
    bank = device.json("/api/quests")
    assert isinstance(bank["items"], list)
    assert bank["count"] == len(bank["items"])
    assert bank["count"] > 0
    for quest in bank["items"]:
        assert quest["id"]
        assert quest["prompt"]


def test_invalid_quest_bank_does_not_replace_active_bank(device: Device) -> None:
    before = device.json("/api/quests")
    response = device.request(
        "POST",
        "/api/quests",
        data='[{"id":"broken"}]',
        headers={"Content-Type": "application/json"},
    )
    assert response.status_code == 400
    after = device.json("/api/quests")
    assert after == before


@pytest.mark.destructive
def test_valid_quest_bank_roundtrip(device: Device, allow_destructive: bool) -> None:
    if not allow_destructive:
        pytest.skip("needs --allow-destructive")
    original = device.json("/api/quests")["items"]
    replacement = [
        {"id": "test01", "prompt": "Test quest one"},
        {"id": "test02", "prompt": "Test quest two"},
    ]
    try:
        response = device.request(
            "POST",
            "/api/quests",
            data=json.dumps(replacement),
            headers={"Content-Type": "application/json"},
        )
        assert response.status_code == 200
        assert response.json()["count"] == 2
        assert device.json("/api/quests")["items"] == replacement
    finally:
        response = device.request(
            "POST",
            "/api/quests",
            data=json.dumps(original),
            headers={"Content-Type": "application/json"},
        )
        assert response.status_code == 200

"""Gallery API: paging, JPEG streaming, cache headers, delete."""

from __future__ import annotations

import pytest

from tests.api_assertions import assert_capture_page, assert_jpeg_response
from tests.device.client import Device

pytestmark = pytest.mark.device


def test_first_page(device: Device) -> None:
    page = device.json("/api/captures?limit=5")
    assert_capture_page(page, limit=5)
    if page["items"]:
        assert page["items"][0]["id"] > page["items"][-1]["id"] or page["total"] == 1


def test_limit_is_clamped(device: Device) -> None:
    page = device.json("/api/captures?limit=999")
    assert_capture_page(page, limit=24)


def test_default_limit(device: Device) -> None:
    page = device.json("/api/captures")
    assert_capture_page(page, limit=24)


def test_paging_cursor_has_no_duplicates(device: Device) -> None:
    first = device.json("/api/captures?limit=2")
    assert_capture_page(first, limit=2)
    if not first["next"]:
        pytest.skip("need at least three captures to page")

    second = device.json(f"/api/captures?limit=2&before={first['next']}")
    assert_capture_page(second, limit=2)
    first_ids = {item["id"] for item in first["items"]}
    second_ids = {item["id"] for item in second["items"]}
    assert first_ids.isdisjoint(second_ids)


def test_unknown_cursor_is_empty(device: Device) -> None:
    page = device.json("/api/captures?limit=5&before=does-not-exist")
    assert_capture_page(page, limit=5)
    assert page["items"] == []


def test_jpeg_is_streamed_with_immutable_cache(device: Device, one_capture: dict) -> None:
    response = device.get(one_capture["url"])
    assert_jpeg_response(response)
    assert response.headers["Cache-Control"] == "public, max-age=31536000, immutable"
    assert len(response.content) == one_capture["bytes"]


def test_missing_jpeg_is_404(device: Device) -> None:
    response = device.get("/captures/capture_00000000_999999.jpg")
    assert response.status_code == 404


@pytest.mark.parametrize("path", ["/captures/not-a-jpg", "/captures/.jpg", "/captures/a%2fb.jpg"])
def test_invalid_capture_path(device: Device, path: str) -> None:
    response = device.get(path)
    assert response.status_code in (400, 404)


@pytest.mark.destructive
def test_delete_removes_file_and_index_row(
    device: Device, request: pytest.FixtureRequest, allow_destructive: bool
) -> None:
    if not allow_destructive:
        pytest.skip("needs --allow-destructive")
    one_capture = request.getfixturevalue("one_capture")
    before = device.json("/api/captures?limit=1")
    response = device.delete(f"/api/captures/{one_capture['id']}")
    assert response.status_code == 200
    assert response.json()["ok"] is True
    assert device.get(one_capture["url"]).status_code == 404

    after = device.json("/api/captures?limit=1")
    assert after["total"] == before["total"] - 1
    assert device.delete(f"/api/captures/{one_capture['id']}").status_code == 404

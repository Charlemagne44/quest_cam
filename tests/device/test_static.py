"""Static UI serving: gzip, cache policy, recovery/404, path safety."""

from __future__ import annotations

import gzip
import http.client
from urllib.parse import urlparse

import pytest

from tests.device.client import Device

pytestmark = pytest.mark.device


def test_index_is_served_uncached(device: Device) -> None:
    response = device.get("/", headers={"Accept-Encoding": "identity"})
    assert response.status_code == 200
    assert response.headers["Content-Type"].split(";")[0] == "text/html"
    assert response.headers["Cache-Control"] == "no-cache"
    assert "Quest Camera" in response.text
    assert "content-encoding" not in response.headers


def test_precompressed_index_is_valid(device: Device) -> None:
    body, response = device.raw_gzip("/")
    assert response.status == 200
    assert response.getheader("Content-Encoding") == "gzip"
    assert response.getheader("Cache-Control") == "no-cache"
    assert int(response.getheader("Content-Length")) == len(body)
    html = gzip.decompress(body)
    assert b"<!doctype html>" in html.lower()
    assert b"Quest Camera" in html


def test_favicon_is_empty(device: Device) -> None:
    response = device.get("/favicon.ico")
    assert response.status_code == 204
    assert response.content == b""


def test_unknown_static_path_is_404(device: Device) -> None:
    response = device.get("/definitely-not-here.txt")
    assert response.status_code == 404


@pytest.mark.parametrize(
    "path",
    [
        "/%2e%2e/%2e%2e/etc/passwd",
        "/%2e%2e/etc/passwd",
        "/a/%2e%2e/%2e%2e/etc/passwd",
        "/..%2f..%2fetc%2fpasswd",
        "/%00",
        "/a%5cb",
        "/a:b",
    ],
)
def test_path_traversal_is_rejected(device: Device, path: str) -> None:
    parsed = urlparse(device.base_url)
    connection = http.client.HTTPConnection(parsed.hostname, parsed.port or 80, timeout=10)
    connection.request("GET", path)
    response = connection.getresponse()
    body = response.read()
    connection.close()

    assert response.status in (400, 404)
    assert b"root:" not in body
    assert b"passwd" not in body


def test_static_path_cannot_escape_www(device: Device) -> None:
    # The page is the only thing at /www; a traversal that succeeds would expose
    # e.g. /quests/quests.json.
    response = device.get("/../quests/quests.json")
    assert response.status_code != 200 or b"quests" not in response.content

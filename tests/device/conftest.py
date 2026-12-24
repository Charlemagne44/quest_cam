"""Fixtures for the real-device acceptance suite.

Run with a camera on the network and (optionally) USB:

    pytest tests/device --device-url http://questcam.local \
        --device-serial /dev/cu.usbmodem1101 --allow-destructive

Without --device-url every test in this directory is skipped, so a normal
`pytest` run stays offline.
"""

from __future__ import annotations

import time

import pytest
import requests

from tests.device.client import Device, SerialConsole


def _find_serial_port() -> str | None:
    try:
        from serial.tools import list_ports
    except ImportError:
        return None

    for port in list_ports.comports():
        haystack = " ".join(
            str(part or "")
            for part in (port.device, port.description, port.hwid, port.manufacturer)
        ).lower()
        if (
            "303a" in haystack  # Espressif USB VID
            or "espressif" in haystack
            or "usbmodem" in haystack
            or "usbserial" in haystack
        ):
            return port.device
    return None


@pytest.fixture(scope="session")
def device_url(pytestconfig: pytest.Config) -> str:
    raw = pytestconfig.getoption("--device-url")
    if not raw:
        pytest.skip(
            "no device configured; pass --device-url http://questcam.local "
            "(or set QUESTCAM_URL)"
        )

    url = raw.rstrip("/")
    deadline = time.monotonic() + 20
    last_error: Exception | None = None
    while time.monotonic() < deadline:
        try:
            response = requests.get(f"{url}/api/status", timeout=3)
            response.raise_for_status()
            return url
        except Exception as error:  # noqa: BLE001 - surfaced below
            last_error = error
            time.sleep(0.5)
    pytest.fail(f"device at {url} is not answering /api/status: {last_error}")


@pytest.fixture(scope="session")
def device(device_url: str) -> Device:
    client = Device(device_url)
    yield client
    client.session.close()


@pytest.fixture(scope="session")
def serial_console(pytestconfig: pytest.Config) -> SerialConsole | None:
    port = pytestconfig.getoption("--device-serial") or _find_serial_port()
    if not port:
        yield None
        return
    console = SerialConsole(port, pytestconfig.getoption("--device-baud"))
    yield console
    console.close()


@pytest.fixture(scope="session")
def require_serial(serial_console: SerialConsole | None) -> SerialConsole:
    if serial_console is None:
        pytest.skip("needs a serial port; pass --device-serial or QUESTCAM_SERIAL")
    return serial_console


@pytest.fixture
def one_capture(device: Device, serial_console: SerialConsole | None) -> dict:
    """Return a capture, taking one over serial when the card is empty."""
    page = device.json("/api/captures?limit=1")
    if page["items"]:
        return page["items"][0]
    if page["total"] != 0:
        pytest.skip("device has no indexed captures; run INDEX REBUILD")
    if serial_console is None:
        pytest.skip("card is empty and no serial console is available")

    serial_console.command("SHOT", wait_for="CaptureService: saved", timeout=20)
    deadline = time.monotonic() + 20
    while time.monotonic() < deadline:
        page = device.json("/api/captures?limit=1")
        if page["items"]:
            return page["items"][0]
        time.sleep(0.5)
    pytest.skip("could not create a capture (camera or SD unavailable)")

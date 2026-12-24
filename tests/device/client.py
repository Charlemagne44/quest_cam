"""Small HTTP and serial client for a real Quest Camera."""

from __future__ import annotations

import http.client
import time
from dataclasses import dataclass
from typing import Any
from urllib.parse import urlparse

import requests


class Device:
    def __init__(self, base_url: str, timeout: float = 15.0) -> None:
        self.base_url = base_url.rstrip("/")
        self.timeout = timeout
        self.session = requests.Session()

    def url(self, path: str) -> str:
        return f"{self.base_url}{path}"

    def request(self, method: str, path: str, **kwargs: Any) -> requests.Response:
        kwargs.setdefault("timeout", self.timeout)
        return self.session.request(method, self.url(path), **kwargs)

    def get(self, path: str, **kwargs: Any) -> requests.Response:
        return self.request("GET", path, **kwargs)

    def post_json(self, path: str, payload: Any, **kwargs: Any) -> requests.Response:
        return self.request("POST", path, json=payload, **kwargs)

    def delete(self, path: str, **kwargs: Any) -> requests.Response:
        return self.request("DELETE", path, **kwargs)

    def json(self, path: str, **kwargs: Any) -> dict:
        response = self.get(path, **kwargs)
        response.raise_for_status()
        return response.json()

    def raw_gzip(self, path: str = "/") -> tuple[bytes, http.client.HTTPResponse]:
        """Return the on-the-wire body and response without transparent decoding."""
        parsed = urlparse(self.url(path))
        if parsed.scheme != "http":
            raise ValueError("raw_gzip only supports http:// device URLs")
        connection = http.client.HTTPConnection(
            parsed.hostname, parsed.port or 80, timeout=self.timeout
        )
        connection.request("GET", parsed.path or "/", headers={"Accept-Encoding": "gzip"})
        response = connection.getresponse()
        body = response.read()
        connection.close()
        return body, response

    def wait_for_capture_count(self, previous: int, timeout: float = 20.0) -> int:
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            status = self.json("/api/status")
            if status["captures"] != previous:
                return status["captures"]
            time.sleep(0.5)
        return self.json("/api/status")["captures"]


@dataclass
class SerialConsole:
    """Line-oriented serial console; ignores the firmware's debug chatter."""

    port: str
    baud: int = 115200

    def __post_init__(self) -> None:
        import serial

        self._serial = serial.Serial(self.port, self.baud, timeout=0.2)
        self._serial.reset_input_buffer()

    def close(self) -> None:
        self._serial.close()

    def drain(self) -> str:
        data = bytearray()
        while self._serial.in_waiting:
            data.extend(self._serial.read(self._serial.in_waiting))
        return data.decode("utf-8", "replace")

    def command(self, line: str, wait_for: str | None = None, timeout: float = 10.0) -> str:
        self.drain()
        self._serial.write((line + "\r").encode("utf-8"))
        self._serial.flush()
        if wait_for is None:
            time.sleep(0.4)
            return self.drain()

        deadline = time.monotonic() + timeout
        output = ""
        while time.monotonic() < deadline:
            chunk = self._serial.read(self._serial.in_waiting or 1)
            if chunk:
                output += chunk.decode("utf-8", "replace")
                if wait_for in output:
                    return output
        return output

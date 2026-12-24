"""Shared pytest options for the on-device and browser test suites."""

from __future__ import annotations

import os

import pytest


def pytest_addoption(parser: pytest.Parser) -> None:
    group = parser.getgroup("questcam")
    group.addoption(
        "--device-url",
        default=os.environ.get("QUESTCAM_URL"),
        help="Base URL of a real Quest Camera (env: QUESTCAM_URL)",
    )
    group.addoption(
        "--device-serial",
        default=os.environ.get("QUESTCAM_SERIAL"),
        help="Serial port for the camera (env: QUESTCAM_SERIAL)",
    )
    group.addoption(
        "--device-baud",
        default=int(os.environ.get("QUESTCAM_BAUD", "115200")),
        type=int,
        help="Serial baud rate (default: 115200)",
    )
    group.addoption(
        "--ui-url",
        default=os.environ.get("QUESTCAM_UI_URL"),
        help="Test an existing UI instead of the in-process mock (env: QUESTCAM_UI_URL)",
    )
    group.addoption(
        "--allow-destructive",
        action="store_true",
        help="Allow tests that delete captures, rewrite quests, or change the clock",
    )


@pytest.fixture(scope="session")
def allow_destructive(pytestconfig: pytest.Config) -> bool:
    return bool(pytestconfig.getoption("--allow-destructive"))

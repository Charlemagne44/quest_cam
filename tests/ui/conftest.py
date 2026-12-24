from __future__ import annotations

import pytest

from tools.mock_device import MockDevice


@pytest.fixture
def ui_url(pytestconfig: pytest.Config):
    explicit = pytestconfig.getoption("--ui-url")
    if explicit:
        yield explicit.rstrip("/")
        return

    server = MockDevice(captures=100).start()
    yield server.url
    server.stop()


@pytest.fixture
def ui_is_mock(pytestconfig: pytest.Config) -> bool:
    return not bool(pytestconfig.getoption("--ui-url"))


@pytest.fixture(scope="session")
def browser_context_args(browser_context_args: dict) -> dict:
    return {
        **browser_context_args,
        "viewport": {"width": 390, "height": 844},
        "device_scale_factor": 3,
        "has_touch": True,
        "accept_downloads": True,
    }

from __future__ import annotations

import pytest

from tools.mock_device import MockDevice


@pytest.fixture
def mock() -> MockDevice:
    server = MockDevice(captures=30).start()
    yield server
    server.stop()

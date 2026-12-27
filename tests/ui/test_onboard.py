"""Browser-level tests for the single-file onboard page.

By default each test starts the in-process contract mock. To point the same
tests at a real camera:

    pytest tests/ui --ui-url http://questcam.local

Destructive tests (delete/rebuild) are skipped for a real device unless
--allow-destructive is also passed.
"""

from __future__ import annotations

import io
import zipfile

import pytest
from playwright.sync_api import Page, expect

JPEG_MAGIC = b"\xff\xd8\xff"

pytestmark = pytest.mark.ui


def open_page(page: Page, url: str) -> list[str]:
    errors: list[str] = []
    page.on("pageerror", lambda error: errors.append(str(error)))
    page.goto(url, wait_until="domcontentloaded")
    expect(page.locator("#status")).to_contain_text("photos", timeout=15_000)
    expect(page.locator("#quest-prompt")).not_to_have_text("Loading…", timeout=10_000)
    return errors


def open_gallery(page: Page, url: str) -> list[str]:
    errors = open_page(page, url)
    page.locator('nav button[data-view="gallery"]').click()
    expect(page.locator("#gallery-empty, .thumb, .stack-toggle").first).to_be_visible(
        timeout=10_000
    )
    return errors


# The gallery groups photos into one stack per day and quest (or free shots).
# A stack of 2+ photos is a collapsed `.stack-tile` until tapped; a lone photo
# is a plain `.thumb`. These helpers hide that from tests that only care about
# individual photos.
GROUP_ROOT = "#grid .grid > :is(.thumb, .stack-tile, .stack-open)"


def expand_all(page: Page) -> None:
    tiles = page.locator(".stack-tile")
    while tiles.count():
        tiles.first.click()


PHOTO_COUNT_JS = """() => document.querySelectorAll('.thumb').length +
    [...document.querySelectorAll('.stack-tile')]
      .reduce((sum, tile) => sum + Number(tile.dataset.count), 0)"""


def photo_count(page: Page) -> int:
    """Photos in the gallery, whether or not their stacks are expanded."""
    return page.evaluate(PHOTO_COUNT_JS)


def wait_for_photo_count(page: Page, expected: int, timeout: int = 15_000) -> None:
    page.wait_for_function(f"({PHOTO_COUNT_JS})() === {expected}", timeout=timeout)


def capture_total(page: Page) -> int:
    return page.evaluate(
        "async () => (await (await fetch('/api/status')).json()).captures"
    )


def require_captures(page: Page) -> None:
    if page.locator(".thumb, .stack-toggle").count() == 0:
        pytest.skip("the device has no captures")


def newest_capture(page: Page) -> dict:
    return page.evaluate(
        "async () => ((await (await fetch('/api/captures?limit=1')).json()).items || [])[0]"
    )


def expected_quest(capture: dict) -> str:
    prompt = (capture.get("prompt") or "").strip()
    if prompt:
        return prompt
    quest_id = (capture.get("quest_id") or "").strip()
    return f"Quest {quest_id}" if quest_id else "Free shot"


def expected_time(capture: dict) -> str:
    return capture["captured_at"][:16].replace("T", " ")


def assert_clean(errors: list[str]) -> None:
    assert errors == []


def test_page_loads_quest_and_status(page: Page, ui_url: str) -> None:
    errors = open_page(page, ui_url)
    expect(page.locator("#quest-id")).to_contain_text("Quest")
    expect(page.locator("#quest-stats")).to_contain_text("Photos")
    assert_clean(errors)


def test_gallery_paginates_and_lazy_images_decode(page: Page, ui_url: str) -> None:
    errors = open_gallery(page, ui_url)
    require_captures(page)
    expand_all(page)

    first_image = page.locator(".thumb img").first
    page.wait_for_function(
        "() => { const img = document.querySelector('.thumb img');"
        " return Boolean(img && img.complete && img.naturalWidth > 0); }",
        timeout=10_000,
    )

    more = page.locator("#btn-more")
    if more.is_visible():
        before = photo_count(page)
        expected = min(capture_total(page), before + 24)
        more.click()
        wait_for_photo_count(page, expected)

    assert_clean(errors)


def test_gallery_thumbnail_shows_capture_quest(page: Page, ui_url: str) -> None:
    errors = open_gallery(page, ui_url)
    require_captures(page)
    capture = newest_capture(page)
    assert capture

    # The newest photo leads the first group: a stack tile (or a lone thumb)
    # captioned with its quest and time.
    first = page.locator(GROUP_ROOT).first
    expect(first.locator(".prompt")).to_have_text(expected_quest(capture), timeout=10_000)
    expect(first.locator(".when")).to_contain_text(expected_time(capture))
    assert_clean(errors)


def test_lightbox_shows_capture_quest(page: Page, ui_url: str) -> None:
    errors = open_gallery(page, ui_url)
    require_captures(page)
    capture = newest_capture(page)
    assert capture

    expand_all(page)
    page.locator(".thumb").first.click()
    expect(page.locator("#lightbox")).to_have_class("open")
    expect(page.locator("#lb-prompt")).to_have_text(expected_quest(capture))
    if capture.get("quest_id"):
        expect(page.locator("#lb-quest")).to_have_text(f"Quest {capture['quest_id']}")
    expect(page.locator("#lb-meta")).to_contain_text(expected_time(capture))
    page.locator("#lb-close").click()
    expect(page.locator("#lightbox")).not_to_have_class("open")
    assert_clean(errors)


def test_free_shots_are_captioned_without_a_quest(page: Page, ui_url: str, ui_is_mock: bool) -> None:
    if not ui_is_mock:
        pytest.skip("needs the mock's seeded free shots")
    errors = open_gallery(page, ui_url)
    expect(page.locator(".stack-tile .prompt.free").first).to_have_text(
        "Free shot", timeout=10_000
    )
    expand_all(page)
    expect(page.locator(".thumb .prompt.free").first).to_have_text("Free shot")
    page.locator(".thumb:has(.prompt.free)").first.click()
    expect(page.locator("#lightbox")).to_have_class("open")
    expect(page.locator("#lb-quest")).to_have_text("Free shot")
    expect(page.locator("#lb-prompt")).to_have_text("No prompt")
    expect(page.locator("#lb-meta")).to_contain_text("(UTC-05:00)")
    page.locator("#lb-close").click()
    assert_clean(errors)


def test_free_shoot_toggle_switches_the_quest_card(
    page: Page, ui_url: str, ui_is_mock: bool
) -> None:
    if not ui_is_mock:
        pytest.skip("changes the real device's mode")
    errors = open_page(page, ui_url)
    expect(page.locator("#btn-mode")).to_have_text("Free shoot")
    page.locator("#btn-mode").click()
    expect(page.locator("#quest-id")).to_contain_text("Free shoot", timeout=10_000)
    expect(page.locator("#quest-prompt")).to_contain_text("No prompt")
    expect(page.locator("#quest-today")).to_be_visible()
    expect(page.locator("#btn-mode")).to_have_text("Back to quest")
    page.locator("#btn-mode").click()
    expect(page.locator("#quest-id")).to_contain_text("Quest", timeout=10_000)
    expect(page.locator("#btn-mode")).to_have_text("Free shoot")
    assert_clean(errors)


def test_time_zone_picker_updates_the_device(
    page: Page, ui_url: str, ui_is_mock: bool
) -> None:
    if not ui_is_mock:
        pytest.skip("changes the real device's time zone")
    errors = open_page(page, ui_url)
    page.locator('nav button[data-view="settings"]').click()
    select = page.locator("#tz-select")
    expect(select).to_be_visible()
    select.select_option("EST5EDT,M3.2.0,M11.1.0")
    expect(page.locator("#set-clock")).to_contain_text("Eastern (US/Canada)", timeout=10_000)
    expect(page.locator("#set-clock")).to_contain_text("-05:00")
    assert_clean(errors)


def test_lightbox_download_is_a_jpeg(page: Page, ui_url: str, tmp_path) -> None:
    errors = open_gallery(page, ui_url)
    require_captures(page)
    expand_all(page)
    page.locator(".thumb").first.click()
    expect(page.locator("#lightbox")).to_have_class("open")
    with page.expect_download(timeout=15_000) as download_info:
        page.locator("#lb-download").click()
    target = tmp_path / "download.jpg"
    download_info.value.save_as(target)
    assert target.read_bytes()[:3] == JPEG_MAGIC
    page.locator("#lb-close").click()
    expect(page.locator("#lightbox")).not_to_have_class("open")
    assert_clean(errors)


def test_download_all_produces_a_valid_zip(page: Page, ui_url: str, tmp_path) -> None:
    errors = open_gallery(page, ui_url)
    require_captures(page)
    with page.expect_download(timeout=180_000) as download_info:
        page.locator("#btn-download-all").click()
    target = tmp_path / "quest-camera.zip"
    download_info.value.save_as(target)

    with zipfile.ZipFile(target) as archive:
        assert archive.testzip() is None
        names = archive.namelist()
        assert names
        assert all(name.endswith(".jpg") for name in names)
        for name in names[:3]:
            assert archive.read(name)[:3] == JPEG_MAGIC
    assert_clean(errors)


def test_delete_updates_gallery(
    page: Page, ui_url: str, ui_is_mock: bool, allow_destructive: bool
) -> None:
    if not ui_is_mock and not allow_destructive:
        pytest.skip("needs --allow-destructive for a real device")
    errors = open_gallery(page, ui_url)
    require_captures(page)
    expand_all(page)
    before = photo_count(page)
    page.on("dialog", lambda dialog: dialog.accept())
    page.locator(".thumb").first.click()
    page.locator("#lb-delete").click()
    wait_for_photo_count(page, before - 1)
    expect(page.locator("#lightbox")).not_to_have_class("open")
    assert_clean(errors)


def test_offline_status_is_handled(page: Page, ui_url: str) -> None:
    page.route("**/api/status", lambda route: route.abort())
    page.goto(ui_url, wait_until="domcontentloaded")
    expect(page.locator("#status")).to_have_text("offline", timeout=10_000)


def test_narrow_phone_layout_has_no_horizontal_overflow(page: Page, ui_url: str) -> None:
    page.set_viewport_size({"width": 320, "height": 568})
    errors = open_page(page, ui_url)
    overflow = page.evaluate(
        "() => document.documentElement.scrollWidth - document.documentElement.clientWidth"
    )
    assert overflow <= 1
    assert_clean(errors)


def test_wifi_tab_lists_and_scans(page: Page, ui_url: str) -> None:
    errors = open_page(page, ui_url)
    page.locator('nav button[data-view="networks"]').click()
    expect(page.locator("#net-current")).to_contain_text("Mode", timeout=10_000)
    expect(page.locator("#net-list")).not_to_be_empty()
    page.locator("#btn-scan").click()
    expect(page.locator("#btn-scan")).to_have_text("Scan nearby", timeout=15_000)
    expect(page.locator("#scan-list")).not_to_be_empty(timeout=10_000)
    assert_clean(errors)


def test_settings_rebuild_index(
    page: Page, ui_url: str, ui_is_mock: bool, allow_destructive: bool
) -> None:
    if not ui_is_mock and not allow_destructive:
        pytest.skip("needs --allow-destructive for a real device")
    errors = open_page(page, ui_url)
    page.locator('nav button[data-view="settings"]').click()
    expect(page.locator("#set-device")).to_contain_text("Firmware")
    page.locator("#btn-rebuild").click()
    expect(page.locator("#toast")).to_contain_text("Index rebuilt", timeout=15_000)
    assert_clean(errors)


def test_empty_gallery_shows_empty_state(page: Page) -> None:
    from tools.mock_device import MockDevice

    server = MockDevice(captures=0).start()
    try:
        errors = open_page(page, server.url)
        page.locator('nav button[data-view="gallery"]').click()
        expect(page.locator("#gallery-empty")).to_be_visible(timeout=10_000)
        expect(page.locator("#btn-more")).to_be_hidden()
        assert_clean(errors)
    finally:
        server.stop()


def test_seeded_captures_form_stacks_that_expand_and_collapse(
    page: Page, ui_url: str, ui_is_mock: bool
) -> None:
    if not ui_is_mock:
        pytest.skip("needs the mock's seeded same-day captures")
    errors = open_gallery(page, ui_url)
    first_page = page.evaluate(
        "async () => (await (await fetch('/api/captures?limit=24')).json()).items"
    )
    free_total = sum(1 for item in first_page if not item["quest_id"] and not item["prompt"])
    assert free_total > 1

    # One day, three quests plus free shots: four stacks, no lone photos.
    expect(page.locator(".day")).to_have_count(1)
    expect(page.locator(".stack-tile")).to_have_count(4)
    expect(page.locator(".thumb")).to_have_count(0)

    free = page.locator(".stack-tile:has(.prompt.free)")
    expect(free.locator(".badge")).to_have_text(str(free_total))
    expect(free).to_have_attribute("aria-expanded", "false")

    # Tapping a stack expands it; it does not open the lightbox.
    free.click()
    expect(page.locator("#lightbox")).not_to_have_class("open")
    expect(page.locator(".stack-open")).to_have_count(1)
    expect(page.locator(".stack-open .stack-toggle")).to_have_attribute("aria-expanded", "true")
    expect(page.locator(".stack-open .title.free")).to_have_text("Free shot")
    expect(page.locator(".stack-open .meta")).to_have_text(f"{free_total} photos")
    expect(page.locator(".stack-open .thumb")).to_have_count(free_total)
    expect(page.locator(".thumb")).to_have_count(free_total)
    expect(page.locator(".stack-tile")).to_have_count(3)

    # A photo inside still opens the lightbox.
    page.locator(".stack-open .thumb").first.click()
    expect(page.locator("#lightbox")).to_have_class("open")
    page.locator("#lb-close").click()

    # Tapping the header collapses it again.
    page.locator(".stack-open .stack-toggle").click()
    expect(page.locator(".stack-open")).to_have_count(0)
    expect(page.locator(".thumb")).to_have_count(0)
    expect(page.locator(".stack-tile")).to_have_count(4)
    assert_clean(errors)


def test_expanded_stack_survives_load_more(page: Page, ui_url: str, ui_is_mock: bool) -> None:
    if not ui_is_mock:
        pytest.skip("needs the mock's seeded captures")
    errors = open_gallery(page, ui_url)
    page.locator(".stack-tile:has(.prompt.free)").click()
    before = page.locator(".stack-open .thumb").count()
    page.locator("#btn-more").click()
    # Older free shots from the same day join the open stack.
    expect(page.locator(".stack-open .thumb")).not_to_have_count(before, timeout=15_000)
    expect(page.locator(".stack-open")).to_have_count(1)
    expect(page.locator(".stack-open .stack-toggle")).to_have_attribute("aria-expanded", "true")
    assert_clean(errors)


def test_deleting_down_to_one_photo_unstacks(page: Page) -> None:
    from tools.mock_device import MockDevice

    # Six captures: q01 x2, q02 x2, q03 and one free shot on their own.
    server = MockDevice(captures=6).start()
    try:
        errors = open_gallery(page, server.url)
        expect(page.locator(".stack-tile")).to_have_count(2)
        expect(page.locator(".thumb")).to_have_count(2)

        page.on("dialog", lambda dialog: dialog.accept())
        page.locator(".stack-tile").first.click()
        expect(page.locator(".stack-open .thumb")).to_have_count(2)
        page.locator(".stack-open .thumb").first.click()
        page.locator("#lb-delete").click()

        # The q01 stack is down to one photo: a plain captioned thumb, no stack.
        expect(page.locator(".stack-open")).to_have_count(0)
        expect(page.locator(".stack-tile")).to_have_count(1)
        expect(page.locator(".thumb")).to_have_count(3)
        expect(page.locator(".thumb .prompt", has_text="Find a strong shadow")).to_have_count(1)
        assert photo_count(page) == 5
        assert_clean(errors)
    finally:
        server.stop()


def test_check_now_probes_the_typed_url_without_saving(
    page: Page, ui_url: str, ui_is_mock: bool
) -> None:
    if not ui_is_mock:
        pytest.skip("needs the mock update host")
    errors = open_page(page, ui_url)
    page.locator('nav button[data-view="settings"]').click()
    expect(page.locator("#upd-status")).to_contain_text("No update source configured")
    page.locator("#upd-url").fill("https://firmware.example/questcam")
    page.locator("#btn-upd-check").click()
    expect(page.locator("#upd-status")).to_contain_text("Update available: 1.5", timeout=10_000)
    expect(page.locator("#upd-url")).to_have_value("https://firmware.example/questcam")
    expect(page.locator("#btn-upd-apply")).to_be_enabled()
    saved = page.evaluate("() => fetch('/api/update').then((r) => r.json())")
    assert saved["url"] == ""
    assert_clean(errors)


@pytest.mark.parametrize(
    ("scheme", "background"),
    [("light", "rgb(255, 255, 255)"), ("dark", "rgb(0, 0, 0)")],
)
def test_theme_follows_the_system_color_scheme(page: Page, ui_url: str, scheme: str, background: str) -> None:
    page.emulate_media(color_scheme=scheme)
    errors = open_page(page, ui_url)
    colour = page.evaluate("() => getComputedStyle(document.body).backgroundColor")
    assert colour == background
    assert_clean(errors)

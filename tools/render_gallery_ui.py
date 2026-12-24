#!/usr/bin/env python3
"""Capture Gallery-tab screenshots for the quick-start Fig. 11.

Starts the in-process mock camera, seeds a small curated gallery (one stack
with a count badge, one lone thumbnail, one Free shot), then screenshots the
live web UI at desktop and phone widths in light and dark themes. The four
plates are composited onto the quick-start paper into
``docs/quickstart/assets/figures/gallery-ui.png``.

    .venv/bin/python tools/render_gallery_ui.py

Run from the repository root. Needs Playwright Chromium and Pillow (already
in ``.venv``).
"""

from __future__ import annotations

import datetime as dt
import io
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont
from playwright.sync_api import sync_playwright

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from tools.mock_device import Capture, MockDevice, _iso  # noqa: E402
FIGURE_OUT = ROOT / "docs" / "quickstart" / "assets" / "figures"
FONT_DIR = ROOT / ".tools" / "fonts"

INK = (38, 44, 43)
PAPER = (244, 239, 228)
MUTED = (110, 106, 94)
COPPER = (184, 115, 51)

# Camera-local day used by the seeded gallery and the mock clock.
SHOT_EPOCH = 1791829445  # 2026-10-12T18:24:05Z
SHOT_OFFSET = -5 * 3600  # EST
SHOT_DATE = "2026-10-12"

DESKTOP = {"width": 1180, "height": 760}
PHONE = {"width": 390, "height": 760}
SCALE = 2


def _jpeg_bytes(image: Image.Image, quality: int = 72) -> bytes:
    buffer = io.BytesIO()
    image.convert("RGB").save(buffer, format="JPEG", quality=quality, optimize=True)
    return buffer.getvalue()


def _photo(seed: int, kind: str) -> bytes:
    """VGA grayscale stand-ins that read as photos at thumbnail size."""
    width, height = 640, 480
    image = Image.new("L", (width, height), 28 + (seed * 17) % 40)
    draw = ImageDraw.Draw(image)

    if kind == "gap":
        # Vertical gap / negative space — matches "The space between things".
        draw.rectangle((0, 0, width, height), fill=42)
        draw.rectangle((0, 0, 250, height), fill=210)
        draw.rectangle((390, 0, width, height), fill=188)
        for y in range(0, height, 18):
            tone = 160 + (y // 18 + seed) % 40
            draw.line((250, y, 390, y), fill=tone)
    elif kind == "shadow":
        draw.rectangle((0, 0, width, height), fill=220)
        draw.polygon([(80, 40), (420, 40), (280, 440), (40, 440)], fill=36)
        draw.ellipse((360, 280, 560, 460), fill=200)
    elif kind == "free":
        draw.rectangle((0, 0, width, height), fill=190)
        for index in range(14):
            y = 40 + index * 30
            shade = 40 + (index * 13 + seed * 7) % 140
            draw.rectangle((60 + index * 8, y, 580 - index * 6, y + 18), fill=shade)
    else:
        cx, cy = 220 + seed * 30, 200 + (seed % 3) * 40
        for radius in range(220, 20, -18):
            tone = 40 + (radius // 2 + seed * 9) % 180
            draw.ellipse((cx - radius, cy - radius, cx + radius, cy + radius), fill=tone)

    # Soft vignette so thumbs don't look like flat UI swatches.
    pixels = image.load()
    for y in range(height):
        for x in range(0, width, 4):
            dx = (x - width / 2) / (width / 2)
            dy = (y - height / 2) / (height / 2)
            falloff = max(0.0, 1.0 - 0.35 * (dx * dx + dy * dy))
            for xx in range(x, min(x + 4, width)):
                pixels[xx, y] = int(pixels[xx, y] * falloff)
    return _jpeg_bytes(image)


def _capture(
    sequence: int,
    minutes_ago: int,
    *,
    quest_id: str,
    prompt: str,
    jpeg: bytes,
) -> Capture:
    timestamp = SHOT_EPOCH - minutes_ago * 60
    local = dt.datetime.fromtimestamp(timestamp + SHOT_OFFSET, dt.timezone.utc)
    return Capture(
        id=f"capture_{local:%Y%m%d}_{sequence:06d}",
        quest_id=quest_id,
        prompt=prompt,
        captured_at=_iso(timestamp, SHOT_OFFSET),
        time_source="ntp",
        data=jpeg,
    )


def seed_gallery(device: MockDevice) -> None:
    """One stack (badge), one lone quest thumb, one Free shot — all today."""
    state = device.state
    state.tz = "EST5"
    state.epoch = SHOT_EPOCH
    state.quests = [
        {"id": "q005", "prompt": "The space between things"},
        {"id": "q001", "prompt": "Find a strong shadow"},
    ]
    # Newest first: three of q005 collapse into a stack with badge "3".
    state.captures = [
        _capture(12, 8, quest_id="q005", prompt="The space between things", jpeg=_photo(1, "gap")),
        _capture(11, 25, quest_id="q005", prompt="The space between things", jpeg=_photo(2, "gap")),
        _capture(10, 41, quest_id="q005", prompt="The space between things", jpeg=_photo(3, "gap")),
        _capture(9, 55, quest_id="", prompt="", jpeg=_photo(4, "free")),
        _capture(8, 70, quest_id="q001", prompt="Find a strong shadow", jpeg=_photo(5, "shadow")),
    ]
    assert state.status()["date"] == SHOT_DATE


def _font(name: str, size: int) -> ImageFont.FreeTypeFont | ImageFont.ImageFont:
    path = FONT_DIR / name
    if path.is_file():
        return ImageFont.truetype(str(path), size)
    return ImageFont.load_default()


def _shot(page, url: str, viewport: dict, scheme: str) -> Image.Image:
    page.set_viewport_size(viewport)
    page.emulate_media(color_scheme=scheme)
    page.goto(url, wait_until="networkidle")
    page.locator('nav button[data-view="gallery"]').click()
    page.wait_for_selector(".thumb, .stack-tile", timeout=10_000)
    page.wait_for_function(
        """() => {
          const imgs = [...document.querySelectorAll('#grid img')];
          return imgs.length > 0 && imgs.every((img) => img.complete && img.naturalWidth > 0);
        }""",
        timeout=10_000,
    )
    page.wait_for_timeout(150)
    # Crop just below the gallery grid so the print plate isn't mostly empty.
    bounds = page.evaluate(
        """() => {
          const grid = document.querySelector('#grid');
          const last = grid && grid.lastElementChild;
          const bottom = last ? last.getBoundingClientRect().bottom : 520;
          return Math.ceil(Math.min(window.innerHeight, bottom + 28));
        }"""
    )
    png = page.screenshot(
        clip={"x": 0, "y": 0, "width": viewport["width"], "height": int(bounds)}
    )
    return Image.open(io.BytesIO(png)).convert("RGB")


def _round_paste(base: Image.Image, shot: Image.Image, origin: tuple[int, int], radius: int = 18) -> None:
    mask = Image.new("L", shot.size, 0)
    draw = ImageDraw.Draw(mask)
    draw.rounded_rectangle((0, 0, shot.size[0] - 1, shot.size[1] - 1), radius=radius, fill=255)
    base.paste(shot, origin, mask)


def compose(plates: dict[str, Image.Image]) -> Image.Image:
    """2×2 plate: desktop/phone × light/dark on quick-start paper."""
    # Scale so desktop plates share one row height; phones keep aspect.
    target_h = 480
    cells: dict[str, Image.Image] = {}
    for key, image in plates.items():
        scale = target_h / image.height
        size = (max(1, round(image.width * scale)), target_h)
        cells[key] = image.resize(size, Image.LANCZOS)

    gap_x = 40
    gap_y = 48
    label_h = 40
    margin = 64
    row_h = target_h
    col_w = max(cells["desktop-light"].width, cells["desktop-dark"].width)
    phone_w = max(cells["phone-light"].width, cells["phone-dark"].width)
    width = margin * 2 + col_w + gap_x + phone_w
    height = margin + label_h + row_h + gap_y + label_h + row_h + margin

    canvas = Image.new("RGB", (width, height), PAPER)
    draw = ImageDraw.Draw(canvas)
    sans = _font("IBMPlexSans-SemiBold.ttf", 28)
    mono = _font("IBMPlexMono-Regular.ttf", 22)

    draw.text((margin, margin - 12), "GALLERY", font=sans, fill=INK)
    draw.line((margin, margin + 24, margin + 120, margin + 24), fill=COPPER, width=3)
    draw.text(
        (width - margin, margin),
        "desktop · phone  ·  light · dark",
        font=mono,
        fill=MUTED,
        anchor="ra",
    )

    layout = [
        ("desktop-light", margin, margin + label_h, "Desktop · light"),
        ("phone-light", margin + col_w + gap_x, margin + label_h, "Phone · light"),
        (
            "desktop-dark",
            margin,
            margin + label_h + row_h + gap_y + label_h - 8,
            "Desktop · dark",
        ),
        (
            "phone-dark",
            margin + col_w + gap_x,
            margin + label_h + row_h + gap_y + label_h - 8,
            "Phone · dark",
        ),
    ]
    for key, x, y, label in layout:
        cell = cells[key]
        ox = x if "desktop" in key else x + max(0, (phone_w - cell.width) // 2)
        draw.text((ox, y - 28), label, font=mono, fill=MUTED)
        _round_paste(canvas, cell, (ox, y), radius=16)
        draw.rounded_rectangle(
            (ox, y, ox + cell.width - 1, y + cell.height - 1),
            radius=16,
            outline=(220, 211, 194),
            width=2,
        )

    # Print master width matches the other quick-start figures.
    if canvas.width != 1600:
        height = round(canvas.height * 1600 / canvas.width)
        canvas = canvas.resize((1600, height), Image.LANCZOS)
    return canvas


def main() -> int:
    FIGURE_OUT.mkdir(parents=True, exist_ok=True)
    device = MockDevice(captures=0).start()
    try:
        seed_gallery(device)
        with sync_playwright() as playwright:
            browser = playwright.chromium.launch()
            context = browser.new_context(device_scale_factor=SCALE)
            page = context.new_page()
            plates = {
                "desktop-light": _shot(page, device.url, DESKTOP, "light"),
                "desktop-dark": _shot(page, device.url, DESKTOP, "dark"),
                "phone-light": _shot(page, device.url, PHONE, "light"),
                "phone-dark": _shot(page, device.url, PHONE, "dark"),
            }
            browser.close()
    finally:
        device.stop()

    for name, image in plates.items():
        path = FIGURE_OUT / f"gallery-{name}.png"
        image.save(path, optimize=True)
        print(f"figures/{path.name}: {image.width}x{image.height}")

    composite = compose(plates)
    out = FIGURE_OUT / "gallery-ui.png"
    composite.save(out, optimize=True)
    print(f"figures/{out.name}: {composite.width}x{composite.height}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

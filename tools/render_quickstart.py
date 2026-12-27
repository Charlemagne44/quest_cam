#!/usr/bin/env python3
"""Render the quick-start screen art and diagrams.

Screens are drawn from the actual Adafruit GFX 5x7 font, using the same
21-character wrap and 10-pixel line spacing as the firmware. Diagrams are
HTML/SVG plates rendered with Playwright.

    .venv/bin/python tools/render_quickstart.py
    .venv/bin/python tools/render_quickstart.py --screens
    .venv/bin/python tools/render_quickstart.py --figures

Fonts are IBM Plex and live in the ignored .tools/fonts directory. The script
downloads them on first use. Run from the repository root.
"""

from __future__ import annotations

import argparse
import io
import json
import re
import urllib.request
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont
from playwright.sync_api import sync_playwright

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "docs" / "quickstart" / "assets" / "src"
SCREEN_OUT = ROOT / "docs" / "quickstart" / "assets" / "screens"
FIGURE_OUT = ROOT / "docs" / "quickstart" / "assets" / "figures"
RENDER_OUT = ROOT / "docs" / "quickstart" / "assets" / "renders"
FONT_DIR = ROOT / ".tools" / "fonts"

INK = (38, 44, 43)
PAPER = (244, 239, 228)
COPPER = (184, 115, 51)
BONE = (220, 211, 194)
SCREEN_BG = (11, 20, 33)
SCREEN_FG = (244, 239, 228)

FONT_URLS = {
    "IBMPlexSans-Regular.ttf": "https://raw.githubusercontent.com/IBM/plex/master/packages/plex-sans/fonts/complete/ttf/IBMPlexSans-Regular.ttf",
    "IBMPlexSans-SemiBold.ttf": "https://raw.githubusercontent.com/IBM/plex/master/packages/plex-sans/fonts/complete/ttf/IBMPlexSans-SemiBold.ttf",
    "IBMPlexMono-Regular.ttf": "https://raw.githubusercontent.com/IBM/plex/master/packages/plex-mono/fonts/complete/ttf/IBMPlexMono-Regular.ttf",
}

FIGURES = {
    "state-diagram.html": "state-diagram.png",
    "gesture-timeline.html": "gesture-timeline.png",
    "file-tree.html": "file-tree.png",
    "power-chart.html": "power-chart.png",
    "first-connection.html": "first-connection.png",
    "inside-callouts.html": "inside-callouts.png",
}

# Final Case v6 renders have a caption baked into the lower-left. Crop above it
# for layout plates.
RENDER_CROPS = {
    "hero-front34.png": ("hero-front34-clean.png", (0, 0, 1600, 1040)),
    "front.png": ("front-clean.png", (0, 0, 1600, 1040)),
    "top34.png": ("top34-clean.png", (0, 0, 1600, 1040)),
    "back34.png": ("back34-clean.png", (0, 0, 1600, 1040)),
    "open-rtc.png": ("open-rtc-clean.png", (0, 0, 1600, 1040)),
    "open-shutter.png": ("open-shutter-clean.png", (0, 0, 1600, 1040)),
    "detail-rtc.png": ("detail-rtc-clean.png", (0, 0, 1600, 1040)),
    "detail-shutter.png": ("detail-shutter-clean.png", (0, 0, 1600, 1040)),
}

# Pre-rendered version 2 (25x25) QR matrices, medium ECC, for the connection
# examples. The firmware generates the same payloads on-device with Nayuki's
# qrcodegen; these fixed examples keep the quick-start renderer dependency-free.
QR_MATRICES = {
    "http://192.168.1.42/": [
        "1111111010111001101111111",
        "1000001010010111001000001",
        "1011101011100011001011101",
        "1011101010111000001011101",
        "1011101011001001101011101",
        "1000001001001001101000001",
        "1111111010101010101111111",
        "0000000010101101000000000",
        "0110101101010110001011111",
        "0001000011101000001100001",
        "1100011001011100101110111",
        "0101110000001110111110010",
        "0011101011000011101101011",
        "0011000000110100011101001",
        "1001101101100010110110111",
        "0101010000100111011101010",
        "1011001010100101111111000",
        "0000000011010010100011111",
        "1111111011110001101010011",
        "1000001000011101100011010",
        "1011101010101000111110011",
        "1011101000110111110010100",
        "1011101011011001110011001",
        "1000001010000100110011010",
        "1111111000011110111100011",
    ],
    "http://192.168.4.1/": [
        "1111111010001001101111111",
        "1000001011011101001000001",
        "1011101011010001001011101",
        "1011101010011000001011101",
        "1011101010110111101011101",
        "1000001000011011001000001",
        "1111111010101010101111111",
        "0000000010111111100000000",
        "0110101101101010001011111",
        "1101100101110000001100001",
        "1111001000111100101110111",
        "1010000000001000111110010",
        "1001011110101001101101011",
        "0100100111001000011101001",
        "1010101101010010110110111",
        "0101100111010101011101010",
        "1001101101001111111111000",
        "0000000010101000100011111",
        "1111111010011001101010011",
        "1000001001010101100011001",
        "1011101011001110111110001",
        "1011101001011101110010100",
        "1011101011010001110011001",
        "1000001010001100110011010",
        "1111111000011100111100011",
    ],
}

# mode: "wrapped" = title + wrapped body; "status" = two unwrapped lines;
# "qr" = centered dark-on-light QR; "qr-caption" = QR left + wrapped text right.
SCREENS = [
    {
        "name": "quest-q005",
        "label": "QUEST q005",
        "mode": "wrapped",
        "line1": "Quest q005",
        "line2": "The space between things",
        "status": "locked",
    },
    {
        "name": "quest-q001",
        "label": "QUEST q001",
        "mode": "wrapped",
        "line1": "Quest q001",
        "line2": "Find a strong shadow",
        "status": "locked",
    },
    {
        "name": "warming-up",
        "label": "WARMING UP",
        "mode": "status",
        "line1": "Warming up...",
        "line2": "q001",
        "status": "locked",
    },
    {
        "name": "capturing",
        "label": "CAPTURING",
        "mode": "status",
        "line1": "Capturing...",
        "line2": "q001",
        "status": "locked",
    },
    {
        "name": "saved",
        "label": "SAVED",
        "mode": "status",
        "line1": "Saved",
        "line2": "q001",
        "status": "locked",
    },
    {
        "name": "saved-free",
        "label": "SAVED / FREE",
        "mode": "status",
        "line1": "Saved",
        "line2": "Free shot",
        "status": "locked",
    },
    {
        "name": "free-shoot",
        "label": "FREE SHOOT",
        "mode": "wrapped",
        "line1": "Free shoot",
        "line2": "No prompt. Hold the button for the quest.",
        "status": "locked",
    },
    {
        "name": "wifi-connected",
        "label": "WI-FI QR",
        "mode": "qr",
        "line1": "Wi-Fi QR",
        "line2": "192.168.1.42",
        "payload": "http://192.168.1.42/",
        "status": "locked",
    },
    {
        "name": "access-point",
        "label": "ACCESS POINT QR",
        "mode": "qr-caption",
        "line1": "QuestCam-3C84",
        "line2": "questcam3C84",
        "payload": "http://192.168.4.1/",
        "status": "locked",
    },
    {
        "name": "no-sd-card",
        "label": "NO SD CARD",
        "mode": "status",
        "line1": "No SD card",
        "line2": "Insert & retry",
        "status": "locked",
    },
    {
        "name": "capture-failed",
        "label": "CAPTURE FAILED",
        "mode": "status",
        "line1": "Capture failed",
        "line2": "Try again",
        "status": "locked",
    },
    {
        "name": "sleep",
        "label": "SLEEP",
        "mode": "blank",
        "line1": "",
        "line2": "",
        "status": "locked",
    },
]


def ensure_fonts() -> None:
    FONT_DIR.mkdir(parents=True, exist_ok=True)
    for name, url in FONT_URLS.items():
        target = FONT_DIR / name
        if target.exists() and target.stat().st_size > 10000:
            continue
        print(f"font: downloading {name}")
        urllib.request.urlretrieve(url, target)


def load_gfx_font() -> list[int]:
    candidates = sorted(
        ROOT.glob(".pio/libdeps/*/Adafruit GFX Library*/glcdfont.c")
    ) + sorted(
        ROOT.glob(".pio/libdeps/*/Adafruit GFX Library*/src/glcdfont.c")
    )
    if not candidates:
        raise SystemExit(
            "Cannot find Adafruit GFX glcdfont.c under .pio/libdeps. "
            "Build the firmware once so PlatformIO installs the library."
        )
    text = candidates[0].read_text()
    block = text.split("static const unsigned char font[] PROGMEM = {", 1)[1]
    block = block.split("};", 1)[0]
    values = [int(value, 16) for value in re.findall(r"0x([0-9A-Fa-f]{2})", block)]
    if len(values) < 128 * 5:
        raise SystemExit(f"Font data looks short: {len(values)} bytes")
    return values


def wrap_text(text: str, max_chars: int = 21, max_lines: int = 6) -> list[str]:
    """Port of src/text_wrap.cpp for the guide's screen art."""
    if not text:
        return []

    lines: list[str] = []
    word = ""
    current = ""

    def flush_line() -> None:
        nonlocal current
        if len(lines) >= max_lines:
            return
        lines.append(current)
        current = ""

    def append_word() -> None:
        nonlocal word, current
        if not word:
            return
        need = len(word) if not current else len(word) + 1
        if len(current) + need > max_chars:
            flush_line()
        if len(lines) >= max_lines:
            word = ""
            return
        if not current:
            current = word
        else:
            current += " " + word
        word = ""

    for char in text:
        if char in " \n\t":
            append_word()
            if char == "\n":
                flush_line()
            continue
        if len(word) < max_chars:
            word += char
    append_word()
    if current:
        flush_line()
    return lines[:max_lines]


def wrap_qr_caption(text: str, width: int = 10) -> list[str]:
    """Port of the firmware's side-panel caption wrapping."""
    lines: list[str] = []
    for segment in text.split("\n"):
        offset = 0
        while offset < len(segment):
            remaining = segment[offset:]
            take = min(len(remaining), width)
            if len(remaining) > width:
                split = 0
                for index in range(width):
                    if remaining[index] in "- ":
                        split = index + 1
                if split == 0:
                    for index in range(1, take):
                        prev = remaining[index - 1]
                        cur = remaining[index]
                        if prev.islower() and (cur.isupper() or cur.isdigit()):
                            split = index
                            break
                if 0 < split < take:
                    take = split
            lines.append(remaining[:take])
            offset += take
            if offset < len(segment) and segment[offset] == " ":
                offset += 1
    return lines


def draw_screen(screen: dict, font: list[int]) -> Image.Image:
    blank = screen["mode"] == "blank"
    qr_mode = screen["mode"].startswith("qr")
    # Normal screens are light-on-dark (mask 1 = lit); QR screens are
    # dark-on-light (mask 1 = white background, 0 = dark modules/text).
    image = Image.new("1", (128, 64), 1 if qr_mode else 0)
    if blank:
        return image

    def put_text(x: int, y: int, text: str, color: int = 1) -> None:
        cursor = x
        for char in text:
            code = ord(char) & 0xFF
            base = code * 5
            for col in range(5):
                bits = font[base + col]
                for row in range(8):
                    if bits & (1 << row):
                        image.putpixel((cursor + col, y + row), color)
            cursor += 6

    def put_qr(matrix: list[str], x0: int, y0: int) -> None:
        for y, row in enumerate(matrix):
            for x, cell in enumerate(row):
                if cell == "1":
                    for dy in range(2):
                        for dx in range(2):
                            image.putpixel((x0 + x * 2 + dx, y0 + y * 2 + dy), 0)

    if screen["mode"] == "wrapped":
        put_text(0, 0, screen["line1"])
        for index, line in enumerate(wrap_text(screen["line2"])):
            put_text(0, 10 + index * 10, line)
    elif screen["mode"] == "qr":
        matrix = QR_MATRICES[screen["payload"]]
        put_qr(matrix, (128 - 50) // 2, (64 - 50) // 2)
    elif screen["mode"] == "qr-caption":
        matrix = QR_MATRICES[screen["payload"]]
        put_qr(matrix, (66 - 50) // 2, (64 - 50) // 2)
        caption = f"SSID\n{screen['line1']}\nPass\n{screen['line2']}"
        for index, line in enumerate(wrap_qr_caption(caption)):
            put_text(68, 1 + index * 9, line, color=0)
    else:
        put_text(0, 16, screen["line1"])
        put_text(0, 32, screen["line2"])

    return image


def colorize(mask: Image.Image, scale: int) -> Image.Image:
    size = (mask.width * scale, mask.height * scale)
    resized = mask.convert("L").resize(size, Image.Resampling.NEAREST)
    rgb = Image.new("RGB", size, SCREEN_BG)
    rgb.paste(SCREEN_FG, mask=resized)
    return rgb


def render_screens(font: list[int]) -> None:
    SCREEN_OUT.mkdir(parents=True, exist_ok=True)
    manifest = []

    for screen in SCREENS:
        mask = draw_screen(screen, font)
        image = colorize(mask, 8)
        path = SCREEN_OUT / f"{screen['name']}.png"
        image.save(path, optimize=True)
        entry = {
            "name": screen["name"],
            "label": screen["label"],
            "mode": screen["mode"],
            "line1": screen["line1"],
            "line2": screen["line2"],
            "status": screen["status"],
            "file": path.name,
            "width": image.width,
            "height": image.height,
        }
        if "payload" in screen:
            entry["payload"] = screen["payload"]
        manifest.append(entry)
        print(f"screens/{path.name}: {image.width}x{image.height}")

    # Contact sheet for review, not print.
    sheet = Image.new("RGB", (1600, 1280), PAPER)
    draw = ImageDraw.Draw(sheet)
    sans_bold = ImageFont.truetype(str(FONT_DIR / "IBMPlexSans-SemiBold.ttf"), 32)
    mono = ImageFont.truetype(str(FONT_DIR / "IBMPlexMono-Regular.ttf"), 22)
    mono_small = ImageFont.truetype(str(FONT_DIR / "IBMPlexMono-Regular.ttf"), 20)

    draw.text((80, 64), "SCREEN STATES / 128 × 64 / 5 × 7 FONT", font=sans_bold, fill=INK)
    draw.text(
        (80, 104),
        "exact 1-bit art / nearest-neighbor / 8x for print",
        font=mono_small,
        fill=(110, 106, 94),
    )
    draw.line((80, 136, 1520, 136), fill=COPPER, width=3)

    x_positions = [80, 560, 1040]
    y_positions = [170, 430, 690, 950]
    for index, screen in enumerate(SCREENS):
        x = x_positions[index % 3]
        y = y_positions[index // 3]
        tile = colorize(draw_screen(screen, font), 3)
        framed = Image.new("RGB", (tile.width + 16, tile.height + 16), SCREEN_BG)
        framed.paste(tile, (8, 8))
        sheet.paste(framed, (x, y))
        draw.rectangle(
            (x - 8, y - 8, x + framed.width + 8, y + framed.height + 8),
            outline=COPPER,
            width=2,
        )
        label = f"{index + 1:02d}  {screen['label']}"
        draw.text((x, y + framed.height + 18), label, font=mono, fill=INK)

    draw.text(
        (80, 1224),
        "Screens marked pending in facts.md are illustrations until the firmware strings are frozen.",
        font=mono_small,
        fill=(110, 106, 94),
    )
    sheet_path = SCREEN_OUT / "screen-sheet.png"
    sheet.save(sheet_path, optimize=True)
    print(f"screens/{sheet_path.name}: {sheet.width}x{sheet.height}")

    (SCREEN_OUT / "manifest.json").write_text(
        json.dumps({"scale": 8, "screens": manifest}, indent=2) + "\n"
    )


def render_plates() -> None:
    RENDER_OUT.mkdir(parents=True, exist_ok=True)
    source_dir = ROOT / "cad" / "renders" / "v6" / "final"
    for source, (target, box) in RENDER_CROPS.items():
        image = Image.open(source_dir / source).convert("RGB").crop(box)
        image.save(RENDER_OUT / target, optimize=True)
        print(f"renders/{target}: {image.width}x{image.height}")


def render_figures() -> None:
    FIGURE_OUT.mkdir(parents=True, exist_ok=True)
    with sync_playwright() as playwright:
        browser = playwright.chromium.launch()
        page = browser.new_page(
            viewport={"width": 1800, "height": 1400},
            device_scale_factor=2,
        )
        for source, target in FIGURES.items():
            page.goto((SRC / source).as_uri())
            page.evaluate("document.fonts.ready")
            page.wait_for_timeout(200)
            shot = page.locator("#canvas").screenshot()
            image = Image.open(io.BytesIO(shot)).convert("RGB")
            if image.width != 1600:
                height = round(image.height * 1600 / image.width)
                image = image.resize((1600, height), Image.LANCZOS)
            image.save(FIGURE_OUT / target, optimize=True)
            print(f"figures/{target}: {image.width}x{image.height}")
        browser.close()


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--screens", action="store_true", help="render only screen art")
    parser.add_argument("--figures", action="store_true", help="render only diagrams")
    parser.add_argument("--renders", action="store_true", help="crop only the render plates")
    args = parser.parse_args()

    selected = args.screens or args.figures or args.renders
    do_screens = args.screens or not selected
    do_figures = args.figures or not selected
    do_renders = args.renders or not selected

    if do_screens or do_figures:
        ensure_fonts()
    if do_screens:
        render_screens(load_gfx_font())
    if do_figures:
        render_figures()
    if do_renders:
        render_plates()


if __name__ == "__main__":
    main()

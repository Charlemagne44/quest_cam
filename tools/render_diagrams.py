#!/usr/bin/env python3
"""Render the editable diagram sources to the PNGs used by the docs.

The sources are plain HTML/CSS/SVG in docs/img/src. Run:

    .venv/bin/python tools/render_diagrams.py

Requires Playwright with Chromium (already in the repo's .venv) and Pillow.
"""

from __future__ import annotations

import io
from pathlib import Path

from PIL import Image
from playwright.sync_api import sync_playwright

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "docs" / "img" / "src"
OUT = ROOT / "docs" / "img"

# source file -> (output file, output width in px)
FIGURES = {
    "stage4-wiring.html": ("stage4-wiring.png", 1600),
    "pinout-wiring.html": ("pinout-wiring.png", 1600),
    "soldered-harness.html": ("soldered-harness.png", 1600),
}


def render() -> None:
    with sync_playwright() as playwright:
        browser = playwright.chromium.launch()
        page = browser.new_page(
            viewport={"width": 1600, "height": 1300},
            device_scale_factor=2,
        )
        for source, (target, width) in FIGURES.items():
            url = (SRC / source).as_uri()
            page.goto(url)
            page.evaluate("document.fonts.ready")
            page.wait_for_timeout(150)
            shot = page.locator("#canvas").screenshot()
            image = Image.open(io.BytesIO(shot)).convert("RGB")
            if image.width != width:
                height = round(image.height * width / image.width)
                image = image.resize((width, height), Image.LANCZOS)
            image.save(OUT / target, optimize=True)
            print(f"{target}: {image.width}x{image.height}")
        browser.close()


if __name__ == "__main__":
    render()

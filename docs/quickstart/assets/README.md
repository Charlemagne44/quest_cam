# Quick start assets

Status: **all Case v6 assets rendered.** Screen art, diagrams, Gallery UI
screenshots, and final Case v6 render plates/composites/callouts are built.
Only the bank grid, wordmark, and QR remain pending. See
[`../storyboard.md`](../storyboard.md) for where each asset goes and
[`../facts.md`](../facts.md) for the frozen strings and numbers.

## Contents

```text
assets/
  screens/
    quest-q005.png        # 1024 x 512, 8x screen art
    quest-q001.png
    warming-up.png
    capturing.png
    saved.png
    saved-free.png
    free-shoot.png
    wifi-connected.png
    access-point.png
    no-sd-card.png
    capture-failed.png
    sleep.png             # blank display
    screen-sheet.png      # review sheet, not for print
    manifest.json
  figures/
    state-diagram.png     # 1600 x 1000
    gesture-timeline.png  # 1600 x 520
    file-tree.png         # 1600 x 900
    power-chart.png       # 1600 x 900
    first-connection.png  # 1600 x 760
    inside-callouts.png   # 1600 x 1040
    gallery-ui.png        # 1600 wide, desktop+phone × light+dark
    gallery-desktop-light.png
    gallery-desktop-dark.png
    gallery-phone-light.png
    gallery-phone-dark.png
  renders/
    hero-front34-clean.png
    front-clean.png
    top34-clean.png
    back34-clean.png
    back34-lit.png        # quest-q005 composited into OLED active area
    side-right-clean.png  # top (+X) wall close-up (shutter, USB-C, microSD)
    open-rtc-clean.png
    open-shutter-clean.png
    detail-rtc-clean.png
    detail-shutter-clean.png
  src/
    style.css
    state-diagram.html
    gesture-timeline.html
    file-tree.html
    power-chart.html
    first-connection.html
    inside-callouts.html
```

## Regenerate

From the repository root:

```bash
.venv/bin/python tools/render_quickstart.py
.venv/bin/python tools/render_quickstart.py --screens
.venv/bin/python tools/render_quickstart.py --figures
.venv/bin/python tools/render_quickstart.py --screens --figures
node tools/render_v6_exteriors.cjs
node tools/render_back34_v6.cjs
.venv/bin/python tools/composite_lit_screen.py
.venv/bin/python tools/render_gallery_ui.py
```

The script needs Pillow and Playwright with Chromium, both already in `.venv`.
It reads the actual Adafruit GFX `glcdfont.c` from
`.pio/libdeps/*/Adafruit GFX Library/`. Build the firmware once if that file is
missing.

IBM Plex Sans and Plex Mono are downloaded into the ignored `.tools/fonts/`
directory on first run. They are not committed. The diagrams reference them
through `style.css`; the generated PNGs bake the type.

## Screen art rules

- Exact 128 × 64 pixels, 1-bit, nearest-neighbor enlargement.
- Adafruit GFX 5 × 7 font at text size 1, 6 px advance.
- Title at `y = 0`; body at `y = 10`, 10 px line height.
- Status screens use `y = 16` and `y = 32`; they do not wrap.
- Body text wraps at 21 characters, 6 lines maximum.
- The 8× PNGs are the print masters. Place them in the OLED active area, not
  stretched edge-to-edge across the module glass.

Do not edit the PNGs by hand. Change the HTML source or the `SCREENS` list in
`tools/render_quickstart.py`, then re-run.

## Render plates

The `renders/` folder holds caption-free Case v6 renders matching the built
camera: `bezel.stl` and `lens_barrel.stl` omitted, camera module poking through
the lid bore, assembly rotated so the shutter sits on top. Exterior plates
(`hero-front34`, `front`, `top34`, `side-right`) are rendered by
`tools/render_v6_exteriors.cjs`; `back34-clean.png` by `tools/render_back34_v6.cjs`;
and `back34-lit.png` is composited by `tools/composite_lit_screen.py`.
Interior/detail crops (`open-rtc`, `open-shutter`, `detail-rtc`,
`detail-shutter`) come from `tools/render_quickstart.py --renders` (note:
running `--renders` alone will overwrite the exterior plates with older
Dec 10 bezel renders, so re-run the Node scripts above afterward). Do not use
v5 external renders.

## Gallery UI screenshots

`tools/render_gallery_ui.py` starts the mock camera, seeds a curated gallery
(one stack with a count badge, one lone thumbnail, one Free shot), and captures
the live Gallery tab at desktop and phone widths in light and dark themes. The
four plates and the print composite `gallery-ui.png` land in `figures/`.

## Still needed

- The bank grid
- Wordmark
- QR code, after the repository is public

## Sources

- Strings and statuses: [`../facts.md`](../facts.md)
- Page plan: [`../storyboard.md`](../storyboard.md)
- Firmware font: `.pio/libdeps/seeed_xiao_esp32s3/Adafruit GFX Library/glcdfont.c`
- Screen layout: [`../../../src/display_view.cpp`](../../../src/display_view.cpp)
- Wrap rules: [`../../../include/text_wrap.h`](../../../include/text_wrap.h)
- Palette and type: [`../facts.md`](../facts.md) section 13

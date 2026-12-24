# Diagram sources

The editable sources for the wiring figures are HTML/CSS/SVG. Regenerate the
PNGs with Playwright and Pillow:

```bash
.venv/bin/python tools/render_diagrams.py
```

| Source | Output | Used by |
|---|---|---|
| `stage4-wiring.html` | `../stage4-wiring.png` | `docs/power.md`, `docs/wiring.md` |
| `pinout-wiring.html` | `../pinout-wiring.png` | `docs/wiring.md`, `docs/bringup.md` |
| `soldered-harness.html` | `../soldered-harness.png` | `docs/wiring.md` |

If you edit a figure, keep the canvas at 1600 px wide; the renderer writes a
1600 px PNG at 2× for crisp text.

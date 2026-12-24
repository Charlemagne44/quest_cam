# Quest Camera quick start

Build files for the printed 16-page quick start.

| File | Purpose |
|---|---|
| [`facts.md`](facts.md) | Single source of truth: copy, numbers, statuses, print gates |
| [`storyboard.md`](storyboard.md) | 16-page plan, copy direction, figure list, asset status |
| [`pages/`](pages/) | All 16 written page sections (`01-cover.md` – `16-back-cover.md`) |
| [`assets/`](assets/) | Screen art and diagrams, plus editable HTML sources |

## Rebuild assets

```bash
.venv/bin/python tools/render_quickstart.py
```

Screens are exact 128 × 64 art; diagrams are 1600 px wide. See
[`assets/README.md`](assets/README.md) for details and the still-needed bank
grid, wordmark, and QR.

## Letter booklet proof

A foldable US-Letter duplex proof (half-letter pages, saddle-stitch
imposition) lives in [`proof/`](proof/):

```bash
.venv/bin/python tools/render_quickstart_booklet.py
```

Then print [`proof/quickstart-booklet-letter.pdf`](proof/quickstart-booklet-letter.pdf)
double-sided, **flip on the short edge**, fold, and staple. See
[`proof/PRINT.txt`](proof/PRINT.txt).

```bash
lp -d PRINTER_NAME -o media=Letter -o sides=two-sided-short-edge \
  docs/quickstart/proof/quickstart-booklet-letter.pdf
```

This is a content proof, not the final A6 layout.

## Status

- Fact sheet and storyboard: approved.
- Asset pass 1: caption-free render plates, screens, state diagram, gesture
  timeline, file tree, power chart, first-connection diagram.
- Case v6 assets: lit-screen rear composite (`back34-lit.png`), side-wall
  close-up (`side-right-clean.png`), inside callouts (`inside-callouts.png`).
- Gallery UI: `assets/figures/gallery-ui.png` (desktop + phone × light + dark).
- Page copy: all 16 sections written in [`pages/`](pages/) (13 ready; 3 pending
  wordmark, bank grid graphic, or back-cover QR).
- Letter booklet proof: [`proof/quickstart-booklet-letter.pdf`](proof/quickstart-booklet-letter.pdf).
- Pending: bank grid, wordmark, QR.
- Not started: final A6 page layout.

# Quest Camera — Case 02 (fresh pass)

A new case concept for the XIAO ESP32-S3 Sense camera, built from the component
dimensions and the hand sketch in [`docs/img/camera-case-sketch.png`](../docs/img/camera-case-sketch.png).
This is a clean-slate layout; it does not reuse the earlier case geometry.

![Case 02 contact sheet](renders/final/contact-sheet.png)

## Intent

A compact, two-tone camera body with a clean front: bone shell, an ink visor
around the OLED and lens, a ribbed grip over the cell, copper accents, and one
orange shutter. The front lid carries the display, camera and RTC; the rear tray
carries the XIAO stack, cell, antenna and shutter. The two halves meet on a flat
seam and a four-tab snap fit.

The exterior is intentionally simple: a 72 mm square with a 7 mm plan corner and
2.6 mm chamfers on the back and front edges. The detail is concentrated on the
front and in the service layout, not on a busy silhouette.

## Envelope

| Dimension | Value |
|---|---|
| Body (W × H × D) | 72 × 72 × 21.6 mm |
| Depth over lens barrel | 24.6 mm from the back |
| Top over shutter cap | 73.8 mm from the base |
| Back panel + feet | −0.75 mm behind the back face |
| Cavity | 68.4 × 68.4 mm, 2.2 mm back wall |
| Wall / seam | 1.8 mm / flat at Z = 18.4 mm |

Datum: X centred, Y = 0 at the bottom, Z = 0 at the back. +Z is the front,
+Y is up, −X is left.

## Layout

- **Left column** — XIAO/Sense stack at the lower left, with the camera module
  carried by the lid and its nose through the front plate. The OLED sits above
  it in a through-window. USB-C leaves through the −X wall; microSD leaves
  through the base. Reset and boot are reached by removing the lid; this pass
  does not cut external service pinholes.
- **Right column** — 51 × 34.5 × 6.3 mm cell in a shallow tray. The RTC
  breakout rides on the inside of the lid, in front of the cell. The ribbed
  front grip covers this column.
- **Between** — a 5 mm service channel with a low rib and three cable clips for
  the battery and shutter leads, plus a clear path for the camera flex.
- **Top** — the 6 mm tactile shutter sits at the top-right on a raised plinth,
  with a copper collar; the 37.2 × 8 mm flex antenna lies flat against the
  inside of the back at the top-left, clear of the cell.
- **Front lid** — OLED pocket/window, camera tower and lens nose, RTC frame,
  OLED clips, four snap tabs. The visor and grip are surface plates.
- **Rear tray** — cell tray, stack standoffs, antenna rails, shutter cradle,
  cable clips, four foot recesses and a thin ink rear panel with a copper ring.

## Printed parts

| Part | `part=` | Material | Print orientation / notes |
|---|---|---|---|
| Rear tray | `body` | bone PLA/PETG | Back on the bed, open front up. No supports. |
| Front lid | `lid` | bone PLA/PETG | Inside face on the bed; tower, RTC frame and nose point up. No supports. |
| Visor | `visor` | ink PLA/PETG | Face down. 0.8 mm plate, VHB tape or CA glue. |
| Grip | `grip` | ink PLA or TPU | Face down. Ribbed 0.8 mm plate, tape/glue. |
| Rear panel | `back_panel` | ink PLA/PETG | Face down. 0.6 mm plate with horizontal flutes. |
| Rear badge | `back_badge` | copper PLA or metal | Flat ring, 0.12 mm proud of the panel. |
| Lens barrel | `lens_barrel` | black PLA/PETG | Print upright on its back face; flutes vertical. Press over the lid nose. |
| Front accents | `accent` | copper PLA or metal | OLED bezel and lens front ring, flat. |
| Shutter collar | `accent_top` | copper PLA or metal | Flat ring around the shutter cap. |

The XIAO stack, camera module, OLED, cell, RTC, shutter switch, antenna, SD card,
USB shell and wiring are modelled for fit and render only; they are not printed.
The front lid carries the OLED, camera and RTC; the rear tray carries the stack,
cell, antenna and shutter. The lid opens by prying at the bottom seam notch.
The panels are cosmetic and can be omitted for a first fit check.

## Open items

This is a **concept / fit-check**, not a print-tested design.

- Snap-tab interference (0.2 mm bump, 0.5 mm dimple) needs a test print.
- Reset/boot access is via lid removal; add external pinholes only after the
  board button centres are confirmed.
- Confirm the USB-C and microSD centres on the real board; the stack is moved
  hard against the −X wall so the USB shell reaches the opening.
- Check camera flex bend radius, lens field of view and barrel length.
- Confirm cell swell/retention and the RTC service loop.
- Tune the visor/grip/rear-panel bond and the lens-barrel press fit.
- Antenna placement is a starting point; keep copper and the cell clear and
  retune if needed.
- No gasket, drop test, or sleep-current validation is represented here.

## SCAD + MCP pipeline

- Design: [`quest_case_v2.scad`](quest_case_v2.scad).
- MCP: `openscad-mcp-server` 1.0.6 over streamable HTTP, exporting one STL per
  logical part. `render_scad_png` was used for quick previews.
- Validation: the repo-local OpenSCAD 2026.11 WASM CLI with `--backend=manifold`;
  every printed part reports `NoError`.
- Final images: a small software z-buffer renderer (`render_zbuf.cjs`) reads the
  MCP-exported STLs, shades each part and writes the 1600 × 1200 views. This
  avoids the painter's-algorithm artefacts of a canvas renderer and needs no GPU.
- The shell is built from direct rounded-rectangle extrusions with chamfered
  exposed faces; an older OpenSCAD WASM build used by the MCP server could drop
  a large `hull`/`intersection` shell, so the model avoids that construction.

Reproduce:

```sh
# OpenSCAD MCP server (repo-local install)
MCP_PORT=7331 node .tools/mcp/node_modules/openscad-mcp-server/dist/index.mjs --http

# Export a part through MCP
python3 .tools/mcp/mcp_call.py export cad/quest_case_v2.scad \
  cad/renders/stl/body.stl --part body

# Final view / contact sheet
node cad/render_zbuf.cjs hero-front34
node cad/contact_sheet.cjs
```

## Renders

| View | Image |
|---|---|
| Front three-quarter | [hero-front34.png](renders/final/hero-front34.png) |
| Front | [front.png](renders/final/front.png) |
| Left / USB-C | [left-usb.png](renders/final/left-usb.png) |
| Rear three-quarter | [back34.png](renders/final/back34.png) |
| Top three-quarter | [top34.png](renders/final/top34.png) |
| Open / internal | [open-internal.png](renders/final/open-internal.png) |
| Split assembly | [split-assembly.png](renders/final/split-assembly.png) |
| Contact sheet | [contact-sheet.png](renders/final/contact-sheet.png) |

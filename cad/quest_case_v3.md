# Quest Camera — Case 03 (rear-display pass)

A v3 of the compact case. The shell, two-tone finish and packing are the v2
design; the 0.96" OLED has moved from the front lid to the rear wall, so the
screen faces the photographer while the lens looks at the subject.

![Case 03 contact sheet](renders/v3/final/contact-sheet.png)

## What changed from v2

- **OLED moved to the back.** It now sits in a rear bay above the XIAO stack:
  1.0 mm lip at the back face, 1.2 mm pocket, and four clips bearing on the
  module stiffener.
- **Rear bezel.** A separate ink plate (28.4 × 29.0 mm) with a recessed copper
  ring frames a 23.2 × 12.2 mm visible window.
- **Front is camera-only.** The lid no longer carries the display. The ink visor
  keeps the lens and gains a small copper aperture badge in the old OLED spot;
  the ribbed grip and RTC frame are unchanged.
- **Rear thumb grip.** The old 50 × 50 fluted rear panel becomes a fluted grip
  on the cell side, with a copper aperture badge below the screen.
- **Antenna moved.** The 37.21 × 8 mm flex antenna moves from the upper-left
  back to the top-right, clear of the display, above the cell and below the
  shutter legs.
- **Feet moved** to (±27, 6.5) and (±27, 66.0) so they clear the rear bezel and
  grip. The battery wires shift 0.4 mm to clear the OLED module.

## Intent

A compact, two-tone camera body with a clean front: bone shell, an ink visor
around the lens, a ribbed grip over the cell, copper accents and one orange
shutter. The back is the photographer's side: OLED upper-right as seen from the
back, thumb grip opposite, copper badge below the screen. The front lid carries
the camera and RTC; the rear tray carries the XIAO stack, cell, display,
antenna and shutter. The two halves meet on a flat seam and a four-tab snap fit.

## Envelope

| Dimension | Value |
|---|---|
| Body (W × H × D) | 72 × 72 × 21.6 mm (back face at Z = 0) |
| Depth over lens | 24.6 mm from the back face |
| Rear bezel / feet | 0.8 mm / 1.05 mm behind the back face |
| Overall depth | ≈25.4 mm from rear bezel to lens front; ≈25.6 mm over the feet |
| Cavity | 68.4 × 68.4 mm, 2.2 mm back wall |
| Wall / seam | 1.8 mm / flat at Z = 18.4 mm |
| Rear screen | 23.2 × 12.2 mm visible; 27.37 × 27.71 × 2.82 mm module |

Datum: X centred, Y = 0 at the bottom, Z = 0 at the back. +Z is the front,
+Y is up, −X is left. The back sits on the print bed.

## Layout

- **Front lid** — camera tower and lens nose lower-left, RTC frame and clips
  behind the grip, four snap tabs. The visor is solid except for the lens bore
  and the badge recess; no display window.
- **Rear tray** — XIAO/Sense stack lower-left, 51 × 34.5 × 6.3 mm cell at the
  right, OLED above the stack, antenna top-right, shutter on the top wall, a
  5 mm service channel between the columns.
- **Rear** — OLED in the upper-right as viewed from the back (model −X side),
  behind an ink bezel and copper ring; fluted thumb grip on the cell side;
  copper aperture badge below the screen. The screen glass sits 0.6 mm behind
  the back face and 1.4 mm behind the bezel face.
- **Top** — 6 mm tactile shutter at +X (front-right; back-left as held); antenna
  bay at the top-right inside, above the cell.
- **Left / base** — USB-C through the −X wall; microSD through the base ahead of
  the stack. Unchanged from v2.

### Rear display fit

| Item | Value |
|---|---|
| Active area | 23.12 × 12.14 mm (datasheet) |
| Case window | 23.60 × 12.60 mm through a 1.0 mm rim |
| Module pocket | 27.80 × 28.10 mm, 1.2 mm deep |
| Visible window | 23.20 × 12.20 mm (bezel overlap) |
| Glass position | Z = 0.60–1.00 mm |
| PCB / stiffener | Z = 1.00–2.60 / 2.60–3.40 mm |
| Pins | Z = 3.40–6.40 mm, above the stack top |
| Clips | four cantilevers at the module's top/bottom edges, Z = 2.2–3.95 mm |

## Printed parts

| Part | `part=` | Material | Print orientation / notes |
|---|---|---|---|
| Rear tray | `body` | bone PLA/PETG | Back on the bed, open front up. No supports. |
| Front lid | `lid_print` | bone PLA/PETG | Nose down on the bed (`lid_print`; `lid` is the assembly position). Tree supports under the 2.25 mm gap around the front face — the lid has no flat face it can stand on. |
| Visor | `visor` | ink PLA/PETG | Face down. 0.8 mm plate, VHB tape or CA glue. 0.12–0.16 mm layers, brim. |
| Front grip | `grip` | ink PLA or TPU | Face down. Ribbed 0.8 mm plate, tape/glue. 0.12–0.16 mm layers, brim. |
| Rear bezel | `rear_bezel` | ink PLA/PETG | Inside face down; window/step up. Tape/glue. |
| Rear thumb grip | `back_panel` | ink PLA or TPU | Inside face down; flutes up. Tape/glue. |
| Front badge | `front_badge` | copper PLA or metal | Flat aperture ring, 0.3 mm. 0.08–0.1 mm layers, or copper foil/vinyl. |
| Rear badge | `back_badge` | copper PLA or metal | Flat aperture ring, 0.18 mm — under one 0.2 mm layer. 0.08 mm layers, or copper foil/vinyl. |
| Lens barrel | `lens_barrel` | black PLA/PETG | Print upright on its back face; flutes vertical. Press over the lid nose. |
| Lens ring | `accent` | copper PLA or metal | Flat ring, 0.35 mm. |
| Rear screen ring | `rear_accent` | copper PLA or metal | Flat ring, 0.2 mm, glued into the bezel step. 0.08–0.1 mm layers. |
| Shutter collar | `accent_top` | copper PLA or metal | Flat ring around the shutter cap. Lay flat (axis is along Y in the model). |

The XIAO stack, camera module, OLED, cell, RTC, shutter switch, antenna, SD
card, USB shell and wiring are modelled for fit and render only; they are not
printed. The front lid carries the camera and RTC; the rear tray carries the
stack, cell, display, antenna and shutter.

### Print notes

- **Millimetres, 1:1.** No scaling. Only the twelve parts above are printed;
  the other STLs in `renders/v3/stl` are fit/render mock-ups.
- **Clearances assume ≈0.2 mm per side.** The OLED pocket (27.80 × 28.10)
  against the 27.37 × 27.71 module leaves 0.195–0.215 mm per side, so a
  calibrated printer or a light pocket clean-up is expected.
- **Thin inlays.** `back_badge` is 0.18 mm and `rear_accent` 0.20 mm — at or
  below a single 0.2 mm layer. Print at 0.08–0.1 mm layers, or cut them from
  copper foil / vinyl.
- **Assembly coordinates.** Visor, grip, bezel, thumb grip and badges are
  modelled in place, so the slicer needs *drop to build plate*; `accent_top`
  must also be laid flat. Only the lid needs a real rotation, which `lid_print`
  already applies.
- Suggested: 0.4 mm nozzle, 0.2 mm layers (0.12–0.16 mm for the 0.8 mm plates),
  3 perimeters, brim on the thin plates.

### Export fixes (this revision)

- **RTC corner clips.** The frame's 0.8 mm inner corner radius left a 0.07 mm
  gap at the clip corner, so the four clips exported as loose shells. They now
  grow 0.3 mm into the frame walls; the lid is one solid.
- **Lens barrel.** Three stacked cylinders shared a face at Z = 24.10 (both
  19.35 mm across), which produced 198 non-manifold edges. Rebuilt as a single
  revolved profile, with the flutes lifted 0.1 mm off the step at Z = 22.65.
- **Shutter cradle.** The three cradles ended exactly on the inner wall face and
  exported as separate shells. They now overlap the wall by 0.2 mm.
- **`lid_print`.** Added a slicer-ready lid, flipped so the lens nose sits on
  Z = 0.
- All twelve printed parts now export as single, closed, manifold solids.

## Open items

This is a **concept / fit-check**, not a print-tested design.

- The four OLED clips are cantilevers in the rear wall; check insertion force
  and whether the 0.05 mm lip engagement holds the module against the rim.
- The screen is recessed 1.4 mm behind the bezel; check glare and viewing angle
  with the bezel and copper ring fitted.
- Snap-tab interference (0.2 mm bump, 0.5 mm dimple) needs a test print.
- Reset/boot access is still via lid removal; add external pinholes only after
  the board button centres are confirmed.
- Confirm the USB-C and microSD centres on the real board.
- Check camera flex bend radius, lens field of view and barrel length.
- Confirm cell swell/retention and the RTC service loop.
- Tune the visor/grip/bezel/badge bonds and the lens-barrel press fit.
- Antenna placement is a starting point: 3.8 mm above the cell, 1.3 mm from the
  screen bezel and below the shutter legs.
- The lid needs support under the front face; check the support scars on the
  visible front and sand if needed.
- **RTC clips vs. PCB.** The corner clips top out at Z = 17.1 while the modelled
  RTC board starts at Z = 16.8, a 0.3 mm overlap. Measure the real module
  thickness (and any underside components) before trusting the frame; drop the
  clips to 16.0–16.8 if the board must sit flush on the lid.
- **Handedness:** keeping the v2 front means the shutter and rear thumb grip
  fall on the left as the camera is held from the back (the v2 layout is a
  left-hand-control layout); the screen sits above the right support hand.
  Mirror the model in X for the right-handed version. I kept the approved v2
  front rather than silently mirroring it.

## SCAD + render pipeline

- Design: [`quest_case_v3.scad`](quest_case_v3.scad).
- Renderer: [`render_zbuf_v3.cjs`](render_zbuf_v3.cjs) reads
  `renders/v3/stl` and writes `renders/v3/final`.
- Contact sheet: [`contact_sheet_v3.cjs`](contact_sheet_v3.cjs).
- The renderer draws the lens highlight only on front views and the OLED glass
  reflection only on rear views, so the overlays do not leak through the case.
- Validation: repo-local OpenSCAD 2026.11 WASM CLI with `--backend=manifold`;
  the shell, lid and other boolean parts report `NoError`, simple extrusions
  export as valid PolySets.

Reproduce:

```sh
parts="body lid lid_print visor grip back_panel rear_bezel rear_accent \
back_badge front_badge accent accent_top stack stack_metal sd_card usb_inner \
camera lens_barrel lens_glass oled oled_glass battery battery_label rtc \
rtc_metal shutter switch switch_legs antenna antenna_trace feet flex \
oled_ribbon ribbon battery_wires shutter_wire"

for p in $parts; do
  .tools/openscad/bin/openscad --backend=manifold \
    -o "cad/renders/v3/stl/$p.stl" -D "part=\"$p\"" cad/quest_case_v3.scad
done

node cad/render_zbuf_v3.cjs
node cad/contact_sheet_v3.cjs
```

## Renders

| View | Image |
|---|---|
| Rear three-quarter (hero) | [hero-back34.png](renders/v3/final/hero-back34.png) |
| Back / photographer side | [back.png](renders/v3/final/back.png) |
| Front / subject side | [front.png](renders/v3/final/front.png) |
| Front three-quarter | [hero-front34.png](renders/v3/final/hero-front34.png) |
| Left / USB-C | [left-usb.png](renders/v3/final/left-usb.png) |
| Top three-quarter | [top34.png](renders/v3/final/top34.png) |
| Open / internal | [open-internal.png](renders/v3/final/open-internal.png) |
| Split assembly | [split-assembly.png](renders/v3/final/split-assembly.png) |
| Rear / thumb grip | [back34.png](renders/v3/final/back34.png) |
| Contact sheet | [contact-sheet.png](renders/v3/final/contact-sheet.png) |

# Quest Camera — Case 04 (fit-fix / right-hand pass)

> **Closure superseded by Case 05:** [`quest_case_v5.md`](quest_case_v5.md)
> replaces the four snap latches with an outside skirt and four M2 screws.
> The electronics layout and component/stack coupons are unchanged.

Case 03 with the fit-check findings fixed, and the layout mirrored for a
right-hand hold. Rear OLED, camera-only front, bone / ink / copper finish
unchanged in intent.

## What changed from v3

| Fix | v3 | v4 |
|---|---|---|
| Handedness | Left-hand shutter/grip from the back | **Right-hand** via `mirror([1,0,0])` on every export |
| Envelope width | 72 mm | **76 mm** (+4 for swell + 8 mm service) |
| Snap tabs | Bumps missed dimples; top tab short | Tabs flush to cavity face; 0.6 mm bumps drive ~0.45 mm into 0.50 mm dimples |
| Camera bore | 8.3 mm (≈0.115/side) | **CAM_BORE = 8.87** (`fit_gap` 0.4/side) |
| Cell curb | ≈0.45–0.50/side | **0.6 mm/side** pouch swell |
| OLED clips | 0.05 mm lip | **0.50 mm** lip; pocket also at 0.4/side |
| RTC clips | Topped at 17.1 into board @ 16.8 | Top at **16.55**, below PCB |
| Service channel | 4.8 mm | **8.0 mm** |
| Antenna | 0.55 mm mock | **1.48 mm** caliper thickness |
| Copper inlays | 0.18–0.20 mm | **≥0.40 mm** |
| Reset / boot | Lid-off only | **2.5 mm pinholes** through lid + visor |
| Lid print | Nose-down, supports only | Nose-down + **0.2 mm breakaway brim** around the nose |

## Intent

Same as Case 03: photographer-facing OLED on the back, clean camera front,
compact two-tone body. From the back as held: shutter and thumb grip on the
**right**, OLED above the left support hand. USB-C and microSD stay on the
stack-side wall / base.

## Envelope

| Dimension | Value |
|---|---|
| Body (W × H × D) | 76 × 72 × 21.6 mm |
| Depth over lens | ≈24.6 mm from the back face |
| Cavity | 72.4 × 68.4 mm, 2.2 mm back wall |
| Wall / seam | 1.8 mm / flat at Z = 18.4 mm |
| Fit / swell | `FIT_GAP` 0.4 mm/side; `CELL_SWELL` 0.6 mm/side |

Datum: X centred, Y = 0 at the bottom, Z = 0 at the back. +Z front, +Y up,
−X left. The back sits on the print bed.

**Authoring note:** packing constants in [`quest_case_v4.scad`](quest_case_v4.scad)
are written in the v3 column sense (stack on −X). `handed()` applies
`mirror([1,0,0])` so every `part=` export and the render assembly is the
right-hand product.

## Layout (right-hand product)

- **Front lid** — camera tower / lens, RTC frame, snap tabs, reset/boot holes
  over the stack, visor + grip plates, copper badge and lens ring.
- **Rear tray** — XIAO/Sense stack, cell bay with swell curb, OLED pocket +
  clips, 8 mm service channel, antenna rails, shutter cradle.
- **Back** — OLED behind ink bezel + copper ring; fluted thumb grip on the
  cell side; copper aperture badge below the screen.
- **Top** — 6 mm tactile shutter on the photographer’s right.
- **Stack-side wall / base** — USB-C; microSD ahead of the stack.

## Printed parts

Same twelve printable parts as v3 (`body`, `lid` / `lid_print`, `visor`,
`grip`, `back_panel`, `rear_bezel`, `rear_accent`, `back_badge`,
`front_badge`, `accent`, `accent_top`, `lens_barrel`), all right-handed.

### Print notes

- Millimetres, 1:1. Only the printable parts above go to the printer.
- Snap interference is intentional (~0.45 mm bump into a 0.50 mm dimple);
  print a wall+tab coupon before the full shell.
- `lid_print` includes a 0.2 mm breakaway brim around the nose — snip after
  printing. Tree supports still fill the front-face gap.
- Copper parts are 0.40 mm; use 0.08–0.12 mm layers or foil/vinyl if the
  printer cannot hold that thickness cleanly.

### Snap coupons

![Where the snap coupon sits in the case](renders/v4/coupons/coupon_context_map.png)

[`coupons_v4.scad`](coupons_v4.scad) reproduces the left-wall snap at 1:1 and
exports the first fit-check plate:

| File | What it is | Print |
|---|---|---|
| `coupon_snap_wall.stl` | Exact v4 body wall + 0.50 mm deep, 4.0 × 0.8 mm dimple | Upright, foot on the bed, no supports |
| `coupon_snap_wall_hole.stl` | Candidate wall: same face, Ø1.0 through-hole at the same centre | Upright, foot on the bed, no supports |
| `coupon_snap_tab.stl` | Exact v4 lid plate + 1.2 × 12 × 2.0 mm tab + Ø1.2 ball | Plate flat, tab up, no supports |
| `coupon_snap_plate.stl` | All three, spaced for one print job | Same as above |

![Snap coupon renders](renders/v4/coupons/coupon_snap_contact_sheet.png)

![Snap coupon test guide](renders/v4/coupons/coupon_snap_test_guide.png)

Individual renders: [v4 pocket wall](renders/v4/coupons/coupon_snap_wall.png) ·
[Ø1.0 hole wall](renders/v4/coupons/coupon_snap_wall_hole.png) ·
[tab](renders/v4/coupons/coupon_snap_tab.png) ·
[plate](renders/v4/coupons/coupon_snap_plate.png) ·
[v4 seated detail](renders/v4/coupons/coupon_snap_detail_v4.png) ·
[hole seated detail](renders/v4/coupons/coupon_snap_detail_hole.png).

The two detail renders cut the pair at Y = 0 and hide the lid plate so the
ball/pocket engagement is visible. They are diagnostic, not a print preview.

Test with the real material and layer height. Set the tab plate on the wall rim
with the ball over the pocket, press down, and check three things: it clicks
without forcing, the plate sits flush on the rim, and it survives ten cycles
without whitening at the tab root or the pocket rim.

**Read this before printing.** The exact v4 dimple is 0.50 mm deep and 0.8 mm
tall; the bump is a Ø1.2 ball. The ball radius (0.60) is deeper than the pocket,
and its diameter (1.20) is taller than the slot, so the ball can bottom on the
pocket floor before its equator reaches the wall face. The coupon is the cheap
way to confirm that. `wall_hole` is the candidate fix: a Ø1.0 through-hole gives
the ball 0.1 mm/side interference and a socket deeper than its radius. Print
both, test both, and only change the case after the result is known.

**v4 result (2026-11-21):** the printed coupon did not click or hold on either
wall. The ball printed as a low, flattened bump. A larger teardrop-bump variant
is in [`coupons_snap_v2.md`](coupons_snap_v2.md).

Regenerate:

```sh
for p in wall wall_hole tab plate; do
  .tools/openscad/bin/openscad --backend=manifold \
    -o "cad/renders/v4/stl/coupons/coupon_snap_${p}.stl" \
    -D "part=\"${p}\"" cad/coupons_v4.scad
done
```

Re-render the coupons (the main four do not need preview STLs):

```sh
# Optional section details used by the last two renders:
.tools/openscad/bin/openscad --backend=manifold \
  -o .tools/openscad/out/coupon_detail_exact.stl \
  -D 'part="assembled_detail"' cad/coupons_v4.scad
.tools/openscad/bin/openscad --backend=manifold \
  -o .tools/openscad/out/coupon_detail_hole.stl \
  -D 'part="assembled_hole_detail"' cad/coupons_v4.scad

node cad/render_coupons.cjs
```

### Component-fit coupons

The electronics/module fits are in
[`component_coupons_v4.md`](component_coupons_v4.md): OLED bay, camera tower,
USB/SD corner, battery bay, and RTC frame, plus two print plates. These are
separate from the snap coupons and test the component pockets, not the lid
latch.

### Stack + lens coupons

The remaining board/camera/lens interfaces are in
[`stack_lens_coupons_v4.md`](stack_lens_coupons_v4.md): the XIAO bay with its
four standoffs and USB/SD references, the camera gauge that seats on the bay
posts at the lid seam, and the nose/barrel seat coupon.

## Open items

Still a **concept / fit-check**, not a print-tested article.

- Snap, component-fit, and stack/lens coupons **exported, awaiting print**.
  Snap result decides pocket vs Ø1.0 hole; component results decide OLED,
  camera, USB/SD, battery, and RTC clearances; stack/lens results decide board
  seating, camera-to-bore alignment, and the barrel seat.
- Full four-tab lid closure, RTC clip force, and battery lead routing still
  need coupons/checks.
- Confirm USB-C / microSD / boot centres on the real stack.
- Camera flex bend radius, lens FOV, full lens/visor stack.
- Cell swell in the wild; RTC service loop.
- Antenna RF with the thicker flex and right-hand routing.
- Visor / grip / bezel bond and lid support scars on the visible face.

## SCAD + render pipeline

- Design: [`quest_case_v4.scad`](quest_case_v4.scad)
- Snap coupons: [`coupons_v4.scad`](coupons_v4.scad) → `renders/v4/stl/coupons`
- Component coupons: [`component_coupons_v4.scad`](component_coupons_v4.scad) → `renders/v4/stl/component_coupons`
- Stack/lens coupons: [`stack_lens_coupons_v4.scad`](stack_lens_coupons_v4.scad) → `renders/v4/stl/stack_lens_coupons`
- Snap renders: `node cad/render_coupons.cjs` → `renders/v4/coupons`
- Component renders: `node cad/render_component_coupons.cjs` → `renders/v4/component_coupons`
- Stack/lens renders: `node cad/render_stack_lens_coupons.cjs` → `renders/v4/stack_lens_coupons`
- Renderer: [`render_zbuf_v4.cjs`](render_zbuf_v4.cjs) → `renders/v4/final`
- Contact sheet: [`contact_sheet_v4.cjs`](contact_sheet_v4.cjs)
- Requirements: [`REQUIREMENTS.md`](REQUIREMENTS.md) tracks Case 04

```sh
parts="body lid lid_print visor grip back_panel rear_bezel rear_accent \
back_badge front_badge accent accent_top stack stack_metal sd_card usb_inner \
camera lens_barrel lens_glass oled oled_glass battery battery_label rtc \
rtc_metal shutter switch switch_legs antenna antenna_trace feet flex \
oled_ribbon ribbon battery_wires shutter_wire"

for p in $parts; do
  openscad --backend=manifold \
    -o "cad/renders/v4/stl/$p.stl" -D "part=\"$p\"" cad/quest_case_v4.scad
done

node cad/render_zbuf_v4.cjs
node cad/contact_sheet_v4.cjs
```

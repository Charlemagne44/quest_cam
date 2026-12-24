# Component-fit coupons — Case 04

These are the **electronics/module fit checks**, separate from the snap
coupons. Each reproduces one interface from [`quest_case_v4.scad`](quest_case_v4.scad)
at 1:1, in the same print orientation as the parent part, with extra material
only where needed to make the coupon rigid and hand-held.

Design: [`component_coupons_v4.scad`](component_coupons_v4.scad)
Renders: [`renders/v4/component_coupons`](renders/v4/component_coupons)

## What is in the set

| Coupon | STL | Real part it checks | Print |
|---|---|---|---|
| OLED bay | `coupon_oled.stl` | 0.96" SSD1306 module, pocket, window, four clips | Back face on the bed, pocket/clips up |
| Camera tower | `coupon_camera.stl` | XIAO Sense camera module in the 8.87 mm square bore | Plate flat, tower up |
| USB/SD corner | `coupon_usbsd.stl` | USB-C plug/overmould and microSD card through the wall | Back on the bed, walls up |
| Battery bay | `coupon_battery.stl` | EEMB LP603449-PCM cell with 0.6 mm/side swell | Back on the bed, curb up |
| RTC frame | `coupon_rtc.stl` | PCF8523 breakout board in the lid frame | Plate flat, frame/clips up |

Two print plates:

| Plate | STL | Contents | Footprint |
|---|---|---|---|
| First plate | `coupon_plate.stl` | OLED + camera + USB/SD | 118.6 × 54 × 12.0 mm |
| Power plate | `coupon_power_plate.stl` | Battery + RTC | 97 × 60 × 5.8 mm |

![Component coupon contact sheet](renders/v4/component_coupons/component_coupon_contact_sheet.png)

## What each coupon tests

### OLED bay

- **Pocket:** 28.17 × 28.51 mm for a 27.37 × 27.71 mm module — 0.4 mm/side.
- **Window:** 23.60 × 12.60 mm active area; the glass sits in the window, the
  PCB rests on the 1.0 mm rim.
- **Clips:** four cantilevers with a 0.50 mm lip engaging the stiffener back.
- **Pass:** module drops in without corner interference, sits against the rim,
  clips engage, and the module can be pushed back out through the window.

This is the highest-risk component coupon: the pocket corners and the clips are
both small clearances.

### Camera tower

- **Bore:** 8.87 mm square; camera module is 8.07 mm square — 0.4 mm/side.
- **Tower:** 13 × 13 mm, 3.8 mm tall, matching the lid's camera tower.
- **Pass:** camera module passes through from the tower side without corner
  binding and sits at the expected depth.

This coupon does **not** include the nose or lens barrel. The 8.97 mm round
nose bore and the barrel press fit are a separate interface still to model.

### USB-C / microSD corner

- **USB-C:** 9.05 × 3.25 mm through-opening, with a 1.0 mm-deep outer recess
  for the cable overmould.
- **microSD:** 11.47 × 3.06 mm through-opening, 1.0 mm outer recess, and the
  fingernail notch at the card's left edge.
- **Pass:** the actual USB-C plug inserts fully and the overmould clears the
  wall; the card inserts/ejects with a fingernail and does not bind.

The microSD card is retained by the board's socket, not by the case. This
coupon checks the wall opening and access, not card retention.

### Battery bay

- **Bay:** 35.7 × 52.2 mm = cell 34.5 × 51 mm plus 0.6 mm/side swell.
- **Curb:** 0.9 mm tall, with the top-edge finger/lead gap.
- **Pass:** the real cell drops in without force, the pouch is not compressed,
  and the leads can exit through the gap.

Do not force the cell. If it needs force, the curb is wrong — open it up rather
than compress the pouch.

### RTC frame

- **Frame:** 26.0 × 22.8 mm outer, 25.1 × 21.9 mm inner; board is
  24.97 × 21.7 mm.
- **Clips:** four corner clips, 0.25 mm clear of the board in the real assembly.
- **Pass:** board drops into the frame, seats against the plate, and the clips
  do not bite the PCB.

The coupon flips the real relationship (plate on the bed, frame up) so the
board can be dropped in from above; the relative clearances are the same.

## Print settings

- 0.4 mm nozzle, 0.2 mm layers, 3 perimeters.
- No supports. The OLED frame/plate and battery tray print flat; the camera
  tower and RTC frame point up.
- Print the coupons in the final material. Clearance is a property of this
  printer + filament + orientation.
- The two plates are arranged for one job each. If a coupon fails, reprint
  only that coupon after changing one dimension.

## What is still missing

The XIAO stack, camera-to-bore alignment, and lens-seat coupons are now in
[`stack_lens_coupons_v4.md`](stack_lens_coupons_v4.md).

- **Full lid closure** — the snap coupon covers one latch, but not lid warp,
  seam fit, or all four tabs together.
- **RTC clip force** — the coupon checks clearance, not how hard the board is
  to remove.
- **Battery lead routing** — the bay checks the cell outline; the wire path is
  still a full-case check.

## Test record

| Coupon | Date | Material / layer | Result | Notes |
|---|---|---|---|---|
| OLED bay | | | | |
| Camera tower | | | | |
| USB/SD corner | | | | |
| Battery bay | | | | |
| RTC frame | | | | |

Record the printer, filament, and layer height with each result. A clearance
that passes on one spool may not pass on the next.

## Regenerate

```sh
for p in oled camera usbsd battery rtc plate power_plate; do
  .tools/openscad/bin/openscad --backend=manifold \
    -o "cad/renders/v4/stl/component_coupons/coupon_${p}.stl" \
    -D "part=\"${p}\"" cad/component_coupons_v4.scad
done
```

Renders:

```sh
node cad/render_component_coupons.cjs
```

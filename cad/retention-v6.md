# Case 06 — PLA component retention

Status: **in progress, not print-tested.**

The goal of this pass is to retain every component with printed PLA geometry,
without relying on the lid or foam. Foam is a later real-world addition.

Rules used here:

- A pocket or curb **locates** a part; it does not retain it.
- Retention needs a feature on the opposite side of the part.
- The lid may not be the only thing keeping a component in the body.
- Do not preload a LiPo pouch or a tactile switch with hard plastic.

## RTC — PCF8523 mezzanine

### What was wrong

The previous cradle had three problems:

1. The long `+X` rail ran under the RTC header and both rear pin rows, so the
   board could not seat. It also intersected the I2C ribbon exit.
2. The RTC south feet ran into the cell curb at `Y 4.8–5.2`.
3. Nothing retained the board from above; it could lift off the seats.

A collision check confirmed all three (`rtc_cradle` vs `rtc_pcb`,
`rtc_metal`, `i2c_ribbon`, and `battery_curb`).

### New support geometry

- **−X rail:** full-depth beam at `X −26.67…−24.37`, `Y 2.2…29.0`,
  `Z 14.56…16.76`. It reaches into the fence so the frame is one connected
  print.
- **+X support:** no long rail under the pins. Two cross-spans at the board
  ends:
  - south: `Y 6.70…8.40`
  - north: `Y 25.50…29.00`

  Both stop outside the RTC pin span (`Y 9.0…24.2`) and the header block
  (`Y 14…19`). The `+X` seats sit on these spans and bridge into the fence.
- **South feet:** both feet are retained and shortened to `Y 2.2…4.7`, which
  clears the cell curb outer wall at `Y 4.8` by 0.1 mm. The `+X` foot is tied
  to the south cross-span by a short `+X` rail from `Y 2.2…8.4`, stopping
  0.6 mm short of the pin row.
- **Seats:** `Z 16.10…16.75`. The RTC board bottom is `Z 16.80`, so the board
  sits **0.05 mm** above the seats.
- **Fence:** unchanged ring, `Z 15.8…17.6`, with the `+X` header gap at
  `Y 13…23`.

### New retention

The measured RTC board is **1.62 mm thick**. The cradle uses a snug FDM slip
fit, not a loose pocket:

| Item | Value |
|---|---|
| X span | −21.0 … −14.0 |
| −Y lip | Y 6.6 … 7.6 |
| +Y lip | Y 28.1 … 29.1 |
| PCB thickness | 1.62 mm |
| PCB bottom / top | Z 16.80 / 18.42 |
| Seat top | Z 16.75 |
| Seat clearance | 0.05 mm |
| Lip underside | Z 18.52 |
| Lip top | Z 19.52 |
| Lip clearance | 0.10 mm |
| Total vertical play | 0.15 mm |

The board is installed from the open front (`+Z`) with the header pins down.
**Slide it in flat at seat height**; do not lower it vertically through the
lips. It passes under the lips and lands on the four corner seats. The lips are
in front of the board’s front face, so the board can move +Z by only 0.10 mm
before it is caught, and it can settle only 0.05 mm onto the seats. Total play
is 0.15 mm — a snug printed slip fit. Add a strip of tape or foam under the lip
if you want zero rattle after the print tolerance is known.

The lips are at `X −21…−14`, well clear of the `+X` header/pin area and the
I2C ribbon. The +Y lip is at `Y 28.1…29.1`, also clear of the pin row.

The RTC coin cell faces the lid and is accessible without removing the board.
The board is not intended for frequent removal; if it must come out, flex the
PCB slightly or relieve one lip.

### Print notes

- The body prints back-on-bed, walls up.
- The retainer lips are fixed 1.0 mm thick shelves with a 1.0 mm overhang. That
  is a small unsupported bridge in the print; clean any droop before fitting
  the board.
- Do not add supports under the lip; they would fill the PCB space.
- The lip walls are vertical extensions of the fence and need no supports.

### Checks

- RTC PCB, header block, pins, and I2C ribbon do not intersect the cradle.
- Both south feet clear the cell curb; the `+X` short rail stops south of the
  pin row.
- Board slides in from the front under both lips and seats on all four
  corners.
- With the board seated, a **+0.10 mm** Z shift is still clear and a
  **+0.20 mm** shift contacts the lip (verified by intersection). That is the
  0.15 mm total play.
- The lid and shutter saddle do not touch the lip top (`Z 19.52`).

## OLED — rear display

### What was wrong

The OLED sat in a 1.0 mm-deep pocket with no clips. It could fall into the
cavity. The pocket is shallow and the board is rigid, so fixed corner lips
cannot be installed by dropping the board in; they would block the `+Z` motion.

### New retention: press-in cap

A separate printed cap retains all four board edges:

- **PCB:** measured 2.82 mm thick; rear pins modelled at 7.86 mm
  (`10.68 − 2.82`). Through-hole wiring exits into the cavity, so the old
  back-plate solder-pin relief slot and glass-face stubs are removed.
- **Top ring:** `29.6 × 29.6 × 1.0`, inner opening `26.6 × 26.6` with a
  5.0 mm corner radius. Underside at `Z 4.12`, **0.10 mm** over the PCB top.
  It overhangs the PCB by **0.70 mm** on all four edges.
- **Skirt:** one wall from the pocket floor `Z 1.20` to the top ring
  `Z 4.12`. Outer `28.85` (**0.05 mm press** into the 28.8 pocket); inner
  square `28.05` (**0.05 mm clear** of the 28.0 PCB). The square inner opening
  clears the PCB corners.
- **Curb notch:** the `−X` skirt is notched over the cell curb
  (`Y 32.4…58.4`, `Z 2.15…4.14`) so the cap does not hit the 0.9 mm battery
  curb.
- **Pry notch:** 5 mm wide at the `−Y` top-ring edge.

The board drops into the pocket; the cap presses in over it. The cap skirt
provides the body friction and the top ring traps the PCB. Add a strip of tape
under the ring if the first print is loose; sand the skirt lightly if it is
tight.

### Fit / checks

- Cap vs PCB: **empty**; the PCB can move only ~0.10 mm in `+Z` before it
  contacts the top ring.
- Cap vs battery curb, shutter saddle, and RTC cradle: **empty**.
- Cap vs body: only the intended **0.05 mm skirt press ring** at
  `Z 1.20…2.20`.
- Board shifted `+0.10 mm` in `Z`: clear; `+0.20 mm`: contacts the cap.
- `body`, `lid`, `oled_cap`, and `oled_cap_print` all export `Simple: yes`.
- Print the cap with `part="oled_cap_print"` (top ring on the bed, skirt up).

The cap covers about 0.7 mm of the board/glass border. The active display area
is smaller than that, so the visible image is unaffected.

## LiPo cell

### What was wrong

The cell sat on a 0.9 mm curb with no top retention. It floats 0.8 mm above the
back plate and could lift or slide out of the bay.

A removable PLA retainer bar was tried (wall pocket + keeper cheeks, ~0.3 mm
clear of the pouch). Fit feedback: it does nothing useful — drop it. Top
retention moves to a foam strip / tape later.

### Floor pad

A printed pad fills the modelled float:

- Outline: cell bay + 0.2 total, corner radius 1.4, sunk 0.01 into the back
  plate and 0.1 into the curb.
- Thickness: `BAT_PAD_T - BAT_PAD_SEAT_CLR = 0.78` printed; top at
  `Z 2.98`. Cell bottom is `Z 3.00`, so the pouch sits 0.02 mm above the pad.
- +Y finger scoop `X −20.4…0.6`, `Y 53.0…57.6`, aligned with the curb finger
  gap and clear of the PCM mock.

### Current retention

- **Locate:** curb + floor pad.
- **Retain (pending):** foam strip or tape on the pouch top once the rest of
  the tray is fit-checked. No hard-plastic preload on the LiPo.
- The printed pad is 0.78 mm, not exactly 0.80, because of the 0.02 mm seat
  clearance. The nominal `BAT_PAD_T` remains 0.80 for the cell height check.
- Pad vs battery and body vs battery: **empty**. `body` exports `Simple: yes`.

## XIAO/Sense stack

### What changed

The stack was carried from below by four posts and caught by the Sense edge
hooks, but nothing stopped it sliding in −X. Two rigid body-side locators were
added and the Y walls tightened:

- **−X end stop:** 1.10 mm rib at `X 8.00…9.10`, `Y 13.40…17.50`,
  `Z 2.19…20.20`. Its `+X` face is **0.10 mm** off the true XIAO edge
  (`X 9.20`). Clear service lane is `X 2.70…8.00 = **5.30 mm**` (was 6.50).
- **+X ledge:** `X 31.30…32.71`, `Y 14.58…23.33`, `Z 15.70…16.40`, with a
  45° print gusset down to `Z 14.30` at the wall. Its `−X` face is
  **0.10 mm** off the true board edge (`X 31.20`). It is **0.10 mm below**
  the USB opening floor (`Z 16.50`), so the plug path is untouched.
- **Tightened Y walls:** clip inner faces moved from `Y 9.60/28.30` to
  `Y 9.80/28.10` — **0.20 mm/side** on the true board edges. Hook bite is now
  **0.80 mm** under the Sense (tips `Y 11.10/26.80`; Sense edges
  `Y 10.30/27.60`).
- **USB opening:** Y width tightened from 9.55 to **9.35 mm** on a measured
  9.05 mm shell — **0.15 mm/side**. The outer plug relief stays 10.35 mm
  (0.65 mm/side).

Z retention is deliberately unchanged: the closed lid's three retainers remain
the only top constraint. A fixed body-side ledge above the Sense would have to
start at `Z 25.06+` and would block the straight `+Z` drop-in; a PLA snap in
that location would be a thin, fatigue-prone finger. The stack still drops in
from the front.

### Clearances

| Item | Nominal |
|---|---|
| XIAO/Sense X play | 0.20 mm total (0.10/side) |
| Y play at clip walls | 0.40 mm total (0.20/side) |
| Y play at USB shell | 0.30 mm total (0.15/side); walls keep 0.05/side reserve |
| Hook bite under Sense | 0.80 mm/side (0.50 minimum) |
| Hook to Sense underside | 1.80 mm (hook top `Z 18.40`) |
| Hook to XIAO top | 0.10 mm (pins desoldered; was 1.60) |
| Clear service lane | 5.30 mm (4.00 minimum) |
| +X ledge to USB shell | 0.15 mm below mock shell; 0.10 below opening |
| +X ledge to SD opening/relief | 7.00 mm below |
| −X stop top to lid −X ledge | 3.66 mm (`Z 20.20` vs `23.86`) |
| +X ledge top to lid +X ledge | 8.76 mm (`Z 16.40` vs `25.16`) |
| Corner posts (`STACK_STAND_H`) | 13.5 mm (was 15.0) |

### Validation

OpenSCAD 2021.01: `part="body"` and `part="lid"` both export
`Simple: yes`. Intersection tests of the new locators **and** the tightened
clips against `stack_pcb`, `stack_metal`, `sd_card`, `flex_cable`,
`camera_module`, `rtc_cradle`, `rtc_pcb`, `rtc_metal`, `battery_curb`,
`battery`, `shutter_saddle`, `usb_inner`, `stack_pin_keepouts`, and
`stack_retainers()` (closed lid) were all empty. `usb_cut()` and `sd_cut()`
were also empty against the new locators, confirming the port openings are not
covered.

Caveats:

- The clip walls still pass through the `battery_wires` and `oled_ribbon` mock
  paths where they did before; real 28 AWG routing must stay inboard of the
  clip walls. The −X stop was placed at `Y 13.40…17.50` specifically to avoid
  the wire keep-outs (`Y 10…13`, `Y 24.9…27.9`) and the shutter/I2C ribbon
  routes at `Y 21.4+`.
- The USB opening is now the tightest Y locator (0.15/side). If the real shell
  is wider than the 9.05 mm measurement, open `USB_H` back toward 9.45 mm.
- The +X ledge assumes the modelled USB shell bottom at `Z 18.05`. If the real
  shell hangs below `Z 17.90`, lower `STACK_XSTOP_Z1` before printing.
- The −X rib is at `X 8.00…9.10`, well clear of the reset/boot buttons at
  `X 12.0…13.2`; the camera flex exits at `Y 26.0…27.2`, above the +Y hook.
- The 0.10 mm end-stop gaps assume a well-calibrated FDM printer. If the stops
  rub, relieve the `−X` stop or `+X` ledge by 0.05–0.10 mm — do not open the Y
  walls, which carry the hook bite.

## Shutter — tactile + flanged cap

### What was wrong

The U-saddle located the switch in Y and supported it from below, and the
center back-stop took press force in −X, but nothing stopped the switch from
bouncing up in Z. The square plunger was a mock solid with no flange, so it
could also fall into the cavity.

### New retention

- **Cheek top lips:** 0.55 mm inward shelves on the ±Y cheeks, 0.10 mm over
  the switch body. Press the tactile in from above past the lips.
- **Flanged cap** (`part="shutter_cap_print"`): outer face proud of the wall,
  flange seated in an outer counterbore, stem through the aperture onto the
  actuator. The flange cannot fall inward; a press-fit or drop of CA keeps it
  from working out. The stem keeps the actuator (and therefore the body) on
  the saddle floor.

### Assembly

1. Drop the tactile into the saddle from above until the top lips catch.
2. Confirm the back-stop bears on the cavity face and the legs clear it.
3. Press the flanged cap in from the outside until the flange seats in the
   counterbore and the stem kisses the actuator.

## Antenna — tape-down (no PLA tray)

### What was wrong

The flex antenna was a free-floating mock over the pouch with no locator. A
PLA tray (±Y rails, end stops, top lips) was added, but fit feedback matched
the battery bar: the rails hover over the pouch and do not retain anything
useful. Dropped.

### Current retention

Tape the flex to the pouch/curb with thin double-sided tape or a light wrap of
Kapton. Do not preload a tuned antenna with hard plastic or copper tape over
the radiating area. Mock envelope stays at `ANT_*` for collision checks only.

## Service-lane wire clips

Dropped. Fit feedback: the hooks do nothing useful. Dress the harness with
tape/tie points later if leads buzz against the shell.

## Still required for zero-rattle confidence

PLA geometry alone leaves intentional slip clearances. Kill the remaining play
and prove the prints:

| Gap | Nominal play | Kill it with |
|---|---:|---|
| RTC lips | 0.15 mm | thin tape/foam under one lip after fit is known |
| OLED cap ring | 0.10 mm | tape under the ring if the first print is loose |
| Stack vs lid retainers | 0.30 mm | optional Sense-corner foam pads (`lid-fit-v6.md`) |
| Cell (no top retainer) | free in +Z | foam strip / tape on the pouch top |
| Lid seam | snap-dependent | 0.5 mm foam tape on the body rim if the lid ticks |
| Antenna flex | free over pouch | tape to pouch/curb (required, not optional) |
| Camera | bore guide only | glue into the bezel pocket (required) |

### Print / fit sequence (do not skip)

1. Coupon or first-article each new interface: shutter saddle+cap, OLED
   cap, power (curb+pad+RTC), stack stops, lid snaps.
2. Measure the real USB shell and OLED/RTC thicknesses; update numbers if
   they disagree with the model.
3. Assemble without foam first. Shake test. Add foam/tape only where play
   remains.
4. Confirm lid snaps engage on all four sides with the rim seated and no
   rock.

Status remains **not print-tested** until that sequence passes.

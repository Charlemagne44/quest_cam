# Case requirements — compact redesign

Status: **Case 04 is the industrial-design source of truth**
([quest_case_v4.scad](quest_case_v4.scad) / [quest_case_v4.md](quest_case_v4.md)).
Datasheet and repo numbers below are real. Anything marked `placeholder` is a
stand-in. The parametric sketch in [case.scad](case.scad) remains a v1 packing
sandbox; do not treat it as the printable shell.

Outer size (Case 04): **76 × 72 × 21.6 mm** (≈24.6 mm over the lens).

Exterior intent only (not to scale): [docs/img/camera-case-sketch.png](../docs/img/camera-case-sketch.png).

Datum: exterior bottom-center, base at Z = 0. Looking at the front (+Z toward
you, +Y up). Case 04 ships **right-handed**: from the back, shutter and thumb
grip on the photographer’s right. In the exported (mirrored) model that puts
the stack / camera / OLED / USB on **+X** (front-right) and the cell / RTC /
shutter on **−X** (front-left). +Y is top; +Z is out the front. The back sits
on the print bed.

## Layout

The cell and the XIAO-plus-Sense stack sit side by side, not stacked. Compact
packing for the **right-hand product** (looking at the front):

- **Right (+X):** Sense stack, camera column past the stack by `fpc_gap`, rear
  OLED above that column (upper-right from the front / upper-left from the
  back), USB-C through the +X wall, microSD through the −Y wall ahead of the
  stack, reset/boot pinholes through the front lid over the stack.
- **Left (−X):** Cell with `cell_swell` curb, RTC bay on the lid in front of
  the cell, shutter on the +Y wall over the cell column.
- **Between:** Service channel ≥ `service_w` (8 mm) for the 2–3 cm wiring loop.
- **Top (+Y):** Antenna strip clear of the cell; shutter is a protruding
  control on the +Y wall (not a boss on the front lid).
- **Front (+Z):** Lid with camera nose proud of the plate, lens bore, reset
  and boot holes over the stack. No front OLED (moved to the rear in Case 03+).
- **Back (−Z):** OLED through-window facing the photographer, thumb grip over
  the cell, copper badge below the screen.

No `switch_blank` in Case 04 — the top shutter is the real tactile switch.

Interior height is `max(stack ceiling, cell + RTC)` so a short caliper stack
height does not crush the RTC bay.

## Stack

| Name                                   | Value                                                                                               | Source                                                                                                                  |
| -------------------------------------- | --------------------------------------------------------------------------------------------------- | ----------------------------------------------------------------------------------------------------------------------- |
| `cell_x` `cell_y` `cell_z`             | 51 × 34.5 × 6.3 mm                                                                                  | datasheet, EEMB LP603449-PCM ([docs/power.md](../docs/power.md))                                                        |
| `cell_swell`                           | 0.6 mm per side                                                                                     | placeholder, pouch swell                                                                                                |
| `stack_x` `stack_y` `stack_z`          | 22 × 17.89 × 7.48 mm                                                                                | caliper bounding box, XIAO ESP32-S3 Sense with expansion board. Camera module is not inside this box.                   |
| `cam_x` `cam_y` `cam_z`                | 8.07 × 8.07 × 5.57 mm                                                                               | caliper, camera module                                                                                                  |
| `cam` position                         | centered in the stack column, past the stack by `fpc_gap` (flex aim still flexible)                 | placeholder until the flex is aimed                                                                                     |
| `oled_win_x` `oled_win_y`              | 23.12 × 12.14 mm                                                                                    | datasheet, 0.96" SSD1306 active area                                                                                    |
| `oled_pcb_x` `oled_pcb_y` `oled_pcb_z` | 27.37 × 27.71 × 2.82 mm (10.68 with pins)                                                           | caliper, 0.96" module; model uses 2.82 pocket depth, pins in the interior                                               |
| `oled_skin`                            | 0 mm                                                                                                | through-window, no plastic over the glass                                                                               |
| `rtc_x` `rtc_y` `rtc_z`                | 24.97 × 21.70 × 5.17 mm                                                                             | caliper / [docs/power.md](../docs/power.md)                                                                             |
| `button_x` `button_y`                  | 6.06 × 6.06 mm                                                                                      | repo, tactile button                                                                                                    |
| `button_h`                             | 4.28 mm (7.42 with legs)                                                                            | caliper, body plus actuator; model uses 4.28                                                                            |
| `button_skin`                          | 0.8 mm                                                                                              | placeholder, outer shutter cap thickness                                                                                |

## Openings

| Name                | Value                   | Source                                                                      |
| ------------------- | ----------------------- | --------------------------------------------------------------------------- |
| `lens_d`            | 8 mm                    | placeholder, matches module face                                            |
| `usb_w` `usb_h`     | 9.05 × 3.25 mm          | caliper, −X wall, kept below the lap                                        |
| `sd_w` `sd_h`       | 11.47 × 3.06 mm         | caliper, −Y wall, in front of the stack. The card is meant to come out.     |
| `sd_z_from_floor`   | 4 mm                    | placeholder                                                                 |
| `boot_d`            | 2.5 mm                  | placeholder, two holes over the stack                                       |
| `boot_sep`          | 7 mm center to center   | placeholder                                                                 |
| `blank_y` `blank_z` | 13 × 7 mm               | placeholder, +X wall. The plug fills it.                                    |

## Internals

| Name                                | Value                   | Source                                                                                     |
| ----------------------------------- | ----------------------- | ------------------------------------------------------------------------------------------ |
| `service_w` `service_l` `service_h` | 8 × 25 × 4 mm           | Case 04 locks `service_w` at 8 mm; length from [docs/wiring.md](../docs/wiring.md) (2–3 cm loop) |
| `ant_l` `ant_y` `ant_z`             | 37.21 × 8 × 1.48 mm     | length/thickness from caliper; `ant_y` tightened for envelope (was 17.56)                  |
| `fpc_w`                             | 10 mm                   | placeholder, corridor from the stack to the camera module                                  |
| `fpc_gap`                           | 4 mm                    | placeholder, at least `2 * fpc_bend_r`                                                     |
| `fpc_bend_r`                        | 2 mm                    | placeholder                                                                                |
| B2B keep-out                        | inside `stack_*`        | datasheet box, not a separate solid                                                        |

## Print

| Name | Value | Source |
|---|---|---|
| `wall` | 1.8 mm | Case 04 shell (was 1.6 placeholder) |
| `fit_gap` | 0.4 mm per side | Case 04 camera bore, OLED pocket, stack bay |
| `lap_h` | 1.6 mm | placeholder, lid plate sits on the rim |
| `lap_t` | 1.0 mm | placeholder, rabbet depth. Fit check, not a structural joint. |
| `part_gap` | 1.0 mm | placeholder, air between the camera column and the antenna |
| `nose_wall` | 1.2 mm | placeholder, camera nose shell |
| layer | 0.2 mm | FDM default |
| `epsilon` | 0.01 mm | model, overlap so booleans are manifold |

No snaps, screws, or texture in this pass.

## What a measurement replaces

Measure these on the real stack and write them over the placeholders: where the
flex wants the lens, USB center on the −X face, SD center on the −Y face, reset
and boot locations, antenna strip depth once the antenna is placed, shutter Z on
the +Y wall. The cell outline stays 34.5 × 51 × 6.3 mm unless the 500 mAh
fallback is chosen after the sleep-current measurement.

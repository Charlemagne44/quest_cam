# Fit coupons — Case 06

1:1 interfaces from [`quest_case_v6.scad`](quest_case_v6.scad). Print floor /
back on the bed, features up. Source: [`coupons_v6.scad`](coupons_v6.scad).

STLs: [`renders/v6/stl/coupons`](renders/v6/stl/coupons)

## New-interface coupons

These cover the two fit-check updates: the revised
battery/mezzanine support and the OLED-to-shutter pin clearance.

| Coupon | STL | What it checks | Footprint |
|---|---|---|---|
| Power | `coupon_power.stl` | Cell curb + finger gap, revised RTC mezzanine, and the −X/+Y shell stubs that framed the jam: N-end +X foot (nearest the XIAO) removed, −X N foot kept, +X rail continuous to the +Y/+X corner | ~44 × 67 × 18 mm |
| Shutter | `coupon_shutter.stl` | OLED pocket + rear pins vs. the raised +X shutter saddle and square aperture | ~38 × 37 × 28 mm |
| Pair | `coupon_updates.stl` | power + shutter on one bed | ~105 × 67 mm |

```openscad
part = "power";     // battery + revised mezzanine
part = "shutter";   // OLED + shutter pocket
part = "updates";   // both on one bed
```

The shutter coupon prints with the back plate on the bed and the +X wall
vertical. The saddle floor is a 7.5 mm cantilever at Z ≈ 14–15 mm, so add
supports under it (or print the coupon with the wall down and accept a
different orientation). The OLED drops into the pocket from above, pins up;
the tactile switch drops into the saddle from the cavity side.

## Primary set

These three coupons cover every back-plate component fit.

| Coupon | STL | What it checks | Footprint |
|---|---|---|---|
| XIAO | `coupon_xiao.stl` | Corner stands, Sense edge clips, USB-C + microSD through the +X wall | ~30 × 28 × 28 mm |
| OLED | `coupon_oled.stl` | Glass aperture, board pocket, +X pin-stub through-slot | 40 × 40 × 2.2 mm |
| Power | `coupon_power.stl` | Cell curb + finger gap, RTC mezzanine, and the −X/+Y shell stubs | ~44 × 67 × 18 mm |

One bed plate:

| Plate | STL | Contents |
|---|---|---|
| Combined | `coupon_plate.stl` | xiao + oled + power |

```openscad
part = "xiao";    // or "oled" | "power" | "plate"
```

## Pass criteria

### XIAO (`part = "xiao"`)

- Stack drops onto the four stands without the long-edge soldered wires hitting posts.
- Under-Sense hooks catch; USB-C plug and microSD card clear their wall mouths
  at the same relative pose as the case.

### OLED (`part = "oled"`)

- 28 × 28 board seats in the pocket; 20 × 28 glass sits in the centred aperture.
- Pre-soldered header stubs on the +X glass face pass through the pin slot so
  the glass sits flat on the ledge.

### Power (`part = "power"`)

- Real cell slides in from the open front, under the mezzanine; the N-end +X
  foot (nearest the XIAO) is gone, so the pouch clears the service-lane
  corner while the sidewall foot keeps the cradle braced.
- The −X rail runs south→north on both feet and is additionally tied to the
  shell at the pouch midpoint.
- The inboard +X rail runs continuously from the S foot to the +Y/+X corner
  seat; the corner seat hangs off the board fence, so there is no free tail.
- PCF8523 seats flat on the corner pads without rocking; the +X fence gap
  stays open above the rail.
- The continuous +X rail now crosses the former RTC header keep-out; check the
  real header/Dupont stack clears it, or trim the rail if the header is used.
- Pouch top clears the deck by ~1.5 mm; the wall gusset clears the swollen
  pouch by ≥0.2 mm.

Do not force the cell. If it needs force, open the curb — do not compress the
pouch.

### Shutter (`part = "shutter"`)

- 28 × 28 OLED board drops into the pocket, pins up, and the 20 × 28 glass
  seats in the centred aperture.
- The four rear header pins clear the saddle floor/cheeks with the shutter at
  its new Z; the modeled gap is ~1.7 mm at 10 mm pin protrusion.
- The 6 × 6 tactile switch drops into the U-saddle from the cavity side; the
  square cap protrudes through the wall aperture and does not touch the pins.
- Check the real caliper pin protrusion against `OLED_PIN_REAR_H`; if it is
  longer than 10 mm, raise `SH_Z` further before committing the case.

### Camera (`coupon_part = "camera"`)

Lid-owned camera seat: snug bore, three rear clips (±Y/+X), FPC notch, and the
separate bezel shoulder.

| Coupon | STL | What it checks |
|---|---|---|
| Camera pair | `coupon_camera.stl` | lid fragment + bezel on one bed |
| Lid only | `coupon_camera_lid.stl` | bore + collar + clips |
| Bezel only | `coupon_camera_bezel.stl` | square pocket + lens shoulder |

```openscad
coupon_part = "camera";        // both
coupon_part = "camera_lid";    // lid fragment
coupon_part = "camera_bezel";  // bezel
```

- Lid fragment: outer face on the bed, collar/clips up (same as `lid_print`).
- Press the real OV2640-style module in from above; clips should click under
  the rear. −X notch clears the FPC.
- Bezel: front face on the bed, pocket up. Seat the body against the lens
  shoulder; tape/CA onto the lid face to test the full stack.
- Bore is free-running (`CAM_FIT = 0.30`); clips retain. Insert from the
  collar mouth (flared). If clips still fight, open `CAM_CLIP_LIP` or the
  relief slots; if it rattles, close `CAM_FIT` slightly after a good click.

## Optional subsets

Kept for isolating one interface: `xiao_stands`, `usb`, `battery`, `rtc`.
The primary set already includes those features.

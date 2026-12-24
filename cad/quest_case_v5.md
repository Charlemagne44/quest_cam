# Quest Camera — Case 05 (skirt + screw closure)

Case 05 keeps the Case 04 electronics layout and replaces the four printed
snap latches with an outside skirt and four M2 screws. The snap coupons were
not converging at 0.2 mm layers; this closure removes the precision fit.

## What changed from v4

| Feature | v4 | v5 |
|---|---|---|
| Closure | Four snap tabs + Ø1.2 bumps + dimples | **Outside skirt + four M2 screws** |
| Lid location | Snap tabs in the body walls | **Skirt overlaps body by 2.2 mm, 0.35 mm/side clearance** |
| Body fasteners | None | **Four internal bosses at the seam, above the cell/stack** |
| Pry notch | Fingernail notch at the seam | Removed; the skirt covers the seam |
| Envelope | 76 × 72 × 21.6 mm | **79.9 × 75.9 × 21.6 mm** at the skirt; front face stays 76 × 72 |
| Electronics | — | **Unchanged** |

The skirt is 1.6 mm thick and extends 2.2 mm past the seam. A 1.0 mm flange
overlaps the lid plate by 1.2 mm, so the skirt is one printed solid.

The four screws sit at **Y = 20 and 50 mm on both side walls**, at **Z = 16.6 mm**.
That is above the cell (Z 3–9.3), the XIAO stack (Z 3–10.5) and the OLED
(Z 0.6–6.4), so no electronics move. The RTC frame is on the lid at X 5.3–30.3;
the bosses stop at X 32.7, leaving 2.4 mm.

![Case 05 front three-quarter](renders/v5/final/hero-front34.png)

![Case 05 split assembly](renders/v5/final/split-assembly.png)

## Hardware

| Item | Quantity | Notes |
|---|---|---|
| M2 × 8 mm button-head self-tapping screws | 4 | Stainless or black; M2 × 6 also works without a washer |
| M2 washers | 4 | Recommended; spread the load on the 1.6 mm skirt |
| M2 heat-set inserts (optional) | 4 | For repeated service; drill the boss to 3.2 mm |

Screw path: skirt 1.6 mm + gap 0.35 mm + body wall 1.8 mm + boss 3.5 mm.
The printed pilot is **Ø1.6 mm** in the boss; the clearance through the skirt
and body wall is **Ø2.2 mm**. The skirt holes are open at their lower edge for
printability; the washer bridges the opening.

## Print

| Part | File | Orientation |
|---|---|---|
| Rear tray / body | `renders/v5/stl/body.stl` | Back on the bed, open front up. No supports. |
| Front lid | `renders/v5/stl/lid_print.stl` | Nose down (existing `lid_print` orientation), 0.2 mm breakaway brim, tree supports under the front-face gap. |
| Cosmetic plates | unchanged v4 parts | As before |

- 0.4 mm nozzle, 0.2 mm layers, 3 perimeters.
- The body bosses have 20° gussets underneath, so they print without supports.
- The skirt is a vertical ring; it needs no supports.
- `lid.stl` is the assembly-position lid; **print `lid_print.stl`**.

Use `body.stl` and `lid_print.stl` from `renders/v5/stl/`. The other printed
parts are unchanged from v4 and are also exported there for convenience.

## Assembly

1. Print the body and `lid_print`. Remove the brim and supports; clean the four
   Ø2.2 skirt holes and Ø1.6 boss pilots with a 2 mm drill bit if needed.
2. Test the empty lid on the body before installing electronics. The skirt
   should drop over the body with 0.35 mm/side clearance and the seam should
   close. If it is tight, lightly sand the skirt's inner faces; if it rocks,
   check for a stray blob on the body's outer wall.
3. Install the electronics as in Case 04. The component and stack/lens coupons
   are still valid — the closure change does not touch those interfaces.
4. Fit the lid, then insert the four screws with washers through the skirt into
   the bosses. Tighten in a cross pattern, snug only.
5. Open and close a few times. The skirt locates the lid; the screws clamp it.
   If the lid rattles, add a strip of 0.5 mm foam tape on the body rim.

Do not overtighten the M2 screws into PLA. If a boss strips, install a heat-set
insert or add a drop of CA glue and leave it assembled.

## What to check on the first print

- Skirt clears the body all around; no scraping at the corners.
- Seam closes with the screws snug; no gap at the top or bottom.
- Screw heads sit on the skirt/washer, not pulled into the plastic.
- Lid does not shift or rock when the case is handled.
- The shutter, USB-C and microSD openings are still clear of the skirt.

## Files

- Design: [`quest_case_v5.scad`](quest_case_v5.scad)
- Body: [`renders/v5/stl/body.stl`](renders/v5/stl/body.stl)
- Lid for printing: [`renders/v5/stl/lid_print.stl`](renders/v5/stl/lid_print.stl)
- Assembly lid: [`renders/v5/stl/lid.stl`](renders/v5/stl/lid.stl)
- Renders: [`renders/v5/final`](renders/v5/final)
- Case 04 reference: [`quest_case_v4.md`](quest_case_v4.md)

## Status

First v5 print pending. The body/lid meshes are manifold; the skirt and boss
clearances are modelled, not yet tested in plastic.

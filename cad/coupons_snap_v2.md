# Snap coupon v2 — larger, printable bump

The v4 snap coupon printed, but the Ø1.2 mm ball came out as a low, flattened
bump and neither the pocket nor the Ø1.0 mm hole clicked or held. This variant
keeps the same coupon layout and changes only the bump and its socket.

## What changed

| Feature | v4 | v2 |
|---|---|---|
| Bump | Ø1.2 mm sphere | **Ø1.6 mm teardrop**, 0.8 mm protrusion |
| Bump profile | round lower half | **45° lower cone + domed top** |
| Pocket | 0.50 mm deep × 0.8 mm tall | **0.80 mm deep × 1.4 mm tall** |
| Hole | Ø1.0 mm | **Ø1.4 mm** |

The teardrop replaces the sphere's lower half with a 45° cone. That removes the
near-horizontal underside that printed as a blob at 0.2 mm layers, while the
domed top still gives the socket a round bump to catch. The larger pocket floor
is 0.05 mm clear of the bump's front pole, so the bump no longer bottoms before
its equator reaches the wall face.

## Files

| File | Contents |
|---|---|
| `renders/v4/stl/coupons_v2/coupon_snap_v2_plate.stl` | All three parts, one job |
| `renders/v4/stl/coupons_v2/coupon_snap_v2_min_plate.stl` | Hole wall + tab only (fastest meaningful test) |
| `renders/v4/stl/coupons_v2/coupon_snap_v2_wall.stl` | Pocket wall only |
| `renders/v4/stl/coupons_v2/coupon_snap_v2_wall_hole.stl` | Ø1.4 hole wall only |
| `renders/v4/stl/coupons_v2/coupon_snap_v2_tab.stl` | Lid tab only |

Design: [`coupons_snap_v2.scad`](coupons_snap_v2.scad)
Preview: [`renders/v4/coupons_v2`](renders/v4/coupons_v2)

![Snap coupon v2 plate](renders/v4/coupons_v2/coupon_snap_v2_plate.png)

## Print

- 0.4 mm nozzle, 0.2 mm layers, 3 perimeters.
- No supports. The plate is already arranged for one job.
- The tab prints plate-flat with the bump on the side; the walls print upright.
- Print the plate once, then test both walls with the same tab.

## Test

Same procedure as the v4 snap coupon:

1. Flip the tab plate over so the bump faces the wall.
2. Set it on one wall with the tab against the pocket face.
3. Press down over the tab, not the far end of the overhang.
4. Check click, flush seat, and retention; repeat 10 times.
5. Do the other wall.

Pass = clicks in, plate sits flush on the rim, stays on when lifted gently,
releases with a firm pull, and survives ten cycles without whitening.

## If v2 passes

Port the v2 bump and socket to `quest_case_v4.scad`, adding a small local boss
around the Ø1.4 hole so the 1.8 mm body wall keeps enough material on each
side. Do not change the case until the v2 coupon passes.

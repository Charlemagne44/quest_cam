# Case 06 — lid component fit (PLA retainers, foam later)

Status: **design pass, not print-tested.**

The lid is a hard seat. Printed PLA geometry keeps the stack located; foam is a
later real-world addition, not a structural requirement. Do not use foam as a
spacer or as the only X/Y locator.

## What the lid touches

The lid underside is the plane `Z = D_BODY = 28.0 mm`. The tallest parts under
it are:

| Feature | Z | Gap to lid underside |
|---|---:|---:|
| microSD cage (mock) | 24.86 | 3.14 |
| Sense reset/boot buttons | 24.26 | 3.74 |
| Sense PCB top | 23.56 | 4.44 |
| Camera rear (bezel-seated) | 27.43 | 0.57 below the lid underside |

The camera is **not** held by foam or by a printed spring. It is glued into the
front bezel pocket, and the lid bore is a 0.4 mm/side clearance guide.

## PLA stack retainers

Three rigid ledges on the lid inner face overhang the stack from above:

| Ledge | Edge | Lip bottom Z | Local stack top |
|---|---|---:|---:|
| −X | Sense PCB left edge | 23.86 | 23.56 |
| +X | microSD cage right edge | 25.16 | 24.86 |
| −Y | Sense PCB bottom edge | 23.86 | 23.56 |

Each ledge is:

- 7.0 mm long along the edge;
- 1.0 mm inward lip over the board;
- 0.8 mm wall outside the board edge;
- 1.2 mm thick at the wall, tapering to 0.4 mm at the tip;
- **0.30 mm clear of the local stack top** when the lid is closed.

The **+Y edge is deliberately open** because the camera FPC ribbon exits there.
The stack is trapped at three edges; the body corner posts and edge clips carry
it from the back.

The lip underside is a 38.7° wedge, so it prints without supports on the lid's
inner face. The lid still bottoms on the body rim; the retainers do not touch
the stack at nominal height. Without foam the stack has up to **0.30 mm** of
vertical play, which is fine for a fit-check article.

If you want a fourth retainer later, the +Y edge needs a gap for the FPC, or the
ribbon route needs to move.

## Camera datum fix

The previous mock had the camera at `CAM_CZ = STACK_Z1 + 5.0` (Z 30.76–36.33),
while the lid/bezel assertion implied the bezel-seated position. The camera now
seats against the bezel pocket floor:

```
CAM_CZ = D_TOTAL + BEZEL_POCKET_D - CAM_D = 31.2 + 1.8 - 5.57 = 27.43
```

That puts the camera at **Z 27.43–33.0**:

- rear is 0.57 mm below the lid underside, inside the camera collar;
- rear clears the SD cage by 1.07 mm;
- front is at the bezel pocket floor;
- the lid bore and bezel pocket together give ~5.5 mm of lateral guide.

The camera collar bottom tracks `STACK_TOP + 0.8` = **25.66 mm**, so it
clears the SD cage by 0.8 mm and surrounds the bezel-seated camera rear
(27.43) by ~1.8 mm. The lens barrel still seats on the bezel front face at
`Z = D_TOTAL + BEZEL_H`.

## Foam (later, optional)

The lid still has four 0.2 mm locating recesses at the Sense PCB corners for the
pads below. `show_foam` is **false** by default so the PLA geometry is what the
model shows.

| Material | Thickness | Use |
|---|---:|---|
| 3M 4032 double-coated urethane foam tape, 0.5 in wide | 0.8 mm | base adhesive layer in each pad |
| BENECREAT self-adhesive foam sheet, 8.3 × 11.8 in | 1.0 mm | pad body; five layers per pad |

**Default pad recipe:** 1 layer of 3M tape + 5 layers of 1 mm sheet = **5.8 mm
free**. The lid recess is 0.2 mm, so the foam sees **4.64 mm** against the Sense
PCB (after the 1.5 mm stand drop) and compresses to **~20 %**.

Lay-up, from the lid downward:

1. 3M 4032 tape, adhesive against the recess floor.
2–5. Four 1 mm sheets, adhesive side up.
6. Final 1 mm sheet, adhesive side up. The **plain foam face** contacts the PCB.

Do not put adhesive against the Sense board. The foam closes the 0.30 mm
retainer clearance and stops rattles; the retainers and body clips still do the
mechanical work.

### Pad locations

| Pad | X0 | Y0 | X1 | Y1 | Size |
|---|---:|---:|---:|---:|---|
| −X −Y | 9.9 | 10.4 | 13.4 | 14.0 | 3.5 × 3.6 |
| −X +Y | 9.9 | 24.0 | 13.4 | 27.4 | 3.5 × 3.4 |
| +X −Y | 27.2 | 10.4 | 30.4 | 12.3 | 3.2 × 1.9 |
| +X +Y | 27.2 | 25.5 | 30.4 | 27.4 | 3.2 × 1.9 |

Keep-outs used in the model:

- camera collar: X 13.965–26.435, Y 12.715–25.185;
- microSD cage mock: X 19.2–31.4, Y 12.8–25.1;
- reset/boot buttons: X 12.0–13.2, Y 15.45–16.05 and 21.85–22.45;
- PLA retainers: the three ledges above.

If the real stack top differs, update `STACK_SENSE_Z1` / `SD_Z1` and
`FOAM_PADS`, then re-run the asserts.

## Assembly

1. Clean the camera bore, the three retainer ledges, and the pad recesses.
2. Glue the camera into the bezel pocket with a **thin** structural adhesive
   (CA or epoxy). Do **not** use the 0.8 mm foam tape here; it moves the optical
   datum and softens the camera seat.
3. Glue the bezel to the lid outer face only after the camera is seated.
4. Test the lid on the empty body. The retainers should drop past the stack
   edges without scraping and the lid should sit on the rim.
5. Fit the stack. The three ledges should sit above the Sense PCB / SD cage with
   a visible 0.3 mm gap. The stack should lift no more than that and should not
   rock.
6. Fit the real stack, then add foam pads only if you want to remove the
   remaining play. Do not add foam until the PLA fit is proven.

## Model / export

```sh
# Printed lid (retainers included, no foam)
openscad -o cad/renders/v6/stl/lid_print.stl -D 'part="lid_print"' \
  cad/quest_case_v6.scad

# Closed assembly with the PLA retainers and no foam
openscad -o cad/renders/v6/assembly.stl -D 'part="render"' \
  cad/quest_case_v6.scad

# Optional: show the compressed foam mock too
openscad -o cad/renders/v6/assembly_foam.stl -D 'part="render"' \
  -D 'show_foam=true' cad/quest_case_v6.scad

# Free-thickness foam pads (cutting check)
openscad -o cad/renders/v6/stl/foam_pads.stl -D 'part="foam"' \
  cad/quest_case_v6.scad

# 2D pad outline for a DXF cutting template
openscad -o cad/renders/v6/stl/foam_pads.dxf -D 'part="foam_dxf"' \
  cad/quest_case_v6.scad
```

The printed lid export (`part="lid"`) never includes the foam mock. The
retainers are part of `lid_solid()` and are always printed while
`show_stack_retainers = true`.

## Print notes

- The retainers and foam recesses are on the lid's inner face. In `lid_print`
  the outer face is on the bed and the inner face points up, so the retainers
  and recesses need no supports.
- The retainer lips are 38.7° overhangs; check the first one on a coupon if your
  printer struggles with 1 mm overhangs.
- 0.2 mm recess depth is one layer at 0.2 mm. If your first layer is 0.3 mm,
  the recess may disappear into the first layer; it is a locating aid, not a
  functional pocket, so that is acceptable.
- The +X retainer wall ends 0.5 mm inside the body's +X inner wall. Keep that
  clearance when sanding or cleaning the print.

## First-print checks

- Lid seats on the body rim; no rock, no gap at the seam.
- Three retainers clear the Sense PCB and SD cage by ~0.3 mm, not touching.
- +Y camera FPC ribbon passes through the open edge without being pinched.
- microSD card inserts and ejects under the +X retainer.
- Reset/boot buttons are not pressed by the −X retainer.
- Camera module sits flat in the bezel pocket and is not pushed off-axis.
- With foam added later, the lid still bottoms on the rim and all four snaps
  engage without forcing.

## Files

- Design: [`quest_case_v6.scad`](quest_case_v6.scad)
- Case 05 reference: [`quest_case_v5.md`](quest_case_v5.md)
- Requirements: [`REQUIREMENTS.md`](REQUIREMENTS.md)

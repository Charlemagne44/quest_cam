# Stack + lens coupons — Case 04

The last three interfaces that were not covered by the snap and component-fit
coupons:

| Coupon | STL | What it checks |
|---|---|---|
| XIAO bay | `coupon_xiao_bay.stl` | Four XIAO standoffs, board seating, USB/SD alignment, camera-gauge posts |
| Camera gauge | `coupon_camera_gauge.stl` | Camera module against the real 8.87 mm lid bore at the seam height |
| Lens seat | `coupon_lens_nose.stl` + `coupon_lens_barrel.stl` | Printed barrel against the nose front: flatness, centring, overlap |

Design: [`stack_lens_coupons_v4.scad`](stack_lens_coupons_v4.scad)
Renders: [`renders/v4/stack_lens_coupons`](renders/v4/stack_lens_coupons)

![Stack and lens coupon contact sheet](renders/v4/stack_lens_coupons/stack_lens_contact_sheet.png)

## XIAO bay + camera gauge

The XIAO bay is a body-floor corner: the four real standoffs, the left and
bottom wall references, and the USB-C/microSD openings. It also has four
18.4 mm posts at the corners of the camera-gauge plate.

The camera gauge is a 40 × 40 lid-plate section with the 13 × 13 tower, the
8.87 mm square bore, and four 3.4 mm holes matching the posts. Flip it over and
drop it on the posts; it sits at the lid seam height with the tower pointing
down, exactly as the lid would close over the stack.

### What it tests

- The XIAO stack sits on all four standoffs without rocking.
- The USB-C connector aligns with the wall opening; the real plug inserts.
- The microSD card aligns with the bottom-wall opening.
- The camera module on the stack enters the 8.87 mm lid bore.
- The camera does not hit the tower or sit at the wrong height.

### What it does not test

- The full body cavity or the lid clamp force.
- The other three lid snaps or the seam.
- The camera flex bend, FOV, or lens focus.
- The USB/SD openings under a full closed case; this is a local corner.

### Print

| File | Orientation |
|---|---|
| `coupon_xiao_bay.stl` | Back on the bed, walls/posts up |
| `coupon_camera_gauge.stl` | Plate flat, tower up; flip to use |
| `coupon_stack_plate.stl` | Both, side by side |

Plate footprint: **119 × 46 × 22.4 mm**. No supports.

## Lens seat

The nose coupon is the front **2.5 mm** of the nose: Ø17.1 front face, widening
to Ø18.7 at the back, with the bore flaring from Ø8.0 to Ø8.97. The front face
is printed on the bed, the same way the real lid prints nose-down.

The barrel coupon is the v4 printed barrel: Ø20.25 outer, Ø8.5 inner, 2.75 mm
tall, with the flutes. It prints back-face down.

### What it tests

- The barrel back face sits flat on the nose front face.
- The barrel is centred on the nose and covers the nose face.
- The barrel's Ø8.5 inner opening clears the nose bore / camera lens.
- The printed front face (with any elephant's-foot swell) does not hold the
  barrel off.

### What it does not test

- The full visor stack, the 19.8 mm visor hole, or the nose-to-visor blend.
- A true snap or press fit. The v4 model has the barrel overlapping the nose in
  Z; this coupon isolates the **front seat** so that interface can be judged.
- Lens focus, FOV, or glass retention.

If the barrel does not seat flat, or the inner/outer overlap is wrong, the
next step is a model revision, not a bigger coupon.

### Print

| File | Orientation |
|---|---|
| `coupon_lens_nose.stl` | Front face on the bed, nose widening upward |
| `coupon_lens_barrel.stl` | Back face on the bed, flutes up |
| `coupon_lens_plate.stl` | Both, side by side |

Plate footprint: **49.5 × 20.25 × 2.75 mm**. No supports.

## Test procedure

### XIAO bay

1. Place the real XIAO/Sense stack on the four standoffs. It should sit without
   rocking and without being forced over the USB or SD connector.
2. Plug in the real USB-C cable; check the connector enters the wall opening
   and the overmould clears.
3. Insert/eject the microSD card with a fingernail.
4. Flip the camera gauge over and lower it onto the four posts. The camera
   module should enter the 8.87 mm bore without hitting the tower.
5. If the gauge will not seat on the posts, check that the stack is fully down
   on the standoffs and that the camera flex is not holding it up.

### Lens seat

1. Put the barrel's back face on the nose front face.
2. Check it sits flat, is centred, and covers the nose face.
3. Look through the barrel: the nose bore and camera lens should be clear.
4. Try a gentle press; it should not crack the nose or rock on the front face.

## Regenerate

```sh
for p in xiao_bay camera_gauge stack_plate lens_nose lens_barrel lens_plate; do
  .tools/openscad/bin/openscad --backend=manifold \
    -o "cad/renders/v4/stl/stack_lens_coupons/coupon_${p}.stl" \
    -D "part=\"${p}\"" cad/stack_lens_coupons_v4.scad
done
```

Renders:

```sh
# Preview assemblies (not for printing):
.tools/openscad/bin/openscad --backend=manifold \
  -o .tools/openscad/out/coupon_stack_assembled.stl \
  -D 'part="stack_assembled"' cad/stack_lens_coupons_v4.scad
.tools/openscad/bin/openscad --backend=manifold \
  -o .tools/openscad/out/coupon_lens_assembled.stl \
  -D 'part="lens_assembled"' cad/stack_lens_coupons_v4.scad

node cad/render_stack_lens_coupons.cjs
```

## Test record

| Coupon | Date | Material / layer | Result | Notes |
|---|---|---|---|---|
| XIAO bay / USB / SD | | | | |
| Camera gauge | | | | |
| Lens seat | | | | |

## What is still missing

- Full four-tab lid closure / seam fit.
- RTC clip removal force.
- Battery lead routing in the closed case.
- Lens/visor stack and camera FOV check.

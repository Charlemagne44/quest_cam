// =============================================================================
// Quest Camera — stack + lens coupons for Case 04
//
// The last three unimplemented interfaces:
//
//   xiao_bay      — body floor, four XIAO standoffs, USB/SD wall references
//   camera_gauge  — lid bore plate with four post holes; sits on the XIAO bay
//                   posts at Z = 18.4 to check camera-to-bore alignment
//   lens_nose     — nose front stub (barrel seat / bore)
//   lens_barrel   — the printed lens barrel, for the seat check
//
// The XIAO bay and camera gauge are a pair. The bay alone checks board seating
// and USB/SD alignment. Drop the gauge onto the four posts to check that the
// camera module on the stack enters the real 8.87 mm lid bore.
//
// The lens pair is a seat check, not a full visor-stack check: the nose stub
// reproduces the front 2.5 mm of the nose, and the barrel is the printed v4
// barrel. Put the barrel on the nose front and check flatness, centring, and
// the inner/outer overlap. The v4 model has the barrel overlapping the nose in
// Z; this coupon isolates the front seat so that interface can be measured.
//
// Print:
//   xiao_bay      — back on the bed, walls/posts up
//   camera_gauge  — plate flat, tower up; flip it over to use
//   stack_plate   — xiao_bay + camera_gauge together
//   lens_nose     — front face on the bed, nose widening upward
//   lens_barrel   — back face on the bed, flutes up
//   lens_plate    — nose + barrel together
//
// Source values copied from quest_case_v4.scad.
// =============================================================================

part = "stack_plate";     // stack_plate | xiao_bay | camera_gauge |
                          // lens_plate | lens_nose | lens_barrel |
                          // stack_assembled | lens_assembled | none

$fn = 48;

// --- Case 04 constants ------------------------------------------------------
WALL      = 1.8;
BACK_T    = 2.2;
D_LID     = 3.2;

STACK_X0  = -35.7;
STACK_X1  = -17.8;
STACK_Y0  = 9.0;
STACK_Y1  = 31.0;

CAM_X     = -21.75;
CAM_Y     = 23.0;
CAM_BORE  = 8.87;
CAM_TOWER = 13.0;
CAM_TOWER_H = 3.8;

// --- XIAO bay coupon --------------------------------------------------------
// Local X = body X + 38 (left outer wall at X = 0).
XIAO_BASE_X0 = -4.0;
XIAO_BASE_X1 = 40.0;
XIAO_BASE_Y0 = 0.0;
XIAO_BASE_Y1 = 46.0;
XIAO_WALL_H  = 12.0;

CAM_LX = CAM_X + 38.0;    // 16.25

// Four posts at the corners of the 40 × 40 camera gauge plate.
POST_DX = 17.0;
POST_DY = 17.0;
POST_Z  = 18.4;           // body seam / lid plate underside
POST_W  = 6.0;
PIN_D   = 3.0;
PIN_H   = 4.0;            // through the 3.2 mm gauge plate + 0.8 mm

// --- Lens -------------------------------------------------------------------
NOSE_FRONT_D  = 17.1;
NOSE_STRAIGHT_D = 17.9;
NOSE_BACK_D   = 18.7;
NOSE_H        = 2.5;
NOSE_BORE_F   = 8.0;
NOSE_BORE_B   = 8.97;

BARREL_OUT_D  = 20.25;
BARREL_IN_D   = 8.5;
BARREL_H      = 2.75;

// -----------------------------------------------------------------------------
// Helpers
// -----------------------------------------------------------------------------
module boxv(x0, y0, z0, x1, y1, z1) {
    translate([x0, y0, z0]) cube([x1 - x0, y1 - y0, z1 - z0]);
}

// -----------------------------------------------------------------------------
// XIAO bay: body-floor corner with standoffs, USB/SD references, gauge posts
// -----------------------------------------------------------------------------
module coupon_xiao_bay() {
    difference() {
        union() {
            // Back / floor
            boxv(XIAO_BASE_X0, XIAO_BASE_Y0, 0,
                 XIAO_BASE_X1, XIAO_BASE_Y1, BACK_T);
            // Left wall (USB side)
            boxv(0, 0, 0, WALL, XIAO_BASE_Y1, XIAO_WALL_H);
            // Bottom wall (microSD side)
            boxv(XIAO_BASE_X0, 0, 0, XIAO_BASE_X1, WALL, XIAO_WALL_H);

            // Four XIAO standoffs, exact body positions
            for (x = [STACK_X0 + 1.2, STACK_X1 - 0.8])
                for (y = [STACK_Y0, STACK_Y1 - 4.0])
                    translate([x + 38, y, BACK_T])
                        cylinder(h = 0.8, d = 2.6);

            // Four gauge posts + locating pins at the camera-gauge corners
            for (x = [CAM_LX - POST_DX, CAM_LX + POST_DX])
                for (y = [CAM_Y - POST_DY, CAM_Y + POST_DY]) {
                    translate([x - POST_W / 2, y - POST_W / 2, BACK_T])
                        cube([POST_W, POST_W, POST_Z - BACK_T]);
                    translate([x, y, POST_Z])
                        cylinder(h = PIN_H, d = PIN_D);
                }
        }

        // USB-C overmould recess + through-opening
        boxv(-1.0, 25.0, 2.2, 1.0, 36.0, 6.65);
        boxv(-1.0, 25.98, 2.8, 2.8, 35.03, 6.05);

        // microSD outer recess + through-opening + fingernail notch
        boxv(2.0, -1.0, 6.0, 14.6, 1.0, 10.0);
        boxv(2.5, -1.0, 6.5, 14.0, 2.3, 9.56);
        boxv(2.0, -1.0, 7.2, 3.0, 0.9, 8.8);
    }
}

// -----------------------------------------------------------------------------
// Camera gauge: 40 × 40 lid plate, 13 × 13 tower, 8.87 bore, four post holes
// -----------------------------------------------------------------------------
module coupon_camera_gauge() {
    difference() {
        union() {
            boxv(-20, -20, 0, 20, 20, D_LID);
            boxv(-CAM_TOWER / 2, -CAM_TOWER / 2, D_LID - 0.01,
                 CAM_TOWER / 2, CAM_TOWER / 2, D_LID + CAM_TOWER_H + 0.01);
        }
        // Camera bore through plate + tower
        translate([-CAM_BORE / 2, -CAM_BORE / 2, -1.0])
            cube([CAM_BORE, CAM_BORE, D_LID + CAM_TOWER_H + 2.0]);

        // Four post holes, matching the XIAO bay posts
        for (x = [-POST_DX, POST_DX])
            for (y = [-POST_DY, POST_DY])
                translate([x, y, -1.0])
                    cylinder(h = D_LID + 2.0, d = PIN_D + 0.4);
    }
}

module coupon_stack_plate() {
    translate([-25, 0, 0]) coupon_xiao_bay();
    translate([70, 20, 0]) coupon_camera_gauge();
}

// -----------------------------------------------------------------------------
// Lens nose stub: front 2.5 mm of the nose, front face on the bed
// -----------------------------------------------------------------------------
module coupon_lens_nose() {
    difference() {
        union() {
            // Front chamfer, straight section, back cone
            cylinder(h = 0.45, d1 = NOSE_FRONT_D, d2 = NOSE_STRAIGHT_D);
            translate([0, 0, 0.45])
                cylinder(h = 1.20, d = NOSE_STRAIGHT_D);
            translate([0, 0, 1.65])
                cylinder(h = 0.85, d1 = NOSE_STRAIGHT_D, d2 = NOSE_BACK_D);
        }
        // Bore flares from 8.0 at the front to 8.97 inside
        translate([0, 0, -0.10])
            cylinder(h = 0.60, d1 = NOSE_BORE_F, d2 = NOSE_BORE_B);
        translate([0, 0, 0.50])
            cylinder(h = NOSE_H + 0.2, d = NOSE_BORE_B);
    }
}

// -----------------------------------------------------------------------------
// Lens barrel: v4 printed barrel, back face on the bed
// -----------------------------------------------------------------------------
module coupon_lens_barrel() {
    difference() {
        rotate_extrude($fn = 64)
            polygon(points = [
                [0.0, 0.0], [10.125, 0.0], [10.125, 0.95],
                [9.675, 0.95], [9.675, 2.40], [9.225, 2.75], [0.0, 2.75]
            ]);
        translate([0, 0, -0.10])
            cylinder(h = BARREL_H + 0.2, d = BARREL_IN_D);
        for (a = [0:30:330])
            rotate([0, 0, a])
                translate([9.6, 0, 1.05])
                    cylinder(h = 1.25, d = 1.0);
    }
}

module coupon_lens_plate() {
    translate([-15, 0, 0]) coupon_lens_nose();
    translate([ 15, 0, 0]) coupon_lens_barrel();
}

// -----------------------------------------------------------------------------
// Preview assemblies (render only, not for printing)
// -----------------------------------------------------------------------------
module coupon_stack_assembled() {
    coupon_xiao_bay();
    translate([CAM_LX, CAM_Y, POST_Z + D_LID + 0.01])
        rotate([180, 0, 0])
            coupon_camera_gauge();
}

module coupon_lens_assembled() {
    coupon_lens_nose();
    // Barrel back face on the nose front face, barrel extending downward.
    translate([0, 0, -0.01])
        rotate([180, 0, 0])
            coupon_lens_barrel();
}

// -----------------------------------------------------------------------------
// Export switch
// -----------------------------------------------------------------------------
if (part == "xiao_bay") {
    coupon_xiao_bay();
} else if (part == "camera_gauge") {
    coupon_camera_gauge();
} else if (part == "stack_plate") {
    coupon_stack_plate();
} else if (part == "lens_nose") {
    coupon_lens_nose();
} else if (part == "lens_barrel") {
    coupon_lens_barrel();
} else if (part == "lens_plate") {
    coupon_lens_plate();
} else if (part == "stack_assembled") {
    coupon_stack_assembled();
} else if (part == "lens_assembled") {
    coupon_lens_assembled();
} else if (part == "none") {
    echo(str("XIAO standoffs at local X=", STACK_X0 + 1.2 + 38, ",",
             STACK_X1 - 0.8 + 38, " Y=", STACK_Y0, ",", STACK_Y1 - 4.0,
             " posts at ", CAM_LX - POST_DX, ",", CAM_LX + POST_DX,
             " / ", CAM_Y - POST_DY, ",", CAM_Y + POST_DY,
             " nose=", NOSE_FRONT_D, "->", NOSE_BACK_D,
             " bore=", NOSE_BORE_F, "->", NOSE_BORE_B));
} else {
    echo(str("Unknown part: ", part));
}

// =============================================================================
// Quest Camera — snap coupon v2 (larger, more printable bump)
//
// v4 coupon result: the Ø1.2 ball printed as a low, flattened bump on the
// tab; neither the 0.50 x 0.8 pocket nor the Ø1.0 hole clicked or held.
//
// This variant keeps the same tab/wall layout but increases the feature so
// a 0.4 mm nozzle at 0.2 mm layers has a better chance of printing it:
//
//   bump        Ø1.2 sphere -> Ø1.6 teardrop (0.6 -> 0.8 mm protrusion)
//   hole        Ø1.0  ->  Ø1.4   (0.1 mm/side interference)
//   pocket      0.50 deep x 0.8 tall  ->  0.80 deep x 1.4 tall
//
// The teardrop is a domed top over a 45-degree lower cone. The cone prints
// without the near-horizontal underside that flattened the v4 sphere, while
// the dome still gives the socket a round bump to catch.
//
// The larger pocket floor is 0.05 mm clear of the ball's front pole, so the
// ball no longer bottoms before its equator reaches the wall face.
//
// Print:
//   wall      upright, foot on the bed, no supports
//   wall_hole upright, foot on the bed, no supports
//   tab       plate flat, tab up, no supports
//   plate     all three, one job
//
// This is still a fit-check coupon. Do not change quest_case_v4.scad until
// the v2 result is known.
// =============================================================================

part = "plate";           // plate | min_plate | wall | wall_hole | tab | none

$fn = 64;

// --- Case 04 geometry, with the v2 snap feature -----------------------------
D_BODY        = 18.4;
D_LID         = 3.2;
SNAP_CLEAR    = 0.05;

SNAP_TAB_T    = 1.2;
SNAP_TAB_L    = 12.0;
SNAP_TAB_H    = 2.0;

SNAP_BUMP_D   = 1.6;      // v2: larger spherical bump
SNAP_DIMPLE_D = 0.80;     // v2: pocket depth
SNAP_DIMPLE_W = 4.0;
SNAP_DIMPLE_H = 1.4;      // v2: pocket height
SNAP_DIMPLE_Z = 17.4;

COUPON_WALL_T = 8.0;
COUPON_FOOT_W = 20.0;
COUPON_FOOT_L = 28.0;
COUPON_FOOT_H = 1.2;
COUPON_HOLE_WALL_T = 3.0;

SNAP_HOLE_D   = 1.4;      // v2: matching through-hole

COUPON_PLATE_X0 = -1.85;
COUPON_PLATE_X1 = 18.0;
COUPON_PLATE_Y  = 30.0;

// --- Body-side coupon: wall block + pocket ----------------------------------
module coupon_wall() {
    difference() {
        union() {
            translate([-COUPON_WALL_T, -12.0, 0])
                cube([COUPON_WALL_T, 24.0, D_BODY]);
            translate([-COUPON_FOOT_W, -COUPON_FOOT_L / 2, 0])
                cube([COUPON_FOOT_W, COUPON_FOOT_L, COUPON_FOOT_H]);
        }
        translate([-SNAP_DIMPLE_D,
                   -SNAP_DIMPLE_W / 2,
                   SNAP_DIMPLE_Z - SNAP_DIMPLE_H / 2])
            cube([SNAP_DIMPLE_D + 0.05, SNAP_DIMPLE_W, SNAP_DIMPLE_H]);
    }
}

// --- Candidate body-side coupon: round through-hole -------------------------
module coupon_wall_hole() {
    difference() {
        union() {
            translate([-COUPON_HOLE_WALL_T, -12.0, 0])
                cube([COUPON_HOLE_WALL_T, 24.0, D_BODY]);
            translate([-COUPON_FOOT_W, -COUPON_FOOT_L / 2, 0])
                cube([COUPON_FOOT_W, COUPON_FOOT_L, COUPON_FOOT_H]);
        }
        translate([-COUPON_HOLE_WALL_T - 0.1, 0, SNAP_DIMPLE_Z])
            rotate([0, 90, 0])
                cylinder(h = COUPON_HOLE_WALL_T + 0.2, d = SNAP_HOLE_D);
    }
}

// --- FDM-friendly bump: domed top, 45-degree lower cone --------------------
module snap_bump(d) {
    r = d / 2;
    // upper hemisphere (z >= 0)
    difference() {
        sphere(r = r, $fn = 64);
        translate([0, 0, -r - 1])
            cube([2 * r + 2, 2 * r + 2, r + 1], center = true);
    }
    // lower cone: point at z = -r, full diameter at z = 0
    translate([0, 0, -r])
        cylinder(h = r, r1 = 0, r2 = r, $fn = 64);
}

// --- Lid-side coupon: plate + tab + teardrop bump --------------------------
module coupon_tab() {
    union() {
        translate([COUPON_PLATE_X0, -COUPON_PLATE_Y / 2, 0])
            cube([COUPON_PLATE_X1 - COUPON_PLATE_X0, COUPON_PLATE_Y, D_LID]);
        translate([SNAP_CLEAR, -SNAP_TAB_L / 2, D_LID])
            cube([SNAP_TAB_T, SNAP_TAB_L, SNAP_TAB_H]);
        translate([SNAP_CLEAR, 0, D_LID + SNAP_TAB_H / 2])
            snap_bump(SNAP_BUMP_D);
    }
}

// --- Export -----------------------------------------------------------------
if (part == "wall") {
    coupon_wall();
} else if (part == "wall_hole") {
    coupon_wall_hole();
} else if (part == "tab") {
    coupon_tab();
} else if (part == "plate") {
    translate([-55.0, 0, 0]) coupon_wall();
    translate([-25.0, 0, 0]) coupon_wall_hole();
    coupon_tab();
} else if (part == "min_plate") {
    // Fastest meaningful test: the candidate hole wall + the tab.
    translate([-25.0, 0, 0]) coupon_wall_hole();
    coupon_tab();
} else if (part == "none") {
    echo(str("v2 bump=D", SNAP_BUMP_D,
             " hole=D", SNAP_HOLE_D,
             " pocket=", SNAP_DIMPLE_D, " deep x ",
             SNAP_DIMPLE_W, " long x ", SNAP_DIMPLE_H, " tall"));
} else {
    echo(str("Unknown part: ", part));
}

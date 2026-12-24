// =============================================================================
// Quest Camera — snap coupons for Case 04
//
// These are the first-print fit checks for the four lid/body snap joints.
// They reproduce the v4 left-wall interface at 1:1:
//
//   body wall inner face  x = 0
//   dimple                x = -0.50 (floor) … 0, 4.0 wide (Y), 0.8 tall (Z)
//   lid tab outer face    x = +0.05 (0.05 clearance)
//   tab                   1.2 thick (X), 12.0 long (Y), 2.0 tall (Z)
//   bump                  Ø1.2 sphere, centre on the tab outer face
//
// The wall coupon is thickened outboard so it is rigid like the assembled
// body, with a foot so it stands on the bed. The tab coupon keeps the real
// 3.2 mm lid plate behind the tab so the tab root has the same backing.
//
// Print:
//   wall — upright, foot on the bed, no supports
//   tab  — plate flat on the bed, tab pointing up, no supports
//   plate — the v4 wall, the candidate wall, and the tab together
//
// Render-only parts: assembled, assembled_section, assembled_hole_section,
// assembled_detail, assembled_hole_detail. These overlap or are cut open;
// they are for the renderer, not the printer.
//
// Source values are copied from quest_case_v4.scad (left-wall snap, lines
// around 300 and 426). If the case snap changes, change them here too.
//
// This is a fit-check coupon, not a finished part. It tests whether the v4
// ball actually cams into the v4 dimple and whether the plate seats on the
// rim. It does not test the rest of the lid or body.
//
// Candidate wall: the v4 pocket is only 0.50 deep and 0.8 tall, while the
// bump is a Ø1.2 ball. The ball is deeper than the pocket and taller than
// the slot, so it may bottom out instead of snapping. `wall_hole` is the
// same wall with a Ø1.0 through-hole at the same centre — a round snap
// socket that gives the ball an undercut and a real lead-in. Print both and
// compare; do not change the case until the test says which one holds.
// =============================================================================

part = "plate";           // plate | wall | wall_hole | tab | assembled |
                          // assembled_section | assembled_hole_section |
                          // assembled_detail | assembled_hole_detail | none

$fn = 48;

// --- Case 04 snap constants -------------------------------------------------
D_BODY        = 18.4;     // body depth / seam height
D_LID         = 3.2;      // lid plate thickness
SNAP_CLEAR    = 0.05;     // tab outer face inset from cavity face

SNAP_TAB_T    = 1.2;      // tab thickness (X)
SNAP_TAB_L    = 12.0;     // tab length (Y)
SNAP_TAB_H    = 2.0;      // tab height below lid plate (Z)
SNAP_BUMP_D   = 1.2;      // spherical bump diameter

SNAP_DIMPLE_D = 0.50;     // depth into wall (X)
SNAP_DIMPLE_W = 4.0;      // slot length (Y)
SNAP_DIMPLE_H = 0.8;      // slot height (Z)
SNAP_DIMPLE_Z = 17.4;     // slot / bump centre above body back

// Coupon-only dimensions
COUPON_WALL_T = 8.0;      // outboard thickening, keeps the wall rigid
COUPON_FOOT_W = 20.0;     // foot depth (X), outward from the inner face
COUPON_FOOT_L = 28.0;     // foot length (Y)
COUPON_FOOT_H = 1.2;
COUPON_HOLE_WALL_T = 3.0; // candidate wall thickness, closer to the real 1.8
SNAP_HOLE_D   = 1.0;      // candidate through-hole; bump is Ø1.2
COUPON_PLATE_X0 = -1.85;  // lid plate outboard of the tab face (real: 1.85)
COUPON_PLATE_X1 = 18.0;
COUPON_PLATE_Y  = 30.0;

// -----------------------------------------------------------------------------
// Body-side coupon: wall block + dimple
// -----------------------------------------------------------------------------
module coupon_wall() {
    difference() {
        union() {
            // Thick wall section, inner face at X = 0
            translate([-COUPON_WALL_T, -12.0, 0])
                cube([COUPON_WALL_T, 24.0, D_BODY]);
            // Foot so the coupon stands while the tab is pressed in
            translate([-COUPON_FOOT_W, -COUPON_FOOT_L / 2, 0])
                cube([COUPON_FOOT_W, COUPON_FOOT_L, COUPON_FOOT_H]);
        }
        // v4 dimple: 0.50 deep, 4.0 long in Y, 0.8 tall in Z
        translate([-SNAP_DIMPLE_D,
                   -SNAP_DIMPLE_W / 2,
                   SNAP_DIMPLE_Z - SNAP_DIMPLE_H / 2])
            cube([SNAP_DIMPLE_D + 0.05, SNAP_DIMPLE_W, SNAP_DIMPLE_H]);
    }
}

// -----------------------------------------------------------------------------
// Candidate body-side coupon: same wall, round Ø1.0 snap hole
// -----------------------------------------------------------------------------
module coupon_wall_hole() {
    difference() {
        union() {
            // 3 mm wall reads closer to the real 1.8 mm wall than the 8 mm
            // rigid block, while still standing on its own foot.
            translate([-COUPON_HOLE_WALL_T, -12.0, 0])
                cube([COUPON_HOLE_WALL_T, 24.0, D_BODY]);
            translate([-COUPON_FOOT_W, -COUPON_FOOT_L / 2, 0])
                cube([COUPON_FOOT_W, COUPON_FOOT_L, COUPON_FOOT_H]);
        }
        // Through-hole along X, centred on the v4 bump height.
        translate([-COUPON_HOLE_WALL_T - 0.1, 0, SNAP_DIMPLE_Z])
            rotate([0, 90, 0])
                cylinder(h = COUPON_HOLE_WALL_T + 0.2, d = SNAP_HOLE_D);
    }
}

// -----------------------------------------------------------------------------
// Lid-side coupon: plate section + tab + spherical bump
// -----------------------------------------------------------------------------
module coupon_tab() {
    union() {
        // Lid plate section; tab is 1.85 mm inboard of the outboard edge.
        translate([COUPON_PLATE_X0, -COUPON_PLATE_Y / 2, 0])
            cube([COUPON_PLATE_X1 - COUPON_PLATE_X0, COUPON_PLATE_Y, D_LID]);
        // Tab rises from the plate in print orientation
        translate([SNAP_CLEAR, -SNAP_TAB_L / 2, D_LID])
            cube([SNAP_TAB_T, SNAP_TAB_L, SNAP_TAB_H]);
        // Bump centre on the tab outer face, mid-height of the tab.
        translate([SNAP_CLEAR, 0, D_LID + SNAP_TAB_H / 2])
            sphere(d = SNAP_BUMP_D);
    }
}

// -----------------------------------------------------------------------------
// Preview: wall + tab in the closed position (do not print this)
// -----------------------------------------------------------------------------
module coupon_assembled() {
    coupon_wall();
    // Print orientation maps lid plate 0…3.2 to 21.6…18.4 and tab
    // 3.2…5.2 to 18.4…16.4, exactly the model seam.
    translate([0, 0, D_BODY + D_LID + 0.01])
        rotate([180, 0, 0])
            coupon_tab();
}

// -----------------------------------------------------------------------------
// Preview sections: cut through Y = 0 to show the ball/pocket engagement
// -----------------------------------------------------------------------------
module coupon_assembled_hole() {
    coupon_wall_hole();
    translate([0, 0, D_BODY + D_LID + 0.01])
        rotate([180, 0, 0])
            coupon_tab();
}

module cut_y0() {
    difference() {
        children();
        // Remove Y > 0, leaving the X-Z section face at Y = 0.
        translate([-100, 0.0, -10]) cube([200, 100, 100]);
    }
}

// -----------------------------------------------------------------------------
// Export switch
// -----------------------------------------------------------------------------
if (part == "wall") {
    coupon_wall();
} else if (part == "wall_hole") {
    coupon_wall_hole();
} else if (part == "tab") {
    coupon_tab();
} else if (part == "plate") {
    // One print job: exact v4 wall, candidate wall, then the tab.
    translate([-55.0, 0, 0]) coupon_wall();
    translate([-25.0, 0, 0]) coupon_wall_hole();
    coupon_tab();
} else if (part == "assembled") {
    coupon_assembled();
} else if (part == "assembled_section") {
    cut_y0() coupon_assembled();
} else if (part == "assembled_hole_section") {
    cut_y0() coupon_assembled_hole();
} else if (part == "assembled_detail") {
    // Section at Y = 0, then remove the lid plate above the seam so the
    // ball and pocket are visible without the plate covering them.
    difference() {
        cut_y0() coupon_assembled();
        translate([-100, -100, 18.41]) cube([200, 200, 20]);
    }
} else if (part == "assembled_hole_detail") {
    difference() {
        cut_y0() coupon_assembled_hole();
        translate([-100, -100, 18.41]) cube([200, 200, 20]);
    }
} else if (part == "none") {
    echo(str("SNAP tab=", SNAP_TAB_T, "x", SNAP_TAB_L, "x", SNAP_TAB_H,
             " bump=D", SNAP_BUMP_D,
             " dimple=", SNAP_DIMPLE_D, " deep x ", SNAP_DIMPLE_W,
             " wide x ", SNAP_DIMPLE_H, " tall at Z=", SNAP_DIMPLE_Z,
             " candidate hole=D", SNAP_HOLE_D));
} else {
    echo(str("Unknown part: ", part));
}

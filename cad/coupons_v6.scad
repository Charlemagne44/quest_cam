// =============================================================================
// Quest Camera — fit coupons for Case 06 (PLA retention pass)
//
// 1:1 interfaces directly from quest_case_v6.scad (no copied constants).
// Print each in the same orientation as the body (back / floor on the bed,
// features up), except shutter_cap which is already in its print orientation.
//
// Coupons:
//   xiao        — corner posts + tightened Sense edge clips + −X end stop
//                 (no +X wall / USB-C / microSD)
//   oled        — back plate + glass aperture + board pocket + ±Y clips
//                 (+Y wall stub so the sidewall clips have somewhere to grow)
//   power       — battery curb + floor pad + RTC mezzanine with retention
//                 lips + −X/+Y shell stubs
//   shutter     — +X wall stub + tactile U-saddle with top lips + counterbore
//   shutter_cap — flanged shutter plunger cap (print orientation)
//   camera      — lid camera bore + rear clips + bezel seat (one bed)
//   camera_lid  — lid fragment only (collar + clips)
//   camera_bezel— bezel only (pocket / lens shoulder)
// =============================================================================

include <quest_case_v6.scad>

// Suppress quest_case_v6.scad's top-level dispatch; drive from coupon_part.
part = "none";
coupon_part = "xiao";  // xiao | oled | power | shutter | shutter_cap | camera | camera_lid | camera_bezel | none
$fn = 48;

COUPON_MARGIN = 4.0;
POWER_WALL_H  = 19.5;  // covers RTC lip top

// -----------------------------------------------------------------------------
// XIAO clips coupon — posts + tightened Sense clips + −X end stop only.
// No +X wall, no USB-C, no microSD port.
// Local origin at stack centre in XY; floor at Z=0.
// -----------------------------------------------------------------------------
module coupon_xiao() {
    ox = -(STACK_X0 + STACK_X1) / 2;
    oy = -(STACK_Y0 + STACK_Y1) / 2;
    x_lo = STACK_STOP_X0 - COUPON_MARGIN;
    x_hi = STACK_X1 + COUPON_MARGIN;
    y_lo = STACK_Y0 - STACK_WALL_GAP - STACK_CLIP_T - COUPON_MARGIN;
    y_hi = STACK_Y1 + STACK_WALL_GAP + STACK_CLIP_T + COUPON_MARGIN;

    translate([ox, oy, 0]) {
        union() {
            boxv(x_lo, y_lo, 0, x_hi, y_hi, BACK_T);
            translate([0, 0, -0.01]) stack_corner_posts();
            translate([0, 0, -0.01]) stack_edge_clips();
            stack_minus_x_stop();
        }
    }
}

// -----------------------------------------------------------------------------
// OLED window coupon — glass aperture + board pocket + ±Y retainer clips.
// Includes a short +Y wall stub and the stack +Y clip walls so both clip
// roots have parent geometry. Local origin at OLED centre; glass face at Z=0.
// -----------------------------------------------------------------------------
module coupon_oled() {
    plate = 40.0;
    wall_h = OLED_CLIP_Z1 + 2.0;
    translate([-OLED_CX, -OLED_CY, 0]) {
        difference() {
            union() {
                boxv(OLED_CX - plate / 2, OLED_CY - plate / 2, 0,
                     OLED_CX + plate / 2, OLED_CY + plate / 2, BACK_T);
                // +Y wall stub for the sidewall clips
                boxv(OLED_CX - plate / 2, H - WALL, 0,
                     OLED_CX + plate / 2, H - WALL + WALL, wall_h);
                // Stack +Y edge-clip walls (roots for the floating −Y arms)
                stack_edge_clips();
                oled_clips();
            }
            oled_cut();
        }
    }
}

// -----------------------------------------------------------------------------
// Power coupon — battery curb + floor pad + RTC mezzanine with retention
// lips + −X/+Y shell stubs.
// Local origin at cell-bay centre in XY; floor at Z=0.
// -----------------------------------------------------------------------------
module coupon_power() {
    ox = -(CELL_BAY_X0 + CELL_BAY_X1) / 2;
    oy = -(CELL_BAY_Y0 + CELL_BAY_Y1) / 2;

    x_lo = -W / 2;
    x_hi = CELL_BAY_X1 + COUPON_MARGIN;
    y_lo = min(CELL_BAY_Y0, RTC_FOOT_S0) - COUPON_MARGIN;
    y_hi = H;

    translate([ox, oy, 0]) {
        union() {
            boxv(x_lo, y_lo, 0, x_hi, y_hi, BACK_T);
            // −X shell stub (carries RTC mid gusset)
            boxv(-W / 2, y_lo, 0, -INNER_W / 2, y_hi, POWER_WALL_H);
            // +Y shell stub
            boxv(x_lo, H - WALL, 0, x_hi, H, POWER_WALL_H);
            translate([0, 0, -0.01]) battery_curb();
            battery_floor_pad();
            rtc_cradle();
        }
    }
}

// -----------------------------------------------------------------------------
// Shutter coupon — +X wall stub + tactile U-saddle (with top lips & back-stop)
// + outer counterbore for the flanged cap.
// Local origin centred on shutter in Y, wall inner face near X=0; floor at Z=0.
// -----------------------------------------------------------------------------
module coupon_shutter() {
    ox = -SH_INNER_X;
    oy = -SH_Y;
    wall_y0 = SH_Y - 10.0;
    wall_y1 = SH_Y + 10.0;
    x_lo = SH_INNER_X - SADDLE_L - 6.0;
    x_hi = SH_OUTER_X + 3.0;

    translate([ox, oy, 0]) {
        difference() {
            union() {
                boxv(x_lo, wall_y0, 0, SH_OUTER_X, wall_y1, BACK_T);
                boxv(SH_INNER_X, wall_y0, 0, SH_OUTER_X, wall_y1, D_BODY);
                // Outer stability foot so the tall wall prints cleanly
                boxv(SH_OUTER_X - 0.01, SH_Y - 4.0, 0, x_hi, SH_Y + 4.0, 6.0);
                shutter_saddle();
            }
            shutter_cut();
        }
    }
}

// -----------------------------------------------------------------------------
// Flanged shutter cap (print orientation).
// -----------------------------------------------------------------------------
module coupon_shutter_cap() {
    shutter_cap_print();
}

// -----------------------------------------------------------------------------
// Camera seat coupon — lid owns the module (snug bore + rear clips + bezel).
//
// Lid fragment prints like lid_print: outer face on the bed, collar/clips up.
// Press the real camera in from above until the rear clips click; the separate
// bezel (pocket up) is the +Z shoulder. Tape/CA the bezel onto the lid face
// to test the full stack, or fit each piece alone.
// Local origin at the camera centre after the print transform.
// -----------------------------------------------------------------------------
module coupon_camera_lid() {
    half = CAM_TOWER_W / 2 + COUPON_MARGIN;
    // Same outer-face-on-bed transform as lid_print(), then centre on camera.
    translate([-CAM_CX, -(H - CAM_CY), 0])
        translate([0, H, D_TOTAL])
            rotate([180, 0, 0])
                difference() {
                    union() {
                        boxv(CAM_CX - half, CAM_CY - half, D_BODY - 0.01,
                             CAM_CX + half, CAM_CY + half, D_TOTAL);
                        lid_camera_collar();
                    }
                    lid_camera_cut();
                }
}

// Bezel alone — front face on the bed, square pocket opens up.
module coupon_camera_bezel() {
    translate([0, 0, BEZEL_H])
        rotate([180, 0, 0])
            translate([-CAM_CX, -CAM_CY, -D_TOTAL])
                lens_bezel();
}

// All three on one bed: lid fragment at origin, bezel to +X, U-keeper to −X.
module coupon_camera() {
    half = CAM_TOWER_W / 2 + COUPON_MARGIN;
    coupon_camera_lid();
    translate([half + 6.0 + BEZEL_OD / 2, 0, 0])
        coupon_camera_bezel();
    translate([-(half + 10.0), 0, 0])
        cam_keeper_print();
}

if (coupon_part == "xiao") {
    coupon_xiao();
} else if (coupon_part == "oled") {
    coupon_oled();
} else if (coupon_part == "power") {
    coupon_power();
} else if (coupon_part == "shutter") {
    coupon_shutter();
} else if (coupon_part == "shutter_cap") {
    coupon_shutter_cap();
} else if (coupon_part == "camera") {
    coupon_camera();
} else if (coupon_part == "camera_lid") {
    coupon_camera_lid();
} else if (coupon_part == "camera_bezel") {
    coupon_camera_bezel();
} else if (coupon_part == "none") {
    echo("coupons_v6: xiao | oled | power | shutter | shutter_cap | camera | camera_lid | camera_bezel");
} else {
    echo(str("Unknown coupon_part: ", coupon_part));
}

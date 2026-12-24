// =============================================================================
// Quest Camera — component-fit coupons for Case 04
//
// These are the "do the real parts fit?" coupons, separate from the snap
// coupons. Each reproduces one interface from quest_case_v4.scad at 1:1, in
// the same print orientation as the parent part, with extra material only
// where needed to make the coupon rigid and hand-held.
//
//   oled      — rear-wall window + OLED pocket + four clips
//   camera    — lid plate + camera tower + 8.87 mm square camera bore
//   usbsd     — corner of the body with the USB-C and microSD openings
//   battery   — cell-bay floor + 0.6 mm/side swell curb + lead gap
//   rtc       — lid plate + RTC frame + four corner clips
//
// Print:
//   oled      — back face on the bed, pocket/clips up
//   camera    — front plate on the bed, tower up
//   usbsd     — back face on the bed, walls up
//   battery   — back face on the bed, curb up
//   rtc       — plate flat on the bed, frame/clips up
//   plate     — oled + camera + usbsd together
//   power_plate — battery + rtc together
//
// These coupons test interfaces, not the whole assembly:
//   • OLED: module drop-in, glass/window, clip engagement, removal.
//   • Camera: 8.07 mm camera module through the 8.87 mm square bore.
//   • USB/SD: plug/card insertion, overmould clearance, fingernail access.
//   • Battery: cell drop-in with pouch swell, lead exit at the top gap.
//   • RTC: board drop-in, frame clearance, corner-clip clearance.
//
// They do NOT test the lid closure, the full cavity, the XIAO stack standoffs,
// or the lens-barrel press fit yet.
//
// Source values copied from quest_case_v4.scad. If the case changes, change
// them here too.
// =============================================================================

part = "plate";           // plate | power_plate | oled | camera | usbsd |
                          // battery | rtc | none

$fn = 48;

// --- Case 04 constants ------------------------------------------------------
FIT_GAP   = 0.4;
BACK_T    = 2.2;
WALL      = 1.8;
D_LID     = 3.2;

// OLED (0.96" SSD1306 module)
OLED_W    = 27.37;
OLED_H    = 27.71;
OLED_POCKET_W = OLED_W + 2 * FIT_GAP;   // 28.17
OLED_POCKET_H = OLED_H + 2 * FIT_GAP;   // 28.51
CASE_WIN_W = 23.60;
CASE_WIN_H = 12.60;
OLED_RIM   = 1.0;
OLED_STIFF_Z1 = 3.40;
OLED_LIP   = 0.50;
OLED_CLIP_Z0 = OLED_STIFF_Z1 - OLED_LIP; // 2.90
OLED_CLIP_Z1 = OLED_STIFF_Z1 + 0.55;     // 3.95

// Camera tower / bore
CAM_S     = 8.07;
CAM_BORE  = CAM_S + 2 * FIT_GAP;         // 8.87
CAM_TOWER = 13.0;
CAM_TOWER_H = 3.8;

// USB-C / microSD opening positions (body coordinates, left/bottom corner)
STACK_X0  = -35.7;

// Cell (EEMB LP603449-PCM)
CELL_X0 = 1.1;
CELL_X1 = 35.6;
CELL_Y0 = 4.0;
CELL_Y1 = 55.0;
CELL_SWELL = 0.6;
CELL_BAY_X0 = CELL_X0 - CELL_SWELL;      // 0.5
CELL_BAY_X1 = CELL_X1 + CELL_SWELL;      // 36.2
CELL_BAY_Y0 = CELL_Y0 - CELL_SWELL;      // 3.4
CELL_BAY_Y1 = CELL_Y1 + CELL_SWELL;      // 55.6

// Coupon-only dimensions
OLED_PLATE   = 42.0;
OLED_FRAME_W = 42.0;
OLED_FRAME_H = 42.0;
OLED_FRAME_IN_W = 26.0;
OLED_FRAME_IN_H = 15.0;
OLED_FRAME_T = 3.0;

CAM_PLATE = 40.0;

USB_SD_X  = 14.6;
USB_SD_Y  = 38.0;
USB_SD_Z  = 12.0;

BAT_PLATE_W = 44.0;
BAT_PLATE_L = 60.0;

// RTC (PCF8523 breakout / RV-3028 footprint)
RTC_X0 = 5.3;
RTC_X1 = 30.27;
RTC_Y0 = 22.0;
RTC_Y1 = 43.7;
RTC_FRAME_W = 26.0;
RTC_FRAME_H = 22.8;
RTC_FRAME_IN_W = 25.1;
RTC_FRAME_IN_H = 21.9;
RTC_FRAME_Z0 = 15.8;
RTC_FRAME_Z1 = 18.4;
RTC_CLIP_Z1 = 16.55;
RTC_PLATE_W = 40.0;
RTC_PLATE_L = 35.0;

// -----------------------------------------------------------------------------
// Helpers
// -----------------------------------------------------------------------------
module rrect(w, h, r = 5) {
    offset(r = r) square([w - 2 * r, h - 2 * r], center = true);
}

module boxv(x0, y0, z0, x1, y1, z1) {
    translate([x0, y0, z0]) cube([x1 - x0, y1 - y0, z1 - z0]);
}

// -----------------------------------------------------------------------------
// OLED bay coupon
// -----------------------------------------------------------------------------
module oled_clips() {
    lip_z0 = OLED_CLIP_Z0;
    lip_z1 = OLED_CLIP_Z1;
    y0 = -OLED_H / 2;   // -13.855
    y1 =  OLED_H / 2;   // +13.855

    for (x = [-10.0, 10.0]) {
        // bottom pair: leg outside the module, lip reaches over the edge
        boxv(x - 0.65, y0 - 1.50, BACK_T - 0.01, x + 0.65, y0 - 0.20, lip_z1);
        boxv(x - 0.65, y0 - 0.20, lip_z0,        x + 0.65, y0 + 0.80, lip_z1);
        // top pair
        boxv(x - 0.65, y1 + 0.20, BACK_T - 0.01, x + 0.65, y1 + 1.50, lip_z1);
        boxv(x - 0.65, y1 - 0.80, lip_z0,        x + 0.65, y1 + 0.20, lip_z1);
    }
}

module coupon_oled() {
    // Shift the whole coupon so the stiffening frame sits on the bed at Z=0.
    // The plate/pocket/clips then sit 3 mm higher, still in the same relative
    // orientation as the real back wall.
    translate([0, 0, OLED_FRAME_T])
    difference() {
        union() {
            // Back-wall plate, back face on Z = 0
            translate([-OLED_PLATE / 2, -OLED_PLATE / 2, 0])
                cube([OLED_PLATE, OLED_PLATE, BACK_T]);

            // Stiffening frame behind the plate; centre stays open so the
            // display can be viewed/pushed from the back.
            translate([0, 0, -OLED_FRAME_T])
                linear_extrude(height = OLED_FRAME_T + 0.01)
                    difference() {
                        rrect(OLED_FRAME_W, OLED_FRAME_H, 3.0);
                        rrect(OLED_FRAME_IN_W, OLED_FRAME_IN_H, 1.2);
                    }

            oled_clips();
        }

        // Active-area window, through plate + frame
        translate([0, 0, -OLED_FRAME_T - 0.1])
            linear_extrude(height = OLED_FRAME_T + OLED_RIM + 0.11)
                rrect(CASE_WIN_W, CASE_WIN_H, 0.8);

        // OLED module pocket, 1.20 mm deep from the inside face
        translate([0, 0, OLED_RIM])
            linear_extrude(height = BACK_T - OLED_RIM + 0.01)
                rrect(OLED_POCKET_W, OLED_POCKET_H, 0.8);
    }
}

// -----------------------------------------------------------------------------
// Camera tower / bore coupon
// -----------------------------------------------------------------------------
module coupon_camera() {
    difference() {
        union() {
            // Lid front plate
            translate([-CAM_PLATE / 2, -CAM_PLATE / 2, 0])
                cube([CAM_PLATE, CAM_PLATE, D_LID]);
            // Camera tower on the inside
            translate([-CAM_TOWER / 2, -CAM_TOWER / 2, D_LID - 0.01])
                cube([CAM_TOWER, CAM_TOWER, CAM_TOWER_H + 0.01]);
        }
        // Exact v4 camera bore, through plate + tower
        translate([-CAM_BORE / 2, -CAM_BORE / 2, -1.0])
            cube([CAM_BORE, CAM_BORE, D_LID + CAM_TOWER_H + 2.0]);
    }
}

// -----------------------------------------------------------------------------
// USB-C / microSD corner coupon
//
// Local origin: outside of left wall (X=0), outside of bottom wall (Y=0),
// back face (Z=0). The body's left wall is 1.8 mm thick and the bottom wall
// is 1.8 mm thick; the back is 2.2 mm.
// -----------------------------------------------------------------------------
module coupon_usbsd() {
    difference() {
        union() {
            // Back wall
            translate([0, 0, 0]) cube([USB_SD_X, USB_SD_Y, BACK_T]);
            // Left wall (USB side)
            translate([0, 0, 0]) cube([WALL, USB_SD_Y, USB_SD_Z]);
            // Bottom wall (microSD side)
            translate([0, 0, 0]) cube([USB_SD_X, WALL, USB_SD_Z]);
        }

        // USB-C outer overmould recess, 1.0 mm into the outside face
        translate([-1.0, 25.0, 2.2]) cube([2.0, 11.0, 4.45]);
        // USB-C through-opening
        translate([-1.0, 25.98, 2.8]) cube([3.8, 9.05, 3.25]);

        // microSD outer recess
        translate([2.0, -1.0, 6.0]) cube([12.6, 2.0, 4.0]);
        // microSD through-opening
        translate([2.5, -1.0, 6.5]) cube([11.5, 3.3, 3.06]);
        // Fingernail notch at the left edge of the card
        translate([2.0, -1.0, 7.2]) cube([1.0, 1.9, 1.6]);
    }
}

// -----------------------------------------------------------------------------
// Battery bay coupon
// -----------------------------------------------------------------------------
module coupon_battery() {
    difference() {
        union() {
            // Floor / back wall
            translate([-BAT_PLATE_W / 2, -BAT_PLATE_L / 2, 0])
                cube([BAT_PLATE_W, BAT_PLATE_L, BACK_T]);

            // Cell curb: inner = cell + CELL_SWELL per side
            translate([0, 0, BACK_T - 0.01])
                linear_extrude(height = 0.9 + 0.01)
                    difference() {
                        rrect(CELL_BAY_X1 - CELL_BAY_X0 + 1.0,
                              CELL_BAY_Y1 - CELL_BAY_Y0 + 1.2, 2.0);
                        rrect(CELL_BAY_X1 - CELL_BAY_X0,
                              CELL_BAY_Y1 - CELL_BAY_Y0, 1.5);
                    }
        }

        // Finger/lead gap at the top edge, matching body_add()
        translate([-11.25, 22.5, BACK_T - 0.1])
            cube([18.5, 4.6, 1.2]);
    }
}

// -----------------------------------------------------------------------------
// RTC frame coupon
//
// Printed plate-flat like the lid. The real frame hangs toward the body from
// the lid inside face, so the coupon flips that relationship: plate on the
// bed, frame and clips up. The board drops in from above and rests on the
// plate; the corner clips sit just above the board.
// -----------------------------------------------------------------------------
module coupon_rtc() {
    difference() {
        union() {
            // Lid plate section
            translate([-RTC_PLATE_W / 2, -RTC_PLATE_L / 2, 0])
                cube([RTC_PLATE_W, RTC_PLATE_L, D_LID]);

            // Frame: outer 26.0 × 22.8, inner 25.1 × 21.9, 2.6 tall
            translate([0, 0, D_LID - 0.01])
                linear_extrude(height = (RTC_FRAME_Z1 - RTC_FRAME_Z0) + 0.01)
                    difference() {
                        rrect(RTC_FRAME_W, RTC_FRAME_H, 1.0);
                        rrect(RTC_FRAME_IN_W, RTC_FRAME_IN_H, 0.8);
                    }

            // Four corner clips, flipped into print orientation. Real Z
            // 15.9–16.55 maps to 5.05–5.70 above the plate top at 3.2.
            for (x = [RTC_X0 - 0.3, RTC_X1 - 2.0])
                for (y = [RTC_Y0 - 0.3, RTC_Y1 - 2.0])
                    translate([x, y, 0]) {
                        // Convert real body X/Y to the coupon centre
                        translate([-(RTC_X0 + RTC_X1) / 2,
                                   -(RTC_Y0 + RTC_Y1) / 2, 0])
                            boxv(0, 0, D_LID + 1.85,
                                 2.3, 2.3, D_LID + 2.50);
                    }
        }
    }
}

// -----------------------------------------------------------------------------
// Print plates
// -----------------------------------------------------------------------------
module coupon_plate() {
    translate([-25, 25, 0]) coupon_oled();
    translate([25, 25, 0]) coupon_camera();
    translate([58, 20, 0]) coupon_usbsd();
}

module coupon_power_plate() {
    translate([-25, 0, 0]) coupon_battery();
    translate([30, 0, 0]) coupon_rtc();
}

// -----------------------------------------------------------------------------
// Export switch
// -----------------------------------------------------------------------------
if (part == "oled") {
    coupon_oled();
} else if (part == "camera") {
    coupon_camera();
} else if (part == "usbsd") {
    coupon_usbsd();
} else if (part == "battery") {
    coupon_battery();
} else if (part == "rtc") {
    coupon_rtc();
} else if (part == "plate") {
    coupon_plate();
} else if (part == "power_plate") {
    coupon_power_plate();
} else if (part == "none") {
    echo(str("OLED pocket=", OLED_POCKET_W, "x", OLED_POCKET_H,
             " window=", CASE_WIN_W, "x", CASE_WIN_H,
             " camera bore=", CAM_BORE,
             " cell bay=", CELL_BAY_X1 - CELL_BAY_X0, "x",
             CELL_BAY_Y1 - CELL_BAY_Y0,
             " rtc frame=", RTC_FRAME_W, "x", RTC_FRAME_H));
} else {
    echo(str("Unknown part: ", part));
}

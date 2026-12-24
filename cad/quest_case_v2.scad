// =============================================================================
// Quest Camera — fresh case concept (v2)
//
// A compact bone / ink / copper enclosure for:
//   • Seeed XIAO ESP32-S3 Sense + expansion board (camera on the front)
//   • 0.96" SSD1306 OLED (front window, upper-left)
//   • EEMB LP603449-PCM protected LiPo (right bay)
//   • PCF8523 RTC breakout (front of the cell, on the lid)
//   • 6 mm tactile shutter (top-right)
//   • 37.21 x 8 mm flex antenna (inside the top-left back)
//
// Datum: X centred, Y = 0 at the bottom, Z = 0 at the back.
// Front is +Z, top is +Y, left is -X.  The back sits on the print bed.
//
// Parts are all printed without supports:
//   body  — open-front tray, back on the bed
//   lid   — inside face on the bed, nose pointing up
//
// This file is a fresh pass; it does not depend on the earlier case model.
// =============================================================================

part = "render";          // render | body | lid | accent | ...
show_components = true;
$fn = 32;

// -----------------------------------------------------------------------------
// Envelope
// -----------------------------------------------------------------------------
W        = 72.0;          // outside width
H        = 72.0;          // outside height
D_BODY   = 18.4;          // tray depth (back at Z=0)
D_LID    = 3.2;           // front plate
D_TOTAL  = D_BODY + D_LID;

WALL     = 1.8;
BACK_T   = 2.2;
RP       = 7.0;           // plan-view corner radius
RE       = 2.6;           // front/back edge radius
INNER_W  = W - 2 * WALL;  // 68.4
INNER_H  = H - 2 * WALL;  // 68.4
INNER_R  = RP - WALL;     // 5.2

// Left column (camera / OLED / XIAO) and right column (cell / RTC)
LEFT_X0  = -INNER_W / 2;          // -34.2
LEFT_X1  = -6.2;
RIGHT_X0 = -1.4;
RIGHT_X1 =  INNER_W / 2;          // 34.2

// OLED
OLED_CX  = -20.2;
OLED_CY  = 52.85;
OLED_W   = 27.37;
OLED_H   = 27.71;
WIN_W    = 23.12;
WIN_H    = 12.14;

// Camera / stack
STACK_X0 = -33.7;
STACK_X1 = -15.8;
STACK_Y0 = 9.0;
STACK_Y1 = 31.0;
STACK_Z0 = 3.0;
STACK_Z1 = 10.48;
CAM_CX   = -19.75;
CAM_CY   = 23.0;
CAM_CZ   = 15.50;          // back of camera module
CAM_D    = 5.57;
CAM_S    = 8.07;

// Cell
CELL_X0  = -0.8;
CELL_X1  = 33.7;
CELL_Y0  = 4.2;
CELL_Y1  = 55.2;
CELL_Z0  = 3.0;
CELL_Z1  = 9.3;

// RTC
RTC_X0   = 5.0;
RTC_X1   = 29.97;
RTC_Y0   = 22.0;
RTC_Y1   = 43.7;
RTC_Z0   = 13.23;          // back of the tallest part
RTC_Z1   = 18.40;

// Shutter
SH_X     = 16.0;
SH_Z     = 13.0;

// Surface plates
VIS_X0   = -33.0;
VIS_X1   =  -2.0;
VIS_Y0   =   6.0;
VIS_Y1   =  68.0;
VIS_T    =   0.8;
GRIP_X0  =   6.0;
GRIP_X1  =  32.0;
GRIP_Y0  =  10.0;
GRIP_Y1  =  60.0;
GRIP_T   =   0.8;

// Antenna
ANT_X0   = -33.8;
ANT_X1   = 3.4;
ANT_Y0   = 57.0;
ANT_Y1   = 65.0;
ANT_Z    = 2.2;

// -----------------------------------------------------------------------------
// Helpers
// -----------------------------------------------------------------------------
module rrect(w, h, r = 5) {
    offset(r = r) square([w - 2 * r, h - 2 * r], center = true);
}

module boxv(x0, y0, z0, x1, y1, z1) {
    translate([x0, y0, z0]) cube([x1 - x0, y1 - y0, z1 - z0]);
}

// The case is split at Z = D_BODY.  Each half is a direct rounded-rect
// extrusion with a chamfer on its exposed face; the mating faces stay flat.
// This avoids a large hull/intersection, which older OpenSCAD WASM builds
// can drop, and gives a clean print seam.
module body_shell() {
    hull() {
        translate([0, H / 2, 0]) linear_extrude(height = 0.01)
            rrect(W - 2 * RE, H - 2 * RE, RP - RE);
        translate([0, H / 2, RE]) linear_extrude(height = 0.01)
            rrect(W, H, RP);
    }
    translate([0, H / 2, RE]) linear_extrude(height = D_BODY - RE)
        rrect(W, H, RP);
}

module lid_shell() {
    translate([0, H / 2, D_BODY]) linear_extrude(height = D_TOTAL - D_BODY - RE)
        rrect(W, H, RP);
    hull() {
        translate([0, H / 2, D_TOTAL - RE]) linear_extrude(height = 0.01)
            rrect(W, H, RP);
        translate([0, H / 2, D_TOTAL - 0.01]) linear_extrude(height = 0.01)
            rrect(W - 2 * RE, H - 2 * RE, RP - RE);
    }
}

module cyl_y(x, y, z, h, d) {
    translate([x, y, z]) rotate([-90, 0, 0]) cylinder(h = h, d = d, $fn = 32);
}

module cyl_z(x, y, z, h, d) {
    translate([x, y, z]) cylinder(h = h, d = d, $fn = 32);
}

// A shallow 2D aperture mark, used on the front and back.
module aperture2d(d = 10, ring = 1.5, slot_w = 0.9) {
    difference() {
        circle(d = d, $fn = 64);
        circle(d = d - 2 * ring, $fn = 64);
        for (a = [0:60:300])
            rotate(a) translate([0, d * 0.24, 0])
                square([d * 0.55, slot_w], center = true);
    }
}

// -----------------------------------------------------------------------------
// Body
// -----------------------------------------------------------------------------
module body_cuts() {
    // Cavity
    translate([0, H / 2, BACK_T])
        linear_extrude(height = D_BODY - BACK_T + 1)
            rrect(INNER_W, INNER_H, INNER_R);

    // microSD — bottom wall, under the left stack
    boxv(-34.0, -1, 6.0, -21.4, 1.0, 10.0);       // outside funnel
    boxv(-33.5, -1, 6.5, -22.0, 2.3, 9.56);       // through slot
    boxv(-34.0, -1, 7.2, -33.0, 0.9, 8.8);        // fingernail notch

    // USB-C — left wall, low
    boxv(-W / 2 - 1, 25.0, 2.2, -W / 2 + 1.0, 36.0, 6.65);
    boxv(-W / 2 - 1, 25.98, 2.8, -W / 2 + WALL + 1, 35.03, 6.05);

    // Shutter stem
    translate([SH_X, H - 0.9, SH_Z]) rotate([-90, 0, 0])
        cylinder(h = 3.2, d = 4.8, $fn = 32);

    // Rubber-foot recesses
    for (x = [-27, 27])
        for (y = [10, 62])
            translate([x, y, -0.01]) cylinder(h = 0.45, d = 6.4, $fn = 32);


    // Snap dimples in the inner walls
    boxv(-INNER_W / 2 - 0.1, 16.0, 17.0, -INNER_W / 2 + 0.5, 20.0, 17.8);
    boxv(INNER_W / 2 - 0.5, 34.0, 17.0, INNER_W / 2 + 0.1, 38.0, 17.8);
    boxv(-4.0, INNER_H + WALL - 0.5, 17.0, 4.0, INNER_H + WALL + 0.1, 17.8);
    boxv(-4.0, BACK_T - 0.1, 17.0, 4.0, BACK_T + 0.5, 17.8);

    // Finger pry notch at the seam
    boxv(-3.0, -0.1, 17.55, 5.0, 1.3, 18.45);
}

module battery_curb() {
    translate([0, 0, BACK_T]) linear_extrude(height = 0.9)
        difference() {
            translate([17.0, 29.6]) rrect(36.4, 53.4, 2.0);
            translate([16.95, 29.6]) rrect(35.4, 52.0, 1.5);
        }
    // finger gap at the top
    // (cut is done by the later subtractive pass in body())
}

module body_add() {
    // Battery curb, with a finger gap
    difference() {
        battery_curb();
        boxv(8.0, 52.4, BACK_T - 0.1, 24.0, 57.0, BACK_T + 1.2);
    }

    // Stack standoffs
    for (x = [-32.5, -17.0])
        for (y = [9.0, 27.0])
            translate([x, y, BACK_T]) cylinder(h = 0.8, d = 2.6, $fn = 24);

    // Service-channel rib, with a wire notch near the top
    difference() {
        boxv(-2.2, 3.0, BACK_T, -1.0, 57.0, 5.2);
        boxv(-2.7, 47.0, BACK_T - 0.1, -0.5, 56.0, 7.4);
        boxv(-2.7, 18.0, BACK_T - 0.1, -0.5, 24.0, 7.4);
    }

    // Cable clips in the service channel
    for (y = [12, 30, 48]) {
        boxv(-5.6, y - 2.2, BACK_T, -4.4, y - 1.0, BACK_T + 2.4);
        boxv(-5.6, y + 1.0, BACK_T, -4.4, y + 2.2, BACK_T + 2.4);
    }

    // Shutter plinth
    translate([SH_X, 71.9, SH_Z]) difference() {
        hull()
            for (x = [-5.0, 5.0])
                for (z = [-3.0, 3.0])
                    translate([x, 0, z]) rotate([-90, 0, 0])
                        cylinder(h = 0.6, d = 4.0, $fn = 24);
        translate([0, -0.1, 0]) rotate([-90, 0, 0])
            cylinder(h = 0.8, d = 4.8, $fn = 32);
    }

    // Shutter cradle
    boxv(11.3, 65.3, SH_Z - 3.1, 12.5, H - WALL, SH_Z - 1.7);
    boxv(19.5, 65.3, SH_Z - 3.1, 20.7, H - WALL, SH_Z - 1.7);
    boxv(12.9, 65.3, SH_Z - 4.3, 19.1, H - WALL, SH_Z - 3.1);

    // Antenna rails
    boxv(ANT_X0 - 0.4, ANT_Y0 - 0.5, ANT_Z - 0.1, ANT_X1 + 0.4, ANT_Y0 + 0.4, ANT_Z + 1.2);
    boxv(ANT_X0 - 0.4, ANT_Y1 - 0.4, ANT_Z - 0.1, ANT_X1 + 0.4, ANT_Y1 + 0.5, ANT_Z + 1.2);

}

module body() {
    difference() {
        body_shell();
        body_cuts();
    }
    body_add();
}

// -----------------------------------------------------------------------------
// Lid
// -----------------------------------------------------------------------------
module lid_add() {
    // Camera tower on the inside
    boxv(CAM_CX - 6.5, CAM_CY - 6.5, 14.6, CAM_CX + 6.5, CAM_CY + 6.5, D_BODY);

    // RTC retaining frame
    translate([0, 0, 15.8]) linear_extrude(height = D_BODY - 15.8)
        difference() {
            translate([(RTC_X0 + RTC_X1) / 2, (RTC_Y0 + RTC_Y1) / 2])
                rrect(26.0, 22.8, 1.0);
            translate([(RTC_X0 + RTC_X1) / 2, (RTC_Y0 + RTC_Y1) / 2])
                rrect(25.1, 21.9, 0.8);
        }
    // RTC corner clips
    for (x = [RTC_X0 + 0.2, RTC_X1 - 2.0])
        for (y = [RTC_Y0 + 0.2, RTC_Y1 - 2.0])
            boxv(x, y, 16.3, x + 1.8, y + 1.8, 17.1);

    // OLED retaining clips
    for (x = [OLED_CX - OLED_W / 2 + 0.2, OLED_CX + OLED_W / 2 - 2.2])
        for (y = [OLED_CY - OLED_H / 2 + 0.2, OLED_CY + OLED_H / 2 - 2.2])
            boxv(x, y, 17.5, x + 2.0, y + 2.0, D_BODY);

    // Lid alignment tabs (snap into the body dimples)
    boxv(-INNER_W / 2 + 0.2, 12.0, 16.4, -INNER_W / 2 + 1.4, 24.0, D_BODY);
    boxv(INNER_W / 2 - 1.4, 30.0, 16.4, INNER_W / 2 - 0.2, 42.0, D_BODY);
    boxv(-6.0, INNER_H - 0.0, 16.4, 6.0, INNER_H + 1.2, D_BODY);
    boxv(-6.0, BACK_T, 16.4, 6.0, BACK_T + 1.2, D_BODY);

    // Snap bumps
    translate([-INNER_W / 2 + 1.4, 18.0, 17.4]) sphere(d = 1.2, $fn = 16);
    translate([ INNER_W / 2 - 1.4, 36.0, 17.4]) sphere(d = 1.2, $fn = 16);
    translate([0.0, INNER_H + 1.2, 17.4]) sphere(d = 1.2, $fn = 16);
    translate([0.0, BACK_T, 17.4]) sphere(d = 1.2, $fn = 16);
}

module nose() {
    translate([CAM_CX, CAM_CY, 0]) difference() {
        union() {
            translate([0, 0, 21.35]) cylinder(h = 0.85, d1 = 18.7, d2 = 17.9, $fn = 64);
            translate([0, 0, 22.2]) cylinder(h = 1.4, d = 17.9, $fn = 64);
            translate([0, 0, 23.4]) cylinder(h = 0.45, d1 = 17.9, d2 = 17.1, $fn = 64);
        }
        translate([0, 0, 21.0]) cylinder(h = 4.2, d = 8.4, $fn = 64);
        translate([0, 0, 23.15]) cylinder(h = 1.0, d1 = 8.4, d2 = 7.6, $fn = 64);
        // eight shallow flutes
        for (a = [0:45:315])
            rotate([0, 0, a]) translate([8.55, 0, 22.15])
                cylinder(h = 1.15, d = 0.9, $fn = 12);
    }
}

module lid_cuts() {
    // OLED pocket (leaves a 1.0 mm front rim)
    translate([OLED_CX, OLED_CY, D_BODY]) linear_extrude(height = 2.2)
        rrect(27.8, 28.1, 0.8);

    // OLED window through the rim
    translate([OLED_CX, OLED_CY, 20.55]) linear_extrude(height = 1.3)
        rrect(WIN_W, WIN_H, 0.8);

    // Decorative bezel recess
    translate([OLED_CX, OLED_CY, 21.15]) linear_extrude(height = 0.6)
        rrect(WIN_W + 3.0, WIN_H + 3.0, 1.6);

    // Camera bore — through the lid and the camera tower
    translate([CAM_CX - 4.15, CAM_CY - 4.15, 14.5])
        cube([8.3, 8.3, D_TOTAL - 14.4]);


}

module lid() {
    difference() {
        union() {
            lid_shell();
            lid_add();
        }
        lid_cuts();
    }
    nose();
}

// -----------------------------------------------------------------------------
// Surface plates
// -----------------------------------------------------------------------------
module visor() {
    translate([0, 0, D_TOTAL]) difference() {
        union() {
            translate([(VIS_X0 + VIS_X1) / 2, (VIS_Y0 + VIS_Y1) / 2, 0])
                linear_extrude(height = VIS_T - 0.25)
                    rrect(VIS_X1 - VIS_X0, VIS_Y1 - VIS_Y0, 6.0);
            translate([(VIS_X0 + VIS_X1) / 2, (VIS_Y0 + VIS_Y1) / 2, VIS_T - 0.25])
                linear_extrude(height = 0.25)
                    rrect(VIS_X1 - VIS_X0 - 0.6, VIS_Y1 - VIS_Y0 - 0.6, 5.7);
        }
        // reveal the OLED bezel
        translate([OLED_CX, OLED_CY, -0.1]) linear_extrude(height = VIS_T + 0.2)
            rrect(WIN_W + 3.8, WIN_H + 3.8, 2.0);
        // clear the lens nose
        translate([CAM_CX, CAM_CY, -0.1]) cylinder(h = VIS_T + 0.2, d = 19.8, $fn = 64);
    }
}

module grip() {
    translate([0, 0, D_TOTAL]) difference() {
        union() {
            translate([(GRIP_X0 + GRIP_X1) / 2, (GRIP_Y0 + GRIP_Y1) / 2, 0])
                linear_extrude(height = GRIP_T - 0.25)
                    rrect(GRIP_X1 - GRIP_X0, GRIP_Y1 - GRIP_Y0, 5.0);
            translate([(GRIP_X0 + GRIP_X1) / 2, (GRIP_Y0 + GRIP_Y1) / 2, GRIP_T - 0.25])
                linear_extrude(height = 0.25)
                    rrect(GRIP_X1 - GRIP_X0 - 0.6, GRIP_Y1 - GRIP_Y0 - 0.6, 4.7);
        }
        // horizontal grip grooves
        for (y = [13:4.5:57])
            translate([GRIP_X0 + 0.6, y, GRIP_T - 0.55]) cube([GRIP_X1 - GRIP_X0 - 1.2, 1.8, 0.7]);
    }
}

// -----------------------------------------------------------------------------
// Rear panel
// -----------------------------------------------------------------------------
module back_panel() {
    translate([0, 0, -0.60]) difference() {
        translate([0, 36, 0]) linear_extrude(height = 0.60)
            rrect(50, 50, 8.0);
        // fine horizontal grooves
        for (y = [14:4:58])
            translate([-23, y, -0.01]) cube([46, 1.2, 0.28]);
    }
}

module back_badge() {
    translate([0, 36, -0.72]) difference() {
        cylinder(h = 0.12, d = 18.5, $fn = 64);
        translate([0, 0, -0.1]) cylinder(h = 0.4, d = 15.2, $fn = 64);
    }
}

// -----------------------------------------------------------------------------
// Copper accent pieces
// -----------------------------------------------------------------------------
module accent() {
    // OLED bezel inlay
    translate([OLED_CX, OLED_CY, 21.15]) linear_extrude(height = 0.4)
        difference() {
            rrect(WIN_W + 2.6, WIN_H + 2.6, 1.5);
            rrect(WIN_W + 0.5, WIN_H + 0.5, 1.1);
        }
    // Copper ring around the lens front
    translate([CAM_CX, CAM_CY, 24.22]) difference() {
        cylinder(h = 0.35, d = 12.4, $fn = 64);
        translate([0, 0, -1]) cylinder(h = 2, d = 8.3, $fn = 64);
    }
}

module accent_top() {
    translate([SH_X, 72.42, SH_Z]) rotate([-90, 0, 0]) difference() {
        cylinder(h = 0.5, d = 13.4, $fn = 48);
        translate([0, 0, -0.1]) cylinder(h = 0.8, d = 11.5, $fn = 48);
    }
}

// -----------------------------------------------------------------------------
// PCB stack
// -----------------------------------------------------------------------------
module stack_pcb() {
    // XIAO board
    boxv(-33.6, 9.1, 3.0, -16.1, 30.1, 4.6);
    // B2B connector
    boxv(-28.6, 19.0, 4.6, -20.1, 22.0, 7.2);
    // Sense board
    boxv(-33.4, 9.4, 7.2, -16.4, 29.9, 8.8);
    // Camera connector
    boxv(-27.8, 22.0, 8.8, -21.8, 26.0, 9.5);
    // microSD socket body
    boxv(-33.5, 8.8, 6.9, -21.6, 11.8, 9.7);
    // Reset / boot buttons
    boxv(-31.0, 29.6, 8.8, -29.8, 30.2, 9.5);
    boxv(-26.8, 29.6, 8.8, -25.6, 30.2, 9.5);
    // Battery pads (visible from the back)
    boxv(-22.8, 10.2, 2.85, -20.2, 12.2, 3.05);
    boxv(-19.8, 10.2, 2.85, -17.2, 12.2, 3.05);
}

module stack_metal() {
    difference() {
        union() {
            // USB-C shell on the left edge
            boxv(-36.0, 25.98, 2.85, -33.4, 35.03, 6.05);
    // Header pins, 7 per side
    for (y = [12.0:2.54:27.4]) {
        translate([-33.0, y, 4.6]) cylinder(h = 1.0, d = 0.65, $fn = 12);
        translate([-16.8, y, 4.6]) cylinder(h = 1.0, d = 0.65, $fn = 12);
    }
            // Camera flex connector latch
            boxv(-27.6, 22.2, 9.5, -22.0, 25.8, 9.8);
        }
        // open the USB-C slot so the dark tongue is visible
        boxv(-35.4, 26.8, 3.4, -33.8, 34.2, 5.5);
    }
}

module sd_card() {
    // Visible card edge in the bottom opening
    boxv(-33.4, 0.4, 7.0, -22.3, 7.4, 9.5);
    // contact strip on the exposed end
    boxv(-32.7, 0.25, 7.2, -23.0, 0.45, 9.3);
}

module usb_inner() {
    // dark tongue inside the USB-C shell
    boxv(-35.0, 27.0, 3.55, -34.35, 34.0, 5.35);
}

module camera_module() {
    // Module body
    boxv(CAM_CX - CAM_S / 2, CAM_CY - CAM_S / 2, CAM_CZ,
         CAM_CX + CAM_S / 2, CAM_CY + CAM_S / 2, CAM_CZ + CAM_D);
    // Lens barrel
    translate([CAM_CX, CAM_CY, 21.0]) cylinder(h = 1.2, d = 7.1, $fn = 48);
}

module lens_glass() {
    translate([CAM_CX, CAM_CY, 23.38]) cylinder(h = 0.20, d = 7.6, $fn = 48);
}

module lens_barrel() {
    translate([CAM_CX, CAM_CY, 0]) difference() {
        union() {
            translate([0, 0, 21.70]) cylinder(h = 0.95, d = 20.25, $fn = 64);
            translate([0, 0, 22.65]) cylinder(h = 1.45, d = 19.35, $fn = 64);
            translate([0, 0, 24.10]) cylinder(h = 0.35, d1 = 19.35, d2 = 18.45, $fn = 64);
        }
        translate([0, 0, 21.60]) cylinder(h = 2.9, d = 8.5, $fn = 64);
        for (a = [0:30:330])
            rotate([0, 0, a]) translate([9.6, 0, 22.65])
                cylinder(h = 1.35, d = 1.0, $fn = 12);
    }
}

module oled_pcb() {
    // PCB
    boxv(OLED_CX - OLED_W / 2, OLED_CY - OLED_H / 2, 19.0,
         OLED_CX + OLED_W / 2, OLED_CY + OLED_H / 2, 20.6);
    // Back stiffener / pin block
    boxv(OLED_CX - 13.5, OLED_CY - 13.5, 18.2,
         OLED_CX + 13.5, OLED_CY + 13.5, 19.0);
    // Four pins
    for (i = [0:3])
        translate([OLED_CX - 3.81 + i * 2.54, OLED_CY - OLED_H / 2 + 1.3, 15.4])
            cylinder(h = 3.0, d = 0.6, $fn = 12);
}

module oled_glass() {
    translate([OLED_CX, OLED_CY, 20.6]) linear_extrude(height = 0.4)
        rrect(WIN_W + 0.3, WIN_H + 0.3, 0.5);
}

module battery() {
    // Pouch cell (rounded)
    hull() {
        for (x = [CELL_X0 + 1.5, CELL_X1 - 1.5])
            for (y = [CELL_Y0 + 1.5, CELL_Y1 - 1.5])
                translate([x, y, CELL_Z0]) cylinder(h = CELL_Z1 - CELL_Z0, d = 3.0, $fn = 24);
    }
    // Protection board at the top edge
    boxv(CELL_X0 + 2.0, CELL_Y1 - 4.0, CELL_Z0 - 0.2, CELL_X0 + 12.0, CELL_Y1 - 1.2, CELL_Z1 + 0.2);
}

module battery_label() {
    translate([17.0, 29.0, CELL_Z1 + 0.03]) linear_extrude(height = 0.12)
        rrect(20.0, 13.0, 1.2);
}

module rtc_pcb() {
    // PCB, against the lid
    boxv(RTC_X0, RTC_Y0, 16.8, RTC_X1, RTC_Y1, 18.4);
    // Main IC
    boxv(8.5, 29.0, 15.5, 13.5, 34.0, 16.8);
    // Crystal
    boxv(15.5, 31.0, 15.9, 18.5, 33.0, 16.8);
    // Passives
    boxv(21.0, 26.0, 16.3, 24.0, 28.0, 16.8);
    boxv(21.0, 38.0, 16.3, 24.0, 40.0, 16.8);
    // Header pins
    for (y = [24.0:2.54:39.2]) {
        translate([RTC_X0 + 1.0, y, 12.0]) cylinder(h = 3.4, d = 0.6, $fn = 12);
        translate([RTC_X0 + 3.0, y, 12.0]) cylinder(h = 3.4, d = 0.6, $fn = 12);
    }
}

module rtc_metal() {
    for (y = [24.0:2.54:39.2]) {
        translate([RTC_X0 + 1.0, y, 15.4]) cylinder(h = 1.6, d = 0.75, $fn = 12);
        translate([RTC_X0 + 3.0, y, 15.4]) cylinder(h = 1.6, d = 0.75, $fn = 12);
    }
}

module shutter_cap() {
    // Stem through the top wall
    translate([SH_X, 69.8, SH_Z]) rotate([-90, 0, 0])
        cylinder(h = 2.4, d = 4.2, $fn = 32);
    // Cap
    translate([SH_X, 72.2, SH_Z]) rotate([-90, 0, 0])
        cylinder(h = 1.5, d = 11.2, $fn = 48);
    // Cap top chamfer
    translate([SH_X, 73.45, SH_Z]) rotate([-90, 0, 0])
        cylinder(h = 0.3, d1 = 11.2, d2 = 10.2, $fn = 48);
    // Recessed grip ring
    translate([SH_X, 73.72, SH_Z]) rotate([-90, 0, 0])
        cylinder(h = 0.08, d = 7.8, $fn = 48);
}

module switch_body() {
    boxv(SH_X - 3.03, 65.9, SH_Z - 3.03, SH_X + 3.03, 70.18, SH_Z + 3.03);
    // Actuator
    translate([SH_X, 70.1, SH_Z]) rotate([-90, 0, 0])
        cylinder(h = 0.9, d = 3.8, $fn = 24);
}

module switch_legs() {
    for (x = [SH_X - 2.7, SH_X + 2.7])
        for (z = [SH_Z - 2.7, SH_Z + 2.7])
            boxv(x - 0.25, 62.8, z - 0.25, x + 0.25, 65.9, z + 0.25);
}

module antenna() {
    translate([ANT_X0, ANT_Y0, ANT_Z + 0.05]) cube([ANT_X1 - ANT_X0, ANT_Y1 - ANT_Y0, 0.55]);
}

module antenna_trace() {
    translate([ANT_X0 + 1.5, ANT_Y0 + 1.4, ANT_Z + 0.60])
        difference() {
            cube([ANT_X1 - ANT_X0 - 3.0, 5.2, 0.22]);
            for (i = [0:6])
                translate([3.0 + i * 4.4, (i % 2 == 0 ? 0.8 : 2.6), -0.1])
                    cube([0.55, 2.2, 0.5]);
        }
}

module feet() {
    for (x = [-27, 27])
        for (y = [10, 62])
            translate([x, y, -0.75]) cylinder(h = 0.90, d1 = 5.0, d2 = 5.4, $fn = 32);
}

// -----------------------------------------------------------------------------
// Wiring (drawn as simple, printable-adjacent geometry for the renders)
// -----------------------------------------------------------------------------
module ribbon(points, width = 4.0, thickness = 0.35) {
    for (i = [0:len(points) - 2])
        hull() {
            translate(points[i]) cube([width, thickness, thickness], center = true);
            translate(points[i + 1]) cube([width, thickness, thickness], center = true);
        }
}

module wire(points, d = 1.0) {
    for (i = [0:len(points) - 2])
        hull() {
            translate(points[i]) sphere(d = d, $fn = 16);
            translate(points[i + 1]) sphere(d = d, $fn = 16);
        }
}

module flex_cable() {
    ribbon([[-25.0, 26.0, 9.6],
            [-25.0, 27.2, 10.2],
            [-21.8, 27.2, 13.2],
            [CAM_CX, 25.4, 15.4]], 6.2, 0.35);
}

module i2c_ribbon() {
    ribbon([[-24.0, 38.6, 18.0],
            [-28.0, 35.0, 15.0],
            [-30.5, 30.0, 12.0],
            [-16.0, 28.8, 9.6]], 4.2, 0.35);
    ribbon([[6.5, 30.0, 16.6],
            [2.0, 32.0, 13.5],
            [-6.0, 27.0, 10.2],
            [-16.0, 24.0, 9.6]], 4.2, 0.35);
}

module battery_wires() {
    wire([[-0.6, 54.0, 9.4], [-4.8, 50.0, 8.0], [-4.8, 12.0, 5.0],
          [-8.0, 9.4, 4.2], [-17.2, 9.0, 3.9]], 1.0);
    wire([[1.2, 54.0, 9.4], [-3.6, 50.0, 7.6], [-3.6, 13.0, 4.6],
          [-6.0, 10.4, 3.9], [-17.2, 10.4, 3.9]], 1.0);
}

module shutter_wire() {
    wire([[SH_X, 65.8, SH_Z - 2.8], [SH_X, 58.0, 4.0],
          [4.0, 57.0, 3.6], [-3.0, 50.0, 3.6],
          [-3.0, 24.0, 4.0], [-16.0, 22.0, 4.2]], 1.1);
}

// -----------------------------------------------------------------------------
// Assembly
// -----------------------------------------------------------------------------
module components() {
    if (show_components) {
        stack_pcb();
        stack_metal();
        sd_card();
        usb_inner();
        camera_module();
        lens_barrel();
        lens_glass();
        oled_pcb();
        oled_glass();
        battery();
        battery_label();
        rtc_pcb();
        rtc_metal();
        shutter_cap();
        switch_body();
        switch_legs();
        antenna();
        antenna_trace();
        feet();
        flex_cable();
        i2c_ribbon();
        battery_wires();
        shutter_wire();
    }
}

module assembly() {
    body();
    lid();
    visor();
    grip();
    back_panel();
    back_badge();
    accent();
    accent_top();
    components();
}

if (part == "render") {
    assembly();
} else if (part == "body") {
    body();
} else if (part == "lid") {
    lid();
} else if (part == "accent") {
    accent();
} else if (part == "accent_top") {
    accent_top();
} else if (part == "visor") {
    visor();
} else if (part == "grip") {
    grip();
} else if (part == "back_panel") {
    back_panel();
} else if (part == "back_badge") {
    back_badge();
} else if (part == "stack") {
    stack_pcb();
} else if (part == "stack_metal") {
    stack_metal();
} else if (part == "sd_card") {
    sd_card();
} else if (part == "usb_inner") {
    usb_inner();
} else if (part == "camera") {
    camera_module();
} else if (part == "oled") {
    oled_pcb();
} else if (part == "oled_glass") {
    oled_glass();
} else if (part == "lens_glass") {
    lens_glass();
} else if (part == "lens_barrel") {
    lens_barrel();
} else if (part == "battery") {
    battery();
} else if (part == "battery_label") {
    battery_label();
} else if (part == "rtc") {
    rtc_pcb();
} else if (part == "rtc_metal") {
    rtc_metal();
} else if (part == "shutter") {
    shutter_cap();
} else if (part == "switch") {
    switch_body();
} else if (part == "switch_legs") {
    switch_legs();
} else if (part == "antenna") {
    antenna();
} else if (part == "antenna_trace") {
    antenna_trace();
} else if (part == "feet") {
    feet();
} else if (part == "flex") {
    flex_cable();
} else if (part == "ribbon") {
    i2c_ribbon();
} else if (part == "battery_wires") {
    battery_wires();
} else if (part == "shutter_wire") {
    shutter_wire();
} else if (part == "components") {
    components();
} else if (part == "none") {
    echo(str("W=", W, " H=", H, " D=", D_TOTAL, " inner=", INNER_W, "x", INNER_H));
} else {
    echo(str("Unknown part: ", part));
}

// =============================================================================
// Quest Camera — case concept (v5, skirt + screw closure)
//
// Built from Case 04 (rear-display, right-hand).  Replaces the four printed
// snap latches with an outside skirt and four M2 screws.
//
// A compact bone / ink / copper enclosure for:
//   • Seeed XIAO ESP32-S3 Sense + expansion board (camera on the front)
//   • 0.96" SSD1306 OLED (rear window above the stack, facing the photographer)
//   • EEMB LP603449-PCM protected LiPo (cell bay)
//   • PCF8523 RTC breakout (front of the cell, on the lid)
//   • 6 mm tactile shutter (top wall; photographer's right as held from the back)
//   • 37.21 x 8 x 1.48 mm flex antenna (inside the back, above the cell)
//
// Datum: X centred, Y = 0 at the bottom, Z = 0 at the back.
// Front is +Z, top is +Y, left is -X.  The back sits on the print bed.
//
// Packing in this file is authored in the v3 column sense (stack on -X), then
// `handed()` applies mirror([1,0,0]) so every exported / rendered part comes
// out right-handed: from the back, shutter and thumb grip on the right,
// OLED above the support hand on the left.
//
// v4 fit fixes vs v3:
//   • snap tabs / dimples actually interfere
//   • camera bore uses fit_gap 0.4 mm/side
//   • cell curb allows 0.6 mm/side pouch swell
//   • OLED clip lip 0.5 mm; pocket fit_gap 0.4 mm/side
//   • RTC clips sit below the PCB (no 0.3 mm bite)
//   • service channel 8 mm; antenna thickness 1.48 mm
//   • copper inlays >= 0.4 mm; front reset/boot pinholes; lid_print brim
//   • envelope widened to 76 mm to absorb swell + service width
//
// v5 closure change:
//   • snap tabs, bumps and dimples removed
//   • lid gains an outside skirt (2.2 mm deep, 1.6 mm wall) that overlaps
//     the body by 0.35 mm/side
//   • four M2 screws through the skirt into internal bosses at the seam,
//     above the cell/stack, so no electronics move
//   • the old pry notch is removed; the skirt covers the seam
//
// Print orientation:
//   body  — open-front tray, back on the bed, no supports
//   lid   — nose on the bed (`part="lid_print"`) with a 0.2 mm breakaway
//           brim around the nose; tree supports under the front-face gap
// =============================================================================

part = "render";          // render | body | lid | accent | ...
show_components = true;
$fn = 32;

// -----------------------------------------------------------------------------
// Envelope
// -----------------------------------------------------------------------------
W        = 76.0;          // outside width (was 72; +4 for swell + service)
H        = 72.0;          // outside height
D_BODY   = 18.4;          // tray depth (back at Z=0)
D_LID    = 3.2;           // front plate
D_TOTAL  = D_BODY + D_LID;

WALL     = 1.8;
BACK_T   = 2.2;
RP       = 7.0;           // plan-view corner radius
RE       = 2.6;           // front/back edge radius
INNER_W  = W - 2 * WALL;  // 72.4
INNER_H  = H - 2 * WALL;  // 68.4
INNER_R  = RP - WALL;     // 5.2

FIT_GAP  = 0.4;           // per-side FDM clearance
CELL_SWELL = 0.6;         // per-side pouch swell

// Columns (authored stack-on-X-negative; mirrored at export)
LEFT_X0  = -INNER_W / 2;          // -36.2
LEFT_X1  = -15.0;
RIGHT_X0 = -7.0;
RIGHT_X1 =  INNER_W / 2;          // 36.2
SERVICE_W = 8.0;
SERVICE_X0 = -12.65;
SERVICE_X1 = SERVICE_X0 + SERVICE_W;

// OLED — rear wall, above the stack
OLED_CX  = -21.0;
OLED_CY  = 46.5;
OLED_W   = 27.37;
OLED_H   = 27.71;
WIN_W    = 23.12;         // active area (datasheet)
WIN_H    = 12.14;
CASE_WIN_W = 23.60;       // clearance around the glass
CASE_WIN_H = 12.60;
GLASS_W    = 23.42;
GLASS_H    = 12.44;

// Rear display bay
OLED_RIM      =  1.0;
OLED_POCKET_W = OLED_W + 2 * FIT_GAP;   // 28.17
OLED_POCKET_H = OLED_H + 2 * FIT_GAP;   // 28.51
OLED_GLASS_Z0 =  0.60;
OLED_GLASS_T  =  0.40;
OLED_PCB_Z0   =  1.00;
OLED_PCB_Z1   =  2.60;
OLED_STIFF_Z0 =  2.60;
OLED_STIFF_Z1 =  3.40;
OLED_PIN_Z0   =  3.40;
OLED_PIN_Z1   =  6.40;
OLED_LIP      =  0.50;     // clip engagement past stiffener back

// Rear bezel
BEZ_W      = 29.00;
BEZ_H      = 29.60;
BEZ_Z0     = -0.80;
BEZ_Z1     =  0.00;
BEZ_WIN_W  = 23.20;
BEZ_WIN_H  = 12.20;
BEZ_STEP_W = 25.60;
BEZ_STEP_H = 14.60;
RING_Z0    = -0.75;
RING_Z1    = -0.35;        // 0.40 mm copper ring (was 0.20)

// Rear thumb grip (cell side)
BP_X0     =  1.5;
BP_X1     = 34.5;
BP_Y0     = 10.5;
BP_Y1     = 55.5;
BP_T      =  0.80;

// Camera / stack (caliper box, stack_x along Y in req → 22 tall here)
STACK_X0 = -35.7;
STACK_X1 = -17.8;
STACK_Y0 = 9.0;
STACK_Y1 = 31.0;
STACK_Z0 = 3.0;
STACK_Z1 = 10.48;
CAM_CX   = -21.75;
CAM_CY   = 23.0;
CAM_CZ   = 15.50;
CAM_D    = 5.57;
CAM_S    = 8.07;
CAM_BORE = CAM_S + 2 * FIT_GAP;   // 8.87

// Cell (datasheet body; curb uses CELL_SWELL)
CELL_X0  = 2.1;          // was 1.1; +1 X (curb / bay / mock)
CELL_X1  = 36.6;          // was 35.6; +1 X
CELL_Y0  = 4.0;
CELL_Y1  = 55.0;
CELL_Z0  = 3.0;
CELL_Z1  = 9.3;
CELL_BAY_X0 = CELL_X0 - CELL_SWELL;   // 1.5
CELL_BAY_X1 = CELL_X1 + CELL_SWELL;   // 37.2
CELL_BAY_Y0 = CELL_Y0 - CELL_SWELL;   // 3.4
CELL_BAY_Y1 = CELL_Y1 + CELL_SWELL;   // 55.6

// RTC
RTC_X0   = 5.3;
RTC_X1   = 30.27;
RTC_Y0   = 22.0;
RTC_Y1   = 43.7;
RTC_Z0   = 13.23;
RTC_Z1   = 18.40;
RTC_BOARD_Z0 = 16.8;      // PCB against the lid
RTC_CLIP_Z1  = 16.55;     // clips below the board (was 17.1, bitten 0.3)

// Shutter (cell-side top; becomes photographer-right after mirror)
SH_X     = 18.35;
SH_Z     = 13.0;

// Surface plates
VIS_X0   = -34.5;
VIS_X1   =  -4.0;
VIS_Y0   =   6.0;
VIS_Y1   =  68.0;
VIS_T    =   0.8;
GRIP_X0  =   4.5;
GRIP_X1  =  34.0;
GRIP_Y0  =  10.0;
GRIP_Y1  =  60.0;
GRIP_T   =   0.8;

// Antenna — full caliper thickness, above the cell
ANT_L    = 37.21;
ANT_Y    = 8.0;
ANT_Z_T  = 1.48;          // caliper thickness (v3 mock was 0.55)
ANT_X0   = -1.51;
ANT_X1   = ANT_X0 + ANT_L;
ANT_Y0   = 59.0;
ANT_Y1   = ANT_Y0 + ANT_Y;
ANT_Z0   = 2.25;
ANT_Z1   = ANT_Z0 + ANT_Z_T;

// Feet
FOOT_X   = 28.5;
FOOT_Y0  = 6.5;
FOOT_Y1  = 66.0;

// Reset / boot pinholes through the front lid over the stack buttons
BOOT_D   = 2.5;
BOOT_SEP = 7.0;
BOOT_Y   = 29.9;
BOOT_Z   = D_TOTAL;       // through the front plate
BOOT_X0  = -30.4;
BOOT_X1  = BOOT_X0 + BOOT_SEP;

// Copper inlay minimum thickness
COPPER_T = 0.40;

// -----------------------------------------------------------------------------
// v5 closure — skirt + M2 screws
// -----------------------------------------------------------------------------
SKIRT_T        = 1.6;     // skirt wall thickness
SKIRT_GAP      = 0.35;    // per-side clearance over the body
SKIRT_H        = 2.2;     // skirt depth below the seam
SKIRT_OVERLAP  = 1.2;     // flange overlap onto the lid plate
SKIRT_FLANGE_T = 1.0;     // flange thickness, inside the lid plate

SCREW_Y        = [20.0, 50.0];   // two per side
SCREW_Z        = 16.6;
SCREW_CLEAR_D  = 2.2;
SCREW_PILOT_D  = 1.6;
SCREW_BOSS_L   = 3.5;     // inward from the cavity face
SCREW_BOSS_W   = 5.0;     // along Y
SCREW_BOSS_Z0  = 15.4;
SCREW_BOSS_Z1  = 18.4;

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
    // Six radial slots cut into the annulus, leaving a thin outer rim so the
    // badge stays one printable piece.
    R = d / 2;
    slot_l = ring * 0.72;
    slot_r = R - ring * 0.34 - slot_l / 2;
    difference() {
        circle(d = d, $fn = 64);
        circle(d = d - 2 * ring, $fn = 64);
        for (a = [0:60:300])
            rotate(a) translate([slot_r, 0, 0])
                square([slot_l, slot_w], center = true);
    }
}


// Mirror for the right-hand product.  Packing above is stack-on-X-negative
// (v3 sense); every exported solid runs through handed() so the printed
// camera is shutter-on-photographer-right.
module handed() {
    mirror([1, 0, 0]) children();
}

// -----------------------------------------------------------------------------
// Body
// -----------------------------------------------------------------------------
module body_cuts() {
    // Cavity
    translate([0, H / 2, BACK_T])
        linear_extrude(height = D_BODY - BACK_T + 1)
            rrect(INNER_W, INNER_H, INNER_R);

    // microSD — bottom wall, under the stack (shifted with STACK_X*)
    boxv(STACK_X0 - 0.3, -1, 6.0, STACK_X0 + 12.3, 1.0, 10.0);
    boxv(STACK_X0 + 0.2, -1, 6.5, STACK_X0 + 11.7, 2.3, 9.56);
    boxv(STACK_X0 - 0.3, -1, 7.2, STACK_X0 + 0.7, 0.9, 8.8);

    // USB-C — stack-side wall, low (size matches calipers)
    boxv(-W / 2 - 1, 25.0, 2.2, -W / 2 + 1.0, 36.0, 6.65);
    boxv(-W / 2 - 1, 25.98, 2.8, -W / 2 + WALL + 1, 35.03, 6.05);

    // Shutter stem
    translate([SH_X, H - 0.9, SH_Z]) rotate([-90, 0, 0])
        cylinder(h = 3.2, d = 4.8, $fn = 32);

    // Rubber-foot recesses
    for (x = [-FOOT_X, FOOT_X])
        for (y = [FOOT_Y0, FOOT_Y1])
            translate([x, y, -0.01]) cylinder(h = 0.45, d = 6.4, $fn = 32);

    // Rear display window + module pocket
    translate([OLED_CX, OLED_CY, -1.0])
        linear_extrude(height = OLED_RIM + 1.01)
            rrect(CASE_WIN_W, CASE_WIN_H, 0.8);
    translate([OLED_CX, OLED_CY, OLED_RIM])
        linear_extrude(height = BACK_T - OLED_RIM + 0.01)
            rrect(OLED_POCKET_W, OLED_POCKET_H, 0.8);

    // v5 screw clearance holes through the side walls.  The skirt covers
    // the heads; the internal bosses carry the thread.
    for (sx = [-1, 1])
        for (y = SCREW_Y)
            translate([sx * W / 2, y, SCREW_Z])
                rotate([0, sx > 0 ? -90 : 90, 0])
                    cylinder(h = WALL + 0.5, d = SCREW_CLEAR_D, $fn = 24);
}

module battery_curb() {
    // Inner opening = cell + CELL_SWELL per side (35.7 x 52.2).
    cx = (CELL_BAY_X0 + CELL_BAY_X1) / 2;
    cy = (CELL_BAY_Y0 + CELL_BAY_Y1) / 2;
    translate([0, 0, BACK_T]) linear_extrude(height = 0.9)
        difference() {
            translate([cx, cy])
                rrect(CELL_BAY_X1 - CELL_BAY_X0 + 1.0,
                      CELL_BAY_Y1 - CELL_BAY_Y0 + 1.2, 2.0);
            translate([cx, cy])
                rrect(CELL_BAY_X1 - CELL_BAY_X0,
                      CELL_BAY_Y1 - CELL_BAY_Y0, 1.5);
        }
}

module oled_retainers() {
    // Four cantilever clips.  Lips engage the stiffener back by OLED_LIP
    // (0.50 mm) — v3 used 0.05 mm, below one FDM layer.
    lip_z0 = OLED_STIFF_Z1 - OLED_LIP;
    lip_z1 = OLED_STIFF_Z1 + 0.55;
    mod_y0 = OLED_CY - OLED_H / 2;
    mod_y1 = OLED_CY + OLED_H / 2;
    for (x = [OLED_CX - 10.0, OLED_CX + 10.0]) {
        // bottom pair — lip reaches 0.8 mm over the module edge
        boxv(x - 0.65, mod_y0 - 1.50, BACK_T, x + 0.65, mod_y0 - 0.20, lip_z1);
        boxv(x - 0.65, mod_y0 - 0.20, lip_z0, x + 0.65, mod_y0 + 0.80, lip_z1);
        // top pair
        boxv(x - 0.65, mod_y1 + 0.20, BACK_T, x + 0.65, mod_y1 + 1.50, lip_z1);
        boxv(x - 0.65, mod_y1 - 0.80, lip_z0, x + 0.65, mod_y1 + 0.20, lip_z1);
    }
}

module body_add() {
    // Battery curb, with a finger gap at the top edge
    difference() {
        battery_curb();
        boxv(CELL_X0 + 6.0, CELL_Y1 - 3.0, BACK_T - 0.1,
             CELL_X1 - 10.0, CELL_BAY_Y1 + 1.0, BACK_T + 1.2);
    }

    // Stack standoffs
    for (x = [STACK_X0 + 1.2, STACK_X1 - 0.8])
        for (y = [STACK_Y0, STACK_Y1 - 4.0])
            translate([x, y, BACK_T]) cylinder(h = 0.8, d = 2.6, $fn = 24);

    oled_retainers();

    // Service-channel rib (8 mm channel between columns)
    sx0 = SERVICE_X0 + 2.8;
    sx1 = SERVICE_X1 - 2.8;
    difference() {
        boxv(sx0, 3.0, BACK_T, sx1, 57.0, 5.2);
        boxv(sx0 - 0.5, 47.0, BACK_T - 0.1, sx1 + 0.5, 56.0, 7.4);
        boxv(sx0 - 0.5, 18.0, BACK_T - 0.1, sx1 + 0.5, 24.0, 7.4);
    }

    // Cable clips in the service channel
    for (y = [12, 30, 48]) {
        boxv(SERVICE_X0 + 0.4, y - 2.2, BACK_T, SERVICE_X0 + 1.6, y - 1.0, BACK_T + 2.4);
        boxv(SERVICE_X0 + 0.4, y + 1.0, BACK_T, SERVICE_X0 + 1.6, y + 2.2, BACK_T + 2.4);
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

    // Shutter cradle — overlap the inner wall by 0.2 mm for a single solid
    boxv(SH_X - 7.05, 65.3, SH_Z - 3.1, SH_X - 5.85, H - WALL + 0.2, SH_Z - 1.7);
    boxv(SH_X + 5.85, 65.3, SH_Z - 3.1, SH_X + 7.05, H - WALL + 0.2, SH_Z - 1.7);
    boxv(SH_X - 5.45, 65.3, SH_Z - 4.3, SH_X + 5.45, H - WALL + 0.2, SH_Z - 3.1);

    // Antenna rails — clear the 1.48 mm flex
    boxv(ANT_X0 - 0.4, ANT_Y0 - 0.5, ANT_Z0 - 0.1, ANT_X1 + 0.4, ANT_Y0 + 0.4, ANT_Z1 + 0.3);
    boxv(ANT_X0 - 0.4, ANT_Y1 - 0.4, ANT_Z0 - 0.1, ANT_X1 + 0.4, ANT_Y1 + 0.5, ANT_Z1 + 0.3);
}

module body_screw_bosses() {
    difference() {
        for (sx = [-1, 1])
            for (y = SCREW_Y) {
                bx0 = sx > 0 ?  W / 2 - WALL - SCREW_BOSS_L
                             : -(W / 2 - WALL + 0.2);
                bx1 = sx > 0 ?  W / 2 - WALL + 0.2
                             : -(W / 2 - WALL - SCREW_BOSS_L);
                xw = sx * (W / 2 - WALL);
                xi = sx * (W / 2 - WALL - SCREW_BOSS_L);

                boxv(bx0, y - SCREW_BOSS_W / 2, SCREW_BOSS_Z0,
                     bx1, y + SCREW_BOSS_W / 2, SCREW_BOSS_Z1);

                // 20-degree gusset under the boss: avoids a 3.5 mm flat
                // overhang when the body prints back-down.
                hull() {
                    boxv(xw - 0.7, y - SCREW_BOSS_W / 2, 14.0,
                         xw + 0.7, y + SCREW_BOSS_W / 2, 15.4);
                    boxv(xi - 0.7, y - SCREW_BOSS_W / 2, 15.3,
                         xi + 0.7, y + SCREW_BOSS_W / 2, 15.5);
                }
            }
        // Pilot holes: 1.6 mm for M2 self-tapping screws.
        for (sx = [-1, 1])
            for (y = SCREW_Y)
                translate([sx * (W / 2 - WALL - SCREW_BOSS_L - 0.2),
                           y, SCREW_Z])
                    rotate([0, sx > 0 ? 90 : -90, 0])
                        cylinder(h = SCREW_BOSS_L + 0.6,
                                 d = SCREW_PILOT_D, $fn = 24);
    }
}

module body() {
    union() {
        difference() {
            body_shell();
            body_cuts();
        }
        body_add();
        body_screw_bosses();
    }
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
    // RTC corner clips — top below RTC_BOARD_Z0 so they do not bite the PCB.
    // Grown 0.3 mm into the frame walls so they stay one solid with the lid.
    for (x = [RTC_X0 - 0.3, RTC_X1 - 2.0])
        for (y = [RTC_Y0 - 0.3, RTC_Y1 - 2.0])
            boxv(x, y, 15.9, x + 2.3, y + 2.3, RTC_CLIP_Z1);

    // v5 has no snap tabs; the outside skirt locates the lid.
}

module nose() {
    translate([CAM_CX, CAM_CY, 0]) difference() {
        union() {
            translate([0, 0, 21.35]) cylinder(h = 0.85, d1 = 18.7, d2 = 17.9, $fn = 64);
            translate([0, 0, 22.2]) cylinder(h = 1.4, d = 17.9, $fn = 64);
            translate([0, 0, 23.4]) cylinder(h = 0.45, d1 = 17.9, d2 = 17.1, $fn = 64);
        }
        translate([0, 0, 21.0]) cylinder(h = 4.2, d = CAM_BORE + 0.1, $fn = 64);
        translate([0, 0, 23.15]) cylinder(h = 1.0, d1 = CAM_BORE + 0.1, d2 = 7.6, $fn = 64);
        for (a = [0:45:315])
            rotate([0, 0, a]) translate([8.55, 0, 22.15])
                cylinder(h = 1.15, d = 0.9, $fn = 12);
    }
}


module lid_cuts() {
    // Camera bore — fit_gap 0.4 mm/side (CAM_BORE ≈ 8.87)
    translate([CAM_CX - CAM_BORE / 2, CAM_CY - CAM_BORE / 2, 14.5])
        cube([CAM_BORE, CAM_BORE, D_TOTAL - 14.4]);

    // Reset / boot pinholes over the stack buttons (through the front plate)
    for (x = [BOOT_X0, BOOT_X1])
        translate([x, BOOT_Y, D_BODY - 0.1])
            cylinder(h = D_LID + VIS_T + 0.3, d = BOOT_D, $fn = 24);
}


// -----------------------------------------------------------------------------
// v5 skirt + screw holes
// -----------------------------------------------------------------------------
module skirt_ring_2d() {
    difference() {
        rrect(W + 2 * (SKIRT_GAP + SKIRT_T),
              H + 2 * (SKIRT_GAP + SKIRT_T),
              RP + SKIRT_GAP + SKIRT_T);
        rrect(W + 2 * SKIRT_GAP, H + 2 * SKIRT_GAP, RP + SKIRT_GAP);
    }
}

module lid_skirt() {
    // Outside wall.  It runs 0.25 mm past the seam so it overlaps the
    // flange in Z instead of meeting it on a coplanar face.
    translate([0, H / 2, D_BODY - SKIRT_H])
        linear_extrude(height = SKIRT_H + 0.25)
            skirt_ring_2d();

    // Top flange: starts 0.05 mm above the lid's bottom face, so it never
    // shares a plane with the lid plate, and overlaps the plate by 1.2 mm.
    translate([0, H / 2, D_BODY + 0.05])
        linear_extrude(height = SKIRT_FLANGE_T)
            difference() {
                rrect(W + 2 * (SKIRT_GAP + SKIRT_T),
                      H + 2 * (SKIRT_GAP + SKIRT_T),
                      RP + SKIRT_GAP + SKIRT_T);
                rrect(W - 2 * SKIRT_OVERLAP,
                      H - 2 * SKIRT_OVERLAP,
                      RP - SKIRT_OVERLAP);
            }
}

module lid_screw_holes() {
    for (sx = [-1, 1])
        for (y = SCREW_Y)
            translate([sx * (W / 2 + SKIRT_GAP), y, SCREW_Z])
                rotate([0, sx > 0 ? 90 : -90, 0])
                    cylinder(h = SKIRT_T + 0.4, d = SCREW_CLEAR_D, $fn = 24);
}

module lid() {
    union() {
        difference() {
            union() {
                lid_shell();
                lid_add();
                lid_skirt();
            }
            lid_cuts();
            lid_screw_holes();
        }
        nose();
    }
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
        // front badge recess — deep enough for COPPER_T inlay
        translate([OLED_CX, 52.85, VIS_T - COPPER_T - 0.02])
            cylinder(h = COPPER_T + 0.04, d = 12.3, $fn = 64);
        // clear the lens nose
        translate([CAM_CX, CAM_CY, -0.1]) cylinder(h = VIS_T + 0.2, d = 19.8, $fn = 64);
        // reset / boot through-holes continue through the visor plate
        for (x = [BOOT_X0, BOOT_X1])
            translate([x, BOOT_Y, -0.1])
                cylinder(h = VIS_T + 0.2, d = BOOT_D, $fn = 24);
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
// Rear display surround + thumb grip
// -----------------------------------------------------------------------------
module rear_bezel() {
    difference() {
        translate([OLED_CX, OLED_CY, BEZ_Z0])
            linear_extrude(height = BEZ_Z1 - BEZ_Z0)
                rrect(BEZ_W, BEZ_H, 4.0);
        // recess for the copper ring
        translate([OLED_CX, OLED_CY, BEZ_Z0 - 0.01])
            linear_extrude(height = RING_Z1 - BEZ_Z0 + 0.01)
                rrect(BEZ_STEP_W, BEZ_STEP_H, 1.6);
        // through-window, 0.36 mm smaller than the case window
        translate([OLED_CX, OLED_CY, BEZ_Z0 - 0.01])
            linear_extrude(height = BEZ_Z1 - BEZ_Z0 + 0.02)
                rrect(BEZ_WIN_W, BEZ_WIN_H, 1.0);
    }
}

module rear_accent() {
    translate([OLED_CX, OLED_CY, RING_Z0])
        linear_extrude(height = RING_Z1 - RING_Z0)
            difference() {
                rrect(BEZ_STEP_W, BEZ_STEP_H, 1.6);
                rrect(BEZ_WIN_W, BEZ_WIN_H, 1.0);
            }
}

module back_panel() {
    // Right-hand thumb grip, mirroring the front grip.
    translate([0, 0, -BP_T]) difference() {
        union() {
            translate([(BP_X0 + BP_X1) / 2, (BP_Y0 + BP_Y1) / 2, 0])
                linear_extrude(height = BP_T - 0.25)
                    rrect(BP_X1 - BP_X0, BP_Y1 - BP_Y0, 5.0);
            translate([(BP_X0 + BP_X1) / 2, (BP_Y0 + BP_Y1) / 2, BP_T - 0.25])
                linear_extrude(height = 0.25)
                    rrect(BP_X1 - BP_X0 - 0.6, BP_Y1 - BP_Y0 - 0.6, 4.7);
        }
        // horizontal flutes into the outer face
        for (y = [BP_Y0 + 2.5:4.5:BP_Y1 - 2.5])
            translate([BP_X0 + 0.6, y, -0.10])
                cube([BP_X1 - BP_X0 - 1.2, 1.8, 0.50]);
    }
}

module back_badge() {
    // Aperture mark low on the stack side of the back, clear of bezel/feet.
    translate([OLED_CX, 18.5, -COPPER_T])
        linear_extrude(height = COPPER_T)
            aperture2d(16.5, 2.0, 0.9);
}

// -----------------------------------------------------------------------------
// Copper accent pieces
// -----------------------------------------------------------------------------
module accent() {
    // Copper ring around the lens front
    translate([CAM_CX, CAM_CY, 24.22]) difference() {
        cylinder(h = COPPER_T, d = 12.4, $fn = 64);
        translate([0, 0, -1]) cylinder(h = 2, d = 8.3, $fn = 64);
    }
}

module front_badge() {
    // Aperture mark in the old OLED position.
    translate([OLED_CX, 52.85, D_TOTAL + VIS_T - COPPER_T])
        linear_extrude(height = COPPER_T)
            aperture2d(11.5, 1.2, 0.72);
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
    boxv(STACK_X0 + 0.1, STACK_Y0 + 0.1, 3.0, STACK_X1 - 0.3, STACK_Y1 - 0.9, 4.6);
    // B2B connector
    boxv(STACK_X0 + 5.1, 19.0, 4.6, STACK_X0 + 13.6, 22.0, 7.2);
    // Sense board
    boxv(STACK_X0 + 0.3, STACK_Y0 + 0.4, 7.2, STACK_X1 - 0.6, STACK_Y1 - 1.1, 8.8);
    // Camera connector
    boxv(STACK_X0 + 5.9, 22.0, 8.8, STACK_X0 + 11.9, 26.0, 9.5);
    // microSD socket body
    boxv(STACK_X0 + 0.2, 8.8, 6.9, STACK_X0 + 12.1, 11.8, 9.7);
    // Reset / boot buttons (under front pinholes)
    boxv(BOOT_X0 - 0.6, 29.6, 8.8, BOOT_X0 + 0.6, 30.2, 9.5);
    boxv(BOOT_X1 - 0.6, 29.6, 8.8, BOOT_X1 + 0.6, 30.2, 9.5);
    // Battery pads
    boxv(STACK_X1 - 6.9, 10.2, 2.85, STACK_X1 - 4.3, 12.2, 3.05);
    boxv(STACK_X1 - 3.9, 10.2, 2.85, STACK_X1 - 1.3, 12.2, 3.05);
}


module stack_metal() {
    difference() {
        union() {
            // USB-C shell on the stack-side wall
            boxv(-W / 2, 25.98, 2.85, STACK_X0 + 0.3, 35.03, 6.05);
            // Header pins, 7 per side
            for (y = [12.0:2.54:27.4]) {
                translate([STACK_X0 + 0.7, y, 4.6]) cylinder(h = 1.0, d = 0.65, $fn = 12);
                translate([STACK_X1 - 1.0, y, 4.6]) cylinder(h = 1.0, d = 0.65, $fn = 12);
            }
            boxv(STACK_X0 + 6.1, 22.2, 9.5, STACK_X0 + 11.7, 25.8, 9.8);
        }
        boxv(-W / 2 + 0.6, 26.8, 3.4, STACK_X0 - 0.1, 34.2, 5.5);
    }
}


module sd_card() {
    boxv(STACK_X0 + 0.3, 0.4, 7.0, STACK_X0 + 11.4, 7.4, 9.5);
    boxv(STACK_X0 + 1.0, 0.25, 7.2, STACK_X0 + 10.7, 0.45, 9.3);
}


module usb_inner() {
    boxv(-W / 2 + 1.0, 27.0, 3.55, -W / 2 + 1.65, 34.0, 5.35);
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
    // One revolved profile instead of three stacked cylinders: the old stack
    // had coincident faces at Z = 24.10 (both 19.35 mm across), which exported
    // as 198 non-manifold edges.
    translate([CAM_CX, CAM_CY, 0]) difference() {
        rotate_extrude($fn = 64)
            polygon(points = [
                [0.0, 21.70], [10.125, 21.70], [10.125, 22.65],
                [9.675, 22.65], [9.675, 24.10], [9.225, 24.45], [0.0, 24.45]
            ]);
        translate([0, 0, 21.60]) cylinder(h = 2.9, d = 8.5, $fn = 64);
        // Flutes start 0.1 mm above the step at Z = 22.65: coplanar cut faces
        // on that step were the last non-manifold edges in this part.
        for (a = [0:30:330])
            rotate([0, 0, a]) translate([9.6, 0, 22.75])
                cylinder(h = 1.25, d = 1.0, $fn = 12);
    }
}

module oled_pcb() {
    // PCB, now sitting in the rear-wall pocket
    boxv(OLED_CX - OLED_W / 2, OLED_CY - OLED_H / 2, OLED_PCB_Z0,
         OLED_CX + OLED_W / 2, OLED_CY + OLED_H / 2, OLED_PCB_Z1);
    // Rear stiffener / pin block
    boxv(OLED_CX - 13.5, OLED_CY - 13.5, OLED_STIFF_Z0,
         OLED_CX + 13.5, OLED_CY + 13.5, OLED_STIFF_Z1);
    // Four pins into the cavity
    for (i = [0:3])
        translate([OLED_CX - 3.81 + i * 2.54, OLED_CY - OLED_H / 2 + 1.3, OLED_PIN_Z0])
            cylinder(h = OLED_PIN_Z1 - OLED_PIN_Z0, d = 0.6, $fn = 12);
}

module oled_glass() {
    translate([OLED_CX, OLED_CY, OLED_GLASS_Z0])
        linear_extrude(height = OLED_GLASS_T)
            rrect(GLASS_W, GLASS_H, 0.5);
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
    translate([(CELL_X0 + CELL_X1) / 2, (CELL_Y0 + CELL_Y1) / 2, CELL_Z1 + 0.03])
        linear_extrude(height = 0.12)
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
    translate([ANT_X0, ANT_Y0, ANT_Z0])
        cube([ANT_X1 - ANT_X0, ANT_Y1 - ANT_Y0, ANT_Z_T]);
}

module antenna_trace() {
    translate([ANT_X0 + 1.5, ANT_Y0 + 1.4, ANT_Z1 - 0.02])
        difference() {
            cube([ANT_X1 - ANT_X0 - 3.0, 5.2, 0.22]);
            for (i = [0:6])
                translate([3.0 + i * 4.4, (i % 2 == 0 ? 0.8 : 2.6), -0.1])
                    cube([0.55, 2.2, 0.5]);
        }
}

module feet() {
    for (x = [-FOOT_X, FOOT_X])
        for (y = [FOOT_Y0, FOOT_Y1])
            translate([x, y, -0.90]) cylinder(h = 1.05, d1 = 5.0, d2 = 5.4, $fn = 32);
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
    ribbon([[STACK_X0 + 8.7, 26.0, 9.6],
            [STACK_X0 + 8.7, 27.2, 10.2],
            [CAM_CX - 0.05, 27.2, 13.2],
            [CAM_CX, 25.4, 15.4]], 6.2, 0.35);
}


module i2c_ribbon() {
    ribbon([[RTC_X0 + 1.5, 30.0, 16.6],
            [2.0, 32.0, 13.5],
            [SERVICE_X0 + 4.0, 27.0, 10.2],
            [STACK_X1 + 0.2, 24.0, 9.6]], 4.2, 0.35);
}


module oled_ribbon() {
    ribbon([[OLED_CX, OLED_CY - OLED_H / 2 + 1.3, 6.0],
            [OLED_CX, STACK_Y1 + 0.7, 8.1],
            [STACK_X1 - 1.2, 29.2, 9.6]], 4.6, 0.35);
}


module battery_wires() {
    wire([[CELL_X0 + 0.5, CELL_Y1 - 1.0, 9.4],
          [SERVICE_X1 - 0.5, 50.0, 8.0],
          [SERVICE_X1 - 0.5, 12.0, 5.0],
          [STACK_X1 + 2.0, 9.4, 4.2],
          [STACK_X1 - 1.5, 9.0, 3.9]], 1.0);
    wire([[CELL_X0 + 2.3, CELL_Y1 - 1.0, 9.4],
          [SERVICE_X1 + 0.7, 50.0, 7.6],
          [SERVICE_X1 + 0.7, 13.0, 4.6],
          [STACK_X1 + 4.0, 10.4, 3.9],
          [STACK_X1 - 1.5, 10.4, 3.9]], 1.0);
}


module shutter_wire() {
    wire([[SH_X, 65.8, SH_Z - 2.8], [SH_X, 58.0, 4.0],
          [SERVICE_X1 + 2.0, 57.0, 3.6], [SERVICE_X0 + 2.0, 50.0, 3.6],
          [SERVICE_X0 + 2.0, 24.0, 4.0], [STACK_X1 + 0.2, 22.0, 4.2]], 1.1);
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
        oled_ribbon();
        battery_wires();
        shutter_wire();
    }
}

module assembly() {
    handed() {
        body();
        lid();
        visor();
        grip();
        back_panel();
        rear_bezel();
        rear_accent();
        back_badge();
        accent();
        front_badge();
        accent_top();
        components();
    }
}

module lid_print_solid() {
    // Nose-down print orientation with a 0.2 mm breakaway brim around the
    // nose so the lid can bed without relying only on the tiny nose tip.
    // rotate([180,0,0]) maps model (x,y,z) → (x,-y,-z); the outer translate
    // then puts the nose tip at Z = 0, with XY at (CAM_CX, -CAM_CY).
    translate([0, 0, D_TOTAL + 2.25]) rotate([180, 0, 0]) lid();
    translate([CAM_CX, -CAM_CY, 0]) difference() {
        cylinder(h = 0.2, d = 28.0, $fn = 64);
        translate([0, 0, -0.05]) cylinder(h = 0.3, d = 18.2, $fn = 64);
    }
}

if (part == "render") {
    assembly();
} else if (part == "body") {
    handed() body();
} else if (part == "lid") {
    handed() lid();
} else if (part == "lid_print") {
    handed() lid_print_solid();
} else if (part == "accent") {
    handed() accent();
} else if (part == "accent_top") {
    handed() accent_top();
} else if (part == "visor") {
    handed() visor();
} else if (part == "grip") {
    handed() grip();
} else if (part == "back_panel") {
    handed() back_panel();
} else if (part == "rear_bezel") {
    handed() rear_bezel();
} else if (part == "rear_accent") {
    handed() rear_accent();
} else if (part == "back_badge") {
    handed() back_badge();
} else if (part == "front_badge") {
    handed() front_badge();
} else if (part == "stack") {
    handed() stack_pcb();
} else if (part == "stack_metal") {
    handed() stack_metal();
} else if (part == "sd_card") {
    handed() sd_card();
} else if (part == "usb_inner") {
    handed() usb_inner();
} else if (part == "camera") {
    handed() camera_module();
} else if (part == "oled") {
    handed() oled_pcb();
} else if (part == "oled_glass") {
    handed() oled_glass();
} else if (part == "lens_glass") {
    handed() lens_glass();
} else if (part == "lens_barrel") {
    handed() lens_barrel();
} else if (part == "battery") {
    handed() battery();
} else if (part == "battery_label") {
    handed() battery_label();
} else if (part == "rtc") {
    handed() rtc_pcb();
} else if (part == "rtc_metal") {
    handed() rtc_metal();
} else if (part == "shutter") {
    handed() shutter_cap();
} else if (part == "switch") {
    handed() switch_body();
} else if (part == "switch_legs") {
    handed() switch_legs();
} else if (part == "antenna") {
    handed() antenna();
} else if (part == "antenna_trace") {
    handed() antenna_trace();
} else if (part == "feet") {
    handed() feet();
} else if (part == "flex") {
    handed() flex_cable();
} else if (part == "ribbon") {
    handed() i2c_ribbon();
} else if (part == "oled_ribbon") {
    handed() oled_ribbon();
} else if (part == "battery_wires") {
    handed() battery_wires();
} else if (part == "shutter_wire") {
    handed() shutter_wire();
} else if (part == "components") {
    handed() components();
} else if (part == "none") {
    echo(str("W=", W, " H=", H, " D=", D_TOTAL, " inner=", INNER_W, "x", INNER_H,
             " fit=", FIT_GAP, " swell=", CELL_SWELL, " service=", SERVICE_W,
             " handed=mirror_x"));
} else {
    echo(str("Unknown part: ", part));
}

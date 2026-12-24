// Quest camera case, compact redesign.
// Datum: exterior bottom-centre. Base at Z = 0 (back on the bed).
// Looking at the front (+Z toward you, +Y up): -X stack/cam/OLED/USB, +X cell/RTC/blank.
// +Y shutter and antenna. Numbers: REQUIREMENTS.md.
// part: "assembly", "body", "lid", "blank", or "none".

/* [Render] */
part = "assembly";

/* [Cell] */
cell_x = 51;       // datasheet, length along X
cell_y = 34.5;     // datasheet
cell_z = 6.3;      // datasheet
cell_swell = 0.6;  // placeholder, per side

/* [Stack] */
stack_x = 22;      // caliper, XIAO + expansion, camera not included
stack_y = 17.89;   // caliper
stack_z = 7.48;    // caliper boards; interior_z also clears RTC on the cell
cam_x = 8.07;      // caliper
cam_y = 8.07;      // caliper
cam_z = 5.57;      // caliper

/* [OLED] */
oled_win_x = 23.12; // repo, active area
oled_win_y = 12.14; // repo
oled_pcb_x = 27.37; // caliper
oled_pcb_y = 27.71; // caliper
oled_pcb_z = 2.82;  // caliper, no pins; pins hang into the interior
oled_skin = 0;      // through-window
oled_rim = 1.2;     // boss wall around the pocket when skin > 0

/* [RTC and button] */
rtc_x = 24.97;     // caliper
rtc_y = 21.70;     // caliper
rtc_z = 5.17;      // caliper
button_x = 6.06;   // repo
button_y = 6.06;   // repo
button_h = 4.28;   // caliper, body plus actuator
button_skin = 0.8; // placeholder, outer cap on +Y
button_rim = 1.2;  // placeholder

/* [Openings] */
lens_d = 8;            // placeholder
usb_w = 9.05;          // caliper, along Y
usb_h = 3.25;          // caliper, along Z
usb_below_lap = 0.4;   // placeholder, keep the opening under the rabbet
sd_w = 11.47;          // caliper, along X
sd_h = 3.06;           // caliper
sd_z_from_floor = 4;   // placeholder
boot_d = 2.5;          // placeholder
boot_sep = 7;          // placeholder, centre to centre
blank_y = 13;          // placeholder, switch window along Y
blank_z = 7;           // placeholder
blank_zc = 7;          // placeholder, window centre height

/* [Keep-outs] */
service_w = 8;     // placeholder
service_l = 25;    // repo, 2–3 cm loop
service_h = 4;     // placeholder
ant_l = 37.21;     // caliper, along X
ant_y = 8;         // tightened for envelope (caliper strip was 17.56)
ant_z = 1.48;      // caliper
fpc_w = 10;        // placeholder
fpc_gap = 4;       // placeholder, >= 2 * fpc_bend_r
fpc_bend_r = 2;    // placeholder

/* [Print] */
wall = 1.6;
fit_gap = 0.4;     // per side
lap_h = 1.6;
lap_t = 1.0;
part_gap = 1.0;
nose_wall = 1.2;   // camera nose shell
epsilon = 0.01;

$fn = 64;

// --- derived bays -----------------------------------------------------------

cell_bay_x = cell_x + 2 * cell_swell;
cell_bay_y = cell_y + 2 * cell_swell;
cell_bay_z = cell_z + 2 * cell_swell;

stack_bay_x = stack_x + 2 * fit_gap;
stack_bay_y = stack_y + 2 * fit_gap;
cam_bay_x = cam_x + 2 * fit_gap;
cam_bay_y = cam_y + 2 * fit_gap;
rtc_bay_x = rtc_x + 2 * fit_gap;
rtc_bay_y = rtc_y + 2 * fit_gap;
rtc_bay_z = rtc_z + fit_gap; // sits on the cell; clearance above only

// Stack left, service, cell right.
interior_x = stack_bay_x + service_w + cell_bay_x;
cam_column_y = stack_bay_y + fpc_gap + cam_bay_y;
interior_y = max(cell_bay_y, cam_column_y) + part_gap + ant_y;
// Short caliper stack must not crush RTC on the cell.
interior_z = max(stack_z + fit_gap, cell_bay_z + rtc_bay_z);

outer_x = interior_x + 2 * wall;
outer_y = interior_y + 2 * wall;
body_top = wall + interior_z;
plate_top = body_top + wall;

oled_pocket_x = oled_pcb_x + 2 * fit_gap;
oled_pocket_y = oled_pcb_y + 2 * fit_gap;
oled_boss_x = oled_pocket_x + 2 * oled_rim;
oled_boss_y = oled_pocket_y + 2 * oled_rim;
oled_boss_z = oled_pcb_z + oled_skin;

button_pocket_x = button_x + 2 * fit_gap;
button_pocket_z = button_h + fit_gap; // depth into the +Y wall / cavity
button_boss_x = button_pocket_x + 2 * button_rim;
button_boss_z = button_pocket_z + 2 * button_rim;
button_boss_y = button_h + button_skin; // protrusion along +Y

nose_outer_x = cam_bay_x + 2 * nose_wall;
nose_outer_y = cam_bay_y + 2 * nose_wall;
nose_z = cam_z; // proud of the front plate

outer_z = plate_top + max(oled_boss_z, nose_z);

ix0 = -interior_x / 2;
iy0 = -interior_y / 2;
iz0 = wall;

// Stack column on the left (-X).
stack_x0 = ix0;
stack_y0 = iy0;
stack_z0 = iz0;
stack_cx = stack_x0 + stack_bay_x / 2;
stack_cy = stack_y0 + stack_bay_y / 2;

svc_x0 = stack_x0 + stack_bay_x;
svc_y0 = iy0;
svc_z0 = iz0;

cell_x0 = svc_x0 + service_w;
cell_y0 = iy0;
cell_z0 = iz0;
cell_cx = cell_x0 + cell_bay_x / 2;
cell_cy = cell_y0 + cell_bay_y / 2;

cam_x0 = stack_x0 + (stack_bay_x - cam_bay_x) / 2;
cam_y0 = stack_y0 + stack_bay_y + fpc_gap;
cam_z1 = iz0 + interior_z;
cam_z0 = cam_z1 - cam_z;
lens_cx = cam_x0 + cam_bay_x / 2;
lens_cy = cam_y0 + cam_bay_y / 2;

rtc_x0 = cell_cx - rtc_bay_x / 2;
rtc_y0 = cell_cy - rtc_bay_y / 2;
rtc_z0 = iz0 + cell_bay_z;

ant_x0 = -ant_l / 2;
ant_y0 = iy0 + interior_y - ant_y;
ant_z0 = iz0;

fpc_x0 = stack_cx - fpc_w / 2;
fpc_y0 = stack_y0 + stack_bay_y;
fpc_y1 = cam_y0;

// OLED left, just below the camera nose so the through-window clears the lens.
// PCB is wider than the stack bay, so it overhangs into the service channel.
oled_cx = ix0 + oled_pocket_x / 2;
oled_cy_hi = lens_cy - nose_outer_y / 2 - oled_win_y / 2 - 0.5;
oled_cy_lo = iy0 + oled_pocket_y / 2 + epsilon;
oled_cy = max(oled_cy_lo, min(oled_cy_hi, iy0 + interior_y - oled_pocket_y / 2 - epsilon));

// Shutter on the +Y wall, over the camera column.
button_cx = lens_cx;
button_cz = body_top - lap_h - button_pocket_z / 2 - 0.5;
button_cy_face = outer_y / 2;

usb_cy = stack_cy;
usb_top = body_top - lap_h - usb_below_lap;
usb_cz = usb_top - usb_h / 2;

sd_cx = stack_cx;
sd_cz = iz0 + sd_z_from_floor;

blank_fit_y = blank_y - 2 * fit_gap;
blank_fit_z = blank_z - 2 * fit_gap;

skirt_z0 = body_top - lap_h + fit_gap;
skirt_reach = lap_t - fit_gap;

// --- constraints ------------------------------------------------------------

assert(wall >= 1.2, "wall is below the FDM minimum");
assert(lap_t < wall, "rabbet cuts through the wall");
assert(fit_gap < lap_t, "lap clearance consumes the rabbet");
assert(fit_gap < lap_h, "lap clearance consumes the skirt height");
assert(fpc_gap >= 2 * fpc_bend_r, "FPC gap is tighter than the bend radius");
assert(cam_bay_x <= stack_bay_x, "camera module is wider than the stack column");
assert(cam_y0 + cam_bay_y <= ant_y0 - part_gap + epsilon, "camera module hits the antenna gap");
assert(ant_y0 >= cell_y0 + cell_bay_y - epsilon, "antenna channel intersects the cell");
assert(rtc_bay_x <= cell_bay_x && rtc_bay_y <= cell_bay_y, "RTC bay is wider than the cell");
assert(rtc_z0 + rtc_bay_z <= iz0 + interior_z + epsilon, "RTC bay hits the lid");
assert(service_l <= interior_y && service_h <= interior_z, "service channel does not fit");
assert(svc_x0 >= stack_x0 + stack_bay_x - epsilon, "service channel intersects the stack");
assert(oled_win_x + 1 < oled_pcb_x && oled_win_y + 1 < oled_pcb_y, "OLED window exceeds the module");
assert(oled_skin >= 0, "OLED skin is negative");
assert(abs(lens_cx) + lens_d / 2 < outer_x / 2, "lens opening misses the front wall in X");
assert(abs(lens_cy) + lens_d / 2 < outer_y / 2, "lens opening misses the front wall in Y");
assert(abs(lens_cx - (cam_x0 + cam_bay_x / 2)) < epsilon, "lens is off the camera module");
assert(abs(lens_cy - (cam_y0 + cam_bay_y / 2)) < epsilon, "lens is off the camera module");
assert(usb_cz + usb_h / 2 <= body_top - lap_h, "USB opening cuts the lap");
assert(usb_cz - usb_h / 2 >= iz0, "USB opening misses the cavity");
assert(usb_cy - usb_w / 2 >= stack_y0 && usb_cy + usb_w / 2 <= stack_y0 + stack_bay_y, "USB opening misses the stack");
assert(button_cz + button_pocket_z / 2 <= body_top - lap_h + epsilon, "shutter cuts the lap");
assert(button_cz - button_pocket_z / 2 >= iz0, "shutter misses the cavity");
assert(abs(button_cx - lens_cx) < epsilon, "shutter is off the camera column");
assert(oled_cx - oled_pocket_x / 2 >= ix0 - epsilon, "OLED pocket leaves the interior in -X");
assert(oled_cx + oled_pocket_x / 2 <= ix0 + interior_x + epsilon, "OLED pocket leaves the interior in +X");
assert(oled_cy - oled_pocket_y / 2 >= iy0 - epsilon, "OLED pocket leaves the interior in -Y");
assert(oled_cy + oled_pocket_y / 2 <= iy0 + interior_y + epsilon, "OLED pocket leaves the interior in +Y");
assert(blank_zc + blank_z / 2 <= body_top - lap_h, "switch window cuts the lap");
assert(blank_zc - blank_z / 2 >= 0, "switch window leaves the back");
assert(sd_cx - sd_w / 2 >= stack_x0 && sd_cx + sd_w / 2 <= stack_x0 + stack_bay_x, "SD opening misses the stack");
assert(stack_cx - boot_sep / 2 - boot_d / 2 >= stack_x0, "boot holes miss the stack");
assert(stack_cx + boot_sep / 2 + boot_d / 2 <= stack_x0 + stack_bay_x, "boot holes miss the stack");
assert(ant_z <= interior_z, "antenna thicker than the cavity");
assert(ant_l <= interior_x, "antenna longer than the cavity");

echo(str("outer_xy ", outer_x, " x ", outer_y, " mm"));
echo(str("outer_z plate ", plate_top, " mm, with nose/bosses ", outer_z, " mm"));
echo(str("interior ", interior_x, " x ", interior_y, " x ", interior_z, " mm"));
echo(str("stack bay origin ", stack_x0, " ", stack_y0, " ", stack_z0,
         " size ", stack_bay_x, " x ", stack_bay_y, " x ", stack_z));
echo(str("cell bay origin ", cell_x0, " ", cell_y0, " ", cell_z0,
         " size ", cell_bay_x, " x ", cell_bay_y, " x ", cell_bay_z));
echo(str("camera origin ", cam_x0, " ", cam_y0, " ", cam_z0,
         " size ", cam_bay_x, " x ", cam_bay_y, " x ", cam_z));
echo(str("rtc bay origin ", rtc_x0, " ", rtc_y0, " ", rtc_z0,
         " size ", rtc_bay_x, " x ", rtc_bay_y, " x ", rtc_bay_z));
echo(str("service origin ", svc_x0, " ", svc_y0, " ", svc_z0,
         " size ", service_w, " x ", service_l, " x ", service_h));
echo(str("antenna origin ", ant_x0, " ", ant_y0, " ", ant_z0,
         " size ", ant_l, " x ", ant_y, " x ", ant_z));
echo(str("oled centre ", oled_cx, " ", oled_cy));
echo(str("shutter centre x/z ", button_cx, " ", button_cz));
echo(str("fpc corridor y ", fpc_y0, " to ", fpc_y1, " width ", fpc_w));

// --- parts ------------------------------------------------------------------

module cube_at(origin, size) {
    translate(origin) cube(size);
}

module body() {
    difference() {
        union() {
            cube_at([-outer_x / 2, -outer_y / 2, 0], [outer_x, outer_y, body_top]);
            // Shutter boss on the +Y wall over the camera column.
            cube_at(
                [button_cx - button_boss_x / 2, outer_y / 2 - epsilon, button_cz - button_boss_z / 2],
                [button_boss_x, button_boss_y + epsilon, button_boss_z]
            );
        }
        // Open interior. The cut extends past the rim so the top is open.
        cube_at([ix0, iy0, iz0], [interior_x, interior_y, interior_z + epsilon]);
        // Rabbet on the inner top of the walls.
        cube_at(
            [-(interior_x / 2 + lap_t), -(interior_y / 2 + lap_t), body_top - lap_h],
            [interior_x + 2 * lap_t, interior_y + 2 * lap_t, lap_h + epsilon]
        );
        // USB-C through the -X wall (stack side).
        cube_at(
            [-outer_x / 2 - epsilon, usb_cy - usb_w / 2, usb_cz - usb_h / 2],
            [wall + 2 * epsilon, usb_w, usb_h]
        );
        // microSD through the -Y wall.
        cube_at(
            [sd_cx - sd_w / 2, -outer_y / 2 - epsilon, sd_cz - sd_h / 2],
            [sd_w, wall + 2 * epsilon, sd_h]
        );
        // Switch blank through the +X wall (cell side).
        cube_at(
            [outer_x / 2 - wall - epsilon, cell_cy - blank_y / 2, blank_zc - blank_z / 2],
            [wall + 2 * epsilon, blank_y, blank_z]
        );
        // Shutter pocket through the +Y wall into the cavity.
        cube_at(
            [button_cx - button_pocket_x / 2, interior_y / 2 - epsilon, button_cz - button_pocket_z / 2],
            [button_pocket_x, wall + button_boss_y + 2 * epsilon, button_pocket_z]
        );
    }
}

module lid() {
    // Plate and skirt first; OLED/boot cuts; then add the camera nose so a
    // through-window that overlaps the lens column cannot float the nose.
    difference() {
        union() {
            difference() {
                union() {
                    cube_at([-outer_x / 2, -outer_y / 2, body_top], [outer_x, outer_y, wall]);
                    difference() {
                        cube_at(
                            [-(interior_x / 2 + skirt_reach), -(interior_y / 2 + skirt_reach), skirt_z0],
                            [interior_x + 2 * skirt_reach, interior_y + 2 * skirt_reach, body_top - skirt_z0 + epsilon]
                        );
                        cube_at(
                            [ix0, iy0, skirt_z0 - epsilon],
                            [interior_x, interior_y, body_top - skirt_z0 + 3 * epsilon]
                        );
                    }
                    if (oled_skin > 0)
                        cube_at(
                            [oled_cx - oled_boss_x / 2, oled_cy - oled_boss_y / 2, body_top],
                            [oled_boss_x, oled_boss_y, oled_boss_z]
                        );
                }
                cube_at(
                    [oled_cx - oled_pocket_x / 2, oled_cy - oled_pocket_y / 2, body_top - epsilon],
                    [oled_pocket_x, oled_pocket_y, oled_pcb_z + epsilon]
                );
                if (oled_skin > 0)
                    cube_at(
                        [oled_cx - oled_win_x / 2, oled_cy - oled_win_y / 2, body_top + oled_pcb_z - epsilon],
                        [oled_win_x, oled_win_y, oled_skin + 2 * epsilon]
                    );
                else
                    cube_at(
                        [oled_cx - oled_win_x / 2, oled_cy - oled_win_y / 2, body_top - epsilon],
                        [oled_win_x, oled_win_y, wall + 2 * epsilon]
                    );
                translate([stack_cx - boot_sep / 2, stack_cy, body_top + wall / 2])
                    cylinder(h = wall + 2 * epsilon, d = boot_d, center = true);
                translate([stack_cx + boot_sep / 2, stack_cy, body_top + wall / 2])
                    cylinder(h = wall + 2 * epsilon, d = boot_d, center = true);
                cube_at(
                    [button_cx - button_boss_x / 2 - fit_gap, outer_y / 2 - wall, skirt_z0 - epsilon],
                    [button_boss_x + 2 * fit_gap, wall + button_boss_y + 2 * epsilon, body_top - skirt_z0 + wall + 2 * epsilon]
                );
            }
            // Nose overlaps the plate; restores shell where the OLED window punched through.
            cube_at(
                [lens_cx - nose_outer_x / 2, lens_cy - nose_outer_y / 2, body_top],
                [nose_outer_x, nose_outer_y, wall + nose_z]
            );
        }
        cube_at(
            [lens_cx - cam_bay_x / 2, lens_cy - cam_bay_y / 2, body_top - epsilon],
            [cam_bay_x, cam_bay_y, wall + nose_z + 2 * epsilon]
        );
        translate([lens_cx, lens_cy, body_top + (wall + nose_z) / 2])
            cylinder(h = wall + nose_z + 2 * epsilon, d = lens_d, center = true);
    }
}

// Printed plug. Datum: bottom-centre, thickness along +Z.
module switch_blank() {
    cube_at([-blank_fit_z / 2, -blank_fit_y / 2, 0], [blank_fit_z, blank_fit_y, wall]);
}

module switch_blank_assembled() {
    translate([outer_x / 2, cell_cy, blank_zc])
        rotate([0, -90, 0])
            switch_blank();
}

module lid_printable() {
    translate([0, 0, -(body_top - lap_h)]) lid();
}

module show() {
    if (part == "body") body();
    else if (part == "lid") lid_printable();
    else if (part == "blank") switch_blank();
    else if (part == "assembly") {
        color("SteelBlue") body();
        color("DarkSeaGreen") lid();
        color("Tan") switch_blank_assembled();
    }
}

if (part != "none") show();

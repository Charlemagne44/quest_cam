// =============================================================================
// Quest Camera — case concept (v6, components-first rebuild)
//
// Fresh start.  Build in this order:
//   1. Component envelopes + positions (mocks) — seeded from v4 measurements
//   2. Holders that touch those boards (standoffs, curb, clips, …)
//   3. Tray / shell (floor, walls, port cuts)
//   4. Lid / camera collar + clips + bezel seat / snap hooks
//
// Datum: X centred, Y = 0 at the bottom, Z = 0 at the back.
// Front is +Z, top is +Y, left is -X.  The back sits on the print bed.
//
// Measurements below are copied from quest_case_v4.scad (authored layout:
// stack on -X).  No handed() mirror in v6 — edit positions as you see them.
// Tweak numbers freely; holders/shell come later.
// =============================================================================

part = "lid"; // [render, body, shutter_cap, shutter_cap_print, lid, lid_print, stack_backstop_print, bezel, bezel_print, cam_keeper, cam_keeper_print, oled_bezel, oled_bezel_print, retrofit_plate, components, none]
show_components = false;
$fn = 32;

// -----------------------------------------------------------------------------
// Envelope (soft targets — shrink/grow after packing is trusted)
// -----------------------------------------------------------------------------
// Packing in X (inner, right-hand): bay clear 1.2 + cell 32.5 + 2×swell
// + service ~6.5 + stack 22 + USB clear → INNER_W 65.4. Ports on +X.
// Packing in Y: cell bay + OLED parked +Y of the stack (side-by-side in Y).
// Antenna rides above the pouch (no dedicated +Y strip).
W        = 69.0;          // +1 vs prior pack; room for wider cell bay
H        = 64.0;          // grown so OLED fits +Y of the stack
// Raised for the soldered harness (header pins + wire exit) under the XIAO
// (was 18.4). Female Dupont housings are NOT accommodated — see
// docs/wiring.md.
D_BODY   = 28.0;
D_LID    = 3.2;
D_TOTAL  = D_BODY + D_LID;

// Front bezel. Defined early because CAM_CZ seats the lid-owned camera
// against the bezel pocket shoulder.
BEZEL_H      = 3.2;
BEZEL_SEAT_D = 1.8;   // deeper seat → more Z for a real clip lead-in ramp

WALL     = 1.8;
BACK_T   = 2.2;
RP       = 7.0;
RE       = 2.6;
INNER_W  = W - 2 * WALL;  // 65.4
INNER_H  = H - 2 * WALL;  // 60.4
INNER_R  = RP - WALL;     // 5.2

FIT_GAP    = 0.4;         // per-side FDM clearance
CELL_SWELL = 0.6;         // per-side pouch swell

// -----------------------------------------------------------------------------
// Layer toggles
// -----------------------------------------------------------------------------
show_stack     = true;
show_battery   = true;
show_oled      = true;
show_rtc       = true;
show_camera    = true;
show_shutter   = true;
show_antenna   = true;
show_wires     = true;

show_holders   = true;
show_rtc_cradle = true;
show_shell     = true;
show_lid       = true;
show_shutter_cap = true;  // inner-flanged moving plunger
show_cam_keeper  = true;  // flat slide-in rear camera keeper clip
show_oled_bezel  = false; // external retrofit bezel for legacy 20.5x28.5 window

// -----------------------------------------------------------------------------
// Columns / service — cell | lane | stack (right-hand / +X ports)
// SERVICE_X* are rebound after CELL_BAY_* so editing CELL_X1 is safe.
// -----------------------------------------------------------------------------
LEFT_X0    = -INNER_W / 2;        // -32.7
RIGHT_X1   =  INNER_W / 2;        // 32.7
SERVICE_W_MIN = 4.0;              // soft target; not a hard lock on CELL_X1

// -----------------------------------------------------------------------------
// OLED — rear back-plate window, +Y of the XIAO stack (side-by-side in Y)
// Updated for the narrower JMD0.96 0.96" I2C board (~27.3 mm along X × 25.0 mm
// along Y; active area 10.86 × 21.74 mm). Column centre (OLED_CX, OLED_CY) stays
// locked to the original 28.8 mm pocket datum so SH_Y (46.8) and the lid stay
// 100% compatible with already-printed white bodies.
// For an existing body with the legacy 20.5 × 28.5 mm cutout, print
// part="oled_bezel_print" (drops in from outside, zero teardown).
// -----------------------------------------------------------------------------
OLED_LEGACY_POCKET = 28.8; // keeps OLED_CX / OLED_CY / SH_Y fixed across revs
OLED_LEGACY_WIN_W  = 20.5; // legacy back-plate through-hole (along X)
OLED_LEGACY_WIN_H  = 28.5; // legacy back-plate through-hole (along Y)

OLED_W   = 27.4;           // JMD0.96 board height along X (header→ribbon)
OLED_H   = 25.0;           // JMD0.96 board width along Y
GLASS_T  = 1.5;
// Viewing aperture on future body prints: frames the 10.86 × 21.74 mm active
// area while hiding the header silkscreen, mounting holes, and flex tail.
GLASS_X  = 16.0;
GLASS_Y  = 23.0;

OLED_POCKET_W = OLED_W + 2 * FIT_GAP;   // 28.2
OLED_POCKET_H = OLED_H + 2 * FIT_GAP;   // 25.8
OLED_WIN_GAP  = 0.25;
OLED_WIN_W    = GLASS_X + 2 * OLED_WIN_GAP;  // 16.5
OLED_WIN_H    = GLASS_Y + 2 * OLED_WIN_GAP;  // 23.5
OLED_POCKET_D = 1.0;                    // board seat depth from inner face
OLED_WIN_R    = 1.0;                    // aperture / pocket corner radius

// External retrofit OLED bezel (for existing bodies with the 20.5 × 28.5 cut).
// Drops in from outside (Z = 0); ±Y filler skirts seal the side gaps around
// the narrower JMD0.96 board without ever touching the glass.
OLED_BEZEL_FLANGE_T   = 1.00;  // proud of outer back face (Z = -1.0..0.0)
OLED_BEZEL_BORDER     = 1.80;  // frame border past the legacy 20.5×28.5 hole
OLED_BEZEL_CHAMFER    = 0.40;  // 45° outer edge chamfer
OLED_BEZEL_VIEW_X     = 15.0;  // viewing height (X); masks header & flex tail
OLED_BEZEL_VIEW_Y     = 23.0;  // viewing width (Y); clears 21.74 mm active area
OLED_BEZEL_SKIRT_Z    = 2.20;  // depth into the legacy ±Y side gaps (Z = 0..2.2)
OLED_BEZEL_FIT_X      = 0.10;  // per-side clearance in legacy 20.5 mm X span
OLED_BEZEL_FIT_Y      = 0.08;  // per-side press-fit in legacy 28.5 mm Y span
OLED_BEZEL_BOARD_CLR  = 25.5;  // clear inner Y span between filler skirts (>25.0)
OLED_BEZEL_LEAD_H     = 0.35;  // tip lead-in chamfer height on filler skirts

// Glass from outer face; board sits in the inner pocket.
OLED_GLASS_Z0 = 0.0;
OLED_GLASS_T  = GLASS_T;
OLED_PCB_Z0   = BACK_T - OLED_POCKET_D;
// Measured module: 27.37 x 27.71 x 2.82 mm, 10.68 mm including the rear pins.
OLED_PCB_T    = 2.82;
OLED_PCB_Z1   = OLED_PCB_Z0 + OLED_PCB_T;   // 4.02
OLED_PIN_REAR_H = 10.68 - OLED_PCB_T;       // 7.86 mm behind the PCB
OLED_PIN_Z0   = OLED_PCB_Z1;
OLED_PIN_Z1   = OLED_PIN_Z0 + OLED_PIN_REAR_H;
// 4-pin header on the +X rim (module rotated into the portrait cut). Wires
// are soldered through-hole and exit into the cavity; no glass-face stubs and
// no back-plate relief slot.
OLED_PIN_N         = 4;
OLED_PIN_PITCH     = 2.54;
OLED_PIN_X         = OLED_W / 2 - 1.3;  // inboard from +X board edge
OLED_PIN_Y0        = -3.81;             // first pin vs board centre (along Y)

// -----------------------------------------------------------------------------
// Camera / stack (caliper box)
// -----------------------------------------------------------------------------
// XIAO USB-C is on a short edge. Long axis along X so that short edge faces
// the case side wall (+X). The v1 harness is soldered: 28 AWG wires go into
// the freed header through-holes and exit flat along the board under the long
// edges, so the bay is four tall corner posts only (no long-edge rails).
//
// Measured on the pinned stack:
//   pin tip → XIAO board bottom  = 8.44 mm
//   XIAO PCB thickness           = 1.9 mm
//   pin tip → Sense/SD top       ≈ 17 mm (earlier caliper)
// STACK_STAND_H covers pin length plus a soldered wire bend. Female Dupont
// housings extend ~5 mm further below the pins and are NOT accommodated by the
// v6 bay — v1 solders into the through-holes instead.
//   See docs/wiring.md.
// Fit check: board had to overhang +X posts to reach the port wall
// (PCB→inner-wall was 2.5 mm). Shift stack +1.5 mm toward +X.
STACK_X0 =  9.2;          // inner short side (toward service / cell)
STACK_X1 = 31.2;          // USB end (short side), near +X cavity wall
STACK_Y0 = 10.0;          // −1 mm from prior pack
STACK_Y1 = 27.9;          // short-side width ~17.9
STACK_USB_X = STACK_X1;   // port face of the board
PORT_WALL_X =  W / 2;     // outer face of the USB/SD wall

// OLED centre: locked to the legacy 28.8 mm pocket datum so OLED_CX (17.5),
// OLED_CY (46.8), and SH_Y (46.8) stay identical across old and new bodies.
OLED_GAP_Y = 4.5;        // clear Sense clips + a little air before the cut
OLED_CX  = INNER_W / 2 - OLED_LEGACY_POCKET / 2 - 0.8;
OLED_CY  = STACK_Y1 + OLED_GAP_Y + OLED_LEGACY_POCKET / 2;
// Board / pocket outlines used by the OLED retainer lips.
OLED_X0  = OLED_CX - OLED_W / 2;          // 3.5
OLED_X1  = OLED_CX + OLED_W / 2;          // 31.5
OLED_Y0  = OLED_CY - OLED_H / 2;          // 32.8
OLED_Y1  = OLED_CY + OLED_H / 2;          // 60.8
OLED_POCKET_X0 = OLED_CX - OLED_POCKET_W / 2;  // 3.1
OLED_POCKET_X1 = OLED_CX + OLED_POCKET_W / 2;  // 31.9
OLED_POCKET_Y0 = OLED_CY - OLED_POCKET_H / 2;  // 32.4
OLED_POCKET_Y1 = OLED_CY + OLED_POCKET_H / 2;  // 61.2

// OLED retention: simple ±Y cantilever clips (no separate cap).
//   +Y: short fingers off the case inner wall, over the board +Y edge.
//   −Y: fingers float off the stack +Y edge-clip wall across OLED_GAP_Y
//       and catch the board −Y edge. X spans match the Sense edge clips
//       so the arms grow straight out of that holder.
// OLED_CLIP_ROOT_Y is bound after STACK_CLIP_* below.
OLED_CLIP_W     = 4.0;    // width along X
OLED_CLIP_T     = 1.0;    // arm thickness in Z
OLED_CLIP_LIP   = 1.10;   // bite over the true board edge
OLED_CLIP_CLEAR = 0.15;   // air above PCB top before arm underside
OLED_CLIP_Z0    = OLED_PCB_Z1 + OLED_CLIP_CLEAR;  // 4.17
OLED_CLIP_Z1    = OLED_CLIP_Z0 + OLED_CLIP_T;     // 5.17
assert(OLED_CLIP_Z0 > OLED_PCB_Z1,
       "OLED clips must sit above the PCB top");
assert(H - WALL - OLED_Y1 >= 1.0,
       "OLED +Y edge needs ≥1 mm to the case wall for a short clip");
assert(OLED_CLIP_LIP >= 0.8,
       "OLED clip lip must bite at least 0.8 mm over the board");
STACK_PIN_H   = 8.44;     // pin tip → XIAO board bottom
STACK_PCB_T   = 1.9;      // XIAO PCB thickness
STACK_STAND_H = 13.5;     // > pin length + soldered wire exit (NOT female Dupont); was 15.0
STACK_STAND_D = 4.0;      // thicker for tall posts
// Long-edge pads sit at the board edge; the soldered wire bundle occupies
// roughly the first STACK_PIN_KEEP_Y mm inboard. Post face must clear that:
// STACK_POST_INSET_Y ≥ keep-out + radius (= 5.0 min).
// At Y=6.0 on a 17.9 mm-wide board the two Ø4 posts still have ~1.9 mm gap.
STACK_PIN_KEEP_Y   = 3.0; // inboard envelope for pins + wire (per long edge)
STACK_POST_INSET_X = 2.5; // was 3.5; short edges have no pin row — sit nearer USB
STACK_POST_INSET_Y = 6.0; // keep-out 3.0 + radius 2.0 + 1.0 mm air
STACK_Z0     = BACK_T + STACK_STAND_H;                 // board bottom
STACK_PCB_Z1 = STACK_Z0 + STACK_PCB_T;                 // XIAO PCB top
// Sense/SD top ≈ pin-tip→SD (17) − pin length, measured from board bottom.
STACK_Z1     = STACK_Z0 + (17.0 - STACK_PIN_H);
// Sense board Z (posts support XIAO; clips catch Sense from underneath)
STACK_SENSE_Z0 = STACK_PCB_Z1 + 2.6;
STACK_SENSE_Z1 = STACK_Z1 - 0.7;
// Edge clips: Sense top is not flat (SD cage, connectors, buttons), so do
// NOT lip over the top. Walls sit outside the long edges; a thin finger
// springs into the XIAO↔Sense air gap and catches the XIAO top (Sense
// rides the B2B). Shorter walls (stop just above the catch) stay clear
// of the SD stack.
STACK_CLIP_T    = 1.2;    // flexing wall thickness
STACK_CLIP_L    = 5.0;    // length along X at each corner
// In-plane locating clearances. The board drops straight in from +Z; the
// walls only locate X/Y, they do not retain it vertically.
STACK_WALL_GAP  = 0.20;   // clip wall → true board edge, per side
STACK_END_GAP   = 0.10;   // X end-stop face → true board edge, per side
// Reach under the Sense edge. The wall sits STACK_WALL_GAP from the true board
// edge, so 1.6 mm gives a 1.1 mm bite under the Sense PCB (1.4 mm over XIAO).
STACK_CLIP_LIP  = 1.60;   // inward reach under Sense
STACK_CLIP_HOOK = 0.70;   // hook thickness in Z (fits in the 2.6 mm B2B gap)
// Hook in the XIAO↔Sense air gap. Pins are desoldered, so drop another
// 1.5 mm toward the XIAO top for a tighter hold (was Sense−0.30 → 19.90).
STACK_CLIP_XIAO_CLEAR = 0.10;  // air above XIAO top before hook underside
STACK_CLIP_LIP_Z0 = STACK_PCB_Z1 + STACK_CLIP_XIAO_CLEAR;  // 17.70
STACK_CLIP_LIP_Z1 = STACK_CLIP_LIP_Z0 + STACK_CLIP_HOOK;   // 18.40
STACK_CLIP_Z1     = STACK_CLIP_LIP_Z1 + 0.80;              // 19.20; wall just above hook
assert(STACK_CLIP_LIP_Z0 > STACK_PCB_Z1,
       "clip hook must stay above the XIAO board");
assert(STACK_CLIP_LIP_Z1 < STACK_SENSE_Z0,
       "clip hook must sit under the Sense board");
assert(STACK_CLIP_Z1 < STACK_SENSE_Z1 - 0.5,
       "clip wall must stop below the Sense top");
assert(STACK_WALL_GAP >= 0.10 && STACK_WALL_GAP <= 0.25,
       "clip wall clearance must be a printable slip fit");
assert(STACK_CLIP_LIP + STACK_Y0 - STACK_WALL_GAP > STACK_Y0 + 0.3 + 0.5,
       "clip hook must bite at least 0.5 mm under the Sense edge");
// −Y OLED arms root on the +Y face of the Sense edge-clip wall.
OLED_CLIP_ROOT_Y = STACK_Y1 + STACK_WALL_GAP + STACK_CLIP_T;  // 29.3
assert(OLED_Y0 - OLED_CLIP_ROOT_Y >= 3.0,
       "OLED −Y clips need span from the stack wall to the board");
CAM_CX   = 20.2;          // stack centre ((STACK_X0+STACK_X1)/2)
CAM_CY   = 18.95;         // stack centre in Y ((STACK_Y0+STACK_Y1)/2)
CAM_D    = 5.57;
CAM_S    = 8.07;
// Lid owns the camera: gentle slip-fit bore + bezel front shoulder + flat
// slide-in rear U-keeper (zero insertion force; replaces the stubby 2.1 mm
// cantilever clips that could not flex in PLA).
CAM_FIT  = 0.18;          // per-side gentle slip fit; U-keeper owns Z
CAM_CZ   = D_TOTAL + BEZEL_SEAT_D - CAM_D;   // 27.43
CAM_BORE = CAM_S + 2 * CAM_FIT;             // 8.43
CAM_LENS_Z = CAM_CZ + CAM_D + 0.5;

// USB-C + microSD wall openings (same +X short end, stacked in Z).
// Measured on the pinned stack edge:
//   USB-C shell ≈ 3.6 mm thick, on the XIAO
//   air above USB to SD underside ≈ 2.7 mm
//   microSD cage ≈ 1.06 mm at its thickest
USB_YC     = (STACK_Y0 + STACK_Y1) / 2;
USB_SHELL_W = 9.05;       // measured shell width along Y
USB_H      = 9.35;        // shell + 0.15/side; was 9.55 (+0.25/side)
USB_T      = 3.6;         // shell thickness
// Fit check: port mouths sit above board-bottom datum on the raised stack.
PORT_Z_LIFT = 0.8;        // was 1.8; photo still shows USB high in mouth
USB_Z0     = STACK_Z0 + PORT_Z_LIFT;
USB_Z1     = USB_Z0 + USB_T;
USB_RELIEF = 0.5;         // extra outer chamfer/recess per side

SD_YC      = USB_YC;      // same short-edge centreline; tweak if cage is offset
SD_H       = 11.47 + 2 * FIT_GAP;  // card/slot width along Y (v4 caliper + gap)
SD_T       = 1.06;        // cage thickness
SD_GAP_USB = 3.7;         // grows with USB drop so SD_Z0 stays put
SD_Z0      = USB_Z1 + SD_GAP_USB;
SD_Z1      = SD_Z0 + SD_T;
SD_RELIEF  = 0.4;

// Highest feature under the lid. The microSD cage mock sits above the nominal
// STACK_Z1, so all lid clearances and foam use this plane (24.86).
STACK_TOP = max([STACK_Z1, SD_Z1, STACK_SENSE_Z1 + 0.7]);

// -----------------------------------------------------------------------------
// XIAO/Sense in-plane location — fixed end stops, no fragile springs
//
// The four posts carry the stack and the edge clips catch the Sense underside,
// but nothing stopped the board sliding toward −X. Add:
//   • a fixed −X end-stop rib on the service-lane side, and
//   • a low +X ledge under the USB-C shell,
// both sized as a 0.10 mm/side slip fit to the true 9.2…31.2 mm board edge.
// No body-side spring or top ledge; edge clips catch Sense from underneath.
// -----------------------------------------------------------------------------
// −X stop: 1.10 mm rib at X 8.00…9.10, on the +X edge of the service lane.
// Y band 13.40…17.50 stays outside the soldered-wire keep-outs (Y 10…13 and
// Y 24.9…27.9) and clear of the shutter / I2C ribbon routes at Y 21.4+.
STACK_STOP_X0 = 8.00;
STACK_STOP_T  = 1.10;
STACK_STOP_X1 = STACK_STOP_X0 + STACK_STOP_T;   // 9.10; 0.10 from board at 9.2
STACK_STOP_Y0 = 13.40;
STACK_STOP_Y1 = 17.50;
STACK_STOP_Z0 = BACK_T - 0.01;                  // sink into the back plate
STACK_STOP_Z1 = 20.20;                          // above XIAO top, clear of Sense

// +X stop: ledge at the XIAO +X edge, tucked under the USB-C shell. It stops
// +X motion but sits entirely below the through-wall port opening (USB_Z0),
// so the plug path and the outer relief are unchanged.
STACK_XSTOP_X0 = STACK_X1 + STACK_END_GAP;      // 31.30
STACK_XSTOP_X1 = INNER_W / 2 + 0.01;            // 32.71; 0.01 into the wall
STACK_XSTOP_Y0 = USB_YC - USB_H / 2 + 0.30;     // 14.575
STACK_XSTOP_Y1 = USB_YC + USB_H / 2 - 0.30;     // 23.325
STACK_XSTOP_Z0 = STACK_Z0;                      // 15.70, XIAO underside
STACK_XSTOP_Z1 = USB_Z0 - 0.10;                 // 16.40, 0.10 under USB shell
STACK_XSTOP_GUSSET = 1.40;                      // 45° print-support gusset depth

assert(STACK_STOP_X1 <= STACK_X0 - 0.05,
       "−X stop must not intersect the XIAO board edge");
assert(STACK_XSTOP_X0 >= STACK_X1 + 0.05,
       "+X stop must not intersect the XIAO board edge");
assert(STACK_STOP_Y0 >= STACK_Y0 + STACK_PIN_KEEP_Y + 0.20,
       "−X stop intrudes into the −Y pin/wire keep-out");
assert(STACK_STOP_Y1 <= STACK_Y1 - STACK_PIN_KEEP_Y - 0.20,
       "−X stop intrudes into the +Y pin/wire keep-out");
assert(STACK_STOP_Z1 > STACK_PCB_Z1 + 0.50,
       "−X stop must rise above the XIAO edge it bears on");
assert(STACK_XSTOP_Z1 <= USB_Z0 - 0.05,
       "+X stop must stay below the USB-C through-wall opening");
assert(STACK_XSTOP_Z1 < SD_Z0 - SD_RELIEF - 0.20,
       "+X stop must stay below the microSD opening / relief");
assert(STACK_XSTOP_Y0 > USB_YC - USB_H / 2,
       "+X stop must sit under the USB shell, not across the opening");
assert(STACK_XSTOP_Y1 < USB_YC + USB_H / 2,
       "+X stop must sit under the USB shell, not across the opening");
assert(STACK_XSTOP_X1 <= PORT_WALL_X,
       "+X stop must not punch through the +X wall");
assert(USB_H > USB_SHELL_W + 0.20 && USB_H < USB_SHELL_W + 0.50,
       "USB opening must be a 0.10–0.25 mm/side slip fit on the shell");
assert(USB_RELIEF >= 0.30,
       "USB outer plug relief must be larger than the through opening");
assert(SD_H > 11.47 + 0.20,
       "microSD opening must clear the card/slot width");

// Lid-integrated XIAO/Sense −X backstop: rigid tapered buttress dropping from
// the lid underside (Z = D_BODY) behind the stack's −X edge so USB-C plug-in
// force is taken into the lid instead of flexing the thin 1.1 mm body rib
// (which also lets the Sense board shift/tilt and pop the microSD card).
// Drops onto already-printed bodies with a stepped relief pocket for the
// existing body rib (stack_minus_x_stop):
//   • Y 17.75..20.50 (spanning USB_YC = 18.95): direct nose down to Z 15.25,
//     bearing straight on both XIAO and Sense PCB edges at X = 9.10.
//   • Y 13.40..17.75: backs the body rib from behind at X = 7.85 below
//     Z = 20.45, then ramps out to X = 9.10 above it to brace the Sense PCB.
// All tapers shrink as the part grows upward in lid_print() — 100% support-free.
STACK_LID_STOP_GAP      = STACK_END_GAP;          // 0.10; matches body −X stop
STACK_LID_STOP_RIB_CLR  = 0.15;                   // X clearance behind body rib
STACK_LID_STOP_RIB_YCLR = 0.25;                   // +Y clearance past body rib
STACK_LID_STOP_RIB_ZCLR = 0.25;                   // +Z clearance above body rib
STACK_LID_STOP_T        = 3.30;                   // tip depth in X (vs 1.1 mm body rib)
STACK_LID_STOP_ROOT_T   = 7.10;                   // root depth in X at lid underside
STACK_LID_STOP_CHAMF    = 0.45;                   // bottom lead-in chamfer (self-align)
STACK_LID_STOP_X1       = STACK_X0 - STACK_LID_STOP_GAP;             // 9.10
STACK_LID_STOP_X0       = STACK_LID_STOP_X1 - STACK_LID_STOP_T;      // 5.80 (at tip)
STACK_LID_STOP_ROOT_X0  = STACK_LID_STOP_X1 - STACK_LID_STOP_ROOT_T; // 2.00 (at lid)
STACK_LID_STOP_RIB_X1   = STACK_STOP_X0 - STACK_LID_STOP_RIB_CLR;    // 7.85 (behind body rib)
STACK_LID_STOP_Y0       = STACK_STOP_Y0;                             // 13.40 (clears −Y pins)
STACK_LID_STOP_Y1       = 20.50;                                     // clears shutter/I2C wires
STACK_LID_STOP_RIB_Y1   = STACK_STOP_Y1 + STACK_LID_STOP_RIB_YCLR;   // 17.75
STACK_LID_STOP_RIB_Z1   = STACK_STOP_Z1 + STACK_LID_STOP_RIB_ZCLR;   // 20.45
STACK_LID_STOP_Z0       = STACK_Z0 - STACK_LID_STOP_CHAMF;           // 15.25 (flat starts at 15.70)

assert(STACK_LID_STOP_X1 <= STACK_X0 - 0.05,
       "lid stack backstop must not intersect the XIAO/Sense nominal edge");
assert(STACK_LID_STOP_RIB_X1 <= STACK_STOP_X0 - 0.10,
       "lid stack backstop relief must clear the existing body −X rib");
assert(STACK_LID_STOP_RIB_Y1 >= STACK_STOP_Y1 + 0.15,
       "lid stack backstop direct nose must clear the existing body −X rib in +Y");
assert(STACK_LID_STOP_RIB_Z1 >= STACK_STOP_Z1 + 0.15,
       "lid stack backstop upper step must clear the existing body −X rib top");
assert(STACK_LID_STOP_Z0 <= STACK_Z0 - 0.20,
       "lid stack backstop must reach below XIAO underside for full edge bearing");
assert(STACK_LID_STOP_ROOT_X0 > RTC_X1 + 2.0,
       "lid stack backstop root must stay clear of the RTC board/header");
assert(STACK_LID_STOP_Y0 >= STACK_Y0 + STACK_PIN_KEEP_Y + 0.20,
       "lid stack backstop intrudes into the −Y pin/wire keep-out");
assert(STACK_LID_STOP_Y1 <= STACK_Y1 - STACK_PIN_KEEP_Y - 1.0,
       "lid stack backstop must stay clear of the +Y pin/wire keep-out");

// -----------------------------------------------------------------------------
// Cell (datasheet body; curb uses CELL_SWELL)
// Bay +X face kisses the service lane (STACK_X0 − SERVICE_W).
// -----------------------------------------------------------------------------
CELL_X0  = -30.4;         // 32.5 mm body; −X wall side
CELL_X1  =  2.1;          // service / stack side (PCM / tabs; +2 vs tight coupon)
CELL_Y0  = 6.0;
CELL_Y1  = 57.0;
CELL_Z0  = 3.0;
CELL_Z1  = 9.3;
CELL_BAY_X0 = CELL_X0 - CELL_SWELL;
CELL_BAY_X1 = CELL_X1 + CELL_SWELL;
CELL_BAY_Y0 = CELL_Y0 - CELL_SWELL;
CELL_BAY_Y1 = CELL_Y1 + CELL_SWELL;

// Live service lane between bay and stack (follows CELL_X1 / STACK_X0).
LEFT_X1    = CELL_BAY_X1;
RIGHT_X0   = STACK_X0;
SERVICE_X0 = LEFT_X1;
SERVICE_X1 = RIGHT_X0;
SERVICE_W  = SERVICE_X1 - SERVICE_X0;
assert(SERVICE_W > 0, "cell bay overlaps stack — lower CELL_X1 or move STACK_X0");
// The −X stack stop eats the +X edge of the lane. Keep a real service corridor.
assert(STACK_STOP_X0 - SERVICE_X0 >= SERVICE_W_MIN,
       "−X stack stop must leave at least 4 mm of clear service lane");
assert(OLED_CY - OLED_POCKET_H / 2 >= STACK_Y1 + OLED_GAP_Y - 0.01,
       "OLED must sit +Y of the stack (side-by-side)");
assert(OLED_CY + OLED_POCKET_H / 2 <= H - WALL + 0.01,
       "OLED must fit under +Y inner wall");

// -----------------------------------------------------------------------------
// RTC (PCF8523 breakout — mezzanine over the pouch; X tracks cell)
// Board ~25×22; header on +X toward the service lane. Coin cup faces the lid
// (empty / jumpered in v1).
//
// Y-only bridge over the cell: two rails along the board ±X edges, feet in the
// unused pouch length south/north of the board. No X cross-spans — cell slides
// under the rails from a Y end. Board frame sits mid-span.
// -----------------------------------------------------------------------------
RTC_X0   = -26.07;
RTC_X1   = -1.1;
// Slide the board/frame along the fixed Y-only rails. The rails, their feet,
// and the mid-pouch gusset stay put (support bars); the corner seats and the
// XY fence travel with the board. Negative = toward the −Y wall.
RTC_SHIFT_Y = -15.0;
RTC_Y0   = 22.0 + RTC_SHIFT_Y;
RTC_Y1   = 43.7 + RTC_SHIFT_Y;
RTC_Z0   = 13.23;
// Measured RTC PCB thickness. The board is a slip fit between the seats and
// the front lips: 0.05 mm under the PCB and 0.10 mm over it = 0.15 mm total.
RTC_BOARD_T   = 1.62;
RTC_BOARD_Z0  = 16.8;
RTC_BOARD_Z1  = RTC_BOARD_Z0 + RTC_BOARD_T;  // 18.42
RTC_Z1        = RTC_BOARD_Z1;
RTC_SEAT_GAP  = 0.05;     // board underside to seat top
RTC_LIP_GAP   = 0.10;     // board top to lip underside
RTC_CLIP_Z1   = RTC_BOARD_Z0 - RTC_SEAT_GAP; // 16.75; seat top
RTC_SEAT_Z0   = RTC_CLIP_Z1 - 0.65;          // 16.10; underside of seats
RTC_FRAME_Z0 = 15.8;
RTC_FRAME_Z1 = RTC_BOARD_Z0 + 0.8;  // short XY fence beside the PCB
RTC_CLEAR_CELL = 1.5;     // air under spanning arms above CELL_Z1
RTC_DECK_Z0  = CELL_Z1 + RTC_CLEAR_CELL;  // 10.8
// XY fence around the board. Inner gets FIT_GAP/side so rrect corners do
// not bite the PCB; outer keeps ~0.8 mm wall for FDM.
RTC_FRAME_IN_W  = (RTC_X1 - RTC_X0) + 2 * FIT_GAP;  // 25.77
RTC_FRAME_IN_H  = (RTC_Y1 - RTC_Y0) + 2 * FIT_GAP;  // 22.50
RTC_FRAME_OUT_W = RTC_FRAME_IN_W + 1.6;               // 27.37
RTC_FRAME_OUT_H = RTC_FRAME_IN_H + 1.6;               // 24.10
RTC_FRAME_OUT_R = 1.0;
RTC_FRAME_IN_R  = 0.4;
RTC_CLIP_XY     = 2.3;
RTC_POST_D      = 2.5;    // south foot depth along Y (clears cell curb)
RTC_ARM_Z       = 2.2;    // rail thickness in Z
RTC_HDR_GAP_Y0  = 28.0 + RTC_SHIFT_Y;   // open +X fence for header pins / Dupont
RTC_HDR_GAP_Y1  = 38.0 + RTC_SHIFT_Y;
// Rail X bands = board ±X edges. The −X rail runs the full depth; the +X side
// is carried by cross-spans at the board ends, outside the pin row (Y9..24.2).
RTC_RAIL_XM0 = RTC_X0 - 0.6;                 // −X rail; reaches into the fence
RTC_RAIL_XM1 = RTC_RAIL_XM0 + RTC_CLIP_XY;
RTC_RAIL_XP0 = RTC_X1 - RTC_CLIP_XY;         // +X seat band (no long rail)
RTC_RAIL_XP1 = RTC_X1;
// South foot only. Stop 0.1 mm short of the cell-curb outer wall (Y 4.8).
RTC_FOOT_S1 = CELL_BAY_Y0 - 0.7;          // 4.7
RTC_FOOT_S0 = RTC_FOOT_S1 - RTC_POST_D;   // 2.2
// Fixed front retainer lips over the RTC board. The board is installed from
// the open front (+Z) and slides under the lips; the lips stop it sliding back
// out. The 1.0 mm overhang is a small unsupported bridge in the print; clean
// any droop before fitting the board.
RTC_LIP_X0   = -21.0;
RTC_LIP_X1   = -14.0;
RTC_LIP      = 1.0;      // inward reach from the fence inner face
RTC_LIP_T    = 1.0;      // shelf thickness
RTC_LIP_Z0   = RTC_BOARD_Z1 + RTC_LIP_GAP;  // 18.52; 0.10 over the PCB top
RTC_LIP_Z1   = RTC_LIP_Z0 + RTC_LIP_T;      // 19.52
// Gusset follows the board's north corner seat so it bears under a seat
// instead of dangling past the moved frame.
RTC_MID_Y1  = RTC_Y1 + 0.3;
RTC_MID_Y0  = RTC_MID_Y1 - 4.0;           // 4 mm wide bearing
RTC_MID_Z0  = RTC_DECK_Z0 + 0.01;         // 10.81; above cell + swell
RTC_MID_Z1  = RTC_SEAT_Z0 - 0.2;          // 15.7; under the board frame
RTC_MID_WALL_OLAP = 0.2;                  // grow into the -X wall
assert(RTC_DECK_Z0 + RTC_ARM_Z <= RTC_SEAT_Z0 + 0.01,
       "RTC rails must finish at/under the seat");
assert(RTC_CLIP_Z1 <= RTC_BOARD_Z0 + 0.01,
       "RTC clips must stay below the PCB");
assert(RTC_FOOT_S1 + 0.01 <= CELL_BAY_Y0,
       "RTC south feet must stay outside the bay");
assert(RTC_RAIL_XP1 < CELL_BAY_X1 + 0.01,
       "RTC +X rail must stay inside the cell bay");
assert(RTC_RAIL_XM0 > CELL_BAY_X0 - 0.01,
       "RTC −X rail must stay inside the cell bay");
assert(RTC_MID_Z0 > CELL_Z1 + CELL_SWELL + 0.2,
       "RTC mid bracket must clear the swollen pouch");
assert(RTC_MID_Z1 < RTC_BOARD_Z0 - 0.1,
       "RTC mid bracket must stay below the RTC board");
assert(RTC_FOOT_S0 >= WALL + 0.2,
       "RTC south foot must stay inside the cavity");
assert(RTC_LIP_X0 > RTC_X0 + 1.0,
       "RTC retainer lip must sit inside the board width");
assert(RTC_LIP_X1 < RTC_X1 - 5.0,
       "RTC retainer lip must clear the +X header");
assert(RTC_LIP_Z0 > RTC_BOARD_Z1 + 0.05,
       "RTC retainer lip must clear the PCB top");
assert(RTC_LIP_Z1 < D_BODY - 1.0,
       "RTC retainer lip must stay under the lid");
assert(RTC_LIP > FIT_GAP + 0.2,
       "RTC retainer lip must bite over the PCB edge");
assert(RTC_SEAT_GAP >= 0.03 && RTC_SEAT_GAP <= 0.10,
       "RTC seat clearance should be a snug FDM slip fit");
assert(RTC_LIP_GAP >= 0.08 && RTC_LIP_GAP <= 0.20,
       "RTC lip clearance should be a snug FDM slip fit");

// -----------------------------------------------------------------------------
// Shutter — +X sidewall, above the OLED in Z (same wall as USB/SD).
// 6×6 tactile seats in an open U-saddle; inner-flanged moving plunger slides
// through the square wall aperture so it has full click travel and cannot fall
// out. The lid's gusseted backstop finger drops between the ±2.7 mm solder
// legs behind the switch body to take press force and retain +Z (replaces the
// fixed body center post, which blocked pre-wired switch insertion).
// -----------------------------------------------------------------------------
BTN_XY        = 6.06;     // tactile body face (REQUIREMENTS.md)
BTN_H         = 3.40;     // body depth along −X into the cavity
BTN_ACT_H     = 0.90;     // round actuator stub past body face
BTN_GAP       = 0.35;     // per-side pocket / aperture clearance
BTN_SQ        = BTN_XY + 2 * BTN_GAP;          // ~6.76 square cut
BTN_FACE_PROUD = 1.50;    // square plunger proud of outer +X face
SADDLE_T      = 1.20;     // cheek / floor thickness
SADDLE_L      = 7.50;     // reach into cavity from inner +X wall
SADDLE_WALL_OLAP = 0.20;  // grow into the wall so the union is manifold
SADDLE_TOP_LIP = 0.55;    // cheek lip over the switch body (Z retention)
SADDLE_TOP_GAP = 0.10;    // air over BTN_XY before the lip bites
// Outer wall counterbore (preserved for visual bevel and compatibility with
// already-printed bodies).
SH_FLANGE_T    = 0.80;    // outer counterbore depth
SH_FLANGE_OVER = 1.00;    // per-side over BTN_SQ

// Inner-flanged moving plunger: installs from the inside through the 6.76 mm
// aperture, clears the saddle top lips, and catches on the inner +X wall above
// the saddle so it cannot fall out while still having >0.5 mm of click travel.
SH_PLUNGER_W        = 6.24;  // Y width (0.26/side glide in BTN_SQ)
SH_PLUNGER_H        = 6.10;  // Z height (clears floor and saddle top lips)
SH_PLUNGER_FLANGE_T = 0.75;  // inner retaining flange thickness in X
SH_PLUNGER_WALL_CLR = 0.05;  // resting air off inner +X wall
SH_PLUNGER_NECK_W   = 5.50;  // Y width passing between saddle top lips (5.96)
SH_PLUNGER_TAB_W    = 8.20;  // upper retaining flange width in Y (> BTN_SQ)
SH_PLUNGER_TAB_Z0   = 22.15; // starts above saddle top lips (22.03)
SH_PLUNGER_TAB_Z1   = 23.60; // upper flange top

// Centre on the OLED column in Y (locked at 46.8 across old and new bodies).
SH_Y     = OLED_CY;
SH_Z     = 18.5;
SH_INNER_X = INNER_W / 2;                 // cavity face of +X wall (32.70)
SH_OUTER_X = W / 2;                       // outer face of +X wall (34.50)

// Plunger sits against inner wall; actuator kisses plunger rear face; switch
// body sits inside the U-saddle behind the actuator.
SH_PLUNGER_X0 = SH_INNER_X - SH_PLUNGER_WALL_CLR - SH_PLUNGER_FLANGE_T; // 31.90
SH_PLUNGER_X1 = SH_OUTER_X + BTN_FACE_PROUD;                            // 36.00
SH_ACT_X1  = SH_PLUNGER_X0;                                             // 31.90
SH_ACT_X0  = SH_ACT_X1 - BTN_ACT_H;                                     // 31.00
SH_BODY_X1 = SH_ACT_X0;                                                 // 31.00
SH_BODY_X0 = SH_BODY_X1 - BTN_H;                                        // 27.60
SH_CAP_FLANGE_X0 = SH_OUTER_X - SH_FLANGE_T;
SH_CAP_FLANGE_X1 = SH_OUTER_X;
SH_CAP_X0  = SH_OUTER_X;
SH_CAP_X1  = SH_PLUNGER_X1;
SH_FLANGE_HALF = BTN_SQ / 2 + SH_FLANGE_OVER;
SH_LEG_X0  = SH_BODY_X0 - 3.1;            // solder legs toward cavity

// Lid-integrated backstop finger: drops straight between the ±2.7 mm solder
// legs behind SH_BODY_X0 when the lid closes, taking press force into the lid
// and capping +Z above the switch. Stops 0.68 mm above the saddle floor so any
// clipped center-post stub on an existing white body is cleared cleanly.
// Uses a continuous tapered −X buttress (no step at SH_STOP_CAP_Z0) so button
// presses load a deep blade rather than a thin vertical post across Z layers.
SH_STOP_GAP    = 0.10;                     // zero-preload clearance behind switch
SH_STOP_T      = 4.00;                     // tip depth in X (was 2.00)
SH_STOP_ROOT_T = 10.50;                    // root depth in X at lid underside
SH_STOP_W      = 2.40;                     // blade width in Y (clears ±2.7 legs)
SH_STOP_ROOT_W = 7.00;                     // root width in Y at lid underside
SH_STOP_CHAMF  = 0.35;                     // bottom lead-in chamfer (self-align)
SH_STOP_X1     = SH_BODY_X0 - SH_STOP_GAP; // 27.50
SH_STOP_X0     = SH_STOP_X1 - SH_STOP_T;   // 23.50 (at tip)
SH_STOP_ROOT_X0 = SH_STOP_X1 - SH_STOP_ROOT_T; // 17.00 (at lid underside)
SH_STOP_Z0     = SH_Z - BTN_SQ / 2 + 0.68; // 15.80 (0.68 mm above saddle floor)
SH_STOP_CAP_Z0 = SH_Z + BTN_SQ / 2 + 0.37; // 22.25 (0.22 mm above saddle top lips)
SH_STOP_CAP_X1 = SH_BODY_X1 - 0.20;        // 30.80 (1.10 mm clear of plunger flange)

assert(SH_Z - BTN_SQ / 2 - SADDLE_T >= OLED_PIN_Z1 + 1.0,
       "shutter saddle floor must clear OLED pin tops");
assert(SH_Y - BTN_SQ / 2 > SD_YC + SD_H / 2 + 1.0,
       "shutter square must clear microSD mouth");
assert(SH_Z + BTN_SQ / 2 < D_BODY - 1.0,
       "shutter square must stay under the lid seam");
assert(SH_FLANGE_T + 0.4 <= WALL,
       "shutter counterbore must leave wall material behind the flange");
assert(SH_FLANGE_OVER >= 0.6,
       "shutter flange must overhang the square aperture");
assert(SADDLE_TOP_LIP >= 0.4,
       "shutter top lip must be printable and catch the switch");
assert(SH_BODY_X0 > SH_INNER_X - SADDLE_L + 1.5,
       "tactile switch body must sit well inside the U-saddle");
assert(SH_STOP_W / 2 < 2.7 - 0.25 - 0.8,
       "lid shutter backstop finger must clear ±2.7 mm switch legs and solder");
assert(SH_STOP_CAP_X1 <= SH_PLUNGER_X0 - 0.8,
       "lid shutter hold-down must stay clear of the moving plunger flange");
assert(SH_STOP_Z0 > OLED_PIN_Z1 + 2.0,
       "lid shutter backstop tip must stay well above OLED pins");
assert(SH_STOP_ROOT_X0 > SERVICE_X1 + 2.0,
       "lid shutter backstop root must stay clear of the service lane");

// -----------------------------------------------------------------------------
// Antenna — caliper thickness; over the pouch (+Y end), clear of RTC in Y.
// No PLA tray: the ±Y rails/end stops hovered over the pouch and did not
// retain anything useful. Tape the flex to the pouch/curb; do not preload a
// tuned antenna with hard plastic.
// -----------------------------------------------------------------------------
ANT_L    = 37.21;
ANT_Y    = 8.0;
ANT_Z_T  = 1.48;
ANT_X0   = -INNER_W / 2 + 0.5;
ANT_X1   = ANT_X0 + ANT_L;
ANT_Y1   = CELL_Y1 - 0.5;         // 54.5; inside the curb
ANT_Y0   = ANT_Y1 - ANT_Y;        // 48.5; above RTC_Y1
ANT_Z0   = CELL_Z1 + 0.5;         // 9.8; above pouch swell
ANT_Z1   = ANT_Z0 + ANT_Z_T;
assert(ANT_Y0 + 0.01 >= RTC_Y1,
       "antenna must clear RTC in Y");
assert(RTC_Y1 + (RTC_FRAME_OUT_H - (RTC_Y1 - RTC_Y0)) / 2
       <= ANT_Y0 + 0.01,
       "RTC frame must clear antenna in Y");
// Antenna stays over the pouch (no Y clash with RTC).

// -----------------------------------------------------------------------------
// Battery curb + floor pad
//
// Curb: tall XY fence around the bay (was 0.9 mm — only a lip). Height reaches
// about halfway up a ~5.9 mm flat pouch so the cell cannot walk out sideways.
// No overhanging lips — LiPo swell must not fight hard plastic. +Z retention
// is foam strip / tape on the pouch top (replaces the removed PLA retainer
// bar, which cleared by ~0.3 mm and did not hold in practice).
//
// Floor pad: the pouch floats 0.8 mm above the back plate (CELL_Z0 = 3.0).
// The pad fills that gap so the cell has a flat, defined seat.
// -----------------------------------------------------------------------------
BAT_CURB_H         = 4.0;                     // from BACK_T; top ≈ CELL_Z0+3.2
BAT_CURB_Z1        = BACK_T + BAT_CURB_H;     // 6.2
BAT_PAD_T          = CELL_Z0 - BACK_T;        // 0.8; fills the modeled float
BAT_PAD_SEAT_CLR   = 0.02;                    // avoid a zero-volume tangency with the mock
BAT_PAD_GROW       = 0.10;                    // into the curb, for a clean union
BAT_PAD_R          = 1.40;
BAT_PAD_FINGER_X0  = CELL_X0 + 10.0;          // −20.4; matches the curb gap
BAT_PAD_FINGER_X1  = CELL_X1 - 1.5;           // 0.6; also clears the PCM mock
BAT_PAD_FINGER_Y0  = CELL_Y1 - 4.0;           // 53.0; service finger scoop

assert(BAT_CURB_H >= 3.0,
       "battery curb must rise enough to locate the pouch in XY");
assert(BAT_CURB_Z1 < CELL_Z1 - 0.5,
       "battery curb must stay below the pouch top (foam owns +Z)");
assert(BAT_CURB_Z1 < RTC_DECK_Z0 - 0.5,
       "battery curb must clear under the RTC deck");
assert(BAT_CURB_Z1 < ANT_Z0,
       "battery curb must stay below the antenna envelope");
assert(BAT_PAD_T + BACK_T <= CELL_Z0
       && BAT_PAD_T + BACK_T >= CELL_Z0 - 0.03,
       "battery floor pad must fill the modeled float");
assert(BAT_PAD_T - BAT_PAD_SEAT_CLR + BACK_T < CELL_Z0,
       "pad seat needs a print-safe clearance under the pouch");
assert(BAT_PAD_FINGER_Y0 < CELL_Y1,
       "finger scoop must start inside the pouch footprint");

// -----------------------------------------------------------------------------
// Boot / feet (for later lid / body cuts)
// -----------------------------------------------------------------------------
BOOT_D   = 2.5;
BOOT_SEP = 7.0;
BOOT_Y   = 29.9;
BOOT_Z   = D_TOTAL;
BOOT_X0  = 24.4;
BOOT_X1  = BOOT_X0 + BOOT_SEP;

FOOT_X   = -24.3;
FOOT_Y0  = 6.5;
FOOT_Y1  = H - 6.0;

// -----------------------------------------------------------------------------
// Lid — plain cover + large cantilever snaps + camera bore
//
// Case 04 Ø1.2 ball snaps printed as flattened bumps and never clicked; the
// Ø1.6 teardrop coupon was the same idea, still too small for 0.2 mm layers.
// These are rectangular through-wall hooks: thick tabs, tall catch faces, and
// a 45° lead-in on the top-outer corner so they flex past the rim lip.
//
// Camera bore: snug CAM_BORE through the lid + inward collar clear of the
// stack top, −X notch for the FPC. Lid owns the module — pre-seat into the
// bezel shoulder, rear clips catch from underneath. Outer face stays flat
// so lid_print() needs no supports.
// -----------------------------------------------------------------------------
CAM_TOWER_WALL   = 2.2;                         // collar wall around CAM_BORE
CAM_TOWER_W      = CAM_BORE + 2 * CAM_TOWER_WALL;  // ~12.83
CAM_TOWER_Z0     = STACK_TOP + 0.65;            // 25.51; clear of SD cage
CAM_RIBBON_NOTCH = 7.0;                         // > 6.2 mm FPC ribbon width
CAM_MOUTH_CHAMF  = 0.35;                        // gentle 45° mouth lead-in

// Flat slide-in rear camera keeper (enters from +X, rides in internal ±Y
// grooves, stops short of the −X FPC notch). Zero insertion force on the
// camera module; prints flat on the bed in ~1 min.
CAM_KEEPER_T     = 0.60;  // keeper plate thickness in Z (3× 0.20 mm layers; clears bridge droop in 1.08 mm slot)
CAM_KEEPER_CLR_Z = 0.10;  // air below camera rear (Z 27.43)
CAM_SLOT_H       = 1.08;  // groove height in Z (0.48 mm nominal clearance for 0.60 mm keeper)
CAM_SLOT_DEPTH   = 0.90;  // internal groove depth into each ±Y collar wall
CAM_SLOT_W       = CAM_BORE + 2 * CAM_SLOT_DEPTH; // 10.23 mm groove span
CAM_SLOT_Z1      = CAM_CZ - 0.04;                 // 27.39
CAM_SLOT_Z0      = CAM_SLOT_Z1 - CAM_SLOT_H;      // 26.31 (0.80 mm rail below)
CAM_SLOT_X0      = CAM_CX - CAM_BORE / 2 + 1.20;  // hard −X stop, clears FPC
CAM_KEEPER_Z1    = CAM_CZ - CAM_KEEPER_CLR_Z;     // 27.33
CAM_KEEPER_Z0    = CAM_KEEPER_Z1 - CAM_KEEPER_T;  // 26.73
CAM_KEEPER_W     = CAM_SLOT_W - 0.30;             // 9.93 (0.15/side glide)
CAM_KEEPER_X0    = CAM_SLOT_X0 + 0.15;            // 0.15 clear of −X stop
CAM_KEEPER_TAB_L = 2.40;                          // +X finger pull-tab length
CAM_KEEPER_X1    = CAM_CX + CAM_TOWER_W / 2 + CAM_KEEPER_TAB_L;
CAM_DETENT_BUMP  = 0.22;                          // gentle click detent per side
CAM_DETENT_X     = CAM_CX + CAM_BORE / 2 + 0.95;  // inside +X collar wall

// Separate front lens bezel (glues onto Z = D_TOTAL; keeps lid_print flat).
// Square pocket seats the body; circular lens aperture is the +Z shoulder.
BEZEL_OD         = 18.0;                        // base flange diameter
BEZEL_BARREL_D   = 17.2;                        // main barrel diameter
BEZEL_FRONT_D    = 16.0;                        // front face diameter (45° chamfer)
// BEZEL_H / BEZEL_SEAT_D are defined in the envelope block (CAM_CZ uses them).
BEZEL_LENS_D     = 7.8;                         // Ø7.1 lens + 0.35/side; < CAM_S

assert(CAM_FIT >= 0.12 && CAM_FIT <= 0.25,
       "camera bore should be a gentle slip fit; slide-in keeper retains Z");
assert(CAM_TOWER_Z0 > STACK_TOP + 0.6, "camera collar must clear the SD cage");
assert(CAM_TOWER_Z0 < D_BODY, "camera collar must extend below lid underside");
assert(CAM_CX + CAM_TOWER_W / 2 < INNER_W / 2 - 1.0,
       "camera collar must clear +X inner wall");
assert(CAM_KEEPER_X1 < INNER_W / 2 - 1.5,
       "camera keeper pull-tab must clear +X inner wall");
assert(CAM_CZ - STACK_TOP >= 0.8,
       "camera body must clear the SD cage when seated in the lid");
assert(abs((CAM_CZ + CAM_D) - (D_TOTAL + BEZEL_SEAT_D)) < 0.01,
       "camera front must seat on the bezel pocket shoulder");
assert(BEZEL_SEAT_D > 0.8 && BEZEL_SEAT_D < BEZEL_H - 0.6,
       "bezel seat needs depth for the body and a front lens wall");
assert(BEZEL_LENS_D < CAM_S - 0.2,
       "lens aperture must be smaller than the camera body (front stop)");
assert(CAM_SLOT_Z0 - CAM_TOWER_Z0 >= 0.70,
       "collar retaining rail below keeper slot must be ≥0.7 mm (printable)");
assert(CAM_SLOT_Z1 < CAM_CZ && CAM_KEEPER_Z1 < CAM_CZ,
       "keeper and slot must sit below the camera rear face");
assert(CAM_TOWER_WALL - CAM_SLOT_DEPTH >= 1.1,
       "outer ±Y collar wall outside keeper groove must stay ≥1.1 mm solid");

// -----------------------------------------------------------------------------
// Lid snaps
// -----------------------------------------------------------------------------
SNAP_TAB_T     = 1.8;     // tab thickness (flexes toward the cavity)
SNAP_TAB_W     = 14.0;    // along the wall
SNAP_TAB_DROP  = 8.0;     // hangs this far below the lid underside
SNAP_HOOK_OUT  = 1.5;     // into the wall (WALL = 1.8)
SNAP_CATCH_H   = 2.8;     // vertical catch face (~14 layers)
SNAP_CHAMFER   = 1.5;     // 45° insertion chamfer (= SNAP_HOOK_OUT)
SNAP_CLEAR     = 0.30;    // tab face inset from the inner wall
SNAP_WIN_GAP_W = 0.60;    // window wider than the tab (total)
SNAP_WIN_GAP_H = 0.50;    // window taller than the hook block (total)
SNAP_WIN_Z_DROP = 0.80;   // drop windows in -Z to pull lid tight against rim

// Four snaps: ±Y mid-sides, −X mid, +X between SD mouth and shutter.
SNAP_X_MID = 0.0;
SNAP_Y_MID = H / 2;
SNAP_XP_Y  = 34.0;

// Hook Z when the lid is seated (underside at Z = D_BODY).
SNAP_HOOK_Z1 = D_BODY - (SNAP_TAB_DROP - SNAP_CHAMFER - SNAP_CATCH_H);
SNAP_HOOK_Z0 = SNAP_HOOK_Z1 - SNAP_CATCH_H;
SNAP_TIP_Z0  = SNAP_HOOK_Z0 - SNAP_CHAMFER;
SNAP_WIN_Z0  = SNAP_HOOK_Z0 - SNAP_WIN_GAP_H / 2 - SNAP_WIN_Z_DROP;
SNAP_WIN_Z1  = SNAP_HOOK_Z1 + SNAP_WIN_GAP_H / 2 - SNAP_WIN_Z_DROP;

assert(SNAP_TIP_Z0 > BACK_T + 1.0, "snap tabs must clear the back plate");
assert(SNAP_WIN_Z1 < D_BODY - 0.4, "snap windows must sit under the rim lip");
assert(SNAP_XP_Y - SNAP_TAB_W / 2 > SD_YC + SD_H / 2 + 1.0,
       "+X snap must clear the microSD mouth");
assert(SNAP_XP_Y + SNAP_TAB_W / 2 < SH_Y - BTN_SQ / 2 - 1.0,
       "+X snap must clear the shutter square");
assert(SNAP_XP_Y + SNAP_TAB_W / 2 < SH_Y - SH_STOP_ROOT_W / 2 - 1.0,
       "+X snap must clear the shutter backstop root");

// -----------------------------------------------------------------------------
// Helpers
// -----------------------------------------------------------------------------
module rrect(w, h, r = 5) {
    offset(r = r) square([w - 2 * r, h - 2 * r], center = true);
}

module boxv(x0, y0, z0, x1, y1, z1) {
    translate([x0, y0, z0]) cube([x1 - x0, y1 - y0, z1 - z0]);
}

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

// -----------------------------------------------------------------------------
// Components (mocks) — step 1
// -----------------------------------------------------------------------------
module stack_pcb() {
    // XIAO board (long axis X, USB at STACK_USB_X / +X)
    boxv(STACK_X0 + 0.1, STACK_Y0 + 0.1, STACK_Z0,
         STACK_X1 - 0.1, STACK_Y1 - 0.1, STACK_PCB_Z1);
    // Sense board (B2B above XIAO; top ≈ STACK_Z1 at SD)
    boxv(STACK_X0 + 0.3, STACK_Y0 + 0.3, STACK_SENSE_Z0,
         STACK_X1 - 0.3, STACK_Y1 - 0.3, STACK_SENSE_Z1);
    // Camera connector (rough, near CAM_*)
    boxv(CAM_CX - 3.0, CAM_CY - 2.0, STACK_SENSE_Z1,
         CAM_CX + 3.0, CAM_CY + 2.0, STACK_SENSE_Z1 + 0.7);
    // microSD cage on the Sense board, mouth toward the +X wall (above USB)
    boxv(STACK_USB_X - 12.0, SD_YC - SD_H / 2 + 0.3, SD_Z0,
         STACK_USB_X + 0.2, SD_YC + SD_H / 2 - 0.3, SD_Z1);
    // Reset / boot near the inner short end
    boxv(STACK_X0 + 2.8, (STACK_Y0 + STACK_Y1) / 2 - 3.5, STACK_SENSE_Z1,
         STACK_X0 + 4.0, (STACK_Y0 + STACK_Y1) / 2 - 2.9, STACK_SENSE_Z1 + 0.7);
    boxv(STACK_X0 + 2.8, (STACK_Y0 + STACK_Y1) / 2 + 2.9, STACK_SENSE_Z1,
         STACK_X0 + 4.0, (STACK_Y0 + STACK_Y1) / 2 + 3.5, STACK_SENSE_Z1 + 0.7);
}

module stack_metal() {
    // Real shell is 9.05 mm; the wall opening uses USB_H (0.15/side).
    y0 = USB_YC - USB_SHELL_W / 2;
    y1 = USB_YC + USB_SHELL_W / 2;
    difference() {
        union() {
            // USB-C on the short +X end, out toward the case wall
            boxv(STACK_USB_X - 0.3, y0, USB_Z0 + 0.05, PORT_WALL_X, y1, USB_Z1);
        }
        boxv(STACK_USB_X + 0.1, y0 + 0.8, USB_Z0 + 0.6,
             PORT_WALL_X - 0.6, y1 - 0.8, USB_Z1 - 0.55);
    }
}

module sd_card() {
    // Card extending out the +X wall through the SD slot (above USB)
    boxv(STACK_USB_X - 1.5, SD_YC - 5.5, SD_Z0,
         PORT_WALL_X + 2.5, SD_YC + 5.5, SD_Z1);
}

module usb_inner() {
    boxv(PORT_WALL_X - 1.65, USB_YC - 3.5, USB_Z0 - 0.2,
         PORT_WALL_X - 1.0, USB_YC + 3.5, USB_Z0 + 1.8);
}

module camera_module() {
    boxv(CAM_CX - CAM_S / 2, CAM_CY - CAM_S / 2, CAM_CZ,
         CAM_CX + CAM_S / 2, CAM_CY + CAM_S / 2, CAM_CZ + CAM_D);
    translate([CAM_CX, CAM_CY, CAM_LENS_Z])
        cylinder(h = 1.2, d = 7.1, $fn = 48);
}

module lens_glass() {
    translate([CAM_CX, CAM_CY, CAM_LENS_Z + 2.18])
        cylinder(h = 0.20, d = 7.6, $fn = 48);
}

module lens_barrel() {
    // Barrel seats on the bezel's front face, not on the camera datum. This
    // keeps the cosmetic barrel out of the bezel when the camera is seated.
    z0 = D_TOTAL + BEZEL_H;
    translate([CAM_CX, CAM_CY, 0]) difference() {
        rotate_extrude($fn = 64)
            polygon(points = [
                [0.0, z0], [10.125, z0], [10.125, z0 + 0.95],
                [9.675, z0 + 0.95], [9.675, z0 + 2.40],
                [9.225, z0 + 2.75], [0.0, z0 + 2.75]
            ]);
        translate([0, 0, z0 - 0.10]) cylinder(h = 2.9, d = 8.5, $fn = 64);
        for (a = [0:30:330])
            rotate([0, 0, a]) translate([9.6, 0, z0 + 1.05])
                cylinder(h = 1.25, d = 1.0, $fn = 12);
    }
}

module oled_pcb() {
    boxv(OLED_CX - OLED_W / 2, OLED_CY - OLED_H / 2, OLED_PCB_Z0,
         OLED_CX + OLED_W / 2, OLED_CY + OLED_H / 2, OLED_PCB_Z1);
    for (i = [0:OLED_PIN_N - 1]) {
        px = OLED_CX + OLED_PIN_X;
        py = OLED_CY + OLED_PIN_Y0 + i * OLED_PIN_PITCH;
        // Through-hole wires / pins on the cavity side.
        translate([px, py, OLED_PIN_Z0])
            cylinder(h = OLED_PIN_Z1 - OLED_PIN_Z0, d = 0.6, $fn = 12);
    }
}

module oled_glass() {
    translate([OLED_CX, OLED_CY, OLED_GLASS_Z0])
        linear_extrude(height = OLED_GLASS_T)
            rrect(GLASS_X, GLASS_Y, 0.5);
}

module battery() {
    hull() {
        for (x = [CELL_X0 + 1.5, CELL_X1 - 1.5])
            for (y = [CELL_Y0 + 1.5, CELL_Y1 - 1.5])
                translate([x, y, CELL_Z0]) cylinder(h = CELL_Z1 - CELL_Z0, d = 3.0, $fn = 24);
    }
    // PCM / tabs on the service-facing (+X) end of the pouch
    boxv(CELL_X1 - 12.0, CELL_Y1 - 4.0, CELL_Z0 - 0.2,
         CELL_X1 - 2.0, CELL_Y1 - 1.2, CELL_Z1 + 0.2);
}

module battery_label() {
    translate([(CELL_X0 + CELL_X1) / 2, (CELL_Y0 + CELL_Y1) / 2, CELL_Z1 + 0.03])
        linear_extrude(height = 0.12)
            rrect(20.0, 13.0, 1.2);
}

module rtc_pcb() {
    boxv(RTC_X0, RTC_Y0, RTC_BOARD_Z0, RTC_X1, RTC_Y1, RTC_BOARD_Z1);
    boxv(RTC_X1 - 5.0, RTC_Y0 + 7.0, 15.5,
         RTC_X1, RTC_Y0 + 12.0, RTC_BOARD_Z0);
    boxv(RTC_X0 + 8.0, RTC_Y0 + 9.0, 15.9,
         RTC_X0 + 11.0, RTC_Y0 + 11.0, RTC_BOARD_Z0);
    boxv(RTC_X0 + 2.0, RTC_Y0 + 4.0, 16.3,
         RTC_X0 + 5.0, RTC_Y0 + 6.0, RTC_BOARD_Z0);
    boxv(RTC_X0 + 2.0, RTC_Y0 + 16.0, 16.3,
         RTC_X0 + 5.0, RTC_Y0 + 18.0, RTC_BOARD_Z0);
    for (dy = [2.0:2.54:17.2]) {
        translate([RTC_X1 - 1.0, RTC_Y0 + dy, 12.0])
            cylinder(h = 3.4, d = 0.6, $fn = 12);
        translate([RTC_X1 - 3.0, RTC_Y0 + dy, 12.0])
            cylinder(h = 3.4, d = 0.6, $fn = 12);
    }
}

module rtc_metal() {
    for (dy = [2.0:2.54:17.2]) {
        translate([RTC_X1 - 1.0, RTC_Y0 + dy, 15.4])
            cylinder(h = 1.6, d = 0.75, $fn = 12);
        translate([RTC_X1 - 3.0, RTC_Y0 + dy, 15.4])
            cylinder(h = 1.6, d = 0.75, $fn = 12);
    }
}

// Inner-flanged moving shutter plunger: slides through the 6.76 mm wall
// aperture from the inside before dropping the tactile switch behind it.
// Upper inner flange catches against the inner +X wall above the saddle top
// lips so it cannot fall out, while still allowing >0.5 mm of inward travel.
module shutter_cap() {
    z0 = SH_Z - SH_PLUNGER_H / 2 - 0.07; // 15.38; 0.26 above saddle floor
    z1 = z0 + SH_PLUNGER_H;              // 21.48; 0.15 below saddle top lips
    fx1 = SH_PLUNGER_X0 + SH_PLUNGER_FLANGE_T; // 32.65
    chamf = 0.35;
    // Main plunger shaft through the wall, chamfered outer finger face.
    hull() {
        boxv(SH_PLUNGER_X0, SH_Y - SH_PLUNGER_W / 2, z0,
             SH_PLUNGER_X1 - chamf, SH_Y + SH_PLUNGER_W / 2, z1);
        boxv(SH_PLUNGER_X1 - 0.05,
             SH_Y - SH_PLUNGER_W / 2 + chamf, z0 + chamf,
             SH_PLUNGER_X1,
             SH_Y + SH_PLUNGER_W / 2 - chamf, z1 - chamf);
    }
    // Neck rising between the saddle top lips (5.50 mm < 5.96 mm gap).
    boxv(SH_PLUNGER_X0, SH_Y - SH_PLUNGER_NECK_W / 2, z1 - 0.05,
         fx1, SH_Y + SH_PLUNGER_NECK_W / 2, SH_PLUNGER_TAB_Z0 + 0.05);
    // Upper inner retaining flange (catches inner +X wall above saddle lips).
    boxv(SH_PLUNGER_X0, SH_Y - SH_PLUNGER_TAB_W / 2, SH_PLUNGER_TAB_Z0,
         fx1, SH_Y + SH_PLUNGER_TAB_W / 2, SH_PLUNGER_TAB_Z1);
}

// Print with the flat −X rear face on the bed (Z = 0), plunger pointing up —
// 100% flat bed contact, zero overhangs, zero supports.
module shutter_cap_print() {
    rotate([0, -90, 0])
        translate([-SH_PLUNGER_X0, -SH_Y, -SH_Z])
            shutter_cap();
}

module switch_body() {
    boxv(SH_BODY_X0, SH_Y - BTN_XY / 2, SH_Z - BTN_XY / 2,
         SH_BODY_X1, SH_Y + BTN_XY / 2, SH_Z + BTN_XY / 2);
    // Round actuator toward +X (under the square plunger).
    translate([SH_ACT_X0, SH_Y, SH_Z]) rotate([0, 90, 0])
        cylinder(h = BTN_ACT_H, d = 3.5, $fn = 24);
}

module switch_legs() {
    for (y = [SH_Y - 2.7, SH_Y + 2.7])
        for (z = [SH_Z - 2.7, SH_Z + 2.7])
            boxv(SH_LEG_X0, y - 0.25, z - 0.25,
                 SH_BODY_X0, y + 0.25, z + 0.25);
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

module flex_cable() {
    ribbon([[STACK_USB_X - 8.7, 26.0, STACK_Z1],
            [STACK_USB_X - 8.7, 27.2, STACK_Z1 + 0.6],
            [CAM_CX + 0.05, 27.2, CAM_CZ - 2.3],
            [CAM_CX, 25.4, CAM_CZ - 0.1]], 6.2, 0.35);
}

module i2c_ribbon() {
    ribbon([[RTC_X1 - 1.5, 30.0 + RTC_SHIFT_Y, 16.6],
            [SERVICE_X0 - 0.5, 32.0 + RTC_SHIFT_Y, 13.5],
            [SERVICE_X1 - 4.0, 27.0, STACK_PCB_Z1 + 2.0],
            [STACK_X0 - 0.2, 24.0, STACK_PCB_Z1 + 1.0]], 4.2, 0.35);
}

module oled_ribbon() {
    // Exit from the +X header toward the stack (−Y).
    ribbon([[OLED_CX + OLED_PIN_X, OLED_CY, 6.0],
            [OLED_CX, STACK_Y1 + 0.7, STACK_Z0 + 2.0],
            [STACK_X0 + 1.2, 29.2, STACK_PCB_Z1 + 1.0]], 4.6, 0.35);
}

module battery_wires() {
    // Route to BAT pads on the XIAO back; stay clear of the wire air under pins.
    wire([[CELL_X1 - 0.5, CELL_Y1 - 1.0, 9.4],
          [SERVICE_X0 + 0.5, 50.0, 8.0],
          [SERVICE_X0 + 0.5, 12.0, STACK_Z0 - 2.0],
          [STACK_X0 - 2.0, 9.4, STACK_Z0 - 1.0],
          [STACK_X0 + 1.5, 9.0, STACK_Z0 - 0.5]], 1.0);
    wire([[CELL_X1 - 2.3, CELL_Y1 - 1.0, 9.4],
          [SERVICE_X0 - 0.7, 50.0, 7.6],
          [SERVICE_X0 - 0.7, 13.0, STACK_Z0 - 2.4],
          [STACK_X0 - 4.0, 10.4, STACK_Z0 - 1.4],
          [STACK_X0 + 1.5, 10.4, STACK_Z0 - 0.5]], 1.0);
}

module shutter_wire() {
    // From +X sidewall switch down the service lane to the stack (D0).
    wire([[SH_BODY_X0 - 0.2, SH_Y, SH_Z - 2.8],
          [SERVICE_X1 - 1.0, SH_Y - 4.0, SH_Z - 4.0],
          [SERVICE_X1 - 1.0, 36.0, 6.0],
          [SERVICE_X1 - 1.0, 24.0, STACK_Z0 - 1.0],
          [STACK_X0 - 0.2, 22.0, STACK_Z0 + 0.5]], 1.1);
}

module components() {
    if (show_components) {
        if (show_stack) {
            stack_pcb();
            stack_metal();
            stack_pin_keepouts();
            sd_card();
            usb_inner();
        }
        if (show_camera) {
            camera_module();
            lens_barrel();
            lens_glass();
            flex_cable();
        }
        if (show_oled) {
            oled_pcb();
            oled_glass();
            if (show_wires) oled_ribbon();
        }
        if (show_battery) {
            battery();
            battery_label();
            if (show_wires) battery_wires();
        }
        if (show_rtc) {
            rtc_pcb();
            rtc_metal();
            if (show_wires) i2c_ribbon();
        }
        if (show_shutter) {
            switch_body();
            switch_legs();
            if (show_wires) shutter_wire();
        }
        if (show_antenna) {
            antenna();
            antenna_trace();
        }
    }
}

// -----------------------------------------------------------------------------
// Holders — step 2
// -----------------------------------------------------------------------------
// Raised curb on the back plate. Inner opening = cell + CELL_SWELL per side.
// XY locate only; foam/tape holds +Z. Finger gap at +Y for pouch removal.
module battery_curb() {
    cx = (CELL_BAY_X0 + CELL_BAY_X1) / 2;
    cy = (CELL_BAY_Y0 + CELL_BAY_Y1) / 2;
    difference() {
        translate([0, 0, BACK_T]) linear_extrude(height = BAT_CURB_H)
            difference() {
                translate([cx, cy])
                    rrect(CELL_BAY_X1 - CELL_BAY_X0 + 1.0,
                          CELL_BAY_Y1 - CELL_BAY_Y0 + 1.2, 2.0);
                translate([cx, cy])
                    rrect(CELL_BAY_X1 - CELL_BAY_X0,
                          CELL_BAY_Y1 - CELL_BAY_Y0, 1.5);
            }
        // Finger gap at the top (high-Y) edge of the curb
        boxv(CELL_X0 + 10.0, CELL_Y1 - 3.0, BACK_T - 0.1,
             CELL_X1 - 6.0, CELL_BAY_Y1 + 1.0, BAT_CURB_Z1 + 0.2);
    }
}

// Printed floor pad: fills the 0.8 mm float under the pouch. The +Y scoop is
// aligned with the curb finger gap so the pouch edge can still be picked up
// for service.
module battery_floor_pad() {
    cx = (CELL_BAY_X0 + CELL_BAY_X1) / 2;
    cy = (CELL_BAY_Y0 + CELL_BAY_Y1) / 2;
    difference() {
        translate([0, 0, BACK_T - 0.01])
            linear_extrude(height = BAT_PAD_T - BAT_PAD_SEAT_CLR + 0.01)
                translate([cx, cy])
                    rrect(CELL_BAY_X1 - CELL_BAY_X0 + 2 * BAT_PAD_GROW,
                          CELL_BAY_Y1 - CELL_BAY_Y0 + 2 * BAT_PAD_GROW,
                          BAT_PAD_R);
        boxv(BAT_PAD_FINGER_X0, BAT_PAD_FINGER_Y0, BACK_T - 0.10,
             BAT_PAD_FINGER_X1, CELL_BAY_Y1 + BAT_PAD_GROW + 1.0,
             CELL_Z0 + 0.10);
    }
}

// Pin + wire keep-outs under the long edges (visual / collision check).
module stack_pin_keepouts() {
    for (y0 = [STACK_Y0, STACK_Y1 - STACK_PIN_KEEP_Y])
        boxv(STACK_X0 + 0.2, y0, BACK_T + 0.2,
             STACK_X1 - 0.2, y0 + STACK_PIN_KEEP_Y, STACK_Z0 - 0.2);
}

// XIAO corner posts: board sits at STACK_Z0 so header pins + soldered wires
// hang in free air under the long edges. No ±Y rails (those hit the headers).
// Posts are inset past the pin/wire envelope; Sense-edge clips retain.
module stack_corner_posts() {
    assert(STACK_POST_INSET_Y >= STACK_PIN_KEEP_Y + STACK_STAND_D / 2,
           "STACK_POST_INSET_Y too small for pin/wire keep-out");
    for (x = [STACK_X0 + STACK_POST_INSET_X, STACK_X1 - STACK_POST_INSET_X])
        for (y = [STACK_Y0 + STACK_POST_INSET_Y, STACK_Y1 - STACK_POST_INSET_Y])
            translate([x, y, BACK_T])
                cylinder(h = STACK_STAND_H, d = STACK_STAND_D, $fn = 24);
}

// Four corner clips on the ±Y long edges. Walls sit outside the board so
// under-board wires stay clear. Hooks sit just above the XIAO top in the
// B2B air gap (pins desoldered) — avoids the lumpy Sense top / SD cage.
// USB (+X) open.
module stack_edge_clips() {
    y_out0 = STACK_Y0 - STACK_WALL_GAP;     // board-side face of -Y wall
    y_out1 = STACK_Y1 + STACK_WALL_GAP;
    // -X end: clean Sense edge. +X end: keep hooks but park them inboard
    // of the SD mouth so the cage is not fighting the catch.
    x_spans = [
        [STACK_X0 + 1.5, STACK_X0 + 1.5 + STACK_CLIP_L],
        [STACK_X1 - 3.0 - STACK_CLIP_L, STACK_X1 - 3.0]
    ];

    for (xs = x_spans) {
        x0 = xs[0];
        x1 = xs[1];
        // -Y wall + under-Sense hook
        boxv(x0, y_out0 - STACK_CLIP_T, BACK_T, x1, y_out0, STACK_CLIP_Z1);
        boxv(x0, y_out0, STACK_CLIP_LIP_Z0,
             x1, y_out0 + STACK_CLIP_LIP, STACK_CLIP_LIP_Z1);
        // +Y wall + under-Sense hook
        boxv(x0, y_out1, BACK_T, x1, y_out1 + STACK_CLIP_T, STACK_CLIP_Z1);
        boxv(x0, y_out1 - STACK_CLIP_LIP, STACK_CLIP_LIP_Z0,
             x1, y_out1, STACK_CLIP_LIP_Z1);
    }
}

// OLED ±Y retainer clips. Board drops into the pocket from the cavity and
// seats under these lips. +Y fingers come off the case sidewall; −Y fingers
// float off the Xiao/Sense edge-clip wall. X centres match those walls.
module oled_clips() {
    y_wall = H - WALL;
    z0 = OLED_CLIP_Z0;
    z1 = OLED_CLIP_Z1;
    // Same X spans as stack_edge_clips so −Y arms grow out of that holder.
    x_spans = [
        [STACK_X0 + 1.5, STACK_X0 + 1.5 + STACK_CLIP_L],
        [STACK_X1 - 3.0 - STACK_CLIP_L, STACK_X1 - 3.0]
    ];

    for (xs = x_spans) {
        cx = (xs[0] + xs[1]) / 2;
        x0 = cx - OLED_CLIP_W / 2;
        x1 = cx + OLED_CLIP_W / 2;

        // +Y sidewall clip: short finger into the cavity over the board.
        y_tip_p = OLED_Y1 - OLED_CLIP_LIP;
        boxv(x0, y_tip_p, z0, x1, y_wall + 0.01, z1);

        // −Y Xiao-holder clip: arm across the gap + lip over the board.
        // 45° gusset under the free span only (stops at the pocket rim) so
        // the overhang prints cleanly with the back on the bed.
        y_tip_m = OLED_Y0 + OLED_CLIP_LIP;
        boxv(x0, OLED_CLIP_ROOT_Y - 0.01, z0, x1, y_tip_m, z1);
        hull() {
            boxv(x0, OLED_CLIP_ROOT_Y - 0.01, z0 - OLED_CLIP_T,
                 x1, OLED_CLIP_ROOT_Y + 0.05, z1);
            boxv(x0, OLED_POCKET_Y0 - 0.15, z0,
                 x1, OLED_POCKET_Y0, z1);
        }
    }
}

// Fixed −X end stop. A rigid rib on the service-lane edge of the stack; the
// XIAO short edge lands against its +X face. Nothing flexes, so it cannot be
// over-travelled or fatigued. It stops 1.1 mm above the XIAO top and is far
// below the lid retainer (Z25.36).
module stack_minus_x_stop() {
    boxv(STACK_STOP_X0, STACK_STOP_Y0, STACK_STOP_Z0,
         STACK_STOP_X1, STACK_STOP_Y1, STACK_STOP_Z1);
}

// Fixed +X end stop. A wall-attached ledge under the USB-C shell; its −X face
// is 0.10 mm off the XIAO +X edge. The underside is a 45° gusset so the
// 1.4 mm cantilever prints cleanly on the body's back-on-bed orientation.
module stack_plus_x_stop() {
    hull() {
        boxv(STACK_XSTOP_X0, STACK_XSTOP_Y0, STACK_XSTOP_Z0,
             STACK_XSTOP_X0 + 0.10, STACK_XSTOP_Y1, STACK_XSTOP_Z1);
        boxv(STACK_XSTOP_X1 - 0.11, STACK_XSTOP_Y0,
             STACK_XSTOP_Z0 - STACK_XSTOP_GUSSET,
             STACK_XSTOP_X1, STACK_XSTOP_Y1, STACK_XSTOP_Z1);
    }
}

// PCF8523 mezzanine — Y-only rails over the pouch.
//   South feet only; both rails now stop at the relocated north seat.
//   Two rails south→north; board frame mid-span. No X cross-spans.
module rtc_cradle() {
    cx = (RTC_X0 + RTC_X1) / 2;
    cy = (RTC_Y0 + RTC_Y1) / 2;
    xm0 = RTC_RAIL_XM0;
    xm1 = RTC_RAIL_XM1;
    xp0 = RTC_RAIL_XP0;
    xp1 = RTC_RAIL_XP1;
    // +X seats stay outside the header pin row.
    seat_yp_s1 = 23.4 + RTC_SHIFT_Y;
    seat_yp_n0 = 40.5 + RTC_SHIFT_Y;
    // Rails stop at the north seat; the old +Y tails carried nothing.
    rail_y1 = RTC_Y1 + 0.3;
    arm_z1 = RTC_SEAT_Z0 + 0.01;   // 0.01 into the seats for a manifold union
    arm_z0 = arm_z1 - RTC_ARM_Z;
    z_join = BACK_T - 0.01;

    y_in0  = cy - RTC_FRAME_IN_H / 2;    // 6.6
    y_out0 = cy - RTC_FRAME_OUT_H / 2;   // 5.8
    y_in1  = cy + RTC_FRAME_IN_H / 2;    // 29.1
    y_out1 = cy + RTC_FRAME_OUT_H / 2;   // 29.9

    difference() {
        union() {
            // South foot pair, both shortened to clear the cell curb. The +X
            // foot is tied to the south cross-span by a short rail.
            boxv(xm0, RTC_FOOT_S0, z_join, xm1, RTC_FOOT_S1, RTC_CLIP_Z1);
            boxv(xp0, RTC_FOOT_S0, z_join, xp1, RTC_FOOT_S1, RTC_CLIP_Z1);

            // Mid-span wall gusset under the -X rail.  It lives above the
            // pouch (Z >= RTC_DECK_Z0) so it never blocks insertion.
            boxv(-INNER_W / 2 - RTC_MID_WALL_OLAP, RTC_MID_Y0,
                 RTC_MID_Z0, xm1, RTC_MID_Y1, RTC_MID_Z1);

            // −X rail: S foot → north seat, plus the mid gusset.
            boxv(xm0, RTC_FOOT_S0, arm_z0, xm1, rail_y1, arm_z1);

            // +X short rail: foot → south seat. Stops 0.6 mm south of the pin
            // row, so it restores the second leg without crossing the header.
            boxv(xp0, RTC_FOOT_S0, arm_z0, xp1, seat_yp_s1, arm_z1);

            // Cross-spans at the board ends, outside the RTC pin span
            // (Y9..24.2) and outside the header block (Y14..19). They carry
            // the +X seats without a long rail over the pins.
            boxv(xm0, RTC_Y0 - 0.3, arm_z0,
                 RTC_X1 + 0.8, seat_yp_s1, arm_z1);
            boxv(xm0, seat_yp_n0, arm_z0,
                 RTC_X1 + 0.8, RTC_Y1 + 0.3, arm_z1);

            // Corner seats on the rails/cross-spans (board rests here).
            boxv(xm0, RTC_Y0 - 0.3, RTC_SEAT_Z0,
                 xm1, RTC_Y0 - 0.3 + RTC_CLIP_XY, RTC_CLIP_Z1);
            boxv(xm0, RTC_Y1 - RTC_CLIP_XY, RTC_SEAT_Z0,
                 xm1, RTC_Y1 + 0.3, RTC_CLIP_Z1);
            // +X seats bridge into the fence so they need no +X foot.
            boxv(xp0, RTC_Y0 - 0.3, RTC_SEAT_Z0,
                 RTC_X1 + 0.8, seat_yp_s1, RTC_CLIP_Z1);
            boxv(xp0, seat_yp_n0, RTC_SEAT_Z0,
                 RTC_X1 + 0.8, RTC_Y1 + 0.3, RTC_CLIP_Z1);

            // XY fence around the board (open on +X for the header row).
            translate([0, 0, RTC_FRAME_Z0])
                linear_extrude(height = RTC_FRAME_Z1 - RTC_FRAME_Z0 + 0.01)
                    difference() {
                        translate([cx, cy])
                            rrect(RTC_FRAME_OUT_W, RTC_FRAME_OUT_H,
                                  RTC_FRAME_OUT_R);
                        translate([cx, cy])
                            rrect(RTC_FRAME_IN_W, RTC_FRAME_IN_H,
                                  RTC_FRAME_IN_R);
                        translate([cx + RTC_FRAME_IN_W / 2 - 0.2,
                                   (RTC_HDR_GAP_Y0 + RTC_HDR_GAP_Y1) / 2])
                            square([2.0, RTC_HDR_GAP_Y1 - RTC_HDR_GAP_Y0],
                                   center = true);
                    }

            // Fixed front lips on the ±Y fence edges. The board is installed
            // from +Z and slides under them; they stop it sliding back out.
            // The 1.0 mm overhang is a small print bridge; clean droop if any.
            boxv(RTC_LIP_X0, y_out0, RTC_FRAME_Z1 - 0.01,
                 RTC_LIP_X1, y_in0, RTC_LIP_Z1);
            boxv(RTC_LIP_X0, y_in0 - 0.01, RTC_LIP_Z0,
                 RTC_LIP_X1, y_in0 + RTC_LIP, RTC_LIP_Z1);
            boxv(RTC_LIP_X0, y_in1, RTC_FRAME_Z1 - 0.01,
                 RTC_LIP_X1, y_out1, RTC_LIP_Z1);
            boxv(RTC_LIP_X0, y_in1 - RTC_LIP, RTC_LIP_Z0,
                 RTC_LIP_X1, y_in1 + 0.01, RTC_LIP_Z1);
        }

        // Pouch bay clear under the deck (feet sit outside ±Y of the opening).
        boxv(CELL_BAY_X0 - 0.05, CELL_BAY_Y0 - 0.05, -0.1,
             CELL_BAY_X1 + 0.05, CELL_BAY_Y1 + 0.05, RTC_DECK_Z0);
    }
}

// U-saddle on the +X inner wall: floor + ±Y cheeks + top lips. Open at −X so
// a pre-wired tactile drops in effortlessly; the lid's backstop finger owns −X
// press force and +Z retention when the case closes.
module shutter_saddle() {
    x1 = SH_INNER_X + SADDLE_WALL_OLAP;
    x0 = x1 - SADDLE_L;
    half = BTN_SQ / 2 + SADDLE_T;
    // Floor under the switch body.
    boxv(x0, SH_Y - half, SH_Z - BTN_SQ / 2 - SADDLE_T,
         x1, SH_Y + half, SH_Z - BTN_SQ / 2);
    // ±Y cheeks.
    boxv(x0, SH_Y - half, SH_Z - BTN_SQ / 2,
         x1, SH_Y - BTN_SQ / 2, SH_Z + BTN_SQ / 2);
    boxv(x0, SH_Y + BTN_SQ / 2, SH_Z - BTN_SQ / 2,
         x1, SH_Y + half, SH_Z + BTN_SQ / 2);
    // Top lips on the ±Y cheeks: lightly locate the switch body in Z while
    // open; lid_shutter_backstop() locks it down when closed.
    lip_z0 = SH_Z + BTN_XY / 2 + SADDLE_TOP_GAP;
    lip_z1 = SH_Z + BTN_SQ / 2 + 0.15;
    boxv(x0 + 0.8, SH_Y - BTN_XY / 2 - SADDLE_TOP_LIP, lip_z0,
         x1, SH_Y - BTN_XY / 2 + 0.05, lip_z1);
    boxv(x0 + 0.8, SH_Y + BTN_XY / 2 - 0.05, lip_z0,
         x1, SH_Y + BTN_XY / 2 + SADDLE_TOP_LIP, lip_z1);
}

module holders() {
    if (show_holders) {
        battery_curb();
        battery_floor_pad();
        stack_corner_posts();
        stack_edge_clips();
        stack_minus_x_stop();
        stack_plus_x_stop();
        oled_clips();
        if (show_rtc_cradle) rtc_cradle();
        shutter_saddle();
    }
}

// -----------------------------------------------------------------------------
// Shell — step 3
// -----------------------------------------------------------------------------
// Back plate: rounded rect, thickness BACK_T, outer face at Z = 0.
module back_plate() {
    translate([0, H / 2, 0])
        linear_extrude(height = BACK_T)
            rrect(W, H, RP);
}

// Side walls: WALL-thick ring from the back plate up to D_BODY.
// Overlaps the plate by 0.01 mm so the union is manifold.
module side_walls() {
    translate([0, H / 2, BACK_T - 0.01])
        linear_extrude(height = D_BODY - BACK_T + 0.01)
            difference() {
                rrect(W, H, RP);
                rrect(INNER_W, INNER_H, INNER_R);
            }
}

// USB-C through the +X wall, centred on the stack short end.
module usb_cut() {
    y0 = USB_YC - USB_H / 2;
    y1 = USB_YC + USB_H / 2;
    // Outer relief (slightly larger)
    boxv(PORT_WALL_X - 1.0, y0 - USB_RELIEF, USB_Z0 - USB_RELIEF,
         PORT_WALL_X + 1, y1 + USB_RELIEF, USB_Z1 + USB_RELIEF);
    // Through-wall opening
    boxv(PORT_WALL_X - WALL - 1, y0, USB_Z0,
         PORT_WALL_X + 1, y1, USB_Z1);
}

// microSD through the same +X wall, stacked above USB by SD_GAP_USB.
module sd_cut() {
    y0 = SD_YC - SD_H / 2;
    y1 = SD_YC + SD_H / 2;
    // Outer relief
    boxv(PORT_WALL_X - 1.0, y0 - SD_RELIEF, SD_Z0 - SD_RELIEF,
         PORT_WALL_X + 1, y1 + SD_RELIEF, SD_Z1 + SD_RELIEF);
    // Through-wall opening (card must come out)
    boxv(PORT_WALL_X - WALL - 1, y0, SD_Z0,
         PORT_WALL_X + 1, y1, SD_Z1);
}

// Rear OLED: centred glass aperture + board pocket. Through-hole wiring exits
// into the cavity, so there is no solder-pin relief through the back plate.
module oled_cut() {
    // Glass through-hole (outer face at Z = 0), centred on the board.
    boxv(OLED_CX - OLED_WIN_W / 2, OLED_CY - OLED_WIN_H / 2, -0.1,
         OLED_CX + OLED_WIN_W / 2, OLED_CY + OLED_WIN_H / 2, BACK_T + 0.1);
    // Board pocket from the inside — shallower than full back thickness.
    boxv(OLED_CX - OLED_POCKET_W / 2, OLED_CY - OLED_POCKET_H / 2,
         BACK_T - OLED_POCKET_D - 0.05,
         OLED_CX + OLED_POCKET_W / 2, OLED_CY + OLED_POCKET_H / 2,
         BACK_T + 0.1);
}

// Square through +X wall — whole plunger face can sit proud of the case.
// Outer counterbore seats the flanged cap so it cannot fall into the cavity.
module shutter_cut() {
    // Through aperture (stem clearance).
    boxv(SH_OUTER_X - WALL - 0.2, SH_Y - BTN_SQ / 2, SH_Z - BTN_SQ / 2,
         SH_OUTER_X + 0.5, SH_Y + BTN_SQ / 2, SH_Z + BTN_SQ / 2);
    // Outer counterbore for the flange (opens to the outside face).
    boxv(SH_CAP_FLANGE_X0 - 0.05, SH_Y - SH_FLANGE_HALF - 0.10,
         SH_Z - SH_FLANGE_HALF - 0.10,
         SH_OUTER_X + 0.5, SH_Y + SH_FLANGE_HALF + 0.10,
         SH_Z + SH_FLANGE_HALF + 0.10);
}

module body_cuts() {
    usb_cut();
    sd_cut();
    oled_cut();
    shutter_cut();
    snap_windows();
}

module body() {
    // Shell + holders as one printable solid. Holders sink 0.01 into the
    // back plate / walls so the union is manifold.
    difference() {
        union() {
            if (show_shell) {
                back_plate();
                side_walls();
            }
            holders();
        }
        if (show_shell) body_cuts();
    }
}

// -----------------------------------------------------------------------------
// Lid — step 4 (cover + snaps only; camera / ports later)
// -----------------------------------------------------------------------------
// Hook cross-section in the plane normal to a wall:
//   +out into the wall, +z toward the lid / rim.
// Tab face at out = 0. 45° chamfer on the rim-facing outer corner so the
// hook flexes past the solid lip above the window, then the catch face
// seats under that lip.
module snap_hook_raw() {
    // Overlap -0.05 into snap_tab_stem() so the union is manifold (nef_volumes = 2).
    hull() {
        // Vertical catch face (outer)
        boxv(SNAP_HOOK_OUT - 0.05, -SNAP_TAB_W / 2, SNAP_HOOK_Z0,
             SNAP_HOOK_OUT,         SNAP_TAB_W / 2, SNAP_HOOK_Z1 - SNAP_CHAMFER);
        // Catch root on the tab face
        boxv(-0.05, -SNAP_TAB_W / 2, SNAP_HOOK_Z0,
             0.05, SNAP_TAB_W / 2, SNAP_HOOK_Z1);
        // 45° lead-in: tip at the tab face, below the catch
        boxv(-0.05, -SNAP_TAB_W / 2, SNAP_TIP_Z0,
             0.05, SNAP_TAB_W / 2, SNAP_TIP_Z0 + 0.05);
        boxv(SNAP_HOOK_OUT - 0.05, -SNAP_TAB_W / 2, SNAP_HOOK_Z0,
             SNAP_HOOK_OUT,         SNAP_TAB_W / 2, SNAP_HOOK_Z0 + 0.05);
    }
    // Fill the catch block solid (hull alone can leave a thin waist)
    boxv(-0.05, -SNAP_TAB_W / 2, SNAP_HOOK_Z0,
         SNAP_HOOK_OUT, SNAP_TAB_W / 2, SNAP_HOOK_Z1 - SNAP_CHAMFER);
}

module snap_tab_stem(x0, y0, x1, y1) {
    boxv(x0, y0, SNAP_TIP_Z0, x1, y1, D_BODY + 0.01);
}

// −Y wall (bottom): outward = −Y
module snap_neg_y() {
    face = WALL + SNAP_CLEAR;
    snap_tab_stem(SNAP_X_MID - SNAP_TAB_W / 2, face,
                  SNAP_X_MID + SNAP_TAB_W / 2, face + SNAP_TAB_T);
    translate([SNAP_X_MID, face, 0])
        rotate([0, 0, -90])
            snap_hook_raw();
}

// +Y wall (top): outward = +Y
module snap_pos_y() {
    face = H - WALL - SNAP_CLEAR;
    snap_tab_stem(SNAP_X_MID - SNAP_TAB_W / 2, face - SNAP_TAB_T,
                  SNAP_X_MID + SNAP_TAB_W / 2, face);
    translate([SNAP_X_MID, face, 0])
        rotate([0, 0, 90])
            snap_hook_raw();
}

// −X wall (left): outward = −X
module snap_neg_x() {
    face = -INNER_W / 2 + SNAP_CLEAR;
    snap_tab_stem(face, SNAP_Y_MID - SNAP_TAB_W / 2,
                  face + SNAP_TAB_T, SNAP_Y_MID + SNAP_TAB_W / 2);
    translate([face, SNAP_Y_MID, 0])
        rotate([0, 0, 180])
            snap_hook_raw();
}

// +X wall (right): outward = +X — parked between SD and shutter
module snap_pos_x() {
    face = INNER_W / 2 - SNAP_CLEAR;
    snap_tab_stem(face - SNAP_TAB_T, SNAP_XP_Y - SNAP_TAB_W / 2,
                  face, SNAP_XP_Y + SNAP_TAB_W / 2);
    translate([face, SNAP_XP_Y, 0])
        snap_hook_raw();
}

module lid_snaps() {
    snap_neg_y();
    snap_pos_y();
    snap_neg_x();
    snap_pos_x();
}

module lid_plate() {
    translate([0, H / 2, D_BODY])
        linear_extrude(height = D_LID)
            rrect(W, H, RP);
}

module lid_camera_collar() {
    // Inward boss around the camera bore; overlaps lid_plate() by 0.01 mm.
    boxv(CAM_CX - CAM_TOWER_W / 2, CAM_CY - CAM_TOWER_W / 2, CAM_TOWER_Z0,
         CAM_CX + CAM_TOWER_W / 2, CAM_CY + CAM_TOWER_W / 2, D_BODY + 0.01);
}

module lid_camera_cut() {
    // Gentle slip-fit square through-bore for the 8.07 mm camera body.
    boxv(CAM_CX - CAM_BORE / 2, CAM_CY - CAM_BORE / 2, CAM_TOWER_Z0 - 0.15,
         CAM_CX + CAM_BORE / 2, CAM_CY + CAM_BORE / 2, D_TOTAL + 0.15);
    // Small 45° mouth lead-in at the collar free end so the body starts cleanly.
    hull() {
        boxv(CAM_CX - CAM_BORE / 2 - CAM_MOUTH_CHAMF,
             CAM_CY - CAM_BORE / 2 - CAM_MOUTH_CHAMF,
             CAM_TOWER_Z0 - 0.15,
             CAM_CX + CAM_BORE / 2 + CAM_MOUTH_CHAMF,
             CAM_CY + CAM_BORE / 2 + CAM_MOUTH_CHAMF,
             CAM_TOWER_Z0 + 0.05);
        boxv(CAM_CX - CAM_BORE / 2 + 0.05, CAM_CY - CAM_BORE / 2 + 0.05,
             CAM_TOWER_Z0 + CAM_MOUTH_CHAMF,
             CAM_CX + CAM_BORE / 2 - 0.05, CAM_CY + CAM_BORE / 2 - 0.05,
             CAM_TOWER_Z0 + CAM_MOUTH_CHAMF + 0.05);
    }
    // −X ribbon relief through the inward collar wall only (plate stays solid).
    boxv(CAM_CX - CAM_TOWER_W / 2 - 0.15, CAM_CY - CAM_RIBBON_NOTCH / 2,
         CAM_TOWER_Z0 - 0.15,
         CAM_CX - CAM_BORE / 2 + 0.15, CAM_CY + CAM_RIBBON_NOTCH / 2,
         D_BODY - 0.02);
    // Horizontal slide-in keeper grooves (±Y internal channels + +X entry).
    // Leaves 1.3 mm solid outer ±Y walls, 1.3 mm (+X, ±Y) corner pillars, and
    // an 0.80 mm retaining rail below the slot.
    boxv(CAM_SLOT_X0, CAM_CY - CAM_SLOT_W / 2, CAM_SLOT_Z0,
         CAM_CX + CAM_TOWER_W / 2 + 0.25, CAM_CY + CAM_SLOT_W / 2, CAM_SLOT_Z1);
    // Tiny ±Y detent pockets near +X entry so the keeper clicks gently home.
    for (s = [-1, 1]) {
        y0 = s > 0 ? CAM_CY + CAM_SLOT_W / 2 - 0.15
                   : CAM_CY - CAM_SLOT_W / 2 - CAM_DETENT_BUMP - 0.08;
        y1 = s > 0 ? CAM_CY + CAM_SLOT_W / 2 + CAM_DETENT_BUMP + 0.08
                   : CAM_CY - CAM_SLOT_W / 2 + 0.15;
        boxv(CAM_DETENT_X - 0.65, y0, CAM_SLOT_Z0 + 0.01,
             CAM_DETENT_X + 0.65, y1, CAM_SLOT_Z1 - 0.01);
    }
}

// Flat slide-in rear camera keeper (prints flat on bed, zero supports).
// Slides into the collar from +X behind the camera rear; stops short of the
// −X FPC exit and clicks softly into the ±Y detent pockets.
module cam_keeper() {
    y0 = CAM_CY - CAM_KEEPER_W / 2;
    y1 = CAM_CY + CAM_KEEPER_W / 2;
    lead = 0.70;
    // Main flat plate with chamfered −X leading corners for easy entry.
    hull() {
        boxv(CAM_KEEPER_X0, y0 + lead, CAM_KEEPER_Z0,
             CAM_KEEPER_X0 + lead, y1 - lead, CAM_KEEPER_Z1);
        boxv(CAM_KEEPER_X0 + lead, y0, CAM_KEEPER_Z0,
             CAM_CX + CAM_TOWER_W / 2 + 0.4, y1, CAM_KEEPER_Z1);
    }
    // Rounded +X finger pull-tab (narrower than the slot window).
    tab_hw = 3.2;
    hull() {
        boxv(CAM_CX + CAM_TOWER_W / 2, CAM_CY - tab_hw, CAM_KEEPER_Z0,
             CAM_CX + CAM_TOWER_W / 2 + 0.5, CAM_CY + tab_hw, CAM_KEEPER_Z1);
        for (sy = [-1, 1])
            translate([CAM_KEEPER_X1 - 0.9, CAM_CY + sy * (tab_hw - 0.9),
                       CAM_KEEPER_Z0])
                cylinder(h = CAM_KEEPER_T, r = 0.9, $fn = 20);
    }
    // Gentle ±Y detent bumps that seat in the collar pockets.
    for (s = [-1, 1])
        translate([CAM_DETENT_X, CAM_CY + s * (CAM_KEEPER_W / 2),
                   CAM_KEEPER_Z0])
            scale([1.4, 1.0, 1.0])
                cylinder(h = CAM_KEEPER_T, r = CAM_DETENT_BUMP, $fn = 16);
}

// Print flat on the bed (Z = 0..0.60 mm) — zero supports, ~1 min print.
module cam_keeper_print() {
    translate([-CAM_CX, -CAM_CY, -CAM_KEEPER_Z0])
        cam_keeper();
}

// Lid-integrated shutter backstop: continuous tapered −X buttress that drops
// between the switch's ±2.7 mm soldered legs to take −X press force into the
// rigid lid and cap +Z above the switch. No sharp step at SH_STOP_CAP_Z0;
// every taper stays well under 45° so lid_print() stays 100% support-free.
module lid_shutter_backstop() {
    hw = SH_STOP_W / 2;
    rhw = SH_STOP_ROOT_W / 2;
    c = SH_STOP_CHAMF;
    // −X edge of the buttress evaluated at SH_STOP_CAP_Z0 so the upper ±Y
    // flare meets the spine smoothly without a sharp notch.
    t_cap = (SH_STOP_CAP_Z0 - SH_STOP_Z0) / (D_BODY - SH_STOP_Z0);
    x0_cap = SH_STOP_X0 + (SH_STOP_ROOT_X0 - SH_STOP_X0) * t_cap;
    x0_ch  = SH_STOP_X0 + (SH_STOP_ROOT_X0 - SH_STOP_X0) * (c / (D_BODY - SH_STOP_Z0));

    // Continuous tapered −X blade (Z 15.80..D_BODY+0.05), chamfered tip for
    // self-aligning entry between the switch legs and behind the switch body.
    hull() {
        boxv(SH_STOP_X0, SH_Y - (hw - c), SH_STOP_Z0,
             SH_STOP_X1 - c * 0.7, SH_Y + (hw - c), SH_STOP_Z0 + 0.05);
        boxv(x0_ch, SH_Y - hw, SH_STOP_Z0 + c,
             SH_STOP_X1, SH_Y + hw, SH_STOP_Z0 + c + 0.05);
    }
    hull() {
        boxv(x0_ch, SH_Y - hw, SH_STOP_Z0 + c,
             SH_STOP_X1, SH_Y + hw, SH_STOP_Z0 + c + 0.05);
        boxv(SH_STOP_ROOT_X0, SH_Y - hw, D_BODY - 0.15,
             SH_STOP_X1, SH_Y + hw, D_BODY + 0.05);
    }

    // Upper ±Y root flare above the saddle lips (Z 22.25..D_BODY+0.05) for
    // lateral stiffness and a wide bond footprint on the lid plate.
    hull() {
        boxv(x0_cap, SH_Y - hw, SH_STOP_CAP_Z0,
             SH_STOP_X1, SH_Y + hw, SH_STOP_CAP_Z0 + 0.15);
        boxv(SH_STOP_ROOT_X0, SH_Y - rhw, D_BODY - 0.15,
             SH_STOP_X1, SH_Y + rhw, D_BODY + 0.05);
    }

    // +Z hold-down cap over the tactile switch (clears saddle lips by 0.22 mm
    // and plunger inner flange by 1.10 mm); 45° sloped root prints cleanly.
    hull() {
        boxv(SH_STOP_X1 - 1.20, SH_Y - 1.8, SH_STOP_CAP_Z0,
             SH_STOP_CAP_X1, SH_Y + 1.8, SH_STOP_CAP_Z0 + 1.20);
        boxv(SH_STOP_X1 - 1.20, SH_Y - 1.8, SH_STOP_CAP_Z0 + 1.20,
             SH_STOP_X1 - 0.05, SH_Y + 1.8, D_BODY + 0.05);
    }
}

// Lid-integrated XIAO/Sense −X backstop: rigid tapered buttress dropping from
// the lid plate behind the stack's −X edge to take USB-C plug-in force. A
// stepped relief pocket clears the existing thin body rib so it fits
// already-printed bodies without modification, while a direct nose across the
// USB-C centerline (Y 17.75..20.50) bears straight on both PCBs even if the
// body rib flexes or breaks. Support-free in lid_print().
module lid_stack_backstop() {
    x0     = STACK_LID_STOP_X0;
    rx0    = STACK_LID_STOP_ROOT_X0;
    x1     = STACK_LID_STOP_X1;
    rx1    = STACK_LID_STOP_RIB_X1;
    y0     = STACK_LID_STOP_Y0;
    y1     = STACK_LID_STOP_Y1;
    ry1    = STACK_LID_STOP_RIB_Y1;
    z0     = STACK_LID_STOP_Z0;
    rz1    = STACK_LID_STOP_RIB_Z1;
    c      = STACK_LID_STOP_CHAMF;
    step_x = x1 - rx1;
    x0_ch  = x0 + (rx0 - x0) * (c / (D_BODY - z0));

    difference() {
        union() {
            // Bottom chamfered lead-in tip (Z 15.25..15.70) for self-aligning
            // closure behind the XIAO/Sense edges.
            hull() {
                boxv(x0, y0 + c, z0,
                     x1 - c, y1 - c, z0 + 0.05);
                boxv(x0_ch, y0, z0 + c,
                     x1, y1, z0 + c + 0.05);
            }
            // Main tapered −X buttress spine (Z 15.70..D_BODY+0.05).
            hull() {
                boxv(x0_ch, y0, z0 + c,
                     x1, y1, z0 + c + 0.05);
                boxv(rx0, y0, D_BODY - 0.15,
                     x1, y1, D_BODY + 0.05);
            }
        }

        // Relief pocket for the existing body −X rib (stack_minus_x_stop),
        // with a 45° upper ramp back to X1 to guide past the Sense edge.
        hull() {
            boxv(rx1, y0 - 0.5, z0 - 0.2,
                 x1 + 0.2, ry1, rz1);
            boxv(x1 - 0.01, y0 - 0.5, rz1 + step_x,
                 x1 + 0.2, ry1, rz1 + step_x + 0.05);
        }

        // Lead-in chamfer at the bottom of the rib-backing face (X = rx1) so
        // the lid glides cleanly behind a slightly bowed body rib.
        hull() {
            boxv(rx1 - c, y0 - 0.5, z0 - 0.2,
                 x1 + 0.2, ry1, z0 + 0.01);
            boxv(rx1, y0 - 0.5, z0 + c,
                 x1 + 0.2, ry1, z0 + c + 0.05);
        }
    }
}

// Standalone glue-on version of lid_stack_backstop(), trimmed flush at
// Z = D_BODY and flipped so the flat 7.1 x 7.1 mm glue face sits on the bed.
module stack_backstop_print() {
    cx = (STACK_LID_STOP_ROOT_X0 + STACK_LID_STOP_X1) / 2;
    cy = (STACK_LID_STOP_Y0 + STACK_LID_STOP_Y1) / 2;
    rotate([180, 0, 0])
        translate([-cx, -cy, -D_BODY])
            intersection() {
                lid_stack_backstop();
                boxv(STACK_LID_STOP_ROOT_X0 - 1, STACK_LID_STOP_Y0 - 1,
                     STACK_LID_STOP_Z0 - 1,
                     STACK_LID_STOP_X1 + 1, STACK_LID_STOP_Y1 + 1, D_BODY);
            }
}

module lid_solid() {
    difference() {
        union() {
            lid_plate();
            lid_camera_collar();
            lid_shutter_backstop();
            lid_stack_backstop();
            lid_snaps();
        }
        lid_camera_cut();
    }
}

module lid() {
    if (show_lid) lid_solid();
    if (show_lid && show_cam_keeper) cam_keeper();
}

// Outer face on the bed, tabs/collar/backstop pointing up — zero supports.
module lid_print() {
    translate([0, H, D_BODY + D_LID])
        rotate([180, 0, 0])
            lid_solid();
}

// Zero-teardown external OLED trim bezel for already-printed white bodies with
// the legacy 20.5 × 28.5 mm cutout. Drops in from outside (Z = 0): the ±Y
// filler skirts plug the side gaps around the narrower JMD0.96 board (without
// touching the glass), and the chamfered outer frame masks the header/ribbon.
module oled_bezel() {
    fw = OLED_LEGACY_WIN_W + 2 * OLED_BEZEL_BORDER; // 24.10
    fh = OLED_LEGACY_WIN_H + 2 * OLED_BEZEL_BORDER; // 32.10
    c  = OLED_BEZEL_CHAMFER;
    sx_half = OLED_LEGACY_WIN_W / 2 - OLED_BEZEL_FIT_X; // 10.15
    sy_out  = OLED_LEGACY_WIN_H / 2 - OLED_BEZEL_FIT_Y; // 14.17
    sy_in   = OLED_BEZEL_BOARD_CLR / 2;                 // 12.75
    difference() {
        union() {
            // Chamfered outer picture-frame flange (Z = -1.00..0.00).
            translate([OLED_CX, OLED_CY, 0]) {
                hull() {
                    translate([0, 0, -OLED_BEZEL_FLANGE_T])
                        linear_extrude(height = 0.05)
                            rrect(fw - 2 * c, fh - 2 * c, 1.2);
                    translate([0, 0, -OLED_BEZEL_FLANGE_T + c])
                        linear_extrude(height = OLED_BEZEL_FLANGE_T - c)
                            rrect(fw, fh, 1.6);
                }
            }
            // ±Y side gap-filler skirts (Z = -0.05..2.20), tapered at the tip.
            for (s = [-1, 1]) {
                y_lo = s > 0 ? OLED_CY + sy_in : OLED_CY - sy_out;
                y_hi = s > 0 ? OLED_CY + sy_out : OLED_CY - sy_in;
                boxv(OLED_CX - sx_half, y_lo, -0.05,
                     OLED_CX + sx_half, y_hi,
                     OLED_BEZEL_SKIRT_Z - OLED_BEZEL_LEAD_H);
                hull() {
                    boxv(OLED_CX - sx_half, y_lo,
                         OLED_BEZEL_SKIRT_Z - OLED_BEZEL_LEAD_H - 0.02,
                         OLED_CX + sx_half, y_hi,
                         OLED_BEZEL_SKIRT_Z - OLED_BEZEL_LEAD_H + 0.02);
                    boxv(OLED_CX - sx_half + 0.25, y_lo + 0.20,
                         OLED_BEZEL_SKIRT_Z - 0.05,
                         OLED_CX + sx_half - 0.25, y_hi - 0.20,
                         OLED_BEZEL_SKIRT_Z);
                }
            }
        }
        // Clean viewing aperture through the outer flange (masks header/ribbon).
        translate([OLED_CX, OLED_CY, -OLED_BEZEL_FLANGE_T - 0.2])
            linear_extrude(height = OLED_BEZEL_FLANGE_T + 0.4)
                rrect(OLED_BEZEL_VIEW_X, OLED_BEZEL_VIEW_Y, 0.6);
    }
}

// Print outer chamfered face on the bed (Z = 0), side skirts pointing up.
module oled_bezel_print() {
    translate([-OLED_CX, -OLED_CY, OLED_BEZEL_FLANGE_T])
        oled_bezel();
}

// Separate front lens bezel — seats on Z = D_TOTAL around the camera bore.
// Square pocket seats the lid-owned camera body; circular lens aperture is
// the +Z shoulder the body cannot pass.
module lens_bezel() {
    chamf_base  = (BEZEL_OD - BEZEL_BARREL_D) / 2;     // 0.4
    chamf_front = (BEZEL_BARREL_D - BEZEL_FRONT_D) / 2; // 0.6
    translate([CAM_CX, CAM_CY, D_TOTAL])
        difference() {
            rotate_extrude($fn = 64)
                polygon(points = [
                    [0, 0],
                    [BEZEL_OD / 2, 0],
                    [BEZEL_OD / 2, 0.4],
                    [BEZEL_BARREL_D / 2, 0.4 + chamf_base],
                    [BEZEL_BARREL_D / 2, BEZEL_H - chamf_front],
                    [BEZEL_FRONT_D / 2, BEZEL_H],
                    [0, BEZEL_H]
                ]);
            // Square body pocket from the lid-mating face to the shoulder.
            translate([-CAM_BORE / 2, -CAM_BORE / 2, -0.1])
                cube([CAM_BORE, CAM_BORE, BEZEL_SEAT_D + 0.1]);
            // Circular lens aperture through the front wall / shoulder.
            translate([0, 0, -0.1])
                cylinder(h = BEZEL_H + 0.2, d = BEZEL_LENS_D, $fn = 64);
        }
}

// Front face on the bed — pocket opens upward, zero supports.
module lens_bezel_print() {
    translate([-CAM_CX, CAM_CY, D_TOTAL + BEZEL_H])
        rotate([180, 0, 0])
            lens_bezel();
}

// Through-wall windows that the hooks seat in. Upper lip (rim → WIN_Z1)
// is the retention face the catch bears against.
module snap_windows() {
    hw = SNAP_TAB_W / 2 + SNAP_WIN_GAP_W / 2;
    // −Y
    boxv(SNAP_X_MID - hw, -0.1, SNAP_WIN_Z0,
         SNAP_X_MID + hw, WALL + 0.1, SNAP_WIN_Z1);
    // +Y
    boxv(SNAP_X_MID - hw, H - WALL - 0.1, SNAP_WIN_Z0,
         SNAP_X_MID + hw, H + 0.1, SNAP_WIN_Z1);
    // −X
    boxv(-W / 2 - 0.1, SNAP_Y_MID - hw, SNAP_WIN_Z0,
         -INNER_W / 2 + 0.1, SNAP_Y_MID + hw, SNAP_WIN_Z1);
    // +X
    boxv(INNER_W / 2 - 0.1, SNAP_XP_Y - hw, SNAP_WIN_Z0,
         W / 2 + 0.1, SNAP_XP_Y + hw, SNAP_WIN_Z1);
}

// One-bed layout for the small zero-teardown retrofit pieces (print alongside
// lid_print.stl): camera U-keeper, shutter plunger, lens bezel, and OLED bezel.
module retrofit_plate() {
    translate([-22, 0, 0]) oled_bezel_print();
    translate([10, 13, 0]) lens_bezel_print();
    translate([8, -11, 0]) cam_keeper_print();
    translate([29, -11, 0]) shutter_cap_print();
}

// -----------------------------------------------------------------------------
// Assembly
// -----------------------------------------------------------------------------
module assembly() {
    body();
    if (show_shutter_cap) shutter_cap();
    if (show_oled_bezel) oled_bezel();
    lid();
    if (show_lid) lens_bezel();
    components();
}

if (part == "render") {
    assembly();
} else if (part == "components") {
    components();
} else if (part == "body") {
    body();
    if (show_components) components();
} else if (part == "shutter_cap") {
    shutter_cap();
} else if (part == "shutter_cap_print") {
    shutter_cap_print();
} else if (part == "lid") {
    lid_solid();
} else if (part == "lid_print") {
    lid_print();
} else if (part == "stack_backstop_print") {
    stack_backstop_print();
} else if (part == "bezel") {
    lens_bezel();
} else if (part == "bezel_print") {
    lens_bezel_print();
} else if (part == "cam_keeper") {
    cam_keeper();
} else if (part == "cam_keeper_print") {
    cam_keeper_print();
} else if (part == "oled_bezel") {
    oled_bezel();
} else if (part == "oled_bezel_print") {
    oled_bezel_print();
} else if (part == "retrofit_plate") {
    retrofit_plate();
} else if (part == "none") {
    echo(str("v6  W=", W, " H=", H, " D=", D_TOTAL,
             " stack=", STACK_X1 - STACK_X0, "x", STACK_Y1 - STACK_Y0,
             " cell=", CELL_X1 - CELL_X0, "x", CELL_Y1 - CELL_Y0));
    echo(str(" battery curb H=", BAT_CURB_H, " Z1=", BAT_CURB_Z1,
             " pad T=", BAT_PAD_T - BAT_PAD_SEAT_CLR,
             " (XY curb; foam for +Z)"));
    echo(str(" antenna (tape-down) Y=", ANT_Y0, "..", ANT_Y1,
             " Z=", ANT_Z0, "..", ANT_Z1));
    echo(str(" shutter plunger X=", SH_PLUNGER_X0, "..", SH_PLUNGER_X1,
             " switch X=", SH_BODY_X0, "..", SH_BODY_X1,
             " lid stop X=", SH_STOP_X0, "..", SH_STOP_X1));
    echo(str(" stack lid stop X=", STACK_LID_STOP_ROOT_X0, "..", STACK_LID_STOP_X1,
             " Y=", STACK_LID_STOP_Y0, "..", STACK_LID_STOP_Y1,
             " Z=", STACK_LID_STOP_Z0, "..", D_BODY,
             " (rib pocket X>", STACK_LID_STOP_RIB_X1,
             " Y<", STACK_LID_STOP_RIB_Y1, " Z<", STACK_LID_STOP_RIB_Z1, ")"));
    echo(str(" camera bore=", CAM_BORE, " keeper Z=", CAM_KEEPER_Z0, "..",
             CAM_KEEPER_Z1, " slot Z=", CAM_SLOT_Z0, "..", CAM_SLOT_Z1));
} else {
    echo(str("Unknown part: ", part));
}

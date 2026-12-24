// =============================================================================
// Quest Camera — glue-on U keychain bridge
//
// The letter U, extruded. Glue the two feet to an outer case wall. A metal
// keychain clasp hooks under the crossbar through the open air in the middle.
//
// Datum: glue faces at Z = 0 (print bed). U lies in the XZ plane; extrusion
// runs along Y. All faces planar — no fillets, no arcs.
// =============================================================================

part = "clip"; // [clip, clip_print]
$fn = 16;

// ---------------------------------------------------------------------------
// Dimensions (mm) — U profile in XZ, extruded in Y
// ---------------------------------------------------------------------------
leg_t      = 2.0;   // thickness of each upright (X)
cross_t    = 2.0;   // thickness of the bridge bar (Z)

inner_w    = 8.0;   // clear width between legs (X) — clasp goes through here
inner_h    = 5.0;   // clear height under the bridge (Z)

extru      = 7.0;   // extrusion depth (Y) — how "thick" the letter is

epsilon    = 0.01;

// Derived outer envelope of the U
outer_w    = inner_w + 2 * leg_t;   // X
outer_h    = inner_h + cross_t;     // Z (feet sit at Z=0, bridge at top)

echo(str("U outer ", outer_w, " × ", extru, " × ", outer_h));
echo(str("open air ", inner_w, " × ", extru, " × ", inner_h));
echo(str("legs ", leg_t, " mm; bridge ", cross_t, " mm"));

assert(inner_w > 3, "opening too tight for a typical clasp");
assert(inner_h > 2, "opening too shallow for a clasp to pass");

// ---------------------------------------------------------------------------
// Geometry — solid block minus the rectangular open-air cavity
// ---------------------------------------------------------------------------
module keychain_clip() {
    difference() {
        // Outer rectangular prism of the U
        translate([-outer_w / 2, -extru / 2, 0])
            cube([outer_w, extru, outer_h]);

        // Open air under the bridge: between the legs, from Z=0 up to inner_h.
        // Extends past Z=0 by epsilon so the feet are two separate glue faces.
        translate([
            -inner_w / 2,
            -extru / 2 - epsilon,
            -epsilon
        ])
            cube([
                inner_w,
                extru + 2 * epsilon,
                inner_h + epsilon
            ]);
    }
}

// Print orientation: feet on the bed — bridge up, no supports.
module keychain_clip_print() {
    keychain_clip();
}

if (part == "clip" || part == "clip_print")
    keychain_clip();

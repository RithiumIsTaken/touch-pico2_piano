// =====================================================================
//  Main-dock enclosure  (for "PCB/rithi's main_board/rithi's main_board.kicad_pcb")
//
//  Sized for JLC3DP SLA resin (jlc3dp.com/help/article/3d-printing-design-guideline):
//  2.0 mm walls (parts > 200 mm), features >= 1.5 mm, 0.2 mm assembly and
//  0.5 mm moving-part clearance, holes no deeper than 3 x diameter, and
//  brass heat-set inserts instead of printed or self-tapped threads.
//
//  Two-shell design, split horizontally:
//    * BASE : 2.0 mm floor and side wall, low rim + alignment lip,
//             5 standoffs under the PCB's M2.5 mounting holes.
//    * LID  : 2.0 mm top and side wall, 5 bosses with heat-set inserts that
//             come down onto the same holes, so ONE screw per hole clamps
//             base + PCB + lid together (screws go in from underneath).
//    * Extras: 3 button caps (SW2/SW3/SW4). SW1 (side-mount slide switch)
//             pokes straight out through a slot in the back wall.
//
//  The PCB sits 6.0 mm above the desk (floor 2 + standoff 4), the same
//  height as the key panels, so the panel sockets line up with J2/J3.
//
//  Render one part:   openscad -D 'part="base"' -o base.stl main-dock-enclosure.scad
//  part = "assembly" | "base" | "lid" | "button" | "pcb"
// =====================================================================

part = "assembly";

/* ---------------- screws ---------------- */
screw        = "M2.5";      // "M2.5" or "M2" (PCB holes are 2.7 mm, both fit)
use_inserts  = true;        // brass heat-set inserts in the lid bosses (JLC3DP can fit them)

/* ---------------- shell ---------------- */
wall      = 2.0;            // side wall   (JLC3DP SLA: 2.0 mm for parts > 200 mm)
floor_t   = 2.0;            // bottom thickness
top_t     = 2.0;            // top thickness
clr       = 0.3;            // gap PCB edge <-> inner wall. Keep clr + wall < 2.71:
                            // that is the gap between dock and panel PCBs when
                            // the panel J1/J2 sockets are mated on J2/J3.
standoff_h = 4.0;           // floor top -> PCB bottom (trim THT leads to < 3 mm)
above_pcb = 21.0;           // PCB top -> lid ceiling (C1 = 12.5x20 mm radial cap)
split_z   = 3.0;            // height where lid meets base
lip_h     = 2.5;            // alignment lip height above split
lip_t     = 1.6;            // lip thickness (positioning features >= 1.5 mm)
fit       = 0.2;            // lid <-> lip clearance (SLA assembly clearance)
corner_r  = 2.0;            // PCB corner radius (Edge.Cuts gr_rect radius 2)

/* ---------------- PCB (from KiCad) ---------------- */
pcb_x0 = 53;  pcb_y0 = 60;  // Edge.Cuts gr_rect start
pcb_w  = 289; pcb_d  = 70;  // 342-53, 130-60
pcb_t  = 1.6;

// KiCad (x right, y down) -> enclosure (X right, Y = toward the back wall)
function P(kx, ky) = [kx - pcb_x0, (pcb_y0 + pcb_d) - ky];

holes = [P(58,65), P(58,125), P(197.5,126), P(337,125), P(337,65)];  // H1,H2,H3,H5,H4

// tact switches SW2/SW3/SW4 (SW_PUSH_6mm_H5mm, centre = origin + (3.25,2.25))
buttons = [P(178.36+3.25, 74.86+2.25), P(178.36+3.25, 85.86+2.25), P(178.36+3.25, 96.86+2.25)];
btn_h        = 5.0;         // plunger top above PCB
btn_head_d   = 5.0;         // part that pokes out of the lid
btn_stem_d   = 4.5;
btn_flange_d = 8.0;
btn_move     = 0.5;         // moving-part clearance per side (SLA)
btn_proud    = 1.5;         // how far the cap sticks out of the lid

// SW1 SS-12D06G5 right-angle slide switch (XKB / LCSC C2884747):
// body 12.95 x 6.6 mm, 11.3 mm deep incl. the 5 mm "G5" handle.
// Handle pokes out through the back wall and slides along X.
sw1          = P(204.4, 62.9);
sw_body      = [12.95, 6.6]; // body length (X) and height above PCB (Z)
sw_handle    = [2.0, 3.0];  // handle cross-section: along X, height Z (check yours)
sw_zc        = 3.3;         // handle centre above PCB top (= half body height)
sw_travel    = 3.0;         // handle travel along X
sw_slot_clr  = 0.5;         // clearance around the handle, each side (moving part)
sw_relief    = 0.5;         // pocket in the wall's inner face for the body front

// Pico USB (micro-B on the back edge)
usb_x   = 120.36 - pcb_x0;
usb_w   = 12.5;             // fits most cable overmolds
usb_zc  = 1.0 + 1.3;        // above main PCB top: Pico PCB + half receptacle
usb_h   = 8.5;

// J2 / J3 right-angle 1x8 headers -> front wall cable windows
panel_ports = [[144.21 - pcb_x0 - 2.75, 161.99 - pcb_x0 + 2.75],   // fits the key panels' J1/J2 socket bodies (21.3 mm)
               [209.45 - pcb_x0 - 2.75, 227.23 - pcb_x0 + 2.75]];
port_z = [-0.2, 5.4];       // relative to PCB top

// OLED window (1.3" SH1106 module on J1, header at y=72.17)
oled_c   = P(155.36, 88.1); // centre of active area (header + ~16 mm)
oled_win = [31.0, 16.5];

// vents above U6 (TPS61088 boost) / U5 (TP5100 charger)
vents = true;
vent_x = [for (kx = [195 : 4 : 223]) kx - pcb_x0];
vent_y = [P(0, 106)[1], P(0, 88)[1]];
vent_w = 2.0;

// extra lid posts that rest on the PCB (stop the top flexing)
posts = [P(140,63), P(110,126.5), P(265,63.5), P(265,126.5)];
post_d = 6.0;               // tall columns: keep them thick for SLA

// speakers: 8 ohm 2 W, 16 x 35 x 5.2 mm, pressed face-up against the lid
// ceiling next to J5 (left) / J6 (right). Long side runs front-to-back.
spk       = [16, 35, 5.2];
spk_c     = [P(69.5, 95), P(324.5, 95)];
spk_fit   = 0.3;            // pocket clearance per side
spk_wall  = 1.6;            // pocket frame wall
spk_grill = [11, 28];       // grille area (cone), rounded rectangle
spk_hole  = 1.6;            // grille hole diameter
spk_pitch = 2.6;            // hex grid pitch

// battery: 105568 LiPo (10.5 x 55 x 68 mm), lying on the PCB in the empty
// right half, next to J4. Lid-hung corner guides keep it in place.
bat       = [68, 55, 10.5]; // X, Y, Z
bat_c     = P(274, 95);
bat_fit   = 1.0;            // room around the pouch per side
bat_gap   = 1.0;            // room above the pouch (swelling)

/* ---------------- derived ---------------- */
pcb_z0  = floor_t + standoff_h;          // PCB bottom
pcb_z1  = pcb_z0 + pcb_t;                // PCB top
ceil_z  = pcb_z1 + above_pcb;            // lid ceiling
H       = ceil_z + top_t;                // overall height

screw_d     = screw == "M2" ? 2.0 : 2.5;
clear_d     = screw_d + 0.5;             // free fit (SLA holes shrink, +-0.3)
insert_d    = screw == "M2" ? 3.2 : 3.6; // heat-set insert hole
insert_len  = screw == "M2" ? 3.0 : 4.0;
pilot_d     = use_inserts ? insert_d : screw_d - 0.3;
hole_depth  = use_inserts ? insert_len + 1.0 : 3 * pilot_d;   // <= 3 x diameter
head_d      = screw == "M2" ? 4.6 : 5.4; // pan/cheese head + clearance
head_h      = 2.2;
standoff_d  = head_d + 3.0;
boss_d      = 8.0;
// longest standard length whose tip stays inside the insert hole
screw_len   = floor(((pcb_z1 - head_h) + hole_depth - 0.4) / 2 + 0.01) * 2;

// back-edge bottom-side parts the alignment lip must clear: [x0, x1] (model X)
lip_cuts = [[usb_x - usb_w/2, usb_x + usb_w/2],
            [P(197.0, 0)[0], P(211.8, 0)[0]],     // SW1 THT pads (1.4 mm from edge)
            [P(140.8, 0)[0], P(145.2, 0)[0]]];    // Q1 SOT-23 on B.Cu (1.6 mm from edge)

$fn = 40;
e = 0.01;

assert(split_z + lip_h < pcb_z0 - 0.3, "lip would hit the PCB");
assert(clr + wall <= 2.71 - 0.3, "front wall too thick for the mated panel sockets");
echo(str("Overall: ", pcb_w + 2*(clr+wall), " x ", pcb_d + 2*(clr+wall), " x ", H, " mm"));
echo(str("Screws: 5x ", screw, " x ", screw_len, " mm (pan/cheese head), from underneath", use_inserts ? str(", into ", screw, " x ", insert_len, " heat-set inserts") : ""));

/* ---------------- helpers ---------------- */
// PCB outline grown by o (negative shrinks)
module outline(o) {
    r = max(corner_r + o, 0.3);
    translate([-o + r, -o + r]) offset(r = r)
        square([pcb_w + 2*o - 2*r, pcb_d + 2*o - 2*r]);
}
module ring(o_out, o_in, z0, z1) {
    translate([0, 0, z0]) linear_extrude(z1 - z0)
        difference() { outline(o_out); outline(o_in); }
}
module rrect(size, r) {
    translate([-size[0]/2 + r, -size[1]/2 + r]) offset(r = r)
        square([size[0] - 2*r, size[1] - 2*r]);
}

/* ================= BASE ================= */
module base() {
    difference() {
        union() {
            translate([0, 0, 0]) linear_extrude(floor_t) outline(clr + wall);
            // rim: full wall + lip thickness below the split (stiff, simple)
            ring(clr + wall, clr - fit - lip_t, 0, split_z);
            // alignment lip, inside the lid wall
            ring(clr - fit, clr - fit - lip_t, split_z - e, split_z + lip_h);
            // standoffs
            for (h = holes) translate([h[0], h[1], 0]) cylinder(d = standoff_d, h = pcb_z0);
        }
        for (h = holes) translate([h[0], h[1], 0]) {
            // counterbore for the head, open on the bed face
            translate([0, 0, -e]) cylinder(d = head_d, h = head_h + e);
            translate([0, 0, head_h - e]) cylinder(d = clear_d, h = pcb_z0);
        }
        // notch the back lip for the USB plug and the bottom-side parts near the edge
        for (c = lip_cuts) translate([c[0], pcb_d + clr - fit - lip_t - 1, split_z - 2*e])
            cube([c[1] - c[0], lip_t + 2, lip_h + 1]);
    }
}

/* ================= speaker grille / battery guides ================= */
module speaker_grille() {
    // hex grid of round holes, clipped to a rounded rectangle
    nx = ceil(spk_grill[0] / spk_pitch) + 1;
    ny = ceil(spk_grill[1] / (spk_pitch * 0.866)) + 1;
    linear_extrude(top_t + 2) intersection() {
        rrect(spk_grill, 4);
        for (j = [-ny : ny], i = [-nx : nx])
            translate([(i + (j % 2) * 0.5) * spk_pitch, j * spk_pitch * 0.866])
                circle(d = spk_hole, $fn = 16);
    }
}

module battery_guides() {
    in  = [bat[0] + 2*bat_fit, bat[1] + 2*bat_fit];
    arm = 10;  t = 2.0;
    z0  = pcb_z1 + 3;                       // guides stop 3 mm above the PCB
    ztop = pcb_z1 + bat[2] + bat_gap;       // hold-down ribs stop here
    translate([bat_c[0], bat_c[1], 0]) {
        for (sx = [-1, 1], sy = [-1, 1])
            translate([sx * in[0]/2, sy * in[1]/2, z0])
                linear_extrude(ceil_z - z0 + e) union() {
                    // arm along Y (outside the X edge) and arm along X (outside the Y edge)
                    translate([sx > 0 ? 0 : -t, sy > 0 ? -arm : -t]) square([t, arm + t]);
                    translate([sx > 0 ? -arm : -t, sy > 0 ? 0 : -t]) square([arm + t, t]);
                }
        for (sy = [-1, 1]) translate([-in[0]/2 + 6, sy * in[1]/4 - 0.8, ztop])
            cube([in[0] - 12, 1.6, ceil_z - ztop + e]);
    }
}

/* ================= LID (modelled in place, Z up) ================= */
module lid() {
    difference() {
        union() {
            translate([0, 0, ceil_z]) linear_extrude(top_t) outline(clr + wall);
            ring(clr + wall, clr, split_z, ceil_z + e);
            // screw bosses down to the PCB top
            for (h = holes) translate([h[0], h[1], pcb_z1]) cylinder(d = boss_d, h = ceil_z - pcb_z1 + e);
            // support posts resting on the PCB
            for (p = posts) translate([p[0], p[1], pcb_z1]) cylinder(d = post_d, h = ceil_z - pcb_z1 + e);
            // button guide tubes
            for (b = buttons) translate([b[0], b[1], ceil_z - 8]) cylinder(d = btn_flange_d + 2*btn_move + 3.2, h = 8 + e);
            // speaker pockets (frame hanging from the ceiling)
            for (c = spk_c) translate([c[0], c[1], ceil_z - spk[2] - 0.3])
                linear_extrude(spk[2] + 0.3 + e) difference() {
                    rrect([spk[0] + 2*(spk_fit + spk_wall), spk[1] + 2*(spk_fit + spk_wall)], 1.5);
                    rrect([spk[0] + 2*spk_fit, spk[1] + 2*spk_fit], 0.8);
                }
            // battery: L-shaped corner guides + two hold-down ribs
            battery_guides();
        }
        // insert holes in the bosses (blind, open toward the PCB)
        for (h = holes) translate([h[0], h[1], pcb_z1 - e])
            cylinder(d = pilot_d, h = hole_depth + e);
        // button guides + holes
        for (b = buttons) translate([b[0], b[1], 0]) {
            translate([0, 0, ceil_z - 8 - e]) cylinder(d = btn_flange_d + 2*btn_move, h = 8 + e);
            cylinder(d = btn_head_d + 2*btn_move, h = H + 1);
        }
        // slide switch slot, back wall
        translate([sw1[0], pcb_d - 1, pcb_z1 + sw_zc]) rotate([-90, 0, 0])
            linear_extrude(clr + wall + 2)
                rrect([sw_handle[0] + sw_travel + 2*sw_slot_clr, sw_handle[1] + 2*sw_slot_clr], 0.5);
        // shallow relief so the switch body can sit flush with the PCB edge
        translate([sw1[0] - sw_body[0]/2 - 0.5, pcb_d + clr - e, pcb_z1 - e])
            cube([sw_body[0] + 1.0, sw_relief + e, sw_body[1] + 0.5]);
        // OLED window, 45 deg chamfer on the outside
        translate([oled_c[0], oled_c[1], ceil_z - e])
            hull() {
                linear_extrude(e) rrect(oled_win, 1);
                translate([0, 0, top_t + e]) linear_extrude(e) rrect(oled_win + [2*top_t, 2*top_t], 1 + top_t);
            }
        // speaker grilles
        for (c = spk_c) translate([c[0], c[1], ceil_z - 1]) speaker_grille();
        // vents
        if (vents) for (x = vent_x) translate([x, vent_y[0], ceil_z - 1])
            linear_extrude(top_t + 2) hull() {
                circle(d = vent_w);
                translate([0, vent_y[1] - vent_y[0]]) circle(d = vent_w);
            }
        // USB window, back wall
        translate([usb_x - usb_w/2, pcb_d - 1, pcb_z1 + usb_zc - usb_h/2])
            cube([usb_w, clr + wall + 2, usb_h]);
        // panel cable windows, front wall
        for (pp = panel_ports) translate([pp[0], -clr - wall - 1, pcb_z1 + port_z[0]])
            cube([pp[1] - pp[0], clr + wall + 2, port_z[1] - port_z[0]]);
    }
}

/* ================= BUTTON CAP ================= */
cap_z0 = pcb_z1 + btn_h + 0.2;           // stem bottom (resting on plunger)
cap_fl = ceil_z - btn_move;              // flange top
module button_cap() {
    // modelled with stem bottom at z=0
    L_head = (H + btn_proud) - cap_fl;
    L_fl   = 1.5;
    L_cone = (btn_flange_d - btn_stem_d) / 2;
    L_stem = (cap_fl - L_fl - L_cone) - cap_z0;
    cylinder(d = btn_stem_d, h = L_stem + e);
    translate([0, 0, L_stem]) cylinder(d1 = btn_stem_d, d2 = btn_flange_d, h = L_cone + e);
    translate([0, 0, L_stem + L_cone]) cylinder(d = btn_flange_d, h = L_fl + e);
    translate([0, 0, L_stem + L_cone + L_fl]) cylinder(d = btn_head_d, h = L_head, $fn = 48);
}

/* ================= PCB dummy (for checking) ================= */
module pcb() {
    color("green") difference() {
        translate([0, 0, pcb_z0]) linear_extrude(pcb_t) outline(0);
        for (h = holes) translate([h[0], h[1], 0]) cylinder(d = 2.7, h = 20);
    }
    color("gray") translate([P(100.5, 93)[0], P(100.5, 93)[1], pcb_z1]) cylinder(d = 12.5, h = 20);   // C1
    color("silver") translate([bat_c[0] - bat[0]/2, bat_c[1] - bat[1]/2, pcb_z1]) cube(bat);       // battery
    for (c = spk_c) color("black") translate([c[0] - spk[0]/2, c[1] - spk[1]/2, ceil_z - spk[2]]) cube(spk);
}

/* ================= output ================= */
if (part == "base")   base();
if (part == "lid")    translate([0, 0, H]) mirror([0, 0, 1]) lid();          // top face on bed
if (part == "button") for (i = [0 : 2]) translate([i * 14, 0, 0]) button_cap(); // 3 caps
if (part == "pcb")    pcb();
// in-place parts (assembly coordinates) for the web viewer
if (part == "lid_inplace")     lid();
if (part == "buttons_inplace") for (b = buttons) translate([b[0], b[1], cap_z0]) button_cap();
if (part == "assembly") {
    color("SteelBlue") base();
    pcb();
    color("WhiteSmoke", 0.45) lid();
    for (b = buttons) color("orange") translate([b[0], b[1], cap_z0]) button_cap();
    // SW1 stand-in: body front ~0.4 mm past the PCB edge, 5 mm handle
    color("red") {
        translate([sw1[0] - sw_body[0]/2, pcb_d + 0.4 - 6.3, pcb_z1]) cube([sw_body[0], 6.3, sw_body[1]]);
        translate([sw1[0] - sw_handle[0]/2, pcb_d + 0.4, pcb_z1 + sw_zc - sw_handle[1]/2])
            cube([sw_handle[0], 5, sw_handle[1]]);
    }
}

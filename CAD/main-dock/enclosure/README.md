# Main-dock enclosure

Two-piece case for the main board (`PCB/rithi's main_board`, 289 × 70 mm), sized for **JLC3DP SLA resin** to the [JLC3DP design guideline](https://jlc3dp.com/help/article/3d-printing-design-guideline).
The source is `main-dock-enclosure.scad` (OpenSCAD 2021.01+). The STLs in `stl/` use the default parameters.

| | |
|---|---|
| Outside size | 293.6 × 74.6 × 30.6 mm |
| Top / bottom / side wall | 2.0 mm |
| PCB height | 6.0 mm above the desk (2 mm floor + 4 mm standoff), the same as the key panels |
| Room under the PCB | 4 mm. Trim THT leads to under 3 mm. |
| Room above PCB | 21 mm (C1 is a 12.5 × 20 mm radial cap) |

## How it follows the JLC3DP SLA rules

| Rule (SLA resin) | Guideline | In this model |
|---|---|---|
| Wall thickness, part over 200 mm | 2.0 mm | Walls, top and floor 2.0 mm. Bosses 8 mm OD, lid posts 6 mm. |
| Protrusions and positioning features | over 1.5 mm | Alignment lip 1.6 mm, speaker pockets 1.6 mm, battery guides 2.0 mm, button guides 1.6 mm. |
| Assembly clearance | 0.2 mm | Lid over lip 0.2 mm, PCB to wall 0.3 mm. |
| Moving-part clearance | 0.5 mm | Button caps 0.5 mm per side in their holes and guides, SW1 slot 0.5 mm. |
| Hole depth | no more than 3 × diameter | Insert holes 3.6 mm × 5 mm deep, screw holes 3.0 mm × 3.8 mm. |
| Threads | M6 and up only | No printed threads. Brass heat-set inserts instead. |
| Hole tolerance | ±0.3 mm (holes shrink) | Clearance holes are screw + 0.5 mm. |
| Max size | 580 × 580 × 380 mm or more | Fits in one piece. |

## Parts

| STL | Qty | Notes |
|---|---|---|
| `main-dock-base.stl` | 1 | 5 counterbored standoffs |
| `main-dock-lid.stl` | 1 | 5 bosses for M2.5 inserts |
| `main-dock-button.stl` | 1 file (3 caps) | SW2 / SW3 / SW4 |

Ordering on JLC3DP: upload each STL separately and choose an SLA resin (for example 9600 or JLC Black). Add the **threaded insert** option for the lid's 5 × M2.5 holes, or fit them yourself with a soldering iron. Orientation and supports are JLC's call. The exported orientation is just how the part was modelled.

## Screws

The screws go through the PCB's 5 mounting holes (H1–H5). Each one goes in from underneath, through a counterbored base standoff and the PCB, then into a **brass M2.5 × 4 mm heat-set insert** in a lid boss. That clamps base, PCB and lid together.

* Default: 5 × **M2.5 × 10 mm** pan or cheese head.
* `screw = "M2"`: 5 × M2 × 10 mm into M2 × 3 inserts (3.2 mm holes).
* `use_inserts = false`: short self-tapping holes instead (3 × diameter deep). Not recommended in resin.

## Connector clearances

The thicker walls were checked against every connector that passes through them:

* **Front wall vs. key-panel sockets:** when panels 2 and 3 are plugged onto J2/J3, their J1/J2 sockets hold the two PCBs **2.71 mm apart**. The front wall stands 2.3 mm past the dock PCB (0.3 mm clearance + 2.0 mm wall), which leaves 0.41 mm. The key-panel plastic stops 0.5 mm inside its own PCB edge, so the real gap is about 0.9 mm. The `.scad` asserts `clr + wall ≤ 2.41` so a future change can't close it.
* **Front cable windows:** 23.3 mm wide for the 21.3 mm socket bodies, about 1 mm each side.
* **SW1 slide switch:** the 5 mm handle still sticks out 3.1 mm past the 2 mm back wall. There's a 0.5 mm relief in the wall's inner face for the switch body, which overhangs the PCB edge by 0.4 mm.
* **Pico USB:** the plug enters a 2.3 mm recess, which is fine for a standard micro-USB plug.
* **Alignment lip:** a 1.6 mm lip would hit SW1's THT pads (1.4 mm from the edge) and Q1 on the bottom side (1.6 mm). The lip is notched there and at the USB opening.

## Openings

* **Back wall:** a window for the Pico micro-USB, and a slot for the side-mounted SW1 power switch.
* **Front wall:** 2 windows for the key-panel J1/J2 sockets to reach J2/J3.
* **Top:**
  * an OLED window (31 × 16.5 mm, sized for a 1.3" SH1106 module on J1)
  * 3 button-cap holes (SW2 Mute, SW3 Refresh, SW4 Menu)
  * vent slots over the TPS61088/TP5100 modules
  * 2 speaker grilles (1.6 mm hex hole pattern) at the left and right ends
* 4 posts on the lid underside rest on empty spots of the PCB to keep the top from flexing.

## Speakers and battery

* **Speakers:** two 8 Ω 2 W, 16 × 35 × 5.2 mm units, one next to J5 and one next to J6. Each sits face-up in a pocket under its grille. Fix it with a dot of hot glue or a foam gasket, which also stops buzzing.
* **Battery:** a 105568 LiPo (10.5 × 55 × 68 mm), laid flat on the empty right half of the PCB next to J4. Four corner guides and two ribs hang from the lid to stop it moving, with 1 mm left above the pouch for swelling. Put Kapton tape or a foam pad between the pouch and the PCB.

## Check before ordering

These values are estimates. They are at the top of the `.scad` file:

* `sw_zc`, `sw_handle`, `sw_travel`: the SS-12D06G5 handle height above the PCB (default 3.3 mm, half the 6.6 mm body), its cross-section (2 × 3 mm) and its throw (3 mm). They set the size of the back-wall slot.
* `oled_c`, `oled_win`: where the OLED's active area sits. This depends on your module and on how high it stands on J1.
* `above_pcb`: lower it if you lay C1 down on its side. The case gets shorter.
* The insert hole sizes (`insert_d`, `insert_len`) are for common M2.5 × 4 inserts. Match them to JLC's insert option or to the inserts you buy.

Render a single part:

```bash
openscad -D 'part="lid"' -o stl/main-dock-lid.stl main-dock-enclosure.scad
```

`part = "assembly"` shows everything in place with a dummy PCB and C1.

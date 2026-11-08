# Main-dock enclosure

Two-piece printed case for the main board (`PCB/rithi's main_board`, 289 × 70 mm).
The source is `main-dock-enclosure.scad` (OpenSCAD 2021.01+). The STLs in `stl/` use the default parameters.

| | |
|---|---|
| Outside size | 293 × 74 × 29.6 mm |
| Top / bottom | 1.0 mm |
| Side wall | 1.5 mm |
| PCB height | 5 mm above the floor (room for THT leads and the B.Cu SMD parts) |
| Room above PCB | 21 mm (C1 is a 12.5 × 20 mm radial cap) |

## Parts

| STL | Qty | Print orientation |
|---|---|---|
| `main-dock-base.stl` | 1 | as exported (floor on bed) |
| `main-dock-lid.stl` | 1 | as exported (top face on bed) |
| `main-dock-button.stl` | 1 file (3 caps) | as exported (stem on bed) |

None of them need supports. The base's counterbores have a 0.2 mm sacrificial layer above them. Push it out with the screw or a 2.5 mm drill.

Suggested settings: 0.2 mm layers, 3+ walls, 4 top/bottom layers, PETG or PLA.

## Screws

The screws go through the PCB's 5 mounting holes (H1–H5). Each screw goes in from underneath, through a counterbored base standoff and the PCB, then into a lid boss. That clamps base, PCB and lid together.

* Default: 5 × **M2.5 × 12 mm** pan or cheese head, self-tapping into a 2.15 mm pilot hole.
* `screw = "M2"`: 5 × M2 × 12 mm (1.65 mm pilot, smaller counterbore).
* `use_inserts = true`: holes for M2.5 (3.6 mm) or M2 (3.2 mm) heat-set inserts. Melt them in from the open bottom of each lid boss. The echo line tells you the screw length.

## Openings

* **Back wall**: a window for the Pico micro-USB, and a slot for the side-mounted SW1 power switch. Its handle pokes straight through the wall.
* **Front wall**: 2 cable windows for J2/J3 (left/right panel headers). Plug the Dupont housings onto the pins and they pass through the wall.
* **Top**:
  * an OLED window (31 × 16.5 mm, sized for a 1.3" SH1106 module on J1)
  * 3 button-cap holes (SW2 Mute, SW3 Refresh, SW4 Menu)
  * vent slots over the TPS61088/TP5100 modules
  * 2 speaker grilles (hex hole pattern) at the left and right ends
* 4 extra posts on the lid underside rest on empty spots of the PCB. They stop the 1 mm top from flexing.

## Speakers and battery

* **Speakers:** two 8 Ω 2 W, 16 × 35 × 5.2 mm units, one next to J5 and one next to J6. Each sits face-up in a pocket under its grille. Fix it with a dot of hot glue or a foam gasket, which also stops buzzing.
* **Battery:** a 105568 LiPo (10.5 × 55 × 68 mm), laid flat on the empty right half of the PCB next to J4. Four corner guides and two ribs hang from the lid to stop it moving. The ribs leave 1 mm above the pouch for swelling. Put Kapton tape or a foam pad between the pouch and the PCB.

## Check before printing

These values are estimates. They are at the top of the `.scad` file:

* `sw_zc`, `sw_handle`, `sw_travel`: the SS-12D06G5 handle height above the PCB (default 3.3 mm, half the 6.6 mm body), its cross-section (2 × 3 mm) and its throw (3 mm). They set the size of the back-wall slot.
* `oled_c`, `oled_win`: where the OLED's active area sits. This depends on your module and on how high it stands on J1.
* `above_pcb`: lower it if you lay C1 down on its side. The case gets shorter.

Render a single part:

```bash
openscad -D 'part="lid"' -o stl/main-dock-lid.stl main-dock-enclosure.scad
```

`part = "assembly"` shows everything in place with a dummy PCB and C1.

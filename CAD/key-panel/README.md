# Key-panel enclosure

A sandwich case for the touch key panels (`PCB/rithi's key_panels`, 329.5 × 166.5 mm), sized for **JLC3DP SLA resin** to the [JLC3DP design guideline](https://jlc3dp.com/help/article/3d-printing-design-guideline). There are four panels, and two of them plug into the main dock.

```
  side view (back edge on the right)

          acrylic 2 mm          top frame 8 mm (black resin)
   ┌──────────────────────┬──┬──────────────────────┐
   │                      │LED  MPR121 pocket  conn │
 ══╧══════════════════════╧══╧══════════════════════╧══  PCB 1.6 mm
 ┌───────────────────────────────────────────────────┐
 │ bottom plate 6.0 mm (= dock floor + standoff)     │
 └───────────────────────────────────────────────────┘
```

* **Bottom frame:** a ladder of solid 6 mm rails, flat on the desk and flat under the PCB, with open windows between the rails. There's a perimeter rail, a rail through the screw holes, one under the middle of the keys, two cross members, and a pad around every screw. It stops 0.5 mm inside the PCB edge, so nothing sticks out and the panels can butt together. It is **6.0 mm** thick, the same height as the main dock's floor plus standoff. That keeps every PCB at the same height, so the panel's J1/J2 sockets line up with the dock's J2/J3 headers and nothing sags or lifts. Where a rail runs under THT pins or B.Cu jumpers, it has a pocket with at least 1.5 mm of wall left. It uses 80 cm³ of resin, against 149 cm³ for a hollowed full plate. It is the same part for all four panels. Set `bottom_style = "plate"` for the full plate (2 mm skin under the PCB, rib grid on the desk side), which covers the whole underside.
* **Top frame:** sits on the PCB, 8 mm thick. It has pockets only for the two MPR121 boards, that panel's connectors and the LED row. Its front strip covers the LEDs and clamps the back 9.7 mm of the acrylic. Behind that strip, the underside is an open rib grid.
* **Acrylic:** 2 mm, covering all 24 keys out to the PCB edges. The WS2812B-4020 LEDs are side-emitting. Each one sits in a laser-cut window in the acrylic and shines into the sheet. The frame stops light leaking upward, so the light comes out only where the acrylic is etched: the key outlines and the black keys glow.

## How it follows the JLC3DP SLA rules

| Rule (SLA resin) | Guideline | In this model |
|---|---|---|
| Wall thickness, part over 200 mm | 2.0 mm | Skins, ribs and perimeters 2.0 mm. Frame top over the MPR121 pockets 2.0 mm. |
| Tolerance on large parts | ±0.3 % (about ±1 mm at 330 mm) | Every outer edge sits 0.5 mm inside the PCB edge, so even a +1 mm part never reaches past the PCB and blocks the next panel. |
| Assembly clearance | 0.2 mm | Acrylic edge 0.3 mm, connector pockets 0.5 mm, MPR121 pockets 0.75 mm. |
| Hole depth | no more than 3 × diameter | Insert holes 3.2 mm × 4 mm deep. |
| Threads | M6 and up only | No printed threads. Brass heat-set inserts instead. |
| Hole tolerance | ±0.3 mm (holes shrink) | Clearance holes 2.6 mm for M2. |
| Thick solid sections | (cost and curing) | The bottom is a ladder of 6 mm rails, and the top frame is hollowed with open cells. Neither has closed cavities, so no escape holes are needed. |
| Max size | 580 × 580 × 380 mm or more | 328.5 mm parts print in one piece, so you don't need `split`. |

## Connector clearances

* **Panel to panel (J5 → J6):** the mated PCBs are about 0.1 mm apart. The plastic is inset 0.5 mm on each panel, so there's a 1.1 mm gap between the parts, enough for the ±1 mm length tolerance.
* **Panel to dock (J1/J2 → dock J2/J3):** the sockets hold the PCBs 2.71 mm apart. The dock wall takes 2.3 mm of that, and this panel's back edge is inset 0.5 mm, which leaves about 0.9 mm.
* The connector pockets stay open to the PCB edge, so the J6 socket (0.55 mm past the left edge) and the J5 pins (6 mm past the right edge) are never covered.

## Panels

| Panel | Connectors fitted | Top frame STL |
|---|---|---|
| 1 | J5 right | `stl/key-panel-top-P1.stl` |
| 2 | J6 left, J2 top-right → dock | `stl/key-panel-top-P2.stl` |
| 3 | J1 top-left → dock, J5 right | `stl/key-panel-top-P3.stl` |
| 4 | J6 left | `stl/key-panel-top-P4.stl` |

Order `stl/key-panel-bottom.stl` (the ladder frame) four times.

## Ordering on JLC3DP

* Upload each STL separately and choose an SLA resin. Order the **top frames in black resin**, such as JLC Black or Imagine Black, so the LEDs don't glow through. The bottom plates can be any resin.
* Add the **threaded insert** option for the frame's 8 × M2 holes, or melt the inserts in yourself.
* Orientation and supports are JLC's choice. The cavities on both parts are open, so no resin is trapped.
* If you print them yourself on a small bed, `split="left"` / `"right"` still exports halves:

```bash
openscad -D 'part="bottom"' -D 'split="left"'  -o stl/key-panel-bottom-L.stl key-panel-enclosure.scad
openscad -D 'part="top"' -D 'panel=2' -D 'split="left"' -o stl/key-panel-top-P2-L.stl key-panel-enclosure.scad
```

## Screws

Per panel: 8 × **M2 × 8 mm**. They go in from underneath, through the counterbored bottom plate and the PCB, then into **M2 × 3 mm brass heat-set inserts** in the top frame. The PCB holes are 2.2 mm, which only fits M2.

A panel is 330 mm long, and SLA can be off by up to about 1 mm over that length. If a screw won't line up with its insert, open the bottom plate's clearance holes a little. The PCB holes are the fixed reference.

## Acrylic: laser cutting and etching

Files are in `acrylic/` and are generated from the KiCad board (see below):

| File | Use |
|---|---|
| `key-panel-acrylic-back.svg` | **Recommended.** Mirrored, for etching the **back** face. The etch lies against the PCB, the top stays glossy and the etched marks look deeper. |
| `key-panel-acrylic.svg` | Not mirrored, for etching the top face. |
| `key-panel-acrylic.dxf` | Same geometry as the top-view SVG, layers `CUT` / `ETCH` / `BARRIER` (no raster fill). |
| `../stl/key-panel-acrylic.stl` | 3D model of the finished sheet, as fitted (etched face down): LED windows through, barrier channels 0.7 mm, black keys 0.15 mm, key outlines 0.1 mm. For fit checks and renders, not for cutting. |

The sheet is **329.1 × 111.8 mm** (0.2 mm inside the PCB edge on 3 sides). That needs a laser bed of at least about 335 × 115 mm, so a stock K40 (300 × 200) is too small.

Colours and layers:

| Colour | Layer | Operation |
|---|---|---|
| green fill | `ETCH_BARRIER` | **deep** raster: 1 mm light-barrier channels (see below) |
| black fill | `ETCH_FILL` | raster engrave: the 10 black keys (frosted) |
| blue 0.1 mm | `ETCH_LINE` | vector score: all 24 key outlines |
| red 0.1 mm | `CUT_INNER` | cut: 24 LED windows, 5.4 × 3.6 mm |
| red 0.1 mm | `CUT_OUTER` | cut: outline, last |

### Light barriers (anti-cross-lighting)

The barrier etch keeps each key lit by its own LED:

* Each key keeps a clear, un-etched light column running from its LED window straight down into the key.
* Between neighbouring columns there is a 1 mm etched channel. It follows every gap between key pads and runs up past the LEDs to the sheet's back edge, under the frame.
* Light heading sideways toward the next key hits the frosted channel and scatters instead of carrying on.
* The deeper the channel, the better it blocks.

Aim for **0.6–0.8 mm deep**, about a third of the sheet. Deeper channels block more light but make the sheet easier to crack along the lines. The channels are on the back face, so they sit against the PCB and are protected.

### Steps

1. **Material:** 2 mm **cast** clear acrylic (PMMA). Cast acrylic engraves bright white. Extruded acrylic engraves poorly and melts at the cut. Use a CO₂ laser: a blue diode laser can't cut clear acrylic.
2. Peel the protective film off the face you will etch (the back face for the `-back` file). Leave the film on the other face to protect it.
3. Import the SVG at 1:1. Check that it measures 329.1 × 111.8 mm (in LightBurn, import SVGs at 96 DPI or use the mm size). Place it at least 3 mm from the sheet edge.
4. Set the layers. These are starting points for a 40–60 W CO₂ laser. **Run a test on scrap first**, because every machine differs:
   * `ETCH_BARRIER` (raster): 200–250 mm/s, 35–45 % power, 0.08 mm line interval, 2–3 passes. Measure the depth on scrap and aim for 0.6–0.8 mm. Set the scan direction along the channels (vertical) if your software allows it.
   * `ETCH_FILL` (raster): 300–400 mm/s, 15–20 % power, 0.1 mm line interval, 1 pass.
   * `ETCH_LINE` (score): 100–150 mm/s, 10–15 % power, 1 pass.
   * `CUT_INNER` and `CUT_OUTER`: 8–15 mm/s, 60–70 % power, air assist on, 1–2 passes. Clean, flame-polished window walls let the most LED light into the sheet.
5. Run them in this order: **barrier → fill → score → inner cuts → outer cut**. Cutting the outline last keeps the piece from shifting.
6. Remove the film, then wash with mild soapy water and dry. **Don't use alcohol or acetone**, because they craze acrylic.
7. Fit the sheet with the etched face down. Its back edge (with the LED windows) slides under the frame, with each LED inside its window.

To hold the front of the sheet flat, put a few small strips of thin double-sided tape on the PCB between the key pads. Touch sensing works through 2 mm acrylic plus tape.

## Assembly

1. Stack: bottom plate → PCB → acrylic (etched face down, LEDs in the windows) → top frame.
2. Turn it over and drive the 8 M2 screws from underneath. The frame clamps the acrylic strip with 0.1 mm of preload (`acr_press`).
3. Plug the panels together, then plug panels 2 and 3 into the dock.

## Measure before ordering

These values are at the top of `key-panel-enclosure.scad`:

* `mpr_h`: how high the MPR121 breakout stands above the PCB (default 6 mm). The frame is `mpr_h + 2` thick.
* `conn_h`: the height of the right-angle header and socket bodies (default 3.5 mm).
* `acr_t`, `acr_press`: your sheet's measured thickness. Cast 2 mm sheet can be 1.8–2.2 mm.

## Regenerating from the PCB

`gen_key_panel.py` reads the KiCad board and writes `key-panel-data.scad` and the three acrylic files. It covers the board outline, holes, LEDs, MPR121s, connectors and key pads. Run it after you change the PCB:

```bash
python CAD/key-panel/gen_key_panel.py
```

#!/usr/bin/env python3
"""
Reads "PCB/rithi's key_panels/rithi's key_panels.kicad_pcb" and writes:

  key-panel-data.scad          board / hole / part positions for key-panel-enclosure.scad
  acrylic/key-panel-acrylic.svg      cut + etch, viewed from the TOP (etch the top face)
  acrylic/key-panel-acrylic-back.svg same, mirrored (etch the BACK face, recommended)
  acrylic/key-panel-acrylic.dxf      same geometry as the top-view SVG, layers CUT / ETCH

Run from anywhere:  python CAD/key-panel/gen_key_panel.py
"""
import math
import os
import re

HERE = os.path.dirname(os.path.abspath(__file__))
PCB = os.path.join(HERE, "..", "..", "PCB", "rithi's key_panels", "rithi's key_panels.kicad_pcb")

# ---------------- acrylic parameters ----------------
ACR_T = 2.0            # sheet thickness (only used in notes)
ACR_EDGE_MARGIN = 0.2  # acrylic edge sits this far inside the PCB edge (left/right/front)
ACR_TOP_Y = 90.0       # KiCad y of the acrylic's back edge (tucked under the top frame)
LED_WIN = (5.4, 3.6)   # LED window size (WS2812B-4020 body 4.5 x 2.75 + clearance)
LED_WIN_R = 0.5
ACR_CORNER_R = 0.5
KEY_ETCH_INSET = 0.0   # etch the copper key-pad outline (pads have 1 mm gaps)


# ---------------- tiny s-expression helpers ----------------
def blocks(text, head):
    """yield every balanced '(head ...)' block"""
    i = 0
    while True:
        j = text.find("(" + head, i)
        if j < 0:
            return
        d = 0
        k = j
        while True:
            c = text[k]
            if c == "(":
                d += 1
            elif c == ")":
                d -= 1
                if d == 0:
                    break
            k += 1
        yield text[j:k + 1]
        i = k + 1


def rot(x, y, deg):
    # KiCad: y down, positive angle = counter-clockwise on screen
    a = math.radians(deg)
    return (x * math.cos(a) + y * math.sin(a), -x * math.sin(a) + y * math.cos(a))


def parse():
    s = open(PCB, encoding="utf8").read()
    fps = {}
    for fp in blocks(s, 'footprint "'):
        ref = re.search(r'\(property "Reference" "([^"]*)"', fp).group(1)
        m = re.search(r'^\(footprint "[^"]+"\s*(?:\(\w+[^()]*\)\s*)*?\(at ([-\d.]+) ([-\d.]+)(?: ([-\d.]+))?\)', fp, re.S)
        if not m:
            m = re.search(r'\(at ([-\d.]+) ([-\d.]+)(?: ([-\d.]+))?\)', fp)
        x, y, r = float(m.group(1)), float(m.group(2)), float(m.group(3) or 0)
        fps.setdefault(ref, []).append((x, y, r, fp))

    # board outline: top-level gr_line on Edge.Cuts (sharp rectangle on this board)
    top = s
    for fp in blocks(s, 'footprint "'):
        top = top.replace(fp, "")
    xs, ys = [], []
    for g in blocks(top, "gr_"):
        if '"Edge.Cuts"' in g:
            for a, b in re.findall(r"\((?:start|end|mid|xy) ([-\d.]+) ([-\d.]+)\)", g):
                xs.append(float(a))
                ys.append(float(b))
    board = (min(xs), min(ys), max(xs), max(ys))
    return fps, board


def key_polys(fps):
    polys = []
    for ref in ("J3", "J4"):
        for fx, fy, fr, fp in fps[ref]:
            for pad in blocks(fp, 'pad "'):
                pm = re.search(r'\(at ([-\d.]+) ([-\d.]+)', pad)
                px, py = float(pm.group(1)), float(pm.group(2))
                best = None
                for gp in blocks(pad, "gr_poly"):
                    pts = [(float(a), float(b)) for a, b in re.findall(r"\(xy ([-\d.]+) ([-\d.]+)\)", gp)]
                    area = abs(sum(pts[i][0] * pts[i - 1][1] - pts[i - 1][0] * pts[i][1] for i in range(len(pts)))) / 2
                    if best is None or area > best[0]:
                        best = (area, pts)
                if best and best[0] > 20:
                    # pad 'at' is relative to the footprint origin; rotate both by the footprint angle
                    pts = []
                    rpx, rpy = rot(px, py, fr) if fr else (px, py)
                    for (x, y) in best[1]:
                        rx, ry = rot(x, y, fr) if fr else (x, y)
                        pts.append((round(fx + rpx + rx, 4), round(fy + rpy + ry, 4)))
                    xs = [p[0] for p in pts]
                    w = max(xs) - min(xs)
                    polys.append({"pts": pts, "black": w < 14 and len(pts) <= 5})
    return polys


def inside(pt, poly):
    x, y = pt
    c = False
    for i in range(len(poly)):
        (x1, y1), (x2, y2) = poly[i - 1], poly[i]
        if (y1 > y) != (y2 > y) and x < x1 + (y - y1) * (x2 - x1) / (y2 - y1):
            c = not c
    return c


def light_barrier(keys, leds, ax0, ax1, ay0):
    """Rectangles (KiCad coords) of the anti-crosstalk channel: every gap between
    key pads, carried straight up past the LEDs to the acrylic's back edge.
    Each key keeps an un-etched 'light column' from its LED window down into
    its pad, and the channels in between scatter light before it can leak
    sideways into the neighbouring key."""
    key_top = min(p[1] for k in keys for p in k["pts"])
    key_bot = max(p[1] for k in keys for p in k["pts"])
    cols = []
    for k in keys:
        ty = min(p[1] for p in k["pts"])
        txs = [p[0] for p in k["pts"] if abs(p[1] - ty) < 1e-6]
        cols.append((min(txs), max(txs)))
    wins = [(lx - LED_WIN[0] / 2 - 0.3, ly - LED_WIN[1] / 2 - 0.3, lx + LED_WIN[0] / 2 + 0.3, ly + LED_WIN[1] / 2 + 0.3)
            for lx, ly in leds]
    for (lx, ly), w in zip(leds, wins):
        assert any(c0 <= w[0] and w[2] <= c1 for c0, c1 in cols), "LED window at x=%g leaves its key column" % lx

    xs = {ax0, ax1} | {p[0] for k in keys for p in k["pts"]} | {w[0] for w in wins} | {w[2] for w in wins}
    ys = {ay0, key_top, key_bot} | {p[1] for k in keys for p in k["pts"]} | {w[1] for w in wins} | {w[3] for w in wins}
    xs = sorted(x for x in xs if ax0 <= x <= ax1)
    ys = sorted(y for y in ys if ay0 <= y <= key_bot)

    def open_cell(cx, cy):
        if any(w[0] < cx < w[2] and w[1] < cy < w[3] for w in wins):
            return True
        if cy < key_top:
            return any(c0 < cx < c1 for c0, c1 in cols)
        return any(inside((cx, cy), k["pts"]) for k in keys)

    rows = []
    for y0, y1 in zip(ys, ys[1:]):
        spans, start = [], None
        for x0, x1 in zip(xs, xs[1:]):
            etch = not open_cell((x0 + x1) / 2, (y0 + y1) / 2)
            if etch and start is None:
                start = x0
            if not etch and start is not None:
                spans.append((start, x0))
                start = None
        if start is not None:
            spans.append((start, xs[-1]))
        rows.append((y0, y1, [s for s in spans if s[1] - s[0] >= 0.3]))
    # merge identical spans of consecutive rows
    rects, live = [], {}
    for y0, y1, spans in rows:
        nxt = {}
        for s in spans:
            nxt[s] = live.pop(s, y0)
        for s, sy in live.items():
            rects.append((s[0], sy, s[1], y0))
        live = nxt
        last = y1
    for s, sy in live.items():
        rects.append((s[0], sy, s[1], last))
    return rects


def main():
    fps, (bx0, by0, bx1, by1) = parse()

    holes = sorted([(fps[r][0][0], fps[r][0][1]) for r in fps if re.fullmatch(r"H\d+", r)])
    leds = sorted([(fps[r][0][0], fps[r][0][1]) for r in fps if re.fullmatch(r"D\d+", r)])
    mpr = sorted([(fps[r][0][0], fps[r][0][1]) for r in ("U1", "U2")])
    conn = {r: fps[r][0][:3] for r in ("J1", "J2", "J5", "J6")}
    smd_b = [fps[r][0][:3] for r in fps if re.fullmatch(r"R\d+", r)]
    keys = key_polys(fps)
    assert len(leds) == 24 and len(keys) == 24, (len(leds), len(keys))

    # ---------- OpenSCAD data ----------
    def v(p):
        return "[%g, %g]" % p
    with open(os.path.join(HERE, "key-panel-data.scad"), "w", encoding="utf8") as f:
        f.write("// generated by gen_key_panel.py from the KiCad board -- do not edit\n")
        f.write("// all coordinates are KiCad (x right, y down), mm\n")
        f.write("kp_board = [%g, %g, %g, %g];  // x0, y0, x1, y1\n" % (bx0, by0, bx1, by1))
        f.write("kp_holes = [%s];\n" % ", ".join(v(h) for h in holes))
        f.write("kp_leds  = [%s];\n" % ", ".join(v(l) for l in leds))
        f.write("kp_mpr   = [%s];   // footprint origin (bottom-left pin row)\n" % ", ".join(v(m) for m in mpr))
        f.write("kp_conn  = [%s];   // J1, J2, J5, J6 : x, y, rot\n" % ", ".join("[%g, %g, %g]" % conn[r] for r in ("J1", "J2", "J5", "J6")))
        f.write("kp_smd_b = [%s];   // B.Cu 1210 jumpers: x, y, rot\n" % ", ".join("[%g, %g, %g]" % r for r in sorted(smd_b)))
        f.write("kp_keys_y = [%g, %g];   // key area top / bottom\n" % (
            min(p[1] for k in keys for p in k["pts"]), max(p[1] for k in keys for p in k["pts"])))

    # ---------- acrylic ----------
    ax0, ax1 = bx0 + ACR_EDGE_MARGIN, bx1 - ACR_EDGE_MARGIN
    ay0, ay1 = ACR_TOP_Y, by1 - ACR_EDGE_MARGIN
    W, H = ax1 - ax0, ay1 - ay0
    barrier = light_barrier(keys, leds, ax0, ax1, ay0)

    # acrylic geometry for the 3D model (same data as the laser files)
    with open(os.path.join(HERE, "key-panel-data.scad"), "a", encoding="utf8") as f:
        f.write("\n// acrylic sheet (KiCad coords)\n")
        f.write("acr_box     = [%g, %g, %g, %g];\n" % (ax0, ay0, ax1, ay1))
        f.write("acr_corner  = %g;\n" % ACR_CORNER_R)
        f.write("acr_win     = [%g, %g, %g];   // LED window w, h, r\n" % (LED_WIN[0], LED_WIN[1], LED_WIN_R))
        f.write("acr_barrier = [%s];\n" % ", ".join("[%.3f, %.3f, %.3f, %.3f]" % r for r in barrier))
        f.write("acr_black   = [%s];\n" % ", ".join(
            "[" + ", ".join("[%g, %g]" % p for p in k["pts"]) + "]" for k in keys if k["black"]))
        f.write("acr_keys    = [%s];\n" % ", ".join(
            "[" + ", ".join("[%g, %g]" % p for p in k["pts"]) + "]" for k in keys))

    def rrect_path(cx, cy, w, h, r):
        x0, y0, x1, y1 = cx - w / 2, cy - h / 2, cx + w / 2, cy + h / 2
        return ("M%.3f,%.3f H%.3f A%.3f,%.3f 0 0 1 %.3f,%.3f V%.3f A%.3f,%.3f 0 0 1 %.3f,%.3f "
                "H%.3f A%.3f,%.3f 0 0 1 %.3f,%.3f V%.3f A%.3f,%.3f 0 0 1 %.3f,%.3f Z") % (
            x0 + r, y0, x1 - r, r, r, x1, y0 + r, y1 - r, r, r, x1 - r, y1,
            x0 + r, r, r, x0, y1 - r, y0 + r, r, r, x0 + r, y0)

    def svg(mirror):
        def X(x):
            x = x - ax0
            return W - x if mirror else x

        def Y(y):
            return y - ay0

        def poly(pts):
            return "M" + " L".join("%.3f,%.3f" % (X(x), Y(y)) for x, y in pts) + " Z"

        out = []
        out.append('<?xml version="1.0" encoding="UTF-8"?>')
        out.append('<svg xmlns="http://www.w3.org/2000/svg" width="%.3fmm" height="%.3fmm" viewBox="0 0 %.3f %.3f">' % (W, H, W, H))
        out.append("<!-- key-panel acrylic, %g mm. %s view. Red = CUT (inner first, outline last), "
                   "green = ETCH_BARRIER (deep raster, anti-crosstalk), blue = ETCH line (vector score), black = ETCH fill (raster). -->" % (
                       ACR_T, "BACK (mirrored)" if mirror else "TOP"))
        # light barrier: deep raster channel between keys, up to the back edge
        out.append('<g id="ETCH_BARRIER" fill="#00a000" stroke="none">')
        for (x0, y0, x1, y1) in barrier:
            xa, xb = sorted((X(x0), X(x1)))
            out.append('<rect x="%.3f" y="%.3f" width="%.3f" height="%.3f"/>' % (xa, Y(y0), xb - xa, y1 - y0))
        out.append("</g>")
        # etch fill: black keys (frosted, glow when edge-lit)
        out.append('<g id="ETCH_FILL" fill="#000000" stroke="none">')
        for k in keys:
            if k["black"]:
                out.append('<path d="%s"/>' % poly(k["pts"]))
        out.append("</g>")
        # etch lines: every key outline
        out.append('<g id="ETCH_LINE" fill="none" stroke="#0000ff" stroke-width="0.1">')
        for k in keys:
            out.append('<path d="%s"/>' % poly(k["pts"]))
        out.append("</g>")
        # cuts: LED windows, then the outline
        out.append('<g id="CUT_INNER" fill="none" stroke="#ff0000" stroke-width="0.1">')
        for (lx, ly) in leds:
            out.append('<path d="%s"/>' % rrect_path(X(lx), Y(ly), LED_WIN[0], LED_WIN[1], LED_WIN_R))
        out.append("</g>")
        out.append('<g id="CUT_OUTER" fill="none" stroke="#ff0000" stroke-width="0.1">')
        out.append('<path d="%s"/>' % rrect_path(W / 2, H / 2, W, H, ACR_CORNER_R))
        out.append("</g>")
        out.append("</svg>")
        return "\n".join(out) + "\n"

    os.makedirs(os.path.join(HERE, "acrylic"), exist_ok=True)
    open(os.path.join(HERE, "acrylic", "key-panel-acrylic.svg"), "w").write(svg(False))
    open(os.path.join(HERE, "acrylic", "key-panel-acrylic-back.svg"), "w").write(svg(True))

    # ---------- DXF (R12, LINE entities, y up) ----------
    def dxf_lines(pts, layer, closed=True):
        seq = pts + ([pts[0]] if closed else [])
        out = []
        for (x1, y1), (x2, y2) in zip(seq, seq[1:]):
            out += ["0", "LINE", "8", layer, "10", "%.4f" % (x1 - ax0), "20", "%.4f" % (ay1 - y1),
                    "30", "0", "11", "%.4f" % (x2 - ax0), "21", "%.4f" % (ay1 - y2), "31", "0"]
        return out

    def rect_pts(cx, cy, w, h):
        return [(cx - w / 2, cy - h / 2), (cx + w / 2, cy - h / 2), (cx + w / 2, cy + h / 2), (cx - w / 2, cy + h / 2)]

    d = ["0", "SECTION", "2", "ENTITIES"]
    d += dxf_lines(rect_pts((ax0 + ax1) / 2, (ay0 + ay1) / 2, W, H), "CUT")
    for (lx, ly) in leds:
        d += dxf_lines(rect_pts(lx, ly, LED_WIN[0], LED_WIN[1]), "CUT")
    for k in keys:
        d += dxf_lines(k["pts"], "ETCH")
    for (x0, y0, x1, y1) in barrier:
        d += dxf_lines([(x0, y0), (x1, y0), (x1, y1), (x0, y1)], "BARRIER")
    d += ["0", "ENDSEC", "0", "EOF"]
    open(os.path.join(HERE, "acrylic", "key-panel-acrylic.dxf"), "w").write("\n".join(d) + "\n")

    print("board %.2f x %.2f, acrylic %.2f x %.2f, %d holes, %d LEDs, %d keys (%d black)" % (
        bx1 - bx0, by1 - by0, W, H, len(holes), len(leds), len(keys), sum(k["black"] for k in keys)))


if __name__ == "__main__":
    main()

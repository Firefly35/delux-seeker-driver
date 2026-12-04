#!/usr/bin/env python3
# Seeker Panel icon, generated from the mouse outlines of the panel drawing
# (common/src/MouseViewsData.hpp): thumb-side view on a graphite rounded
# square, light rim around the silhouette.
#
#   make_icon.py                      writes seeker-panel.svg (detailed, for
#                                     64 px and up) and seeker-panel-small.svg
#                                     (silhouette only, for 16 and 32 px)
#   make_icon.py --icns <file.icns>   also builds the macOS icon (macOS only:
#                                     sips and iconutil)
#
# The outlines come from an automatic photo cut-out: the icon smooths them
# (moving average), since its rim would show every small bump. The panel
# drawing itself is unchanged. Output is deterministic; the generated files
# are committed, so building the project does not need Python.
#
# Copyright (c) 2026 Loïc Touraine
# SPDX-License-Identifier: MIT

import math
import os
import re
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
DATA = os.path.join(HERE, "..", "src", "MouseViewsData.hpp")

# Icon grid: 1024 canvas, 824 rounded square (macOS template), mouse
# outline fitted to MOUSE_WIDTH and centered on MOUSE_CENTER.
SQUARE = '<rect x="100" y="100" width="824" height="824" rx="185"/>'
MOUSE_WIDTH = 720
MOUSE_CENTER = (512, 535)

BACKGROUND_TOP, BACKGROUND_BOTTOM = "#3a3d44", "#17181b"
RIM = "#b4b8bf"
BODY, REST, HONEYCOMB, SEAM = "#4a4e56", "#5a5e66", "#5b8ff0", "#2a2c30"
BUTTON_FILL, BUTTON_EDGE = "#1d1f22", "#4a4d52"
SOCKET, DOME_LIGHT, DOME_DARK = "#121315", "#d6d8dc", "#2a2c30"


def points(source, name):
    match = re.search(r"const Point %s\[\] = \{(.*?)\};" % name, source, re.S)
    if match is None:
        sys.exit("make_icon: %s not found in %s" % (name, DATA))
    return [(float(x), float(y)) for x, y in re.findall(r"\{(\d+), (\d+)\}", match.group(1))]


def averaged(pts, half_window=3, passes=2):
    """Circular moving average: removes the cut-out's small bumps."""
    n = len(pts)
    span = 2 * half_window + 1
    for _ in range(passes):
        pts = [(sum(pts[(i + j) % n][0] for j in range(-half_window, half_window + 1)) / span,
                sum(pts[(i + j) % n][1] for j in range(-half_window, half_window + 1)) / span)
               for i in range(n)]
    return pts


def spline(pts, closed=True):
    """Catmull-Rom through the points, as cubic Bézier segments."""
    n = len(pts)
    d = "M%.1f,%.1f" % pts[0]
    for i in range(n if closed else n - 1):
        p0 = pts[(i - 1) % n] if closed or i > 0 else pts[0]
        p1, p2 = pts[i], pts[(i + 1) % n]
        p3 = pts[(i + 2) % n] if closed or i + 2 < n else p2
        c1 = (p1[0] + (p2[0] - p0[0]) / 6, p1[1] + (p2[1] - p0[1]) / 6)
        c2 = (p2[0] - (p3[0] - p1[0]) / 6, p2[1] - (p3[1] - p1[1]) / 6)
        d += " C%.1f,%.1f %.1f,%.1f %.1f,%.1f" % (c1 + c2 + p2)
    return d + (" Z" if closed else "")


def hexagons(x0, y0, x1, y1, radius, gap):
    cells = []
    width = math.sqrt(3) * radius
    row, y = 0, y0
    while y < y1:
        x = x0 + (width / 2 if row % 2 else 0)
        while x < x1:
            corners = " ".join("%.1f,%.1f" % (x + (radius - gap) * math.cos(math.radians(60 * k + 30)),
                                              y + (radius - gap) * math.sin(math.radians(60 * k + 30)))
                               for k in range(6))
            cells.append('<polygon points="%s"/>' % corners)
            x += width
        y += 1.5 * radius
        row += 1
    return "".join(cells)


def icon(paths, detailed):
    # Outline bounding box in photo pixels: x 343..1944, y 238..1291.
    scale = MOUSE_WIDTH / 1601.0
    transform = "translate(%d %d) scale(%.4f) translate(-1143.5 -764.5)" % (
        MOUSE_CENTER[0], MOUSE_CENTER[1], scale)
    defs = ('<linearGradient id="background" x1="0" y1="0" x2="0" y2="1">'
            '<stop offset="0" stop-color="%s"/><stop offset="1" stop-color="%s"/></linearGradient>'
            '<clipPath id="square">%s</clipPath>' % (BACKGROUND_TOP, BACKGROUND_BOTTOM, SQUARE))
    mouse = ['<g transform="%s">' % transform,
             '<path d="%s" fill="none" stroke="%s" stroke-width="%d" stroke-linejoin="round"/>'
             % (paths["outline"], RIM, 26 if detailed else 40),
             '<path d="%s" fill="%s"/>' % (paths["outline"], REST),
             '<path d="%s" fill="%s"/>' % (paths["body"], BODY)]
    if detailed:
        defs += ('<clipPath id="honeycomb"><path d="%s"/></clipPath>'
                 '<radialGradient id="dome" cx="0.4" cy="0.3" r="0.8">'
                 '<stop offset="0" stop-color="%s"/><stop offset="1" stop-color="%s"/></radialGradient>'
                 % (paths["honeycomb"], DOME_LIGHT, DOME_DARK))
        mouse += ['<g clip-path="url(#honeycomb)" fill="%s">%s</g>'
                  % (HONEYCOMB, hexagons(1000, 330, 1450, 1060, 26, 5)),
                  '<path d="%s" fill="none" stroke="%s" stroke-width="10"/>' % (paths["seam"], SEAM)]
        mouse += ['<path d="%s" fill="%s" stroke="%s" stroke-width="6"/>' % (paths[b], BUTTON_FILL, BUTTON_EDGE)
                  for b in ("button_front", "button_back")]
        mouse += ['<ellipse cx="714" cy="532" rx="118" ry="108" fill="%s"/>' % SOCKET,
                  '<ellipse cx="714" cy="532" rx="88" ry="80" fill="url(#dome)"/>']
    else:
        mouse.append('<path d="%s" fill="%s"/>' % (paths["honeycomb_band"], HONEYCOMB))
    mouse.append("</g>")
    return ('<svg xmlns="http://www.w3.org/2000/svg" width="1024" height="1024" viewBox="0 0 1024 1024">'
            '<defs>%s</defs><g clip-path="url(#square)">'
            '<rect x="100" y="100" width="824" height="824" fill="url(#background)"/>%s</g></svg>\n'
            % (defs, "".join(mouse)))


def build_icns(detailed_svg, small_svg, output):
    # (file name in the iconset, pixel size): 16 and 32 px use the small icon.
    sizes = [("16x16", 16), ("16x16@2x", 32), ("32x32", 32), ("32x32@2x", 64),
             ("128x128", 128), ("128x128@2x", 256), ("256x256", 256),
             ("256x256@2x", 512), ("512x512", 512), ("512x512@2x", 1024)]
    work = tempfile.mkdtemp()
    try:
        iconset = os.path.join(work, "SeekerPanel.iconset")
        os.mkdir(iconset)
        for name, size in sizes:
            source = small_svg if size <= 32 else detailed_svg
            subprocess.run(["sips", "-s", "format", "png", "-z", str(size), str(size), source,
                            "--out", os.path.join(iconset, "icon_%s.png" % name)],
                           check=True, stdout=subprocess.DEVNULL)
        subprocess.run(["iconutil", "-c", "icns", iconset, "-o", output], check=True)
    finally:
        shutil.rmtree(work)


def main():
    source = open(DATA, encoding="utf-8").read()
    paths = {
        "outline": spline(averaged(points(source, "THUMB_OUTLINE"))),
        "body": spline(averaged(points(source, "THUMB_BODY"))),
        # The honeycomb is a thin, pointed area: averaging would narrow it.
        # The detailed icon clips its cells with the raw outline; the small
        # icon fills the averaged one, a plain band at 16 and 32 px.
        "honeycomb": spline(points(source, "THUMB_HONEYCOMB")),
        "honeycomb_band": spline(averaged(points(source, "THUMB_HONEYCOMB"))),
        "seam": spline(points(source, "THUMB_SEAM"), closed=False),
        "button_front": spline(points(source, "THUMB_BUTTON_FRONT")),
        "button_back": spline(points(source, "THUMB_BUTTON_BACK")),
    }
    detailed = os.path.join(HERE, "seeker-panel.svg")
    small = os.path.join(HERE, "seeker-panel-small.svg")
    for path, is_detailed in ((detailed, True), (small, False)):
        with open(path, "w", encoding="utf-8") as out:
            out.write(icon(paths, is_detailed))
    if len(sys.argv) == 3 and sys.argv[1] == "--icns":
        build_icns(detailed, small, sys.argv[2])
    elif len(sys.argv) != 1:
        sys.exit("usage: make_icon.py [--icns <file.icns>]")


if __name__ == "__main__":
    main()

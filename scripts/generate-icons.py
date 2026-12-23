#!/usr/bin/env python3
"""Generate `packages/uikit/icons_data.blood` from the icons the React UI uses.

Reads every `@tabler/icons-react` import in `ui/src` (excluding `ui/src/features/ports`)
plus the GameNode wordmark SVG, normalises the SVG geometry to absolute M/L/C/Q/Z
path data, triangulates filled paths (even-odd), and writes one Blood table.

Usage:
    python3 scripts/generate-icons.py [--check]

--check only compares the generated output with the committed file and exits 1 on a
difference.
"""
from __future__ import annotations

import argparse
import json
import math
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "ui" / "src"
TABLER = ROOT / "ui" / "node_modules" / "@tabler" / "icons-react" / "dist" / "esm" / "icons"
LOGO = SRC / "assets" / "icons" / "gamenode-logo.svg"
OUT = ROOT / "packages" / "uikit" / "icons_data.blood"

# Brand/module icons that have no legacy import but are part of the fixed public icon set.
EXTRA_TABLER: list[str] = []


def used_icons() -> list[str]:
    names: set[str] = set()
    for path in sorted(SRC.rglob("*")):
        if path.suffix not in (".ts", ".tsx"):
            continue
        if "features/ports" in path.parts:
            continue
        text = path.read_text(errors="ignore")
        for match in re.finditer(
            r"import\s*\{([^}]*)\}\s*from\s*'@tabler/icons-react'", text, re.S
        ):
            for item in match.group(1).split(","):
                item = item.strip().removeprefix("type").strip()
                if item.startswith("Icon") and item != "TablerIcon":
                    names.add(item)
    names.update(EXTRA_TABLER)
    return sorted(names)


# ---------------------------------------------------------------------------
# SVG path parsing and normalisation to absolute M / L / C / Q / Z


class PathReader:
    def __init__(self, d: str):
        self.d = d
        self.i = 0

    def skip(self) -> None:
        while self.i < len(self.d) and self.d[self.i] in " \t\r\n,":
            self.i += 1

    def command(self) -> str | None:
        self.skip()
        if self.i >= len(self.d):
            return None
        c = self.d[self.i]
        if c.isalpha():
            self.i += 1
            return c
        return None

    def number(self) -> float:
        self.skip()
        start = self.i
        if self.d[self.i] in "+-":
            self.i += 1
        seen_dot = False
        while self.i < len(self.d):
            c = self.d[self.i]
            if c.isdigit():
                self.i += 1
            elif c == "." and not seen_dot:
                seen_dot = True
                self.i += 1
            else:
                break
        if self.i < len(self.d) and self.d[self.i] in "eE":
            j = self.i + 1
            if j < len(self.d) and self.d[j] in "+-":
                j += 1
            if j < len(self.d) and self.d[j].isdigit():
                self.i = j
                while self.i < len(self.d) and self.d[self.i].isdigit():
                    self.i += 1
        return float(self.d[start:self.i])

    def flag(self) -> bool:
        self.skip()
        c = self.d[self.i]
        self.i += 1
        return c == "1"


def arc_to_cubics(p0, rx, ry, phi_deg, large, sweep, p1):
    """Endpoint parameterisation of an ellipse arc to cubic Béziers (SVG F.6)."""
    x0, y0 = p0
    x1, y1 = p1
    if rx == 0 or ry == 0 or (x0 == x1 and y0 == y1):
        return [("L", x1, y1)]
    rx, ry = abs(rx), abs(ry)
    phi = math.radians(phi_deg % 360.0)
    cosphi, sinphi = math.cos(phi), math.sin(phi)
    dx, dy = (x0 - x1) / 2.0, (y0 - y1) / 2.0
    x1p = cosphi * dx + sinphi * dy
    y1p = -sinphi * dx + cosphi * dy
    lam = (x1p * x1p) / (rx * rx) + (y1p * y1p) / (ry * ry)
    if lam > 1.0:
        s = math.sqrt(lam)
        rx *= s
        ry *= s
    num = rx * rx * ry * ry - rx * rx * y1p * y1p - ry * ry * x1p * x1p
    den = rx * rx * y1p * y1p + ry * ry * x1p * x1p
    if den == 0:
        return [("L", x1, y1)]
    coef = math.sqrt(max(0.0, num / den))
    if large == sweep:
        coef = -coef
    cxp = coef * (rx * y1p / ry)
    cyp = coef * (-ry * x1p / rx)
    cx = cosphi * cxp - sinphi * cyp + (x0 + x1) / 2.0
    cy = sinphi * cxp + cosphi * cyp + (y0 + y1) / 2.0

    def angle(ux, uy, vx, vy):
        dot = ux * vx + uy * vy
        det = ux * vy - uy * vx
        return math.atan2(det, dot)

    ux, uy = (x1p - cxp) / rx, (y1p - cyp) / ry
    vx, vy = (-x1p - cxp) / rx, (-y1p - cyp) / ry
    theta1 = angle(1.0, 0.0, ux, uy)
    dtheta = angle(ux, uy, vx, vy)
    if not sweep and dtheta > 0:
        dtheta -= 2 * math.pi
    elif sweep and dtheta < 0:
        dtheta += 2 * math.pi
    segments = max(1, int(math.ceil(abs(dtheta) / (math.pi / 2.0) - 1e-9)))
    delta = dtheta / segments
    t = 4.0 / 3.0 * math.tan(delta / 4.0)
    out = []
    for k in range(segments):
        a0 = theta1 + k * delta
        a1 = a0 + delta
        e0 = (math.cos(a0), math.sin(a0))
        e1 = (math.cos(a1), math.sin(a1))
        c1x, c1y = e0[0] - t * e0[1], e0[1] + t * e0[0]
        c2x, c2y = e1[0] + t * e1[1], e1[1] - t * e1[0]

        def map_pt(px, py):
            qx, qy = px * rx, py * ry
            return (
                cx + cosphi * qx - sinphi * qy,
                cy + sinphi * qx + cosphi * qy,
            )

        a = map_pt(*e0)
        b = map_pt(c1x, c1y)
        c = map_pt(c2x, c2y)
        d = map_pt(*e1)
        if k == 0:
            a = (x0, y0) if abs(a[0] - x0) < 1e-6 and abs(a[1] - y0) < 1e-6 else a
        if k == segments - 1:
            d = (x1, y1)
        out.append(("C", b[0], b[1], c[0], c[1], d[0], d[1]))
    return out


def normalize_path(d: str) -> list[tuple]:
    """Absolute-only M/L/C/Q/Z operations with curves preserved."""
    r = PathReader(d)
    ops: list[tuple] = []
    cur = (0.0, 0.0)
    start = (0.0, 0.0)
    last_ctrl: tuple[float, float] | None = None
    last_cmd = ""
    cmd = ""
    while True:
        r.skip()
        if r.i >= len(r.d):
            break
        if r.d[r.i].isalpha():
            cmd = r.d[r.i]
            r.i += 1
        elif cmd == "":
            break
        # else: implicit repeat of the previous command (M repeats as L)
        c = cmd
        rel = c.islower()
        up = c.upper()
        if up == "M":
            x, y = r.number(), r.number()
            if rel:
                x, y = cur[0] + x, cur[1] + y
            ops.append(("M", x, y))
            cur = start = (x, y)
            last_ctrl = None
            if cmd == "M":
                cmd = "L"
            elif cmd == "m":
                cmd = "l"
        elif up == "L":
            x, y = r.number(), r.number()
            if rel:
                x, y = cur[0] + x, cur[1] + y
            ops.append(("L", x, y))
            cur = (x, y)
            last_ctrl = None
        elif up == "H":
            x = r.number()
            if rel:
                x = cur[0] + x
            ops.append(("L", x, cur[1]))
            cur = (x, cur[1])
            last_ctrl = None
        elif up == "V":
            y = r.number()
            if rel:
                y = cur[1] + y
            ops.append(("L", cur[0], y))
            cur = (cur[0], y)
            last_ctrl = None
        elif up == "C":
            x1, y1, x2, y2, x, y = (r.number() for _ in range(6))
            if rel:
                x1, y1, x2, y2, x, y = (
                    x1 + cur[0], y1 + cur[1], x2 + cur[0], y2 + cur[1],
                    x + cur[0], y + cur[1],
                )
            ops.append(("C", x1, y1, x2, y2, x, y))
            last_ctrl = (x2, y2)
            cur = (x, y)
        elif up == "S":
            x2, y2, x, y = (r.number() for _ in range(4))
            if rel:
                x2, y2, x, y = x2 + cur[0], y2 + cur[1], x + cur[0], y + cur[1]
            if last_ctrl is not None and last_cmd in ("C", "S"):
                x1, y1 = 2 * cur[0] - last_ctrl[0], 2 * cur[1] - last_ctrl[1]
            else:
                x1, y1 = cur
            ops.append(("C", x1, y1, x2, y2, x, y))
            last_ctrl = (x2, y2)
            cur = (x, y)
        elif up == "Q":
            x1, y1, x, y = (r.number() for _ in range(4))
            if rel:
                x1, y1, x, y = x1 + cur[0], y1 + cur[1], x + cur[0], y + cur[1]
            ops.append(("Q", x1, y1, x, y))
            last_ctrl = (x1, y1)
            cur = (x, y)
        elif up == "T":
            x, y = r.number(), r.number()
            if rel:
                x, y = x + cur[0], y + cur[1]
            if last_ctrl is not None and last_cmd in ("Q", "T"):
                x1, y1 = 2 * cur[0] - last_ctrl[0], 2 * cur[1] - last_ctrl[1]
            else:
                x1, y1 = cur
            ops.append(("Q", x1, y1, x, y))
            last_ctrl = (x1, y1)
            cur = (x, y)
        elif up == "A":
            rx, ry, rot = r.number(), r.number(), r.number()
            large, sweep = r.flag(), r.flag()
            x, y = r.number(), r.number()
            if rel:
                x, y = x + cur[0], y + cur[1]
            ops.extend(arc_to_cubics(cur, rx, ry, rot, large, sweep, (x, y)))
            cur = (x, y)
            last_ctrl = None
        elif up == "Z":
            ops.append(("Z",))
            cur = start
            last_ctrl = None
        else:
            raise ValueError(f"unsupported path command {c!r} in {d!r}")
        last_cmd = up
    return ops


def fmt(v: float) -> str:
    if abs(v) < 0.0005:
        v = 0.0
    s = f"{v:.3f}".rstrip("0")
    if s.endswith("."):
        s += "0"
    if s in ("-0.0", ""):
        s = "0.0"
    return s


def op_string(ops: list[tuple]) -> str:
    parts: list[str] = []
    for op in ops:
        if op[0] == "Z":
            parts.append("Z")
        else:
            parts.append(op[0])
            parts.extend(fmt(v) for v in op[1:])
    return " ".join(parts)


def subpaths(ops: list[tuple]) -> list[list[tuple[float, float]]]:
    """Flatten ops into closed point loops (for fills only)."""
    loops: list[list[tuple[float, float]]] = []
    loop: list[tuple[float, float]] = []
    cur = (0.0, 0.0)
    for op in ops:
        if op[0] == "M":
            if loop:
                loops.append(loop)
            loop = [(op[1], op[2])]
            cur = (op[1], op[2])
        elif op[0] == "L":
            loop.append((op[1], op[2]))
            cur = (op[1], op[2])
        elif op[0] == "Q":
            x1, y1, x, y = op[1:]
            steps = 8
            for i in range(1, steps + 1):
                t = i / steps
                u = 1.0 - t
                px = u * u * cur[0] + 2 * u * t * x1 + t * t * x
                py = u * u * cur[1] + 2 * u * t * y1 + t * t * y
                loop.append((px, py))
            cur = (x, y)
        elif op[0] == "C":
            x1, y1, x2, y2, x, y = op[1:]
            steps = 10
            for i in range(1, steps + 1):
                t = i / steps
                u = 1.0 - t
                px = u**3 * cur[0] + 3 * u * u * t * x1 + 3 * u * t * t * x2 + t**3 * x
                py = u**3 * cur[1] + 3 * u * u * t * y1 + 3 * u * t * t * y2 + t**3 * y
                loop.append((px, py))
            cur = (x, y)
        elif op[0] == "Z":
            if loop and loop[-1] != loop[0]:
                loop.append(loop[0])
    if loop:
        loops.append(loop)
    # Drop degenerate polygons.
    cleaned = []
    for lp in loops:
        if len(lp) >= 3:
            cleaned.append(lp)
    return cleaned


def triangulate(loops: list[list[tuple[float, float]]]) -> list[tuple]:
    """Even-odd scanline triangulation: `(a, b, c, sharp)` for each triangle.

    `sharp` marks the edges that two triangles share: AB 8, BC 16, CA 32 (`TRI_SHARP_*` in
    vendor/ui/gpu/abi.blood). Without the marks, Direct3D smooths them and seams show.
    """
    edges: list[tuple[tuple[float, float], tuple[float, float]]] = []
    ys: set[float] = set()
    for loop in loops:
        for i in range(len(loop)):
            a = loop[i]
            b = loop[(i + 1) % len(loop)]
            if a[1] == b[1]:
                continue
            edges.append((a, b))
            ys.add(round(a[1], 4))
            ys.add(round(b[1], 4))
    if not edges:
        return []
    sorted_ys = sorted(ys)
    bands: list[tuple[float, float, list[tuple[float, float, float, float]]]] = []

    def x_at(edge, y):
        a, b = edge
        return a[0] + (y - a[1]) * (b[0] - a[0]) / (b[1] - a[1])

    for k in range(len(sorted_ys) - 1):
        y0, y1 = sorted_ys[k], sorted_ys[k + 1]
        if y1 - y0 < 1e-4:
            continue
        ym = (y0 + y1) * 0.5
        active: list[tuple[float, tuple, tuple]] = []
        for a, b in edges:
            lo, hi = (a[1], b[1]) if a[1] < b[1] else (b[1], a[1])
            if lo <= ym < hi:
                active.append((x_at((a, b), ym), a, b))
        parts = []
        active.sort(key=lambda item: item[0])
        for j in range(0, len(active) - 1, 2):
            _, a0, b0 = active[j]
            _, a1, b1 = active[j + 1]
            edge0 = (a0, b0)
            edge1 = (a1, b1)
            ax0, bx0 = x_at(edge0, y0), x_at(edge0, y1)
            ax1, bx1 = x_at(edge1, y0), x_at(edge1, y1)
            if max(ax0, bx0, ax1, bx1) - min(ax0, bx0, ax1, bx1) < 1e-4:
                continue
            parts.append(tuple(round(x, 3) for x in (ax0, ax1, bx0, bx1)))
        bands.append((round(y0, 3), round(y1, 3), parts))

    def chain(x0: float, x1: float, beside: list[tuple[float, float]]) -> list[tuple[float, bool]]:
        """The points of a flat edge, each with "a neighbour shares the piece after it"."""
        xs = sorted({x0, x1, *(x for pair in beside for x in pair if x0 < x < x1)})
        out = []
        for n, x in enumerate(xs):
            middle = (x + xs[n + 1]) / 2 if n + 1 < len(xs) else None
            out.append((x, middle is not None and any(lo < middle < hi for lo, hi in beside)))
        return out

    tris: list[tuple] = []

    def add(a, b, c, sharp: int) -> None:
        if abs((b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])) > 1e-9:
            tris.append((a, b, c, sharp))

    for k, (y0, y1, parts) in enumerate(bands):
        above = [(q[2], q[3]) for q in bands[k - 1][2]] if k and bands[k - 1][1] == y0 else []
        below = [(q[0], q[1]) for q in bands[k + 1][2]] if k + 1 < len(bands) and bands[k + 1][0] == y1 else []
        for ax0, ax1, bx0, bx1 in parts:
            top, bottom = chain(ax0, ax1, above), chain(bx0, bx1, below)
            i = j = 0
            while i + 1 < len(top) or j + 1 < len(bottom):
                left = 0 if i == 0 and j == 0 else 1
                if i + 1 < len(top) and (j + 1 >= len(bottom) or i <= j):
                    right = 0 if i + 2 == len(top) and j + 1 == len(bottom) else 1
                    add((top[i][0], y0), (top[i + 1][0], y0), (bottom[j][0], y1), 8 * top[i][1] | 16 * right | 32 * left)
                    i += 1
                else:
                    right = 0 if j + 2 == len(bottom) and i + 1 == len(top) else 1
                    add((top[i][0], y0), (bottom[j + 1][0], y1), (bottom[j][0], y1), 8 * right | 16 * bottom[j][1] | 32 * left)
                    j += 1
    return tris


# ---------------------------------------------------------------------------
# Collect icon definitions


def parse_node(t) -> list[tuple[str, dict]]:
    return [(tag, attrs) for tag, attrs in t]


def tabler_icon(name: str) -> dict:
    path = TABLER / f"{name}.mjs"
    text = path.read_text()
    typ = re.search(r'createReactComponent\("(\w+)"', text).group(1)
    node_match = re.search(r"const __iconNode = (\[.*\]);", text, re.S)
    node = json.loads(node_match.group(1))
    strokes: list[tuple[str, int]] = []
    fills: list[tuple[str, int]] = []
    for tag, attrs in parse_node(node):
        if tag != "path":
            attr_text = " ".join(f'{k}="{v}"' for k, v in attrs.items() if k != "key")
            raise ValueError(f"{name}: unsupported element <{tag} {attr_text}>")
        d = attrs["d"]
        ops = normalize_path(d)
        fill_attr = attrs.get("fill")
        is_fill = fill_attr == "currentColor" or (typ == "filled" and "stroke" not in attrs)
        if is_fill:
            fills.append((op_string(ops), 0))
        else:
            strokes.append((op_string(ops), 0))
    variant = re.sub(r"^Icon", "", name)
    return {
        "variant": variant,
        "label": re.sub(r"(?<!^)(?=[A-Z])", "-", variant).lower(),
        "width": 24.0,
        "height": 24.0,
        "strokes": strokes,
        "fills": fills,
    }


def logo_icon() -> dict:
    svg = LOGO.read_text()
    strokes: list[tuple[str, int]] = []
    fills: list[tuple[str, int]] = []
    vb = re.search(r'viewBox="([^"]+)"', svg)
    parts = [float(p) for p in vb.group(1).split()]
    for group in re.finditer(r'<g[^>]*id="([^"]+)"[^>]*>(.*?)</g>', svg, re.S):
        gid, body = group.group(1), group.group(2)
        group_fill = 0xFFFFFF if gid == "GAME" else 0xF15025
        for pm in re.finditer(r'<path[^>]*d="([^"]+)"[^>]*fill="([^"]+)"', body):
            d, fill = pm.group(1), pm.group(2)
            color = group_fill
            if fill.startswith("#"):
                color = int(fill[1:], 16)
            elif fill == "white":
                color = 0xFFFFFF
            fills.append((op_string(normalize_path(d)), color))
    return {
        "variant": "GameNodeLogo",
        "label": "gamenode-logo",
        "width": parts[2],
        "height": parts[3],
        "strokes": strokes,
        "fills": fills,
    }


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()

    icons = [tabler_icon(name) for name in used_icons()]
    icons.append(logo_icon())
    # Keep enum alphabetical so diffs stay small when the UI imports more icons.
    icons.sort(key=lambda item: item["variant"])

    metas: list[str] = []
    strokes: list[str] = []
    tris: list[str] = []

    for icon in icons:
        stroke_first = len(strokes)
        for d, color in icon["strokes"]:
            strokes.append(f'    IconStrokePart {{ d: "{d}", color: {color}u32 }}')
        stroke_count = len(strokes) - stroke_first
        tri_first = len(tris)
        for d, color in icon["fills"]:
            ops = normalize_path(d)
            loops = subpaths(ops)
            for a, b, c, sharp in triangulate(loops):
                tris.append(
                    "    IconTri { "
                    f"ax: {fmt(a[0])}, ay: {fmt(a[1])}, "
                    f"bx: {fmt(b[0])}, by: {fmt(b[1])}, "
                    f"cx: {fmt(c[0])}, cy: {fmt(c[1])}, color: {color}u32, sharp: {sharp}u32"
                    " }"
                )
        tri_count = len(tris) - tri_first
        metas.append(
            "    IconMeta { "
            f"view_w: {fmt(icon['width'])}, view_h: {fmt(icon['height'])}, "
            f"stroke_first: {stroke_first}, stroke_count: {stroke_count}, "
            f"tri_first: {tri_first}, tri_count: {tri_count}"
            " }"
        )

    variants = [icon["variant"] for icon in icons]
    lines: list[str] = []
    lines.append("/// Generated by `scripts/generate-icons.py`; do not edit by hand.")
    lines.append("/// Icon geometry from `@tabler/icons-react` v3.50.0 (MIT) and the GameNode wordmark.")
    lines.append("namespace gn.uikit")
    lines.append("")
    lines.append("@derive(Eq, Show, Hash, Copy)")
    lines.append("pub enum IconName {")
    for variant in variants:
        lines.append(f"    {variant},")
    lines.append("}")
    lines.append("")
    lines.append("@derive(Eq, Show, Hash, Copy)")
    lines.append("pub struct IconMeta {")
    lines.append("    pub view_w: f32")
    lines.append("    pub view_h: f32")
    lines.append("    pub stroke_first: u32")
    lines.append("    pub stroke_count: u32")
    lines.append("    pub tri_first: u32")
    lines.append("    pub tri_count: u32")
    lines.append("}")
    lines.append("")
    lines.append("/// One normalised absolute SVG path (`M x y L x y C ... Q ... Z`).")
    lines.append("/// `color` 0 means the caller's icon color; non-zero is a fixed `0xRRGGBB` fill.")
    lines.append("pub struct IconStrokePart {")
    lines.append("    pub d: str")
    lines.append("    pub color: u32")
    lines.append("}")
    lines.append("")
    lines.append("@derive(Copy)")
    lines.append("pub struct IconTri {")
    lines.append("    pub ax: f32")
    lines.append("    pub ay: f32")
    lines.append("    pub bx: f32")
    lines.append("    pub by: f32")
    lines.append("    pub cx: f32")
    lines.append("    pub cy: f32")
    lines.append("    pub color: u32")
    lines.append("    /// The edges that another triangle shares.")
    lines.append("    pub sharp: u32")
    lines.append("}")
    lines.append("")
    lines.append(f"const ICON_METAS: [IconMeta; {len(metas)}] = [")
    lines.extend(metas)
    lines.append("]")
    lines.append("")
    lines.append(f"const ICON_STROKES: [IconStrokePart; {len(strokes)}] = [")
    lines.extend(strokes)
    lines.append("]")
    lines.append("")
    lines.append(f"const ICON_TRIS: [IconTri; {len(tris)}] = [")
    lines.extend(tris)
    lines.append("]")
    lines.append("")
    lines.append("pub fn IconName.index(name: IconName) -> u64 {")
    lines.append("    match name {")
    for i, variant in enumerate(variants):
        lines.append(f"        IconName.{variant} => {i}u64")
    lines.append("    }")
    lines.append("}")
    lines.append("")
    lines.append("pub fn IconName.label(name: IconName) -> str {")
    lines.append("    match name {")
    for icon in icons:
        lines.append(f'        IconName.{icon["variant"]} => "{icon["label"]}"')
    lines.append("    }")
    lines.append("}")
    lines.append("")
    lines.append("pub fn icon_meta(name: IconName) -> IconMeta {")
    lines.append("    ICON_METAS[name.index()]")
    lines.append("}")
    lines.append("")
    lines.append("pub fn icon_stroke_part(i: u32) -> IconStrokePart {")
    lines.append("    ICON_STROKES[i.to_u64()]")
    lines.append("}")
    lines.append("")
    lines.append("pub fn icon_tri(i: u32) -> IconTri {")
    lines.append("    ICON_TRIS[i.to_u64()]")
    lines.append("}")
    lines.append("")
    text = "\n".join(lines)

    if args.check:
        current = OUT.read_text() if OUT.exists() else ""
        if current != text:
            print("icons_data.blood is out of date; run scripts/generate-icons.py", file=sys.stderr)
            return 1
        print(f"icons: {len(icons)} icons, {len(strokes)} paths, {len(tris)} triangles (up to date)")
        return 0
    OUT.write_text(text)
    print(f"wrote {OUT.relative_to(ROOT)}: {len(icons)} icons, {len(strokes)} paths, {len(tris)} triangles")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

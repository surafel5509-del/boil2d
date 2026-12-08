#!/usr/bin/env python3
"""Generate the NEON HOP demo level (resource/levels/level1.json).

Kept in the repo so the level can be regenerated or tweaked:
    python3 tools/make_level.py
"""
import json
import os

W, H = 64, 18

def blank():
    return [["."] * W for _ in range(H)]

def rect(grid, x, y, w, h, ch):
    for j in range(y, min(y + h, H)):
        for i in range(x, min(x + w, W)):
            grid[j][i] = ch

solids = blank()

# main ground: grass row + dirt below, with two pits
rect(solids, 0, 14, W, 4, "%")          # dirt base
rect(solids, 0, 14, W, 1, "#")          # grass top
rect(solids, 20, 14, 4, 4, ".")         # pit 1
rect(solids, 41, 14, 5, 4, ".")         # pit 2 (bridged by moving platform)

# stone steps
rect(solids, 30, 12, 4, 2, "X")

# floating metal platforms
rect(solids, 10, 10, 4, 1, "=")
rect(solids, 25, 8, 4, 1, "=")
rect(solids, 37, 10, 4, 1, "=")
rect(solids, 50, 9, 5, 1, "=")

# floating stone islands in the sky (background layer uses these too)
bg = blank()
rect(bg, 6, 3, 5, 1, "X")
rect(bg, 22, 2, 4, 1, "X")
rect(bg, 44, 4, 6, 1, "X")
rect(bg, 56, 1, 5, 1, "X")

rows_solids = ["".join(r) for r in solids]
rows_bg = ["".join(r) for r in bg]

objects = [
    {"type": "player", "x": 64, "y": 400},

    # coins: arcs over platforms and pits
    {"type": "coin", "x": 352, "y": 272},
    {"type": "coin", "x": 384, "y": 256},
    {"type": "coin", "x": 416, "y": 272},
    {"type": "coin", "x": 832, "y": 208},
    {"type": "coin", "x": 864, "y": 192},
    {"type": "coin", "x": 672, "y": 400},
    {"type": "coin", "x": 704, "y": 368},
    {"type": "coin", "x": 736, "y": 400},
    {"type": "coin", "x": 1216, "y": 272},
    {"type": "coin", "x": 1248, "y": 256},
    {"type": "coin", "x": 1376, "y": 384},
    {"type": "coin", "x": 1408, "y": 352},
    {"type": "coin", "x": 1440, "y": 384},
    {"type": "coin", "x": 1648, "y": 240},
    {"type": "coin", "x": 1680, "y": 224},

    # enemies with patrol ranges
    {"type": "enemy", "x": 480, "y": 416, "props": {"patrol": 130, "speed": 75}},
    {"type": "enemy", "x": 1120, "y": 416, "props": {"patrol": 160, "speed": 85}},
    {"type": "enemy", "x": 1560, "y": 416, "props": {"patrol": 120, "speed": 70}},
    {"type": "enemy", "x": 1632, "y": 240, "props": {"patrol": 60, "speed": 55}},

    # moving platforms bridging the pits
    {"type": "platform", "x": 640, "y": 420, "props": {"w": 128, "h": 24, "dx": 1, "dy": 0, "range": 190, "speed": 70}},
    {"type": "platform", "x": 1330, "y": 400, "props": {"w": 112, "h": 24, "dx": 0, "dy": 1, "range": 130, "speed": 55}},

    # goal portal
    {"type": "goal", "x": 1920, "y": 400},
]

level = {
    "name": "neon-hop-1",
    "tile_size": 32,
    "tileset": {"texture": "art/tiles", "columns": 4, "tile_count": 4},
    "layers": [
        {
            "name": "background",
            "type": "tile",
            "parallax": 0.35,
            "legend": {"X": 3},
            "rows": rows_bg,
        },
        {
            "name": "solids",
            "type": "tile",
            "collision": True,
            "legend": {"#": 1, "%": 2, "X": 3, "=": 4},
            "rows": rows_solids,
        },
        {
            "name": "entities",
            "type": "object",
            "objects": objects,
        },
    ],
}

out = os.path.join(os.path.dirname(__file__), "..", "resource", "levels", "level1.json")
os.makedirs(os.path.dirname(out), exist_ok=True)
with open(out, "w") as f:
    json.dump(level, f, indent=1)
print("wrote", os.path.normpath(out))

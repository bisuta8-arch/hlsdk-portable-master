#!/usr/bin/env python3
"""Pack the HEV hand blockout's existing face UVs into component atlas zones.

Run in models/hev/source:
    python tools/pack_hev_hand_uv.py

This is a deterministic atlas zoning pass, not an automatic unwrap. It separates
wrist/palm and each finger chain, with dorsal and palm-facing surfaces placed
on different atlas rows. Side-facing faces use a third row. The source mesh
still needs a proper unwrap and seam review in a 3D editor before release.
"""
from pathlib import Path

SOURCE = Path("v_hev_hand_reference.smd")
if not SOURCE.exists():
    raise SystemExit(f"Missing {SOURCE}; run from models/hev/source")

# Component columns: wrist/palm, thumb, index, middle, ring, little.
COMPONENT_COLUMN = {
    0: 0, 1: 1, 2: 1, 3: 2, 4: 2,
    5: 3, 6: 3, 7: 4, 8: 4, 9: 5, 10: 5,
}
# Six columns x three rows: dorsal, palm-facing, and edge/side surfaces.
COLS, ROWS = 6, 3
MARGIN = 0.035
lines = SOURCE.read_text(encoding="utf-8").splitlines()
out = []
i = 0
triangles = 0

while i < len(lines):
    line = lines[i]
    out.append(line)
    if line.strip() != "triangles":
        i += 1
        continue
    i += 1
    while i < len(lines) and lines[i].strip() != "end":
        material = lines[i]
        out.append(material)
        i += 1
        verts = []
        for _ in range(3):
            if i >= len(lines):
                raise SystemExit("Unexpected EOF inside triangle list")
            parts = lines[i].split()
            if len(parts) < 9:
                raise SystemExit(f"Malformed SMD vertex line: {lines[i]}")
            verts.append(parts)
            i += 1

        # Use the first vertex's bone as the owning component for this face.
        bone = int(verts[0][0])
        col = COMPONENT_COLUMN.get(bone, 0)
        nz = sum(float(v[6]) for v in verts) / 3.0
        if nz > 0.45:
            row = 0  # dorsal surface
        elif nz < -0.45:
            row = 1  # palm-facing surface
        else:
            row = 2  # sidewalls and bevels

        for v in verts:
            # Keep the authored face projection, but constrain it to its own
            # atlas cell with a small gutter to reduce texture bleeding.
            old_u, old_v = float(v[7]), float(v[8])
            local_u = MARGIN + max(0.0, min(1.0, old_u)) * (1.0 - 2*MARGIN)
            local_v = MARGIN + max(0.0, min(1.0, old_v)) * (1.0 - 2*MARGIN)
            u = (col + local_u) / COLS
            vv = (row + local_v) / ROWS
            v[7], v[8] = f"{u:.6f}", f"{vv:.6f}"
            out.append(" ".join(v))
        triangles += 1
    out.append(lines[i])
    i += 1

SOURCE.write_text("\n".join(out) + "\n", encoding="utf-8")
print(f"Packed UVs for {triangles} triangles into a {COLS}x{ROWS} component atlas.")
print("Review seams and island distortion in a 3D editor before final compilation.")

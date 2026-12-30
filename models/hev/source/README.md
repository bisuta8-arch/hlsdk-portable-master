# HEV glove hand source model

This folder contains an editable GoldSrc SMD source mesh and QC recipe for the optional inspection hand.

## Generate the placeholder texture

From this directory run:

```text
python tools/generate_hev_glove_texture.py
```

The script writes `hev_glove.bmp` (256x256, 24-bit BMP) using only the Python standard library. It provides an olive rubberized base, reinforced dorsal panel, amber identification panel, palm grip ribs, seam marks, and a caution strip. It is a procedural blockout texture, not a final hand-painted HEV texture.

## Build

After generating the BMP, run a GoldSrc-compatible `studiomdl` from this directory:

```text
studiomdl.exe v_hev_hand.qc
```

The QC writes `models/hev/v_hev_hand.mdl`. Copy the compiled model and its compiled studio texture data into the game's `models/hev/` directory.

## UV and mesh status

The current SMD is still a blockout. Its UVs are simple face projections that reuse the 0..1 texture range; they are not a production UV unwrap. Consequently, the generated atlas is a visual placeholder and some panels or markings will repeat across separate faces. Before treating the model as finished, unwrap the hand into distinct dorsal-hand, palm, finger, and cuff islands, then repaint the texture to match those islands. Refine topology, smooth transitions, proportions, and skin weights as part of that pass.

## Axis and rig

The wrist/cuff is toward negative X; fingers extend toward positive X. Y is hand width and Z is thickness. Bone 0 is the wrist/root; finger and thumb bones are separate children so the mesh can be refined for posing.

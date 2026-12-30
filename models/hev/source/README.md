# HEV glove hand source model

This folder contains an editable GoldSrc SMD source mesh and QC recipe for the optional inspection hand.

## Build

Run a GoldSrc-compatible `studiomdl` from this directory:

```text
studiomdl.exe v_hev_hand.qc
```

The QC writes `models/hev/v_hev_hand.mdl`. Copy the compiled model and its compiled studio texture data into the game's `models/hev/` directory.

The SMD is a neutral, open-hand blockout intended as a real starting mesh, not a finished Half-Life-authentic asset. Refine topology, UVs, texture painting, proportions, and rigging before shipping. The source references `hev_glove.bmp`; provide an authored 8-bit or 24-bit BMP texture in the source directory before compiling.

## Axis and rig

The wrist/cuff is toward negative X; fingers extend toward positive X. Y is hand width and Z is thickness. Bone 0 is the wrist/root; finger and thumb bones are separate children so the mesh can be refined for posing.

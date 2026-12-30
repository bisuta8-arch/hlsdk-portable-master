# HEV inspection hand model asset

The client-side inspector optionally loads this runtime asset:

`models/hev/v_hev_hand.mdl`

This file is deliberately not fabricated or committed as a binary placeholder. The HLSDK repository does not contain the Half-Life game art assets, and a valid GoldSrc studio model must be authored and compiled from real mesh/rig source.

## Model contract

- Format: GoldSrc Studio Model v10 (`.mdl`), loadable by the Xash3D/GoldSrc client model loader.
- Runtime path: `models/hev/v_hev_hand.mdl`.
- Coordinate space: first-person viewmodel convention; wrist/forearm end at the model origin-facing attachment side, hand extends forward along the viewmodel's forward axis.
- Geometry: one complete HEV-gloved hand, including palm, back of hand, thumb, four individually shaped fingers, seams, padded knuckles, wrist cuff, and a short sleeve segment.
- Mesh should be closed/manifold where practical, with no detached floating pieces; keep fingers visibly separated in the neutral pose.
- Texture: use an authored texture in the model's skin/material set. Do not assume external PBR maps are read by the classic studio renderer.
- Skeleton: a root/wrist chain plus independently weighted thumb and finger joints. Keep the wrist pivot at the cuff so the hand can be posed naturally.
- Reference pose: relaxed open hand, palm slightly cupped, fingers gently curved; avoid a clenched fist because the inspection camera must reveal the palm and finger anatomy.
- Minimum sequence: sequence 0 named `idle`, with a stable reference pose. The current inspector selects sequence 0 for a neutral inspection view.

## Suggested source layout

Keep authoring files outside the runtime `models/` directory until compiled:

```
models/hev/source/
  v_hev_hand.qc
  v_hev_hand_reference.smd
  v_hev_hand_idle.smd
  hev_glove.tga
  README.md
```

The QC should declare a GoldSrc studio model, the reference SMD, the idle sequence, the texture directory, and a sensible model origin/scale. Compile with a GoldSrc-compatible `studiomdl` toolchain, then install the resulting binary at `models/hev/v_hev_hand.mdl` in the game/mod directory.

## In-game use

1. Install the compiled model at the runtime path above.
2. Start the HEV inspection with `soulness_suit_inspect`.
3. Run `soulness_suit_inspect_hand`.
4. Use the existing view rotation and zoom commands to inspect the palm, back, side, fingers, cuff, and sleeve.

If the optional model is absent or invalid, the command reports the missing asset and leaves the current inspection mode unchanged.

## Important limitation

The current command provides a standalone-model slot and camera controls; it does not extract hand geometry from stock `v_*.mdl` files. A real `.mdl` must be supplied or authored and compiled separately.

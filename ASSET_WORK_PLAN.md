# Asset Work Plan

This document separates confirmed formats from those still under analysis.
No phase authorizes replacing a binary in `assets/files`: the tools write
only to `assets/workbench`.

## 1. Textures and UI — completed for confirmed formats

- `.BG` backgrounds: reversible PNG with original palette.
- `.CWH`, `.DUP`, and tuning data: editable JSON with verified rebuild.
- `ACTNFNT.OVL` font: 124-glyph RGBA5551 PNG atlas.
- `CLOUD*.TEX`, `ENVMAP1.TEX`: PNG with documented format.
- `EFFECTS.TEX`: 30 individual PNGs and atlas; container verified.

**Verification:** export and inspect the manifests in
`assets/workbench/previews_clean`.

## 2. `.OBJ` Objects — static geometry completed

- The game's loader and command interpreter were used to recover vertex and
  triangle loads.
- All 22 `.OBJ` files export to Wavefront OBJ in
  `assets/workbench/meshes`.
- The exporter refuses to emit a mesh if a command variant is unsupported,
  rather than substituting approximate geometry.

**Tools:** `tools/model_command_inspector.py` and
`tools/obj_mesh_export.py`.

## 3. `.CAR` Vehicles — geometry and textures completed (GLB pending)

- `tools/model_mesh_export.py` ports `Mesh_FillVtx` (group-indexed vertices)
  and `Mesh_BuildDisplayList` (commands), and decodes textures per
  `Texture_Load` (`func_8007F61C`: RGBA16, I8, RGBA32, CI8). It handles both
  CAR and OBJ, replacing `obj_mesh_export.py`, which misread opcode 2 and
  the position table.
- Each root of a CAR is a body LOD (4) and its children are the wheels.
  OBJ exports LOD 0; JSON preserves all of them.
- Texture 0 = environment map (`EnvMap_Apply`: high-res `ENVMAP1.TEX`,
  low-res screen capture), tinted by the prim color: this is the car's paint.
- `tools/car_viewer.py` displays the real mesh with textures, spinning
  wheels, and LOD selector (`build/car_viewer.html#NAME`).
- Pending: GLB.

**Acceptance criteria:** each of the 41 car bodies must open as a mesh with
its exact part count and no out-of-range vertex references.

## 4. `.BLD` Buildings — under analysis

- Does not share the CAR/OBJ container and will not be exported as a mesh
  until its loader and internal blocks are identified.
- First: header map, references, block sizes, and command list; then:
  vertices, faces, and materials.

**Acceptance criteria:** a small BLD opens as GLB and its block count matches
the game's loader.

## 5. `.WLD`, `.SCN`, `.SKY` Stages — pending after BLD

- `.WLD`: track geometry/base.
- `.SCN`: OBJ/BLD instances and placement.
- `.SKY`: sky layers.
- Deliverable: viewer that composes all four resources of a track.

## 6. Importing and ROM — pending after validated export

- Create a per-format importer checking size, alignment, offsets, palettes,
  and references.
- Recompress the required LZ formats and update the file table.
- Build and test the ROM before enabling vehicle modifications.

## 7. Custom Vehicles — final step

Progress: the `car_viewer.html` garage edits paint (prim colors), textures,
proportions, and stats; `tools/car_edit_import.py` writes a new uncompressed
`.CAR` and `.CWH` (paint, textures, and stats; shape not yet). Still needed:
the LZ compressor and file table update to pack the `.CAR` into the ROM.
`car_viewer.py --demo` generates a page without game data.

- CAR + CWH + texture/palette template.
- Use available slots first.
- If the limit is exceeded, extend tables and game code, followed by tests
  for selection, racing, damage, physics, and sound.

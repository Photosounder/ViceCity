# Collision model tools

Offline tools for fixing a model's collision through the game's `model_override` folder
(`reVC/src/collision/ColOverride.c`): a `model_override\<model>.col` file in the game directory
replaces the collision model of that name every time the game parses its `.col` archive, including
each time the archive streams back in. Only COL1 (`COLL`) records are read, and only models that
already have a collision model in some archive are affected. The override is read once at startup.

Run the Python tools with `python -I` (numpy needed); they find their modules next to themselves.
Paths below assume the game is in `C:\msys\home\reVC\GTA reVC` and a scratch folder `work`.

| Tool | Does |
| --- | --- |
| `imgx.py` | lists or extracts entries of `models\gta3.img` |
| `colinfo.py` | lists an archive's records, details one model (with `--dff`, `--above Z`), extracts a record (`--extract`) |
| `seethrough.py` | PNG views of the visual model against the collision; red = collision where the visual is see-through |
| `gapfind.py` | lists collision far from any visual surface and visual surfaces swallowed by the collision |
| `colverify.py` | checks an override file (format as the game reads it, bounds, diff with the original, solidity probes) |
| `cut_nbt_hotel05.py` | the recipe that made `model_override\nbt_hotel05.col` (open rooftop level of the North Beach hotel) |
| `colfmt.py`, `dff.py`, `geom.py`, `meshes.py` | COL1 read/write (exact round trip), DFF reader, geometry helpers, loaders |
| `harness/run.sh` | builds `ColOverride.c` with stubs and tests it on the game's folder and on broken files |

## Workflow

1. **Find the model.** The map's `.ide` line gives the model name, the `.ipl` line its instance
   position and rotation (quaternion); the archive is named after the map folder, e.g.
   `data\maps\nbeachbt\nbeachbt.ipl` uses `nbeachbt.col`. The game streams the level archives from
   `models\gta3.img` (the copies in `data\maps` are the same files without sector padding), and
   building DFFs live there too.
2. **Extract** the archive and the visual model:
   `python -I imgx.py "<game>\models\gta3.dir" "<game>\models\gta3.img" work nbeachbt.col nbt_hotel05.dff`
   (`imgx.py <dir> --list hotel` searches names).
3. **Inspect:** `python -I colinfo.py work\nbeachbt.col nbt_hotel05 --dff work\nbt_hotel05.dff`, then
   `--above Z` to list what is above a height. Coordinates are model space: world = instance rotation
   applied, plus the instance position.
4. **Find the gap:** `python -I seethrough.py work\nbt_hotel05.dff work\nbeachbt.col nbt_hotel05 --out work\st`
   writes `work\st_<view>.png` (view them, red marks blocked openings), and
   `python -I gapfind.py work\nbt_hotel05.dff work\nbeachbt.col nbt_hotel05` lists the triangles involved.
5. **Edit:** write a recipe like `cut_nbt_hotel05.py`: load with `meshes.load_col`, edit the `ColModel`
   (`verts`, `tris` as `(a, b, c, Surf)`, `spheres`, `boxes`), write with `colfmt.pack_record`. Rules:
   - The game's triangle normal is `(c-a) x (b-a)` (`geom.game_normal`); it must point out of the solid,
     up for floors, down for ceilings. Copy the winding of neighbouring faces and assert it.
   - Spheres and boxes are axis-aligned in model space; use triangles for rotated shapes.
   - Keep every vertex inside the stored bounding box and sphere, or update them: the game culls with them.
   - Counts are read as int16, so stay under 32768 of each.
6. **Verify:** `python -I colverify.py work\nbeachbt.col work\nbt_hotel05.col --probe=x,y,z,label ...`
   and rerun `seethrough.py` on the new file (give it without a model name).
7. **Install:** copy the file to `<game>\model_override\` (and keep a copy in the repo's
   `files to add to the game\model_override\`), restart the game. The debug output shows
   `Loaded collision override ...` at startup and `Using collision override for <model>` when it is used.
   `sh harness/run.sh "<game>"` checks that the game code would pick it up.

## nbt_hotel05 example

```
python -I imgx.py "C:\msys\home\reVC\GTA reVC\models\gta3.dir" "C:\msys\home\reVC\GTA reVC\models\gta3.img" work nbeachbt.col nbt_hotel05.dff
python -I cut_nbt_hotel05.py work\nbeachbt.col work\nbt_hotel05.dff work\nbt_hotel05.col
python -I colverify.py work\nbeachbt.col work\nbt_hotel05.col --probe=-40,10,84,open --probe=-26.086,36.859,84,pillar --probe=-40,10,89.5,canopy --probe=-40,10,60,tower
python -I seethrough.py work\nbt_hotel05.dff work\nbt_hotel05.col --out work\new --view h-36
```

The instance is at (330.318, 713.810, 12.711) without rotation, so the open level spans world z
92.5 to 101.4.

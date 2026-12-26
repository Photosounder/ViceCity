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
| `survey.py` | checks every tall building of the map in world space (visual against the collision of it and its neighbours), writes `survey.csv` and one image per building |
| `report.py` | HTML page of a survey with the images and an optional verdict per building |
| `offsets.py` | how far off each surveyed building's collision is in both directions, counting only what can be seen: drawn parts sticking out of the collision, collision standing in front of the drawn walls, collision held for neighbours, water surfaces |
| `slices.py` | horizontal cross-sections of one building (visual against collision), side views of the visual coloured by its distance to the collision, and of the collision in view coloured by its distance to the visual |
| `colpatch.py` | rebuilds a height slab of a collision model from the visual model, or adds the visual parts the collision misses |
| `colfix.py` | applies the steps of `fixes.txt` to models taken straight from the game files and writes the override files |
| `fixes.txt`, `verdicts.csv` | the fixes made from the survey, and the verdict on every building the survey flagged |
| `gamedata.py` | reads `data\gta_vc.dat`, the IDE/IPL files, `gta3.img` and every collision archive; instance transforms as the game does them |
| `colfmt.py`, `dff.py`, `geom.py`, `meshes.py`, `raster.py` | COL1 read/write (exact round trip), DFF reader, geometry helpers, loaders, depth rasteriser and PNG writer |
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

## Whole-map review

1. **Survey:** `python -I survey.py "<game>" work\survey` (about 3 minutes with 14 processes) loads every
   exterior instance from `data\gta_vc.dat`, and for each one whose visual top is at least 35 m measures,
   above a cut 8 m over its lowest collision point, in world space against the collision of all overlapping
   instances: `uncov` (visual area with no collision within 1.2 m: missing tops and parts), `ghost`
   (collision seen from outside with nothing visible along the line of sight: invisible walls, blocked
   openings) and `topdef` (roof area more than 2 m above all collision). Boxes and spheres count as surfaces.
   It writes `survey.csv` sorted by `uncov + ghost` and `img\<model>.png`: a top view and four side views
   in model space (cyan = visual with no collision behind it, red = collision with no visual).
2. **Measure the offsets:** `python -I offsets.py "<game>" work\survey work\survey\offsets.csv` (about 3 minutes)
   sorts the buildings by the visible area more than 2 m off: `out2`/`out4` for drawn parts sticking out of the
   collision, `inv2`/`inv4` for collision in view standing in front of the drawn walls (which `ghost` misses when
   the wall is right behind it). `held` is collision the building holds for a neighbour (rebuilding would drop it
   unless a box keeps it out), `water_z` the top of any water surface to keep below a rebuild. `nofloor` is flat
   surface with room to stand on (nothing drawn 0.05-0.5 m above it) and no collision from 0.3 m under it to
   0.1 m over it: floors a ped falls through (peds find the ground with a vertical line down to their feet, so
   the distance numbers miss a balcony floor sticking 1 m out of a wall whose collision is right next to it).
   Both facings count, because buildings are drawn two-sided and some floors face down (the balconies of
   `havhotel`). `nofloor1` is the part with no collision within 1 m below either (a real fall rather than a
   sink). What is left after the fixes is mostly floors inside sealed collision: the recess under the quay
   lip of `docks10` and the gap under the rooftop canopy of `newbuild01` are inside solid collision boxes, and
   original collision floating 0.1-0.3 m over a roof only makes peds stand that much higher.
3. **Review** the images from the top of the list. The numbers alone mislead: tree canopies, lights and
   alpha decals have no collision on purpose, rotating objects (the airport radar) have collision for their
   whole sweep, and a building's collision can hold other objects' parts (`doontoon_top10` holds the boxes
   of the two `BillBd1` billboards next to it, which the side views show in red).
   For a building in doubt, `python -I slices.py "<game>" work\survey <model> work\insp` tells a missing
   piece (one compact area far from any collision: the billboard on `newbuild01`) from collision that is a
   simplified version of the facade (thin strips 1 to 4 m off along whole walls: the chords across the
   faceted walls of `od_chariot`). Look for low surfaces that must stay as they are before a rebuild: the pool
   water of `od_chariot` is collision (surface 19, water), so its rebuild starts above it. Collision with
   nothing drawn on it can be a blocker: the wall at the west end of `doontoon30` closes off an undrawn void
   under an overhang (no floor behind it, drawn or collision), so check what lies behind before removing it.
4. **Fix** with a line in `fixes.txt` per model: `add` keeps the collision and adds the visual surfaces
   farther than 1 m from it (missing tops), the floors with no collision under them (the balconies of
   `havhotel`) and the walls with no collision within 1 m along their normal (the partitions between those
   balconies, 1.1 m deep and right next to the facade collision), `rebuild` replaces everything above a height with the visual
   (collision that doesn't follow the visual). The default height is the survey's cut, so collision at
   street level (ramps over steps, curbs) stays as it is. Two-sided visuals (every triangle drawn twice
   with opposite winding, as in `buildingsite2` and `cranebasea0`) are merged to one triangle facing out,
   because the game's line test reports the plane normal of the first triangle it hits (wheels use it). Use
   `add` when parts only stick out (`inv` near 0) and `rebuild` when the collision also stands in front of the
   walls. `skip=TEX,...` leaves out textures the game lets you pass through or that are too fine to matter
   (cables, hanging wires, strip lights, tree foliage: `havhotel` skips its planter leaves, which the floor
   and wall rules would otherwise make solid); check the textures before a rebuild or an `add` that catches
   floors and walls, and look at what a texture covers before skipping it (`boardlights_64` on
   `lhbillboard05xx` is the billboard's lit top hood, not lamps). New triangles take the surface
   of the nearest original triangle, box or sphere. Several lines for one model apply in order (`doontoon32`
   adds its walkways, then rebuilds two boxes on the roof), and a model with an empty collision record
   (`doontoon32_alfa`, the walkway railings) gets collision the same way. Then
   `python -I colfix.py "<game>" fixes.txt work\ovr` writes the override files (`--only` for some models).
5. **Verify:** `colverify.py` on each file (format and bounds as the game reads them), and
   `python -I survey.py "<game>" work\after --overrides work\ovr --only <models>` and the same with
   `offsets.py ... --overrides work\ovr --only <models>` to see the numbers drop.
   `CollisionModel_ProcessColModels` collects the building triangles that touch the other object's
   bounding sphere into a fixed array (`MAXNUMTRIS` in `collision/CollisionModel.c`, raised from 1200 to
   4096, and the loops now stop when it is full instead of writing past it). The most detailed fix,
   `buildingsite2`, reaches about 1210 triangles within 20 m (the submarine's radius is 49 m, but most
   objects stay under 10 m).
6. **Report:** `python -I report.py work\survey --verdicts verdicts.csv --after work\after --min-score 300`
   writes `work\survey\report.html` with the numbers, verdicts and before/after images.
7. **Install** the files as in step 7 of the workflow above.

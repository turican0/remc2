# MC1 / Hidden Worlds graphics

High resolution graphics of Magic Carpet 1 and Hidden Worlds for the HW renderer of remc1 (the `highResGraphicsFolder`
path of `MagicCarpet` / `HiddenWorlds` in `config.json`, with `enabled` true), and the scripts that make them. The MC2
high-res graphics (`enhancedassets/MC2/graphics/high-res`) are the old set of 2019-2022 (its skies made again by these
scripts); how it was made, and the models compared, is in `enhancedassets/MC2/graphics/METHODS.md`.

| Folder | Content |
|---|---|
| `high-res/` | the graphics loaded by remc1, in the format of the MC2 high-res graphics (below) |
| `fixed/menu/` | HUD frames 085 / 086 repaired (they were half resolution, as in MC2) |
| `scripts/` | the scripts below |
| `extract/`, `work/`, `upscale*/`, `compare/` | made by the scripts: the extracted game data, caches, previews (not in git) |

## Output format

| File | Content |
|---|---|
| `high-res/TMAPS/TMAPS0-0-<tmap>-<frame>.data` (HW `TMAPS1-0-...`) | a tmap 4x, raw palette indices, width\*4 x height\*4; frame 00 the stored picture, 01.. the frames of its animation |
| `high-res/blk0-1-128.data` (HW `blk1-1-128.data`) | the 152 terrain tiles of `BLK?-1.DAT` as 128x128, a picture 256 wide with 2 tiles a row (as MC2 `block128.data`) |
| `high-res/sky-1024.data` (HW `sky1-0-1024.data`) | the sky 1024x1024 |
| MC2 `TMAPS2-<world>-<tmap>-<frame>.data`, `block128.data`, `bl128f0-0/n0-0/c0-0.data`, `skyd1024.data`, `skyn1024.data` | the same for the MC2 worlds (day / night / cave) |

## How they are made

MC1 and Hidden Worlds follow the method of the old MC2 high-res set (`oldmethod.py`, found by comparing that set
with every model of its time, see `enhancedassets/MC2/graphics/METHODS.md`):

1. **Sprites (tmaps)**: one method for a whole object (all its rotations and frames; the objects are the
   `spriteDefs_99BA0_99BA0` table of remc1), so the rotations and the animations stay consistent:
   - an object that is the same picture as an MC2 one (only the palette differs) takes the old MC2 high-res, its
     colours mapped by an affine RGB map fitted on the pairs of the source pixels;
   - else the ESRGAN model of the object (`sprite-models.csv`: game, first tmap, name, model; 4xSGI where not
     given, reboutblend is the other one the old set used) upscales the sprite on six backgrounds; transparent where
     the six results differ (as `tools/compressTMAPS` `findMask`), so the model draws the outline; the mask then one
     pixel narrower; the colours from one more upscale on the colours of the nearest opaque pixels.
   The choice per object is written to `upscale*/sprite-plan.csv`.
2. **Terrain**: a tile that is the same picture as an MC2 one takes the old MC2 tile (mapped the same way); else the
   tile mirrored 32 pixels around (repeating it would bleed its opposite edge into the seam: the tiles do not continue
   into themselves), enlarged 2x by bicubic interpolation (so the model sees smooth shapes, not the stairs of the
   pixels), upscaled 4x by the model and scaled down 2x, the centre cut out. The model: 4xSGI (that of the old MC2
   terrain) for MC1, reboutblend for Hidden Worlds (4xSGI makes polygons of the blocky dark spots on the snow). The
   noisy tiles (148-151) by xBRZ.
3. **Back to the game palette** by `tools/convertpal`, the original tool of the MC2 high-res graphics (two
   directional error diffusion; its `#define` variants as `--colors`): `all` for the sprites (the whole palette, as
   the old MC2 sprites: smooth gradients), `tile` = only the colours of the picture for the terrain and the skies
   (MC2 when its set is made again: `ranges` = the water stays in 0..11 for day and `F` terrain, `from12` for cave).
4. **Animations**: every frame is upscaled on its own; where the source did not change against the previous frame
   (3x3 around the pixel) the previous result is kept, else the error diffusion makes the still parts flicker.
5. Hidden Worlds: the frames that are the same as MC1 in RGB (279 of 1397) take the upscaled MC1 frame.
6. The skies: 4x-UltraSharpV2 (DAT2), wrapped around, `tile` with dithering.

`upscale_all.py mc2` still makes MC2 by 4x-UltraSharpV2 with an xBRZ mask (the set of 2026-12-01, replaced by the
old one: the model enlarged the dithering of the sources into grain, the xBRZ mask kept the stairs on the outlines).

## Running

Needs: the game data in `x64/Debug/MC1/CD_Files/DATA` and `x64/Debug/MC2/CD_Files/DATA`, built tools
(`tools/decompressTMAPS` x64 Release, `tools/convertpal` x64 Release -> `tools/convertpal/bin/convertpal.exe`,
`tools/xbrz/bin/xbrzscale.exe`, see the build lines in their sources), a Python with torch (CUDA), opencv, numpy,
Pillow, and in `scripts/`:

```powershell
cd enhancedassets\MC1\graphics\scripts
python -m pip install --target pylib --no-deps spandrel
# models\4x-UltraSharpV2.safetensors from https://huggingface.co/Kim2091/UltraSharpV2 (CC BY-NC-SA 4.0)
# models\4xSGI_103000_G.pth and models\reboutblend.pth: the ESRGAN models of the old MC2 set (OpenModelDB)
```

Extraction (from the repository root):

```powershell
$exe = "tools\decompressTMAPS\DecompressTMAPS\x64\Release\DecompressTMAPS.exe"
$mc1 = "x64\Debug\MC1\CD_Files\DATA"; $mc2 = "x64\Debug\MC2\CD_Files\DATA"; $g = "enhancedassets\MC1\graphics"
foreach ($game in 'mc1','mc1hw') { & $exe --game $game --data $mc1 -i data -o "$g\extract\tmaps-$game-data" }
foreach ($world in 'day','night','cave') { & $exe --game mc2 --world $world --data $mc2 -i data -o "$g\work\mc2\tmaps-$world-data" }
foreach ($f in 'PAL0-0','PAL1-0','BLK0-1','BLK1-1','SKY','SKY1-0','HSPR0-0','HSPR1-0') {
    foreach ($ext in 'DAT','TAB') { if (Test-Path "$mc1\$f.$ext") { & $exe -u "$mc1\$f.$ext" "$g\extract\raw\$f.$ext" } } }
```

Then:

| Script | Does |
|---|---|
| `upscale_all.py mc1\|hw\|mc2 [--palette-only]` | the high-res graphics of a game (phase 1 GPU into `upscale*/cache`, phase 2 convertpal); finished files are kept, the run can be stopped and started |
| `fix_ui.py` | the HUD frames 085 / 086 into `fixed/menu` (the marble of the full resolution panel 054 with the frame's own shading and shape; MC2's repaired frames have other colours, so they are not taken) |
| `ui_resolution.py` | which MC1 UI sprites have a higher resolution version in MC2 that is the same picture (none) |
| `compare_mc1_mc2.py`, `extract_blocks_sky.py` | MC1 / HW against MC2 and its high-res graphics (what MC2 has of MC1), PNGs of the terrain and the sky |
| `compare_mc2_hires.py` | the old and the new MC2 high-res graphics side by side |

## Notes

- The MC1 tmaps have the format of MC2 (TMAPS + TAB, RNC, FLC like animations); MC1 has 0x211 = 529 of them, MC2 504.
  Hidden Worlds has the drawings of MC1 with a slightly changed palette.
- The MC1 terrain `BLK?-1` has the format of MC2 `BLOCK32` / `BL32*` (256x608, 8 x 19 tiles of 32x32).
- The palette of MC2 (`PALD-0`) differs from MC1's (`PAL0-0`) in 96 of 256 colours, so a picture with the same
  indices looks different; MC2 graphics are only taken for MC1 when they are the same picture.
- License: 4x-UltraSharpV2 is CC BY-NC-SA 4.0, which applies to the graphics made with it.

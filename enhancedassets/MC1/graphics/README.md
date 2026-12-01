# MC1 / Hidden Worlds graphics

High resolution graphics of Magic Carpet 1 and Hidden Worlds for the HW renderer of remc1 (`useHighResGraphics`,
`highResGraphicsFolder` of `MagicCarpet` / `HiddenWorlds` in `config.json`), and the scripts that make them and the
new MC2 high-res graphics (`enhancedassets/MC2/graphics/high-res`).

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

1. **Upscaling 4x** with the model 4x-UltraSharpV2 (DAT2). Before it the transparent pixels take the colour of the
   nearest opaque ones (no fringe); the transparency mask (palette index 0, always hard) is scaled by xBRZ with a
   threshold. Terrain tiles are padded by mirroring, the sky by wrapping; noisy tiles (MC1 / HW / MC2 day 148-151)
   go through xBRZ, the models invent patterns there.
2. **Back to the game palette** by `tools/convertpal`, the original tool of the MC2 high-res graphics (two
   directional error diffusion; its `#define` variants as `--colors`): `tile` = only the colours of the picture
   (tmaps, MC1 / HW terrain, MC2 night terrain), `ranges` = the water stays in 0..11 (MC2 day and `F` terrain),
   `from12` (MC2 cave terrain), `tile` for the skies too (only the colours of the original sky, so no water etc.
   gets in; dithered, while `convertpal-sky` took the nearest colour of the whole palette, which gave bands in the
   4x gradients).
3. **Animations**: every frame is upscaled on its own; where the source did not change against the previous frame
   (3x3 around the pixel) the previous result is kept, else the error diffusion makes the still parts flicker.
4. Hidden Worlds: the frames that are the same as MC1 in RGB (279 of 1397) take the upscaled MC1 frame.

The method was chosen by comparing nearest, xBRZ, Real-ESRGAN x4plus, Real-ESRGAN anime 6B, 4x-UltraSharp and
4x-UltraSharpV2 on sprites, terrain and sky (UltraSharpV2 kept the most of the original detail without inventing
it), and the palette conversions on animations (flicker of the still parts: error diffusion alone up to 3.9 %, with
the kept blocks 0 %).

## Running

Needs: the game data in `x64/Debug/MC1/CD_Files/DATA` and `x64/Debug/MC2/CD_Files/DATA`, built tools
(`tools/decompressTMAPS` x64 Release, `tools/convertpal` x64 Release -> `tools/convertpal/bin/convertpal.exe`,
`tools/xbrz/bin/xbrzscale.exe`, see the build lines in their sources), a Python with torch (CUDA), opencv, numpy,
Pillow, and in `scripts/`:

```powershell
cd enhancedassets\MC1\graphics\scripts
python -m pip install --target pylib --no-deps spandrel
# models\4x-UltraSharpV2.safetensors from https://huggingface.co/Kim2091/UltraSharpV2 (CC BY-NC-SA 4.0)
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

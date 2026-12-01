"""4x upscale of the world graphics of MC1 or MC2 into the format of the MC2 enhanced assets (high-res).

    python upscale_all.py mc1|hw|mc2 [--palette-only]   (hw = Hidden Worlds; --palette-only: only phase 2)

  tmaps   every frame -> <out>/TMAPS/<prefix>-<index>-<frame>.data (raw indices, width*4 x height*4)
  terrain the 32x32 block files -> <out>/<name>.data (256 wide, 2 tiles of 128 per row, as MC2 block128.data)
  sky     256x256 -> <out>/<name>.data (1024x1024)

Upscaling: 4x-UltraSharpV2 (DAT2), the transparency mask by xBRZ with a threshold (chosen by the
comparisons of README.md).
Back to the palette: tools/convertpal (the original tool of the MC2 enhanced graphics, two directional error
diffusion, the colours of the picture / the water ranges as its #define variants), one picture per call. Animations
afterwards: where the source did not change against the previous frame, the previous result is kept (no flicker).
Noisy terrain tiles (more than NOISY of the pixels next to a much different one) by xBRZ, the models invent patterns.

Phase 1 (GPU) writes <work>/cache/*.npz, phase 2 (all cores) the palette and the outputs. Finished files are not
made again, so the run can be stopped and started.
"""

import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass, field
from pathlib import Path

import numpy as np
from PIL import Image

import palette as gp

HERE = Path(__file__).resolve().parent
MC1_GRAPHICS = HERE.parent
ASSETS = MC1_GRAPHICS.parent.parent  # enhancedassets
REPO = ASSETS.parent
CONVERTPAL = REPO / "tools" / "convertpal" / "bin" / "convertpal.exe"
# the inputs (README.md): MC1 / HW unpacked by DecompressTMAPS into extract/, MC2 extracted into work/mc2 and its CD files
MC1_RAW = MC1_GRAPHICS / "extract" / "raw"
MC2_DATA = REPO / "x64" / "Debug" / "MC2" / "CD_Files" / "DATA"
MC2_TMAPS = MC1_GRAPHICS / "work" / "mc2"
S = gp.SCALE
PAD = 8
NOISY = 0.4


@dataclass
class TmapSet:
    folder: Path      # DecompressTMAPS -i data extraction
    prefix: str       # the names of the extracted files (TAB name)
    palette: Path
    out_prefix: str   # the names in high-res/TMAPS (MC2: TMAPS2-<world>, as remc2 loads them)


@dataclass
class PictureSet:
    name: str         # cache and preview name
    data: Path        # unpacked indices, 256 wide
    palette: Path
    out: str          # file in the output folder
    colors: str = "tile"     # convertpal --colors (the skies: tile, no transparency; dithered, unlike convertpal-sky)


@dataclass
class Game:
    out: Path
    work: Path
    tmaps: list = field(default_factory=list)
    blocks: list = field(default_factory=list)
    skies: list = field(default_factory=list)
    # tmaps of another game whose upscaled frames can be taken when the picture is the same in RGB (Hidden Worlds:
    # the drawings of MC1 with a slightly changed palette): (its TmapSet, its cache folder)
    reuse: tuple | None = None


def game_profile(name: str) -> Game:
    raw = MC1_RAW
    if name == "mc1":
        return Game(out=MC1_GRAPHICS / "high-res", work=MC1_GRAPHICS / "upscale",
                    tmaps=[TmapSet(MC1_GRAPHICS / "extract" / "tmaps-mc1-data", "TMAPS0-0", raw / "PAL0-0.DAT", "TMAPS0-0")],
                    blocks=[PictureSet("BLK0-1", raw / "BLK0-1.DAT", raw / "PAL0-0.DAT", "blk0-1-128.data", "tile")],
                    skies=[PictureSet("SKY", raw / "SKY.DAT", raw / "PAL0-0.DAT", "sky-1024.data", "tile")])
    if name == "hw":  # Hidden Worlds: the same folder as MC1 (remc1 picks the files by the variant), its own work folder
        mc1 = game_profile("mc1")
        return Game(out=MC1_GRAPHICS / "high-res", work=MC1_GRAPHICS / "upscale-hw",
                    tmaps=[TmapSet(MC1_GRAPHICS / "extract" / "tmaps-mc1hw-data", "TMAPS1-0", raw / "PAL1-0.DAT", "TMAPS1-0")],
                    blocks=[PictureSet("BLK1-1", raw / "BLK1-1.DAT", raw / "PAL1-0.DAT", "blk1-1-128.data", "tile")],
                    skies=[PictureSet("SKY1-0", raw / "SKY1-0.DAT", raw / "PAL1-0.DAT", "sky1-0-1024.data", "tile")],
                    reuse=(mc1.tmaps[0], mc1.work / "cache"))
    data, work = MC2_DATA, MC2_TMAPS
    return Game(out=ASSETS / "MC2" / "graphics" / "high-res", work=ASSETS / "MC2" / "graphics" / "upscale",
                tmaps=[TmapSet(work / "tmaps-day-data", "TMAPS0-0", data / "PALD-0.DAT", "TMAPS2-0"),
                       TmapSet(work / "tmaps-night-data", "TMAPS1-0", data / "PALN-0.DAT", "TMAPS2-1"),
                       TmapSet(work / "tmaps-cave-data", "TMAPS2-0", data / "PALC-0.DAT", "TMAPS2-2")],
                # the colour variants of the original convertpal: level2 / level25 / level1 / level4
                blocks=[PictureSet("BLOCK32", data / "BLOCK32.DAT", data / "PALD-0.DAT", "block128.data", "ranges"),
                        PictureSet("BL32F0-0", data / "BL32F0-0.DAT", data / "PALF-0.DAT", "bl128f0-0.data", "ranges"),
                        PictureSet("BL32N0-0", data / "BL32N0-0.DAT", data / "PALN-0.DAT", "bl128n0-0.data", "tile"),
                        PictureSet("BL32C0-0", data / "BL32C0-0.DAT", data / "PALC-0.DAT", "bl128c0-0.data", "from12")],
                skies=[PictureSet("SKYD0-0", data / "SKYD0-0.DAT", data / "PALD-0.DAT", "skyd1024.data", "tile"),
                       PictureSet("SKYN0-0", data / "SKYN0-0.DAT", data / "PALN-0.DAT", "skyn1024.data", "tile")])


def tmap_frames(tset: TmapSet) -> dict[int, list[tuple[int, np.ndarray]]]:
    result: dict[int, list[tuple[int, np.ndarray]]] = {}
    for path in sorted(tset.folder.glob(f"{tset.prefix}-*.data")):
        parts = path.stem[len(tset.prefix) + 1:].split("-")
        index, frame = int(parts[0]), int(parts[1])
        data = path.read_bytes()
        width, height = int.from_bytes(data[2:4], "little"), int.from_bytes(data[4:6], "little")
        if width * height == 0 or len(data) < 6 + width * height:
            continue
        result.setdefault(index, []).append((frame, np.frombuffer(data[6:6 + width * height], np.uint8).reshape(height, width)))
    return result


def block_image(pset: PictureSet) -> np.ndarray:
    return np.frombuffer(pset.data.read_bytes(), np.uint8).reshape(-1, 256)


def tile_of(image: np.ndarray, tile: int) -> np.ndarray:
    row, column = divmod(tile, 8)
    return image[row * 32:(row + 1) * 32, column * 32:(column + 1) * 32]


def noisy_tiles(pset: PictureSet) -> set[int]:
    """tiles where most pixels differ a lot from their neighbours (the models invent patterns there)"""
    palette = gp.load_palette(pset.palette)
    image = block_image(pset)
    result = set()
    for tile in range(image.shape[0] // 32 * 8):
        rgb = palette[tile_of(image, tile)].astype(np.float32)
        dx = np.abs(np.diff(rgb, axis=1)).sum(2)
        dy = np.abs(np.diff(rgb, axis=0)).sum(2)
        if ((dx > 90).mean() + (dy > 90).mean()) / 2 > NOISY:
            result.add(tile)
    return result


# -------------------------------------------------------------------------------- phase 1: GPU

def crop(image):
    return image[PAD * S:-PAD * S, PAD * S:-PAD * S]


def sprite_mask(up, src: np.ndarray) -> np.ndarray:
    mask_img = np.dstack([np.where(src != 0, 255, 0).astype(np.uint8)] * 3)
    return crop(up.xbrz(np.pad(mask_img, ((PAD, PAD), (PAD, PAD), (0, 0)))))[:, :, 0] >= 128


def phase_gpu(game: Game) -> None:
    import upscalers as up  # torch and the models only here
    model = up.default_model()
    cache = game.work / "cache"
    cache.mkdir(parents=True, exist_ok=True)

    reuse_frames, reuse_palette = {}, None
    if game.reuse:
        reuse_set = game.reuse[0]
        reuse_palette = gp.load_palette(reuse_set.palette)
        reuse_frames = {(index, frame): src for index, frames in tmap_frames(reuse_set).items() for frame, src in frames}

    for tset in game.tmaps:
        palette = gp.load_palette(tset.palette)
        done = reused = 0
        for index, frames in tmap_frames(tset).items():
            for frame, src in frames:
                target = cache / f"{tset.out_prefix}-{index:03d}-{frame:02d}.npz"
                if target.exists():
                    continue
                other = reuse_frames.get((index, frame))
                if (other is not None and other.shape == src.shape and np.array_equal(other == 0, src == 0)
                        and np.array_equal(reuse_palette[other], palette[src])):
                    source = game.reuse[1] / f"{game.reuse[0].out_prefix}-{index:03d}-{frame:02d}.npz"
                    if source.exists():  # the same picture in RGB: the same upscaled frame
                        target.write_bytes(source.read_bytes())
                        reused += 1
                        continue
                rgb = gp.bleed(np.pad(palette[src].astype(np.uint8), ((PAD, PAD), (PAD, PAD), (0, 0))), np.pad(src != 0, PAD))
                np.savez(target, rgb=crop(model(rgb)), mask=sprite_mask(up, src))
                done += 1
                if done % 200 == 0:
                    print(f"GPU {tset.out_prefix}: {done} frames", flush=True)
        if reused:
            print(f"{tset.out_prefix}: {reused} frames taken from {game.reuse[0].out_prefix} (the same in RGB)", flush=True)

    for pset in game.blocks:
        palette = gp.load_palette(pset.palette)
        image = block_image(pset)
        noisy = noisy_tiles(pset)
        print(f"{pset.name}: xBRZ for the noisy tiles {sorted(noisy)}", flush=True)
        for tile in range(image.shape[0] // 32 * 8):
            target = cache / f"{pset.name}-{tile:03d}.npz"
            if target.exists():
                continue
            rgb = np.pad(palette[tile_of(image, tile)].astype(np.uint8), ((PAD, PAD), (PAD, PAD), (0, 0)), mode="reflect")
            np.savez(target, rgb=crop(up.xbrz(rgb) if tile in noisy else model(rgb)))

    for pset in game.skies:
        target = cache / f"{pset.name}.npz"
        if target.exists():
            continue
        palette = gp.load_palette(pset.palette)
        src = np.frombuffer(pset.data.read_bytes(), np.uint8).reshape(256, 256)
        rgb = np.pad(palette[src].astype(np.uint8), ((PAD, PAD), (PAD, PAD), (0, 0)), mode="wrap")
        np.savez(target, rgb=crop(model(rgb)))
    print("GPU: done", flush=True)


# -------------------------------------------------------------------------------- phase 2: palette (convertpal)

def convertpal(work: Path, name: str, src: np.ndarray, rgb: np.ndarray, mask: np.ndarray | None, palette: Path,
               colors: str, sky: bool = False, extra: list | None = None) -> np.ndarray:
    """one picture through tools/convertpal; returns the indices"""
    tmp = work / "tmp"
    tmp.mkdir(parents=True, exist_ok=True)
    src_path, png_path, out_path = tmp / f"{name}.src", tmp / f"{name}.png", tmp / f"{name}.out"
    src.astype(np.uint8).tofile(src_path)
    alpha = np.where(mask, 255, 0).astype(np.uint8) if mask is not None else np.full(rgb.shape[:2], 255, np.uint8)
    Image.fromarray(np.dstack([rgb.astype(np.uint8), alpha]), "RGBA").save(png_path)
    args = [str(CONVERTPAL), "--palette", str(palette), "--source", str(src_path), "--size", f"{src.shape[1]}x{src.shape[0]}",
            "--upscaled", str(png_path), "--out", str(out_path), "--colors", colors]
    if sky:
        args += ["--transparent", "none"]
    args += extra or []
    result = subprocess.run(args, capture_output=True, text=True)
    if result.returncode != 0:
        raise RuntimeError(f"convertpal {name}: {result.stdout} {result.stderr}")
    out = np.fromfile(out_path, np.uint8).reshape(rgb.shape[0], rgb.shape[1])
    for path in (src_path, png_path, out_path):
        path.unlink()
    return out


def to_png(indices: np.ndarray, palette: np.ndarray, path: Path, transparent: bool) -> None:
    rgb = palette[indices].astype(np.uint8)
    alpha = np.where(indices != 0, 255, 0).astype(np.uint8) if transparent else np.full(indices.shape, 255, np.uint8)
    Image.fromarray(np.dstack([rgb, alpha]), "RGBA").save(path)


def convert_tmap(game: Game, tset: TmapSet, index: int, frames) -> str:
    palette = gp.load_palette(tset.palette)
    previous_src, previous_out = None, None
    for frame, src in frames:
        name = f"{tset.out_prefix}-{index:03d}-{frame:02d}"
        target = game.out / "TMAPS" / f"{name}.data"
        if target.exists():
            out = np.fromfile(target, np.uint8).reshape(src.shape[0] * S, src.shape[1] * S)
        else:
            cached = np.load(game.work / "cache" / f"{name}.npz")
            out = convertpal(game.work, name, src, cached["rgb"], cached["mask"], tset.palette, "tile")
            if previous_src is not None and previous_src.shape == src.shape:  # animations: no flicker
                out = np.where(gp.unchanged_blocks(previous_src, src), previous_out, out)
            out.tofile(target)
            to_png(out, palette, game.work / "preview" / "tmaps" / f"{name}.png", True)
        previous_src, previous_out = src, out
    return f"{tset.out_prefix} {index:03d}: {len(frames)} frames"


def convert_blocks(game: Game, pset: PictureSet, pool) -> None:
    palette = gp.load_palette(pset.palette)
    image = block_image(pset)
    count = image.shape[0] // 32 * 8
    jobs = {tile: pool.submit(lambda t=tile: convertpal(game.work, f"{pset.name}-{t:03d}", tile_of(image, t),
                                                        np.load(game.work / "cache" / f"{pset.name}-{t:03d}.npz")["rgb"],
                                                        None, pset.palette, pset.colors))
            for tile in range(count)}
    out = np.zeros((count // 2 * 128, 256), np.uint8)
    preview = np.zeros((count // 8 * 128, 8 * 128), np.uint8)
    for tile, job in jobs.items():
        big = job.result()
        out[(tile // 2) * 128:(tile // 2 + 1) * 128, (tile % 2) * 128:(tile % 2 + 1) * 128] = big
        preview[(tile // 8) * 128:(tile // 8 + 1) * 128, (tile % 8) * 128:(tile % 8 + 1) * 128] = big
    out.tofile(game.out / pset.out)
    to_png(preview, palette, game.work / "preview" / f"{pset.name}-128.png", False)
    print(f"{pset.name} -> {pset.out}", flush=True)


def convert_sky(game: Game, pset: PictureSet) -> None:
    src = np.frombuffer(pset.data.read_bytes(), np.uint8).reshape(256, 256)
    rgb = np.load(game.work / "cache" / f"{pset.name}.npz")["rgb"]
    out = convertpal(game.work, pset.name, src, rgb, None, pset.palette, pset.colors, sky=True)
    out.tofile(game.out / pset.out)
    to_png(out, gp.load_palette(pset.palette), game.work / "preview" / f"{pset.name}-1024.png", False)
    print(f"{pset.name} -> {pset.out}", flush=True)


def phase_palette(game: Game) -> None:
    (game.out / "TMAPS").mkdir(parents=True, exist_ok=True)
    (game.work / "preview" / "tmaps").mkdir(parents=True, exist_ok=True)
    with ThreadPoolExecutor(max(1, (os.cpu_count() or 2) - 4)) as pool:
        for pset in game.skies:
            convert_sky(game, pset)
        for pset in game.blocks:
            convert_blocks(game, pset, pool)
        for tset in game.tmaps:
            tmaps = tmap_frames(tset)
            jobs = [pool.submit(convert_tmap, game, tset, index, frames) for index, frames in tmaps.items()]
            for done, job in enumerate(jobs, 1):
                message = job.result()
                if done % 100 == 0:
                    print(f"palette {tset.out_prefix}: {done}/{len(tmaps)} ({message})", flush=True)
    print("palette: done", flush=True)


def main() -> None:
    if len(sys.argv) < 2 or sys.argv[1] not in ("mc1", "hw", "mc2"):
        print(__doc__)
        return
    game = game_profile(sys.argv[1])
    if "--palette-only" not in sys.argv:
        phase_gpu(game)
    phase_palette(game)


if __name__ == "__main__":
    main()

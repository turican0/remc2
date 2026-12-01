"""Sheets: the original MC2 graphics | an older high-res set | the current one (enhancedassets/MC2/graphics/high-res,
made by upscale_all.py mc2). Output: enhancedassets/MC2/graphics/upscale/preview/srovnani-*.png

    python compare_mc2_hires.py <folder of the older set>
    e.g. the set before 4x-UltraSharpV2:
    git archive c27ae503c enhancedassets/MC2/graphics/high-res | tar -x -C old
    python compare_mc2_hires.py old/enhancedassets/MC2/graphics/high-res
"""

import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFont

import palette as gp
import upscale_all as ua

GAME = ua.game_profile("mc2")
NEW = GAME.out
OUT = GAME.work / "preview"
FONT = ImageFont.truetype("arial.ttf", 14)
TITLES = ["původní", "stará hi-res", "nová DAT2 + convertpal"]
SAMPLES = {"TMAPS2-0": [14, 54, 62, 78, 80, 105, 145, 150, 153, 177, 200, 300],
           "TMAPS2-1": [14 + 8, 54, 62, 78, 80, 105, 145, 150, 153, 177, 200, 300],
           "TMAPS2-2": [22, 54, 62, 78, 80, 105, 145, 150, 153, 177, 200, 300]}


def rgba(indices: np.ndarray, palette: np.ndarray, transparent: bool) -> Image.Image:
    alpha = np.where(indices != 0, 255, 0) if transparent else np.full(indices.shape, 255)
    return Image.fromarray(np.dstack([palette[indices], alpha]).astype(np.uint8), "RGBA")


def sheet(rows, path, cell):
    image = Image.new("RGB", (3 * cell + 110, len(rows) * cell + 30), (36, 36, 36))
    draw = ImageDraw.Draw(image)
    for c, title in enumerate(TITLES):
        draw.text((110 + c * cell, 6), title, fill=(170, 200, 255), font=FONT)
    for r, (label, pictures) in enumerate(rows):
        draw.text((6, 34 + r * cell), label, fill=(220, 220, 120), font=FONT)
        for c, picture in enumerate(pictures):
            picture = picture.copy()
            picture.thumbnail((cell - 8, cell - 8), Image.NEAREST if c == 0 else Image.BILINEAR)
            image.paste(picture, (110 + c * cell + (cell - picture.width) // 2, 30 + r * cell + (cell - picture.height) // 2), picture)
    image.save(path)


def main():
    global OLD
    if len(sys.argv) < 2:
        print(__doc__)
        return
    OLD = Path(sys.argv[1])
    for tset in GAME.tmaps:
        palette = gp.load_palette(tset.palette)
        frames = ua.tmap_frames(tset)
        rows = []
        for index in SAMPLES[tset.out_prefix]:
            if index not in frames:
                continue
            src = dict(frames[index])[0]
            h, w = src.shape
            name = f"{tset.out_prefix}-{index:03d}-00.data"
            old = np.fromfile(OLD / "TMAPS" / name, np.uint8)[: h * 4 * w * 4].reshape(h * 4, w * 4)
            new = np.fromfile(NEW / "TMAPS" / name, np.uint8).reshape(h * 4, w * 4)
            rows.append((f"{index:03d}", [rgba(src, palette, True).resize((w * 4, h * 4), Image.NEAREST),
                                         rgba(old, palette, True), rgba(new, palette, True)]))
        sheet(rows, OUT / f"srovnani-{tset.out_prefix}.png", 240)

    rows = []
    for pset in GAME.blocks:
        palette = gp.load_palette(pset.palette)
        src = ua.block_image(pset)[:96, :]  # the first 3 rows of tiles (24 tiles)

        def big(path):  # 256 wide, 2 tiles of 128 per row -> 8 per row
            data = np.fromfile(path, np.uint8).reshape(-1, 256)
            out = np.zeros((3 * 128, 8 * 128), np.uint8)
            for tile in range(24):
                out[(tile // 8) * 128:(tile // 8 + 1) * 128, (tile % 8) * 128:(tile % 8 + 1) * 128] = \
                    data[(tile // 2) * 128:(tile // 2 + 1) * 128, (tile % 2) * 128:(tile % 2 + 1) * 128]
            return out
        rows.append((pset.name, [rgba(src, palette, False).resize((1024, 384), Image.NEAREST),
                                 rgba(big(OLD / pset.out), palette, False), rgba(big(NEW / pset.out), palette, False)]))
    sheet(rows, OUT / "srovnani-bloky.png", 520)

    rows = []
    for pset in GAME.skies:
        palette = gp.load_palette(pset.palette)
        src = np.frombuffer(pset.data.read_bytes(), np.uint8).reshape(256, 256)
        old = np.fromfile(OLD / pset.out, np.uint8).reshape(1024, 1024)
        new = np.fromfile(NEW / pset.out, np.uint8).reshape(1024, 1024)
        rows.append((pset.name, [rgba(src, palette, False).resize((1024, 1024), Image.NEAREST),
                                 rgba(old, palette, False), rgba(new, palette, False)]))
    sheet(rows, OUT / "srovnani-obloha.png", 420)


if __name__ == "__main__":
    main()

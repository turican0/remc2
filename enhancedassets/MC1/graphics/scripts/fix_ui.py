"""Repairs the MC1 / Hidden Worlds HUD sprites (HSPR) that are half resolution doubled to 2x (every 2x2 block one
colour), as MC2 did by hand in enhancedassets/MC2/graphics/fixed/menu.

Doubled in MC1: the frames 085 and 086 (marble), the digits 031-039 and the flat red panel 055. The digits are a
5x7 pixel font made that way and the panel is flat (the doubling is not visible), MC2 left them too; they stay.

The frames: rebuilding them from the half picture does not work (the texture is not there, the palette brings the
2x2 blocks back; tried). As in MC2 the frame gets the marble of the panels in full resolution, only from MC1's own
graphics (the MC2 frames have other colours):
  1. marble = the full resolution panel 054 (128x44), repeated over the frame;
  2. the shading of the frame (its bevel, light and dark edges) = the frame blurred a little, the detail of the
     marble = marble / marble blurred; new colour = frame shading * marble detail;
  3. the shape (transparency) stays exactly the frame's;
  4. back to the palette by tools/convertpal (--colors tile: the colours of the frame, two directional error
     diffusion).
Output: ../fixed/menu/<SET>.DAT_<index>.png (RGBA, transparent = alpha 0, as MC2 fixed/menu) and
../upscale/preview/ui-fix.png (original | repaired | MC2 fixed, 3x).

Run with the Python of the README (torch, opencv).
"""

import struct
from pathlib import Path

import cv2
import numpy as np
from PIL import Image, ImageDraw, ImageFont

import palette as gp
import upscale_all

HERE = Path(__file__).resolve().parent
GRAPHICS = HERE.parent
RAW = GRAPHICS / "extract" / "raw"
FIXED = GRAPHICS / "fixed" / "menu"
WORK = GRAPHICS / "upscale"
PREVIEW = WORK / "preview"
MC2_FIXED = GRAPHICS.parents[1] / "MC2" / "graphics" / "fixed" / "menu" / "DAY"

SETS = [("HSPR0-0", "PAL0-0.DAT"), ("HSPR1-0", "PAL1-0.DAT")]
FRAMES = [85, 86]
MARBLE = 54  # the full resolution marble panel
SHADING_BLUR = 1.2


def read_sprites(name: str) -> list[np.ndarray]:
    """the RLE sprites of a set (TAB of 6 byte records), palette indices, 0 transparent"""
    dat = (RAW / f"{name}.DAT").read_bytes()
    tab = (RAW / f"{name}.TAB").read_bytes()
    sprites = []
    for i in range(len(tab) // 6):
        offset, width, height = struct.unpack_from("<IBB", tab, i * 6)
        picture = np.zeros((height, width), np.uint8)
        flat = picture.reshape(-1)
        pos, out, line = offset, 0, 0
        while line < height and pos < len(dat) and width:
            count = dat[pos]
            pos += 1
            if count == 0:
                line += 1
                out = line * width
            elif count < 128:
                n = min(count, flat.size - out)
                flat[out:out + n] = np.frombuffer(dat[pos:pos + n], np.uint8)
                out += count
                pos += count
            else:
                out += 256 - count
        sprites.append(picture)
    return sprites


def luminance(rgb: np.ndarray) -> np.ndarray:
    return rgb @ np.array([0.299, 0.587, 0.114], np.float32)


def repair_frame(name: str, src: np.ndarray, marble_idx: np.ndarray, palette: np.ndarray, palette_file: Path) -> np.ndarray:
    """the frame with the marble texture in full resolution, its own shading and shape"""
    h, w = src.shape
    reps = (-(-h // marble_idx.shape[0]), -(-w // marble_idx.shape[1]))
    marble = palette[np.tile(marble_idx, reps)[:h, :w]].astype(np.float32)
    mask = src != 0
    frame = gp.bleed(palette[src].astype(np.uint8), mask).astype(np.float32)

    shading = cv2.GaussianBlur(frame, (0, 0), SHADING_BLUR)
    marble_luma = luminance(marble)
    detail = marble_luma / np.maximum(cv2.GaussianBlur(marble_luma, (0, 0), SHADING_BLUR * 2), 1)
    new = np.clip(shading * detail[..., None], 0, 255)
    return upscale_all.convertpal(WORK, name, src, new, mask, palette_file, "tile")


def rgba(indices: np.ndarray, palette: np.ndarray) -> Image.Image:
    rgb = palette[indices].astype(np.uint8)
    alpha = np.where(indices != 0, 255, 0).astype(np.uint8)
    return Image.fromarray(np.dstack([rgb, alpha]), "RGBA")


def main() -> None:
    FIXED.mkdir(parents=True, exist_ok=True)
    PREVIEW.mkdir(parents=True, exist_ok=True)
    rows = []
    for name, palette_file in SETS:
        palette = gp.load_palette(RAW / palette_file)
        sprites = read_sprites(name)
        for index in FRAMES:
            src = sprites[index]
            out = repair_frame(f"{name}-{index:03d}", src, sprites[MARBLE], palette, RAW / palette_file)
            rgba(out, palette).save(FIXED / f"{name}.DAT_{index:03d}.png")
            print(f"{name} {index:03d}: {src.shape[1]}x{src.shape[0]}, {float((out != src).mean()):.0%} of pixels changed")
            mc2 = MC2_FIXED / f"HSPRD0-0.DAT_{index:03d}.png"
            rows.append((f"{name} {index:03d}", rgba(src, palette), rgba(out, palette),
                         Image.open(mc2).convert("RGBA") if mc2.exists() else None))

    z = 4
    font = ImageFont.truetype("arial.ttf", 14)
    width = max(r[1].width for r in rows) * z + 12
    height = sum(r[1].height * z + 22 for r in rows) + 30
    sheet = Image.new("RGBA", (130 + 3 * width, height), (36, 36, 36, 255))
    draw = ImageDraw.Draw(sheet)
    for c, title in enumerate(["MC1 původní", "MC1 opravené", "MC2 fixed (pro srovnání)"]):
        draw.text((130 + c * width, 6), title, fill=(170, 200, 255, 255), font=font)
    y = 30
    for label, *pictures in rows:
        draw.text((6, y), label, fill=(220, 220, 120, 255), font=font)
        for c, picture in enumerate(pictures):
            if picture is not None:
                sheet.alpha_composite(picture.resize((picture.width * z, picture.height * z), Image.NEAREST), (130 + c * width, y))
        y += pictures[0].height * z + 22
    sheet.convert("RGB").save(PREVIEW / "ui-fix.png")


if __name__ == "__main__":
    main()

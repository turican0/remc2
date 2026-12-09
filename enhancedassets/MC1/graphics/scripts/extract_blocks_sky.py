"""MC1 / Hidden Worlds terrain blocks, sky and full screen pictures to PNG (from extract/raw, unpacked by
DecompressTMAPS -u). A block file is one 256 pixel wide picture of whole rows of tiles: blk?-0 16x16, blk?-1 32x32."""

from pathlib import Path

import numpy as np
from PIL import Image

GRAPHICS = Path(__file__).resolve().parent.parent  # enhancedassets/MC1/graphics
RAW = GRAPHICS / "extract" / "raw"
MC1_DATA = GRAPHICS.parents[2] / "x64" / "Debug" / "MC1" / "CD_Files" / "DATA"
OUT = GRAPHICS / "extract"


def palette(path: Path) -> np.ndarray:
    data = path.read_bytes()[:768]
    return np.minimum(np.frombuffer(data, np.uint8).reshape(256, 3).astype(np.int32) * 4, 255).astype(np.uint8)


def save_picture(data: bytes, width: int, pal: np.ndarray, path: Path) -> np.ndarray:
    image = pal[np.frombuffer(data, np.uint8).reshape(-1, width)]
    Image.fromarray(image).save(path)
    return image


def save_tiles(image: np.ndarray, tile: int, folder: Path) -> int:
    folder.mkdir(parents=True, exist_ok=True)
    count = 0
    for row in range(image.shape[0] // tile):
        for column in range(image.shape[1] // tile):
            part = image[row * tile:(row + 1) * tile, column * tile:(column + 1) * tile]
            Image.fromarray(part).save(folder / f"{count:03d}.png")
            count += 1
    return count


def main() -> None:
    for game, number in (("mc1", 0), ("mc1hw", 1)):
        pal = palette(RAW / f"PAL{number}-0.DAT")
        blocks = OUT / "blocks"
        blocks.mkdir(exist_ok=True)
        for suffix, tile in (("0", 16), ("1", 32)):
            name = f"BLK{number}-{suffix}"
            image = save_picture((RAW / f"{name}.DAT").read_bytes(), 256, pal, blocks / f"{name}.png")
            count = save_tiles(image, tile, blocks / name)
            print(f"{name}: {count} tiles {tile}x{tile}")
        sky = "SKY" if number == 0 else "SKY1-0"
        save_picture((RAW / f"{sky}.DAT").read_bytes(), 256, pal, OUT / f"{sky}.png")
        print(f"{sky}: 256x256")

    # the full screen pictures with their own palettes
    screens = OUT / "screens"
    screens.mkdir(exist_ok=True)
    for name, pal_path, width in (("SEL0-0.DAT", MC1_DATA / "SELP0-0.DAT", 320), ("SEL1-0.DAT", MC1_DATA / "SELP1-0.DAT", 640)):
        save_picture((MC1_DATA / name).read_bytes(), width, palette(pal_path), screens / name.replace(".DAT", ".png"))
        print(f"{name}: {width} wide")


if __name__ == "__main__":
    main()

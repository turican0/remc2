"""The method of the old MC2 high-res sprites (2019-2022, tools/compressTMAPS), for MC1 and Hidden Worlds.

- upscale: the sprite upscaled by an ESRGAN model (4xSGI by default, reboutblend for some objects) on six
  backgrounds (red, green, blue, black, grey, white; FRAME pixels around); transparent where the six results differ
  (findMask: the sum of |a - b| over all pairs and channels above KOEF), so the model draws the outline itself; the
  colours from one more upscale on the colours of the nearest opaque pixels ("Final")
- the mask then one pixel narrower (as the old masks are; the last step of compressTMAPS)
- back to the palette by tools/convertpal, the whole palette (as the old MC2 day sprites), in upscale_all.py
- take_from_mc2: a sprite that is the same picture as an MC2 one (only the palette differs) takes the old MC2
  high-res, its colours mapped by an affine RGB map fitted on the pairs of the source pixels

The models are compared in enhancedassets/MC2/graphics/METHODS.md.
"""

import itertools

import cv2
import numpy as np

import palette as gp

SCALE = gp.SCALE
FRAME = 30
KOEF = 10000
BACKGROUNDS = [(255, 0, 0), (0, 255, 0), (0, 0, 255), (0, 0, 0), (128, 128, 128), (255, 255, 255)]
MODELS = {"4xSGI": "4xSGI_103000_G.pth", "reboutblend": "reboutblend.pth"}
# the terrain tiles that are not taken from MC2: 4xSGI is the model of the old MC2 terrain; it makes polygons of the
# blocky dark spots on the Hidden Worlds snow, reboutblend keeps them round
TERRAIN_MODEL = {"mc1": "4xSGI", "hw": "reboutblend"}
TERRAIN_AROUND = 32  # source pixels around the tile (mirrored: repeated, the opposite edge would bleed into the seam), cut off at the end


def terrain_upscale(model, rgb32: np.ndarray, around: str = "reflect") -> np.ndarray:
    """a 32x32 terrain tile -> 128x128 RGB: the tile repeated ("wrap") or mirrored ("reflect") around itself, enlarged
    2x by bicubic interpolation (the model sees smooth shapes, not the stairs of the pixels), upscaled 4x by the model,
    scaled down 2x, the centre"""
    n = TERRAIN_AROUND
    big = np.pad(rgb32.astype(np.uint8), ((n, n), (n, n), (0, 0)), mode=around)
    big = cv2.resize(big, (big.shape[1] * 2, big.shape[0] * 2), interpolation=cv2.INTER_CUBIC)
    out = model(big).astype(np.float32)
    out = cv2.resize(out, (out.shape[1] // 2, out.shape[0] // 2), interpolation=cv2.INTER_AREA)
    return np.clip(out[n * SCALE:-n * SCALE, n * SCALE:-n * SCALE] + 0.5, 0, 255).astype(np.uint8)
NARROW = np.array([[0, 1, 0], [1, 1, 1], [0, 1, 0]], np.uint8)


def _inside(model, rgb):
    return model(rgb)[FRAME * SCALE:-FRAME * SCALE, FRAME * SCALE:-FRAME * SCALE]


def upscale(model, src: np.ndarray, palette: np.ndarray):
    """-> (the colours 4x, uint8; the mask 4x before narrowing)"""
    opaque = src != 0
    rgb_src = palette[src]
    outs = []
    for colour in BACKGROUNDS:
        rgb = np.where(opaque[..., None], rgb_src, np.array(colour)).astype(np.uint8)
        rgb = np.dstack([np.pad(rgb[..., c], FRAME, constant_values=colour[c]) for c in range(3)])
        outs.append(_inside(model, rgb).astype(np.int32))
    score = sum(np.abs(a - b).sum(2) for a, b in itertools.permutations(outs, 2))
    final = _inside(model, np.pad(gp.bleed(rgb_src.astype(np.uint8), opaque), ((FRAME, FRAME), (FRAME, FRAME), (0, 0)), mode="edge"))
    return final.astype(np.uint8), score <= KOEF


def narrow(mask: np.ndarray) -> np.ndarray:
    return cv2.erode(mask.astype(np.uint8), NARROW) > 0


def _fit(a, b):
    x = np.hstack([a, np.ones((len(a), 1))])
    return np.linalg.lstsq(x, b, rcond=None)[0]


def _apply(m, rgb):
    return np.clip(np.dstack([rgb, np.ones(rgb.shape[:2])]) @ m, 0, 255)


class Mc2Tiles:
    """the MC2 terrain tiles (32x32 source, the old 128x128 high-res), for the MC1 / Hidden Worlds tiles that are the
    same pictures"""

    def __init__(self, block_sets, block_image, tile_of, hires_folder):
        self.tiles = []
        for pset in block_sets:
            path = hires_folder / pset.out
            if not path.exists():
                continue
            palette = gp.load_palette(pset.palette)
            image = block_image(pset)
            old = np.fromfile(path, np.uint8).reshape(-1, 256)
            for tile in range(image.shape[0] // 32 * 8):
                r, c = divmod(tile, 2)
                big = old[r * 128:(r + 1) * 128, c * 128:(c + 1) * 128]
                if big.shape == (128, 128):
                    self.tiles.append((palette, tile_of(image, tile), big))

    def find(self, src: np.ndarray, palette: np.ndarray, before: float = 4.0, fit: float = 3.0):
        """the old MC2 tile of the same picture in the colours of this palette (RGB 128x128), or None"""
        rgb1 = palette[src].astype(np.float64).reshape(-1, 3)
        best = None
        for palette2, src2, big in self.tiles:
            rgb2 = palette2[src2].astype(np.float64).reshape(-1, 3)
            if np.abs(rgb1 - rgb2).mean() >= before:
                continue
            m = _fit(rgb2, rgb1)
            after = np.abs(_apply(m, rgb2[None])[0] - rgb1).mean()
            if after < fit and (best is None or after < best[0]):
                best = (after, m, palette2, big)
        if best is None:
            return None
        _, m, palette2, big = best
        return _apply(m, palette2[big].astype(np.float64)).astype(np.uint8)


class Mc2Pool:
    """the MC2 frames (source and the old high-res) by size and transparency, for take_from_mc2"""

    def __init__(self, tmap_sets, frames_of, hires_folder):
        self.pool = {}
        for tset in tmap_sets:
            palette = gp.load_palette(tset.palette)
            for index, frames in frames_of(tset).items():
                for frame, src in frames:
                    if src.size:
                        path = hires_folder / "TMAPS" / f"{tset.out_prefix}-{index:03d}-{frame:02d}.data"
                        self.pool.setdefault((src.shape, (src != 0).tobytes()), []).append((palette, src, path))

    def find(self, src: np.ndarray, palette: np.ndarray, before: float = 15.0, fit: float = 3.0):
        """the old MC2 high-res of the same picture in the colours of this palette (RGB 4x) and its mask, or None"""
        opaque = src != 0
        rgb1 = palette[src].astype(np.float64)
        best = None
        for palette2, src2, path in self.pool.get((src.shape, opaque.tobytes()), []):
            rgb2 = palette2[src2].astype(np.float64)
            if np.abs(rgb1 - rgb2)[opaque].mean() >= before or not path.exists():
                continue
            m = _fit(rgb2[opaque], rgb1[opaque])
            after = np.abs(_apply(m, rgb2) - rgb1)[opaque].mean()
            if after < fit and (best is None or after < best[0]):
                best = (after, m, palette2, path)
        if best is None:
            return None
        _, m, palette2, path = best
        old = np.fromfile(path, np.uint8)
        if old.size < src.size * SCALE * SCALE:
            return None
        old = old[: src.size * SCALE * SCALE].reshape(src.shape[0] * SCALE, src.shape[1] * SCALE)
        return _apply(m, palette2[old].astype(np.float64)).astype(np.uint8), old != 0

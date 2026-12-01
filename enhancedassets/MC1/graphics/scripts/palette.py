"""The game palette around the upscaling (the palette conversion itself is tools/convertpal).

- load_palette: the 768 byte VGA palette (0..63) of the games in 0..255, as tools/palletelight
- bleed: before upscaling the transparent pixels (index 0) take the colour of the nearest opaque ones, so the
  model makes no dark or green fringe
- unchanged_blocks: animations, where the source did not change against the previous frame (the previous result
  is kept there, so the frames do not flicker after the error diffusion)
"""

from pathlib import Path

import cv2
import numpy as np

SCALE = 4


def load_palette(path: Path) -> np.ndarray:
    data = Path(path).read_bytes()[:768]
    return np.minimum(np.frombuffer(data, np.uint8).reshape(256, 3).astype(np.int32) * 4, 255)


def bleed(rgb: np.ndarray, mask: np.ndarray, steps: int = 64) -> np.ndarray:
    """the transparent pixels take the mean colour of their opaque (or already filled) neighbours"""
    rgb = rgb.astype(np.float32).copy()
    known = mask.copy()
    for _ in range(steps):
        if known.all():
            break
        weight = cv2.blur(known.astype(np.float32), (3, 3))
        summed = cv2.blur(rgb * known[..., None], (3, 3))
        fill = ~known & (weight > 0)
        rgb[fill] = summed[fill] / weight[fill][:, None]
        known = known | fill
    return np.clip(rgb + 0.5, 0, 255).astype(np.uint8)


def unchanged_blocks(previous: np.ndarray, current: np.ndarray, scale: int = SCALE) -> np.ndarray:
    """source pixels whose 3x3 neighbourhood is the same in both frames, as a mask of the scaled output"""
    a = np.pad(previous, 1, mode="edge")
    b = np.pad(current, 1, mode="edge")
    same = np.ones(current.shape, bool)
    for dy in range(3):
        for dx in range(3):
            same &= a[dy:dy + current.shape[0], dx:dx + current.shape[1]] == b[dy:dy + current.shape[0], dx:dx + current.shape[1]]
    return same.repeat(scale, 0).repeat(scale, 1)

"""Which MC1 UI sprites (640x480 mode) have a higher resolution version in MC2 (or in MC2 fixed/menu).

The rule: the MC2 version may only be taken when it is the same picture (the same colours, ±24 in RGB); where it
differs, the MC1 version is upscaled or repaired from MC1's own graphics (fix_ui.py). So the pairing is by colour.

For every MC1 sprite of HSPR0-0, POINTERS and BUILD0-0 the most similar MC2 sprite of the same set is looked for:
  - of the same size (RGB similarity of the drawn pixels, as compare_mc1_mc2.py), or
  - of twice the size (the MC2 sprite reduced to half by area, then compared).
The resolution of a picture = 1 - the share of one colour 2x2 blocks on its best grid (0 = doubled, higher = more
real detail). MC2 is higher when it is twice the size, or when its resolution is higher by RESOLUTION_GAIN.
Output: ../compare/ui-resolution.csv and the list on the console.
"""

import csv
from pathlib import Path

import cv2
import numpy as np
from PIL import Image

HERE = Path(__file__).resolve().parent
GRAPHICS = HERE.parent
MC1 = GRAPHICS / "extract" / "sprites"
MC2 = GRAPHICS / "work" / "mc2" / "sprites"
MC2_FIXED = GRAPHICS.parents[1] / "MC2" / "graphics" / "fixed" / "menu" / "DAY"
SETS = [("HSPR0-0", "HSPRD0-0"), ("POINTERS", "POINTERS"), ("BUILD0-0", "BUILD0-0")]
SIMILAR = 0.6
RESOLUTION_GAIN = 0.2


def load(path: Path) -> np.ndarray:
    return np.asarray(Image.open(path).convert("RGBA")).astype(np.int32)


def resolution(a: np.ndarray) -> float:
    rgb, opaque = a[..., :3], a[..., 3] > 0
    best = 0.0
    for oy in (0, 1):
        for ox in (0, 1):
            h, w = (a.shape[0] - oy) // 2 * 2, (a.shape[1] - ox) // 2 * 2
            if h < 2 or w < 2:
                continue
            blocks = rgb[oy:oy + h, ox:ox + w].reshape(h // 2, 2, w // 2, 2, 3)
            drawn = opaque[oy:oy + h, ox:ox + w].reshape(h // 2, 2, w // 2, 2).any(axis=(1, 3))
            uniform = (blocks == blocks[:, :1, :, :1]).all(axis=(1, 3, 4)) & drawn
            best = max(best, uniform.sum() / max(drawn.sum(), 1))
    return 1.0 - best


def similarity(a: np.ndarray, b: np.ndarray) -> float:
    if a.shape != b.shape:
        return 0.0
    oa, ob = a[..., 3] > 0, b[..., 3] > 0
    drawn = oa | ob
    if not drawn.any():
        return 0.0
    close = np.abs(a[..., :3] - b[..., :3]).max(axis=2) <= 24
    return float((oa & ob & close).sum() / drawn.sum())


def half(a: np.ndarray) -> np.ndarray:
    h, w = a.shape[0] // 2, a.shape[1] // 2
    rgb = cv2.resize(a[: h * 2, : w * 2, :3].astype(np.float32), (w, h), interpolation=cv2.INTER_AREA)
    alpha = cv2.resize((a[: h * 2, : w * 2, 3] > 0).astype(np.float32), (w, h), interpolation=cv2.INTER_AREA) >= 0.5
    return np.dstack([rgb, alpha * 255]).astype(np.int32)


def main() -> None:
    rows = []
    for mc1_set, mc2_set in SETS:
        mc2 = {int(p.stem.split("-")[-2]): load(p) for p in (MC2 / mc2_set).glob("*.png")}
        fixed = {int(p.stem.split("_")[-1]): load(p) for p in MC2_FIXED.glob("*.png")} if mc2_set == "HSPRD0-0" else {}
        for path in sorted((MC1 / mc1_set).glob("*.png")):
            index = int(path.stem.split("-")[-2])
            a = load(path)
            if (a[..., 3] > 0).sum() < 16:
                continue
            best = (0.0, None, "")
            for j, b in mc2.items():
                for version, picture in (("", b), ("fixed", fixed.get(j))):
                    if picture is None:
                        continue
                    if picture.shape == a.shape:
                        best = max(best, (similarity(a, picture), j, version or "stejná velikost"), key=lambda t: t[0])
                    elif picture.shape[0] == a.shape[0] * 2 and picture.shape[1] == a.shape[1] * 2:
                        best = max(best, (similarity(a, half(picture)), j, (version + " " if version else "") + "2x"), key=lambda t: t[0])
            score, j, kind = best
            if j is None or score < SIMILAR:
                continue
            mc2_picture = fixed[j] if kind.startswith("fixed") else mc2[j]
            r1, r2 = resolution(a), resolution(mc2_picture)
            higher = "2x" in kind or r2 - r1 >= RESOLUTION_GAIN
            rows.append({"sada": mc1_set, "mc1": f"{index:03d}", "rozměr MC1": f"{a.shape[1]}x{a.shape[0]}",
                         "MC2": f"{j:03d}", "verze MC2": kind, "rozměr MC2": f"{mc2_picture.shape[1]}x{mc2_picture.shape[0]}",
                         "shoda": round(score, 2), "rozlišení MC1": round(r1, 2), "rozlišení MC2": round(r2, 2),
                         "MC2 vyšší": "ano" if higher else ""})
    out = GRAPHICS / "compare" / "ui-resolution.csv"
    with out.open("w", newline="", encoding="utf-8-sig") as f:
        writer = csv.DictWriter(f, list(rows[0]), delimiter=";")
        writer.writeheader()
        writer.writerows(rows)
    for row in rows:
        if row["MC2 vyšší"]:
            print(row)
    print(f"{len(rows)} paired, {sum(1 for r in rows if r['MC2 vyšší'])} with MC2 higher")


if __name__ == "__main__":
    main()

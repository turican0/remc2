"""Compares the graphics of Magic Carpet 1 (and Hidden Worlds) with Magic Carpet 2 and its enhanced assets.

For every MC1 picture (tmaps, terrain blocks, sky, HUD sprites) it finds the most similar MC2 picture of the same
size (in RGB, so the different palettes do not matter) and tells whether MC2 has an enhanced version of it
(enhancedassets/MC2/graphics: high-res = 4x upscaled, fixed = hand corrected).

Input (made by tools/decompressTMAPS, see README.md here):
    extract/tmaps-mc1-data, extract/tmaps-mc1hw-data   MC1 / HW tmaps with their animation frames (.data)
    extract/raw                                        MC1 files unpacked (DecompressTMAPS -u)
    extract/sprites/<name>                             MC1 sprites (PNG)
    work/mc2/tmaps-<world>-data, work/mc2/sprites      the same of MC2
Output: ../compare/ (CSV per kind, side by side sheets, the summary porovnani-mc1-mc2.md)
"""

import csv
import re
from dataclasses import dataclass
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw

GRAPHICS = Path(__file__).resolve().parent.parent  # enhancedassets/MC1/graphics
REPO = GRAPHICS.parents[2]
MC1_DATA = REPO / "x64" / "Debug" / "MC1" / "CD_Files" / "DATA"
MC2_DATA = REPO / "x64" / "Debug" / "MC2" / "CD_Files" / "DATA"
MC2_ENHANCED = REPO / "enhancedassets" / "MC2" / "graphics"
EXTRACT = GRAPHICS / "extract"
MC2_WORK = GRAPHICS / "work" / "mc2"
OUT = GRAPHICS / "compare"

MC2_WORLDS = {"day": ("PALD-0.DAT", 0), "night": ("PALN-0.DAT", 1), "cave": ("PALC-0.DAT", 2)}
# the terrain blocks of MC2 and their 4x versions (ReadAndDecompress.cpp)
MC2_BLOCKS = {"BLOCK32": "block128", "BL32F0-0": "bl128f0-0", "BL32N0-0": "bl128n0-0", "BL32C0-0": "bl128c0-0"}
MC2_BLOCK_PALETTE = {"BLOCK32": "PALD-0.DAT", "BL32F0-0": "PALD-0.DAT", "BL32N0-0": "PALN-0.DAT", "BL32C0-0": "PALC-0.DAT"}

NEAR = 0.90       # share of equal pixels for "near" (else "similar" / "different")
SIMILAR = 0.60


def load_palette(path: Path) -> np.ndarray:
    data = path.read_bytes()[:768]
    return np.minimum(np.frombuffer(data, np.uint8).reshape(256, 3).astype(np.int32) * 4, 255)


@dataclass
class Picture:
    name: str
    width: int
    height: int
    rgb: np.ndarray     # height x width x 3
    opaque: np.ndarray  # height x width bool
    idx: np.ndarray | None = None  # palette indices when known (tmaps, blocks)


def picture_from_indices(name, indices, width, height, palette) -> Picture:
    idx = np.frombuffer(bytes(indices), np.uint8)[: width * height].reshape(height, width)
    return Picture(name, width, height, palette[idx], idx != 0, idx)


def picture_from_png(path: Path) -> Picture:
    im = np.asarray(Image.open(path).convert("RGBA")).astype(np.int32)
    return Picture(path.stem, im.shape[1], im.shape[0], im[:, :, :3], im[:, :, 3] > 0)


def similarity(a: Picture, b: Picture) -> float:
    """Share of the drawn pixels (opaque in either picture) that are opaque in both with a colour within 12;
    the transparent background does not count, so small sprites are not similar just by their empty space."""
    if a.width != b.width or a.height != b.height:
        return 0.0
    drawn = a.opaque | b.opaque
    if not drawn.any():
        return 1.0
    colour_close = np.abs(a.rgb - b.rgb).max(axis=2) <= 12
    same = a.opaque & b.opaque & colour_close
    return float(same.sum() / drawn.sum())


def recolouring(mc1: Picture, mc2: Picture) -> float:
    """Share of the drawn pixels that one table MC2 index -> MC1 index explains (the same drawing, only other colours):
    then the MC2 picture, and its 4x version, can be recoloured to MC1 exactly. The transparency has to be the same.
    Strict, so that small or noisy pictures (few pixels per colour, any table fits) do not pass: the table has to hold
    both ways, the shape has to be the same and the brightness of the two pictures has to follow each other."""
    if mc1.idx is None or mc2.idx is None or mc1.width != mc2.width or mc1.height != mc2.height:
        return 0.0
    drawn = mc1.opaque | mc2.opaque
    both = mc1.opaque & mc2.opaque
    if both.sum() < 64:
        return 0.0
    pairs = mc2.idx[both].astype(np.int32) * 256 + mc1.idx[both]
    counts = np.bincount(pairs, minlength=65536).reshape(256, 256)
    forward = counts.max(axis=1).sum() / drawn.sum()   # MC2 index -> MC1 index
    backward = counts.max(axis=0).sum() / drawn.sum()  # and back
    luma1 = mc1.rgb[both] @ np.array([0.299, 0.587, 0.114])
    luma2 = mc2.rgb[both] @ np.array([0.299, 0.587, 0.114])
    if luma1.std() < 1 or luma2.std() < 1 or np.corrcoef(luma1, luma2)[0, 1] < 0.8:
        return 0.0
    return float(min(forward, backward))


def best_match(picture: Picture, candidates: list[Picture]):
    """the most similar picture of the same size (by the colours, or by the drawing when it can be recoloured);
    returns it with its colour similarity and its recolouring share"""
    best, best_score, best_similarity, best_recolouring = None, 0.0, 0.0, 0.0
    for candidate in candidates:
        if candidate.width != picture.width or candidate.height != picture.height:
            continue
        same = similarity(picture, candidate)
        recolour = recolouring(picture, candidate)
        if max(same, recolour) > best_score:
            best, best_score, best_similarity, best_recolouring = candidate, max(same, recolour), same, recolour
            if same == 1.0:
                break
    return best, best_similarity, best_recolouring


RECOLOUR = 0.97
USABLE = ("shodné", "přebarvené", "téměř shodné")  # MC2 has the picture: its enhanced version can be taken


def verdict(score: float, recolour: float = 0.0) -> str:
    if score >= 0.999:
        return "shodné"
    if recolour >= RECOLOUR:
        return "přebarvené"
    if score >= NEAR:
        return "téměř shodné"
    if score >= SIMILAR:
        return "podobné"
    return "jiné"


# ---------------------------------------------------------------------------------------------------- tmaps

TMAP_NAME = re.compile(r"(.+)-(\d{3})-(\d{2})\.data$")


def load_tmaps(folder: Path, palette: np.ndarray, label: str) -> dict[int, list[Picture]]:
    """index -> frames (frame 0 first) of a DecompressTMAPS -i data extraction"""
    tmaps: dict[int, dict[int, Picture]] = {}
    for path in folder.glob("*.data"):
        match = TMAP_NAME.match(path.name)
        if not match:
            continue
        index, frame = int(match.group(2)), int(match.group(3))
        data = path.read_bytes()
        width, height = int.from_bytes(data[2:4], "little"), int.from_bytes(data[4:6], "little")
        if width * height == 0 or len(data) < 6 + width * height:
            continue
        tmaps.setdefault(index, {})[frame] = picture_from_indices(f"{label} {index:03d}-{frame:02d}", data[6:], width, height, palette)
    return {index: [frames[f] for f in sorted(frames)] for index, frames in tmaps.items()}


def mc2_high_res_frames(world_number: int, index: int) -> int:
    return len(list((MC2_ENHANCED / "high-res" / "TMAPS").glob(f"TMAPS2-{world_number}-{index:03d}-*.data")))


def high_res_tmap(world_number: int, index: int, width: int, height: int, palette: np.ndarray):
    path = MC2_ENHANCED / "high-res" / "TMAPS" / f"TMAPS2-{world_number}-{index:03d}-00.data"
    if not path.exists() or path.stat().st_size < width * 4 * height * 4:
        return None
    return picture_from_indices("hi", path.read_bytes(), width * 4, height * 4, palette)


def compare_tmaps(game: str, mc1_palette: np.ndarray) -> list[dict]:
    mc1 = load_tmaps(EXTRACT / f"tmaps-{game}-data", mc1_palette, game.upper())
    mc2 = {}
    for world, (palette_name, number) in MC2_WORLDS.items():
        palette = load_palette(MC2_DATA / palette_name)
        for index, frames in load_tmaps(MC2_WORK / f"tmaps-{world}-data", palette, f"MC2 {world}").items():
            mc2[(world, index)] = frames
    candidates = [frames[0] for frames in mc2.values()]
    by_name = {frames[0].name: key for key, frames in mc2.items()}

    rows = []
    for index in sorted(mc1):
        frames = mc1[index]
        match, score, recolour = best_match(frames[0], candidates)
        row = {"mc1": f"{index:03d}", "rozměr": f"{frames[0].width}x{frames[0].height}", "snímků MC1": len(frames),
               "MC2": "", "svět MC2": "", "shoda": round(score, 3), "přebarvení": round(recolour, 3),
               "výsledek": verdict(score, recolour) if match else "jiný rozměr",
               "snímků MC2": "", "hi-res MC2 (snímků)": 0}
        if match:
            world, mc2_index = by_name[match.name]
            row.update({"MC2": f"{mc2_index:03d}", "svět MC2": world, "snímků MC2": len(mc2[(world, mc2_index)]),
                        "hi-res MC2 (snímků)": mc2_high_res_frames(MC2_WORLDS[world][1], mc2_index)})
        row["_pictures"] = (frames[0], match)
        rows.append(row)
    return rows


# ---------------------------------------------------------------------------------------------------- blocks

def load_tiles(data: bytes, palette: np.ndarray, label: str, tile: int = 32) -> list[Picture]:
    """a block file is one 256 pixel wide picture of whole rows of tiles"""
    image = np.frombuffer(data, np.uint8).reshape(-1, 256)
    tiles = []
    per_row = 256 // tile
    for row in range(image.shape[0] // tile):
        for column in range(per_row):
            part = image[row * tile:(row + 1) * tile, column * tile:(column + 1) * tile]
            picture = Picture(f"{label} {row * per_row + column:03d}", tile, tile, palette[part], np.ones(part.shape, bool), part)
            tiles.append(picture)
    return tiles


def compare_blocks(game: str, block_file: str, mc1_palette: np.ndarray) -> list[dict]:
    mc1 = load_tiles((EXTRACT / "raw" / f"{block_file}.DAT").read_bytes(), mc1_palette, game.upper())
    candidates, owner = [], {}
    for name in MC2_BLOCKS:
        tiles = load_tiles((MC2_DATA / f"{name}.DAT").read_bytes(), load_palette(MC2_DATA / MC2_BLOCK_PALETTE[name]), name)
        for i, tile in enumerate(tiles):
            owner[tile.name] = (name, i)
            candidates.append(tile)
    rows = []
    for i, tile in enumerate(mc1):
        match, score, recolour = best_match(tile, candidates)
        name, mc2_index = owner[match.name] if match else ("", 0)
        result = verdict(score, recolour)
        rows.append({"mc1": f"{i:03d}", "MC2 soubor": name, "MC2": f"{mc2_index:03d}" if match else "", "shoda": round(score, 3),
                     "přebarvení": round(recolour, 3), "výsledek": result,
                     "hi-res MC2": MC2_BLOCKS.get(name, "") if result in USABLE else "",
                     "_pictures": (tile, match)})
    return rows


# ---------------------------------------------------------------------------------------------------- sprites

def compare_sprites(mc1_folder: Path, mc2_folder: Path, fixed_folder: Path | None) -> list[dict]:
    candidates = [picture_from_png(p) for p in sorted(mc2_folder.glob("*.png"))]
    fixed = {}
    if fixed_folder and fixed_folder.exists():
        fixed = {int(p.stem.split("_")[-1]): p for p in fixed_folder.glob("*.png")}
    rows = []
    for path in sorted(mc1_folder.glob("*.png")):
        picture = picture_from_png(path)
        match, score, _ = best_match(picture, candidates)
        mc2_index = int(match.name.split("-")[-2]) if match else None
        rows.append({"mc1": path.stem.split("-")[-2], "rozměr": f"{picture.width}x{picture.height}",
                     "MC2": f"{mc2_index:03d}" if match else "", "shoda": round(score, 3),
                     "výsledek": verdict(score) if match else "jiný rozměr",
                     "opraveno v MC2 (fixed)": "ano" if match and score >= NEAR and mc2_index in fixed else "",
                     "_pictures": (picture, match)})
    return rows


# ---------------------------------------------------------------------------------------------------- output

def write_csv(path: Path, rows: list[dict]) -> None:
    fields = [k for k in rows[0] if not k.startswith("_")]
    with path.open("w", newline="", encoding="utf-8-sig") as f:
        writer = csv.DictWriter(f, fields, delimiter=";", extrasaction="ignore")
        writer.writeheader()
        writer.writerows(rows)


def to_image(picture: Picture | None, size: int) -> Image.Image:
    cell = Image.new("RGBA", (size, size), (48, 48, 48, 255))
    if picture is None:
        return cell
    rgba = np.dstack([picture.rgb, np.where(picture.opaque, 255, 0)]).astype(np.uint8)
    im = Image.fromarray(rgba, "RGBA")
    scale = min(size / picture.width, size / picture.height, 4)
    im = im.resize((max(1, int(picture.width * scale)), max(1, int(picture.height * scale))), Image.NEAREST)
    cell.alpha_composite(im, ((size - im.width) // 2, (size - im.height) // 2))
    return cell


def write_sheet(path: Path, rows: list[dict], title: str, extra=None, size: int = 96, columns: int = 4) -> None:
    """pairs MC1 | MC2 (| MC2 hi-res) with the score"""
    if not rows:
        return
    parts = 3 if extra else 2
    pair_width = size * parts + 12
    lines = (len(rows) + columns - 1) // columns
    sheet = Image.new("RGBA", (columns * pair_width, 24 + lines * (size + 18)), (30, 30, 30, 255))
    draw = ImageDraw.Draw(sheet)
    draw.text((6, 6), title, fill=(230, 230, 230, 255))
    for i, row in enumerate(rows):
        x = (i % columns) * pair_width
        y = 24 + (i // columns) * (size + 18)
        mc1, mc2 = row["_pictures"]
        sheet.alpha_composite(to_image(mc1, size), (x, y))
        sheet.alpha_composite(to_image(mc2, size), (x + size, y))
        if extra:
            sheet.alpha_composite(to_image(extra(row), size), (x + 2 * size, y))
        draw.text((x + 2, y + size + 2), f"{row['mc1']} > {row.get('MC2', '')} {row['shoda']:.2f}", fill=(200, 200, 120, 255))
    sheet.convert("RGB").save(path)


def count(rows: list[dict], key: str = "výsledek") -> dict[str, int]:
    result: dict[str, int] = {}
    for row in rows:
        result[row[key]] = result.get(row[key], 0) + 1
    return result


def main() -> None:
    OUT.mkdir(exist_ok=True)
    mc1_palette = load_palette(EXTRACT / "raw" / "PAL0-0.DAT")
    hw_palette = load_palette(EXTRACT / "raw" / "PAL1-0.DAT")
    summary = []

    for game, palette in (("mc1", mc1_palette), ("mc1hw", hw_palette)):
        rows = compare_tmaps(game, palette)
        write_csv(OUT / f"tmaps-{game}.csv", rows)
        good = [r for r in rows if r["výsledek"] in USABLE]
        def hires(row):
            frame, _ = row["_pictures"]
            world = row["svět MC2"]
            return high_res_tmap(MC2_WORLDS[world][1], int(row["MC2"]), frame.width, frame.height,
                                 load_palette(MC2_DATA / MC2_WORLDS[world][0])) if world else None
        write_sheet(OUT / f"tmaps-{game}-shodne.png", good, f"{game.upper()} tmaps: MC1 | MC2 | MC2 hi-res (shodne, prebarvene, temer shodne)", hires)
        write_sheet(OUT / f"tmaps-{game}-podobne.png", [r for r in rows if r["výsledek"] == "podobné"], f"{game.upper()} tmaps: podobne")
        write_sheet(OUT / f"tmaps-{game}-jine.png", [r for r in rows if r["výsledek"] in ("jiné", "jiný rozměr")],
                    f"{game.upper()} tmaps: bez protejsku v MC2", columns=6)
        summary.append((f"Textury (tmaps) {game.upper()}", rows, sum(1 for r in good if r["hi-res MC2 (snímků)"])))

    for game, block_file, palette in (("mc1", "BLK0-1", mc1_palette), ("mc1hw", "BLK1-1", hw_palette)):
        rows = compare_blocks(game, block_file, palette)
        write_csv(OUT / f"bloky-{game}.csv", rows)
        write_sheet(OUT / f"bloky-{game}.png", rows, f"{game.upper()} bloky terenu 32x32: MC1 | nejpodobnejsi MC2", size=64, columns=8)
        summary.append((f"Bloky terénu 32x32 {game.upper()} ({block_file})", rows,
                        sum(1 for r in rows if r["výsledek"] in USABLE)))

    for game, sky, palette in (("mc1", "SKY", mc1_palette), ("mc1hw", "SKY1-0", hw_palette)):
        image = np.frombuffer((EXTRACT / "raw" / f"{sky}.DAT").read_bytes(), np.uint8).reshape(256, 256)
        mc1_sky = Picture(sky, 256, 256, palette[image], np.ones((256, 256), bool))
        Image.fromarray(mc1_sky.rgb.astype(np.uint8)).save(OUT / f"obloha-{game}.png")
        rows = []
        for name in ("SKYD0-0", "SKYN0-0", "SKYC0-0"):
            pal = load_palette(MC2_DATA / {"SKYD0-0": "PALD-0.DAT", "SKYN0-0": "PALN-0.DAT", "SKYC0-0": "PALC-0.DAT"}[name])
            other = np.frombuffer((MC2_DATA / f"{name}.DAT").read_bytes(), np.uint8).reshape(256, 256)
            score = similarity(mc1_sky, Picture(name, 256, 256, pal[other], np.ones((256, 256), bool)))
            rows.append({"mc1": sky, "MC2": name, "shoda": round(score, 3), "výsledek": verdict(score), "_pictures": (None, None)})
        write_csv(OUT / f"obloha-{game}.csv", rows)
        summary.append((f"Obloha {game.upper()} ({sky})", rows, 0))

    sprite_sets = [("mc1", "HSPR0-0", "HSPRD0-0", MC2_ENHANCED / "fixed" / "menu" / "DAY"),
                   ("mc1hw", "HSPR1-0", "HSPRD0-0", MC2_ENHANCED / "fixed" / "menu" / "DAY"),
                   ("mc1", "FONT1", "FONT1", None), ("mc1", "BUILD0-0", "BUILD0-0", None), ("mc1", "POINTERS", "POINTERS", None)]
    for game, mc1_name, mc2_name, fixed in sprite_sets:
        rows = compare_sprites(EXTRACT / "sprites" / mc1_name, MC2_WORK / "sprites" / mc2_name, fixed)
        write_csv(OUT / f"sprity-{mc1_name}.csv", rows)
        write_sheet(OUT / f"sprity-{mc1_name}.png", rows, f"{mc1_name}: MC1 | nejpodobnejsi {mc2_name}", size=64, columns=8)
        summary.append((f"Sprity {mc1_name} ↔ MC2 {mc2_name}", rows, sum(1 for r in rows if r.get("opraveno v MC2 (fixed)"))))

    lines = ["# Grafika MC1 / Hidden Worlds proti MC2", "",
             "Vygenerováno skriptem `compare_mc1_mc2.py`. Shoda = podíl kreslených (neprůhledných) pixelů, které jsou v obou "
             "obrázcích stejného rozměru a mají stejnou barvu (±12 v RGB); porovnává se s nejpodobnějším obrázkem MC2. "
             f"Shodné ≥ 99,9 %, téměř shodné ≥ {NEAR:.0%}, podobné ≥ {SIMILAR:.0%}.", "",
             f"Přebarvené = stejná kresba, jen jiné barvy: jedna tabulka index MC2 → index MC1 vysvětlí ≥ {RECOLOUR:.0%} "
             "pixelů, takže jde přesně přebarvit i hi-res verze z MC2.", "",
             "| Skupina | Celkem | Shodné | Přebarvené | Téměř shodné | Podobné | Jiné / jiný rozměr | Vylepšení v MC2 k dispozici |",
             "|---|---|---|---|---|---|---|---|"]
    for title, rows, enhanced in summary:
        c = count(rows)
        lines.append(f"| {title} | {len(rows)} | {c.get('shodné', 0)} | {c.get('přebarvené', 0)} | {c.get('téměř shodné', 0)} | {c.get('podobné', 0)} | "
                     f"{c.get('jiné', 0) + c.get('jiný rozměr', 0)} | {enhanced} |")
    (OUT / "porovnani-mc1-mc2.md").write_text("\n".join(lines) + "\n", encoding="utf-8")
    print("\n".join(lines))


if __name__ == "__main__":
    main()

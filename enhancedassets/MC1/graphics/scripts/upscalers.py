"""The upscalers of the graphics scripts: a 4x model through spandrel and xBRZ (tools/xbrz/bin/xbrzscale.exe).

spandrel is installed next to the scripts (pip install --target pylib --no-deps spandrel), the models are in
models/ (4x-UltraSharpV2.safetensors, see README.md); torch (CUDA) comes from the Python that runs the scripts.
"""

import itertools
import os
import subprocess
import sys
from pathlib import Path

import numpy as np
import torch
from PIL import Image

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[3]
MODELS = HERE / "models"
XBRZ = REPO / "tools" / "xbrz" / "bin" / "xbrzscale.exe"
TMP = HERE / "tmp"
SCALE = 4

sys.path.insert(0, str(HERE / "pylib"))
import spandrel  # noqa: E402

_models = {}
_xbrz_counter = itertools.count()


def model_upscaler(path: Path):
    """a 4x model of any architecture spandrel knows (ESRGAN, DAT, HAT, ...): RGB uint8 -> RGB uint8 4x"""
    def run(rgb: np.ndarray) -> np.ndarray:
        if path not in _models:
            _models[path] = spandrel.ModelLoader().load_from_file(str(path)).eval().cuda()
        model = _models[path]
        with torch.no_grad():
            x = torch.from_numpy(rgb.astype(np.float32) / 255).permute(2, 0, 1)[None].cuda()
            y = model(x).clamp(0, 1)[0].permute(1, 2, 0).cpu().numpy()
        return (y * 255 + 0.5).astype(np.uint8)
    return run


def default_model():
    """the model the graphics are made with"""
    return model_upscaler(MODELS / "4x-UltraSharpV2.safetensors")


def xbrz(image: np.ndarray, factor: int = SCALE) -> np.ndarray:
    """RGB or RGBA through xbrzscale.exe"""
    TMP.mkdir(exist_ok=True)
    # unique names: more scripts may run at once (a shared name once mixed their masks)
    token = f"{os.getpid()}-{next(_xbrz_counter)}"
    src, dst = TMP / f"xbrz_in-{token}.png", TMP / f"xbrz_out-{token}.png"
    Image.fromarray(image).save(src)
    subprocess.run([str(XBRZ), str(factor), str(src), str(dst)], check=True, capture_output=True)
    with Image.open(dst) as im:
        result = np.asarray(im.convert("RGBA" if image.shape[2] == 4 else "RGB"))
    src.unlink()
    dst.unlink()
    expected = (image.shape[0] * factor, image.shape[1] * factor)
    if result.shape[:2] != expected:
        raise RuntimeError(f"xBRZ returned {result.shape[:2]}, expected {expected}")
    return result

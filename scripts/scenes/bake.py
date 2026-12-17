"""Compile and bake the 5 offline 3D relief vistas into ui/*.webp (or preview PNGs).
Usage:
  python3 scripts/scenes/bake.py --preview [scene...]   # fast 1280x720 1x1 AA PNGs into release/scene-previews/
  python3 scripts/scenes/bake.py [scene...]             # final 2560x1440 2x2 SSAA WebPs into ui/
"""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import subprocess as sp
import sys
import tempfile
import time
import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter

ROOT = Path(__file__).resolve().parent
UI = ROOT.parent.parent / "ui"
ALL = ["fjord", "orbit", "shrine", "caldera", "karst"]

args = sys.argv[1:]
preview = False
out_dir = UI
if "--preview" in args:
    preview = True
    args.remove("--preview")
    out_dir = ROOT.parent.parent / "release" / "scene-previews"
    out_dir.mkdir(parents=True, exist_ok=True)
scenes = args if args else ALL

W, H = (1280, 720) if preview else (2560, 1440)
AA = 1 if preview else 2

def compile_one(name, tmp):
    exe = Path(tmp) / name
    t0 = time.time()
    sp.run(
        ["g++", "-std=c++17", "-fopenmp", "-O3", "-march=native", "-ffast-math",
         str(ROOT / f"{name}.cpp"), "-o", str(exe)],
        check=True,
    )
    print(f"compiled {name} in {time.time() - t0:.2f}s", flush=True)
    return exe

def bake_one(name, exe):
    t0 = time.time()
    raw = sp.check_output([str(exe), str(W), str(AA)])
    arr = np.frombuffer(raw, np.uint8).reshape(H, W, 6)
    rgb = arr[:, :, :3].astype(np.float32)
    field = arr[:, :, 3:6].copy()
    del raw, arr

    # Subtle filmic halation bloom on intense highlights (beacon, lantern, magma, sun, limb)
    luma = 0.2126 * rgb[:, :, 0] + 0.7152 * rgb[:, :, 1] + 0.0722 * rgb[:, :, 2]
    hot = np.clip((luma - 178.0) / 77.0, 0.0, 1.0) ** 2.6
    r1 = 10.0 * (W / 2560.0)
    r2 = 42.0 * (W / 2560.0)
    halo = gaussian_filter(hot, r1) * 0.58 + gaussian_filter(hot, r2) * 0.42
    tint = {
        "fjord":   np.array([1.00, 0.86, 0.72]),
        "orbit":   np.array([0.82, 0.90, 1.00]),
        "shrine":  np.array([1.00, 0.76, 0.48]),
        "caldera": np.array([1.00, 0.52, 0.24]),
        "karst":   np.array([1.00, 0.88, 0.68]),
    }[name]
    strength = {"caldera": 36.0, "shrine": 26.0, "fjord": 20.0, "orbit": 16.0, "karst": 20.0}[name]
    rgb += halo[:, :, None] * tint[None, None, :] * strength

    # Very subtle micro-grain to eliminate any 8-bit twilight banding
    rng = np.random.default_rng(abs(hash(name)) & 0xffffffff)
    grain = (rng.random((H, W, 1), dtype=np.float32) + rng.random((H, W, 1), dtype=np.float32) - 1.0) * 1.8
    img = Image.fromarray(np.clip(rgb + grain + 0.5, 0, 255).astype(np.uint8), "RGB")

    if preview:
        img.save(out_dir / f"{name}.png")
        Image.fromarray(field, "RGB").save(out_dir / f"{name}-field.png")
        print(f"previewed {name} in {time.time() - t0:.2f}s", flush=True)
    else:
        img_path = out_dir / f"{name}.webp"
        fld_path = out_dir / f"{name}-field.webp"
        img.save(img_path, quality=91, method=5)
        fld_img = Image.fromarray(field, "RGB").resize((W // 2, H // 2), Image.Resampling.BILINEAR)
        fld_img.save(fld_path, lossless=True, method=4)
        print(
            f"baked {name} in {time.time() - t0:.2f}s "
            f"({img_path.stat().st_size // 1024} KB + {fld_path.stat().st_size // 1024} KB)",
            flush=True,
        )

with tempfile.TemporaryDirectory() as tmp:
    with ThreadPoolExecutor(max_workers=5) as ex:
        exes = {name: ex.submit(compile_one, name, tmp) for name in scenes}
        compiled = {name: fut.result() for name, fut in exes.items()}
    # Run sequentially so each OpenMP binary gets all 32 cores cleanly
    for name in scenes:
        bake_one(name, compiled[name])

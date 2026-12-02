"""Regenerate the browser preview frames with a C++ compiler and Pillow."""

from pathlib import Path
import subprocess
import tempfile

from PIL import Image


PROJECT = Path(__file__).resolve().parents[1]
OUT = PROJECT / "preview" / "screens"
OUT.mkdir(exist_ok=True)

with tempfile.TemporaryDirectory() as temp_dir:
    scratch = Path(temp_dir)
    renderer = scratch / "preview"
    subprocess.run(
        [
            "c++", "-std=c++17", "-Wall", "-Wextra", "-pedantic", "-O2",
            "-Isrc", "scripts/preview.cpp", "src/dashboard.cpp", "-o", str(renderer),
        ],
        cwd=PROJECT,
        check=True,
    )
    subprocess.run([renderer, scratch], check=True)
    for frame in sorted(scratch.glob("*.ppm")):
        with Image.open(frame) as image:
            image.save(OUT / (frame.stem + ".png"), optimize=True)

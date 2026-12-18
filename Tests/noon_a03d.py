"""Check the native settings screenshots with Pillow, without editing the PNGs.

python -B Tests/noon_a03d.py Saved/Perf/Precision720 Saved/Perf/PrecisionWide
"""
import argparse
from pathlib import Path
from PIL import Image


def check(path, values):
    with Image.open(path) as shot:
        w, h = shot.size
        s = min(w / 1440, h / 810)
        left, top = (w - s * 1440) / 2, (h - s * 810) / 2
        pixels = shot.load()

        def bright(x0, y0, x1, y1):
            for y in range(round(top + y0 * s), round(top + y1 * s)):
                for x in range(round(left + x0 * s), round(left + x1 * s)):
                    r, g, b = pixels[x, y][:3]
                    if r >= 158 and g >= 120 and b >= 60:
                        yield x, y

        def require(test, description):
            if not test:
                raise ValueError(f"{path.name} at {w}x{h}: {description}")

        for row, fraction in values.items():
            y = 282 + row * 54
            # Sample the handle, skipping the horizontal rule through its centre.
            marks = list(bright(312, y - 8, 556, y - 3))
            require(len(marks) >= 4 * s * s, f"missing knob on row {row}")
            x = (sum(m[0] for m in marks) / len(marks) - left) / s
            require(abs(x - (321 + 226 * fraction)) < 3, f"wrong knob on row {row}")
            require(any(bright(574, y - 12, 650, y + 12)), f"missing numeric readout on row {row}")
        require(any(bright(149, 700, 363, 724)), "missing back action")
        require(any(bright(460, 700, 657, 724)), "missing reset action")
        require(not any(bright(369, 694, 410, 732)), "footer actions overlap")
        require(not any(bright(452, 725, 658, 739)), "old footer text below reset")
        print(path.name, w, h, "handles, readouts and footer OK")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folders", nargs="+", type=Path)
    for folder in parser.parse_args().folders:
        check(folder / "CP02Mouse.png", {0: 236 / 999, 1: 608 / 999, 3: 1})
        check(folder / "CP02Audio.png", {0: .36, 1: .67, 2: 1, 3: 1})

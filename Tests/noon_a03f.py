"""Verify full-width battle rendering and compare reference points across sizes.
The saved game captures are read only. Pillow is needed for pixel access.
"""
from pathlib import Path
import argparse
from PIL import Image
from noon_a03e import front


def check(folder):
    item = front(folder / "Run.log")
    with Image.open(folder / "CP02Fight.png") as shot:
        w, h = shot.size
        if (w, h) != (item["width"], item["height"]):
            raise ValueError("screenshot and projection size differ")
        for x in (5, w - 6):
            visible = sum(max(shot.getpixel((x, y))[:3]) > 22 for y in range(h))
            if visible < .62 * h:
                raise ValueError(f"{folder} pillarbox at {x}")
    if not (.80 < item["stance"][1] < .975):
        raise ValueError("insufficient space below player feet")
    if abs(item["offset"][0]) + abs(item["offset"][1]) > .001:
        raise ValueError("shoulder correction applied twice")
    return item


def compare(paths):
    results = [check(p) for p in paths]
    a = results[0]
    for b in results[1:]:
        for name in ("hero", "stance", "rival", "feet"):
            # An extra-wide window should reveal more scenery, not enlarge the
            # fighters or clip their feet. Compare in units of screen height.
            ax = (a[name][0] - .5) * a["width"] / a["height"]
            bx = (b[name][0] - .5) * b["width"] / b["height"]
            if abs(ax - bx) > .02 or abs(a[name][1] - b[name][1]) > .02:
                raise ValueError(f"subject drift at {name}")
    print("Full-width battle composition OK", len(results))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folders", nargs="+", type=Path)
    compare(parser.parse_args().folders)

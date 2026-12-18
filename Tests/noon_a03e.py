"""Check a native -ArenaPauseTest development run and, optionally, a view replay."""
from pathlib import Path
import argparse
import math


def rows(path):
    seen = set()
    for line in path.read_text(encoding="utf-8-sig", errors="replace").splitlines():
        _, marker, text = line.partition("ARENA_COMPOSITION ")
        if not marker:
            continue
        item = {}
        for token in text.split():
            key, value = token.split("=")
            numbers = tuple(map(float, value.split(",")))
            if key in item or not all(map(math.isfinite, numbers)):
                raise ValueError("bad field: " + token)
            item[key] = numbers if len(numbers) > 1 else numbers[0]
        if item["frame"] in seen:
            raise ValueError("duplicate tick")
        seen.add(item["frame"])
        yield item


def front(path):
    shot, = rows(path)
    if shot["frame"] != 55 or shot["first"] or shot["side"] != 1:
        raise ValueError("not the third-person opening")
    hx, hy = shot["hero"]
    rx, ry = shot["rival"]
    fx, fy = shot["feet"]
    print(path.parent.name, int(shot["width"]), int(shot["height"]), "player", hx, hy, "rival", rx, ry, "feet", fx, fy)
    if not (.18 <= hx <= .43 and .21 <= hy <= .66 and .40 <= rx <= .66 and .19 <= ry <= .54):
        raise ValueError("heads outside composition")
    if not (rx - hx > .075 and .46 <= fy <= .94 and .36 <= fx <= .68):
        raise ValueError("opponent approach or stance obscured")
    return shot


def controls(path):
    frames = {x["frame"]: x for x in rows(path)}
    if set(frames) != {45, 53, 69, 88, 178, 198, 220}:
        raise ValueError("missing camera change")
    if not frames[88]["first"] or frames[178]["side"] != -1 or frames[220]["side"] != 1:
        raise ValueError("V cycle lost")
    for index in (45, 53, 69):
        if frames[index]["first"] or frames[index]["side"] != 1:
            raise ValueError("wrong shoulder while guarding")
    print(path.name, "shoulder, guard, first person, wide, restore OK")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("logs", nargs="+", type=Path)
    parser.add_argument("--view", type=Path)
    args = parser.parse_args()
    checked = [front(path) for path in args.logs]
    if args.view:
        controls(args.view)

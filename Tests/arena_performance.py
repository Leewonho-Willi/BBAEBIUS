"""Validate or collect CP02 measurements using only the standard library.

python -B Tests/arena_performance.py --windows C:/Games/BBAEBIUS --repeat 3
python -B Tests/arena_performance.py --read result.txt --dlss --target 100 --gpu 4060
A missing GPU requirement is never inferred from a similar machine.
"""
import argparse
import math
import os
from pathlib import Path
import shlex
import statistics
import subprocess
import sys
import tempfile
import unittest


def read_result(text, dlss=None, gpu="", width=1920, height=1080):
    tokens = shlex.split(text)
    if not tokens or tokens[0] != "ARENA_PERF":
        raise ValueError("Missing benchmark result")
    values = {}
    for token in tokens[1:]:
        key, match, value = token.partition("=")
        if not match or not key or key in values:
            raise ValueError("Bad metric " + token)
        values[key] = value
    for key in ("frames", "width", "height", "contacts", "resets", "wind", "dlss", "over50"):
        values[key] = int(values[key])
    for key in ("fps", "low1", "elapsed_ms", "p50_ms", "p95_ms", "p99_ms", "worst_ms", "pct"):
        values[key] = float(values[key])
        if not math.isfinite(values[key]) or values[key] <= 0:
            raise ValueError("Invalid " + key)
    if (values["frames"], values["width"], values["height"]) != (720, width, height):
        raise ValueError("Unexpected sample count or viewport")
    if abs(values["fps"] - 1000 * values["frames"] / values["elapsed_ms"]) > .011:
        raise ValueError("FPS must match measured wall time")
    if not (values["low1"] <= values["fps"] and
            values["p50_ms"] <= values["p95_ms"] <= values["p99_ms"] <= values["worst_ms"]):
        raise ValueError("Inconsistent frame distribution")
    if not (0 <= values["over50"] <= values["frames"] and values["pct"] <= 100.01):
        raise ValueError("Out of range")
    if values["wind"] != 1:
        raise ValueError("The cooked banner material is missing")
    if values["contacts"] <= 0 or values["resets"] < 0:
        raise ValueError("No combat in measured interval")
    if values["dlss"] not in (0, 1):
        raise ValueError("Invalid upscaler state")
    if dlss is not None and bool(values["dlss"]) != dlss:
        raise ValueError("Requested DLSS state differs from reported state")
    method = values["method"]
    if values["dlss"]:
        if method not in ("DLSS Quality", "DLSS Balanced", "DLAA"):
            raise ValueError("Unexpected NVIDIA mode")
        if (method == "DLAA") != (values["pct"] >= 99.99):
            raise ValueError("DLSS Super Resolution must render fewer pixels")
    elif method != "TSR":
        raise ValueError("Expected TSR fallback")
    if not values["gpu"] or gpu.casefold() not in values["gpu"].casefold():
        raise ValueError("Required GPU not present in report")
    return values


def capture(windows, profile, number, output, window):
    app = windows / "BBAEBIUS.exe"
    game = windows / "BBAEBIUS"
    if not app.is_file() or not (game / "Content/Paks").is_dir():
        raise ValueError("Choose the folder containing the packaged BBAEBIUS.exe")
    shipping = (game / "Binaries/Win64/BBAEBIUS-Win64-Shipping.exe").is_file()
    saved = Path(os.environ["LOCALAPPDATA"]) / "BBAEBIUS/Saved" if shipping else game / "Saved"
    report = saved / "ArenaBenchmark.txt"
    stamp = report.stat().st_mtime_ns if report.is_file() else 0
    cmd = [str(app), "-ArenaBenchmark", "-NoSteam", "-NoSplash", "-NoVSync", "-windowed",
           "-ForceRes", "-ResX=1920", "-ResY=1080", "-NoCrashDialog", "-NoCrashReportClient",
           "-unattended", "-Arena" + profile]
    if not window:
        cmd.extend(["-RenderOffscreen", "-nosound"])
    subprocess.run(cmd, cwd=windows, check=True, timeout=360,
                   creationflags=0 if window else getattr(subprocess, "CREATE_NO_WINDOW", 0))
    if not report.is_file() or report.stat().st_mtime_ns <= stamp:
        raise ValueError("The run did not produce a fresh report")
    text = report.read_text(encoding="utf-8-sig")
    target = output / (profile + "-" + str(number) + ".txt")
    with target.open("x", encoding="utf-8") as stream:
        stream.write(text)
    print(target, text.strip(), flush=True)
    return text


class ReportTests(unittest.TestCase):
    sample = ('ARENA_PERF frames=720 width=1920 height=1080 elapsed_ms=7200 fps=100 low1=75 '
              'p50_ms=9 p95_ms=11 p99_ms=12 worst_ms=14 over50=0 contacts=4 resets=0 '
              'wind=1 dlss=1 pct=66.67 method="DLSS Quality" gpu="Example RTX 4060"')

    def test_timing(self):
        self.assertEqual(read_result(self.sample, True, "4060")["fps"], 100)
        for before, after in (("7200", "6200"), ("720 ", "71 "), ("pct=66.67", "pct=100"),
                              ("1920", "1280"), ("low1=75", "low1=inf"), ("contacts=4", "contacts=0"),
                              ("wind=1", "wind=0"), ("p99_ms=12", "p99_ms=50")):
            with self.subTest(before=before), self.assertRaises(ValueError):
                read_result(self.sample.replace(before, after))

    def test_modes(self):
        with self.assertRaises(ValueError):
            read_result(self.sample, False)
        with self.assertRaises(ValueError):
            read_result(self.sample, True, "4070")
        with self.assertRaises(ValueError):
            read_result(self.sample + " fps=99")
        fallback = self.sample.replace("dlss=1", "dlss=0").replace("DLSS Quality", "TSR")
        self.assertEqual(read_result(fallback, False)["method"], "TSR")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    action = parser.add_mutually_exclusive_group()
    action.add_argument("--windows", type=Path)
    action.add_argument("--read", type=Path, nargs="+")
    parser.add_argument("--profile", choices=("Balanced", "Fast", "High", "Max", "Native", "NoDLSS",
                                              "TSR", "DLSSQuality", "DLSSBalanced"), default="Balanced")
    parser.add_argument("--repeat", type=int, choices=range(1, 11), default=1)
    parser.add_argument("--window", action="store_true", help="Use the normal window and sound")
    parser.add_argument("--gpu", default="")
    parser.add_argument("--target", type=float)
    parser.add_argument("--dlss", action=argparse.BooleanOptionalAction, default=None)
    args = parser.parse_args()
    if not args.windows and not args.read:
        unittest.main(argv=[sys.argv[0]])
        return
    if args.target is not None and (not math.isfinite(args.target) or args.target <= 0):
        parser.error("--target must be a positive frame rate")
    if args.windows:
        output = Path(tempfile.mkdtemp(prefix="CP02-"))
        results = [capture(args.windows.resolve(), args.profile, i + 1, output, args.window)
                   for i in range(args.repeat)]
    else:
        results = [path.read_text(encoding="utf-8-sig") for path in args.read]
    rows = [read_result(text, args.dlss, args.gpu) for text in results]
    if len({(r["gpu"], r["method"], r["pct"]) for r in rows}) != 1:
        raise ValueError("Compare one GPU and reconstruction mode at a time")
    fps = statistics.median(r["fps"] for r in rows)
    low = statistics.median(r["low1"] for r in rows)
    print(f'{rows[0]["gpu"]}, {rows[0]["method"]} {rows[0]["pct"]:.1f}%, '
          f'{len(rows)} run(s), median {fps:.2f} fps, median 1% low {low:.2f} fps')
    if args.target is not None and fps < args.target:
        sys.exit("Frame rate target missed")


if __name__ == "__main__":
    main()

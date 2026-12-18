"""Run the native pause flow or validate a local evidence directory.
python -B Tests/pause_menu.py --windows D:/CP02/BBAEBIUS
python -B Tests/pause_menu.py --evidence Saved/Perf/Pause720 --tsr --width 1280 --height 720
No screenshots or save data are sent anywhere.
"""
import argparse
from hashlib import sha256
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest

SHOTS = ("Fight", "Pause", "Settings", "Mouse", "Audio", "Guide", "Confirm", "Court")
REPORT = "ArenaPauseTest.txt"


def parse(text, width, height, tsr):
    parts = text.strip().split()
    if not parts or parts[0] != "ARENA_PAUSE":
        raise ValueError("Expected ARENA_PAUSE")
    result = dict(pair.split("=", 1) for pair in parts[1:])
    if len(result) != len(parts) - 1:
        raise ValueError("Duplicate fields")
    if int(result["checks"]) < 39 or int(result["failures"]) != 0 or result["failed"] != "none":
        raise ValueError("Replay failed: " + text.strip())
    if int(result["frames"]) != 446 or (int(result["width"]), int(result["height"])) != (width, height):
        raise ValueError("Wrong replay or viewport")
    if result["dlss"] not in ("0", "1") or tsr and result["dlss"] != "0":
        raise ValueError("Incorrect upscaler")
    return result


def verify(folder, width, height, tsr):
    text = (folder / REPORT).read_text(encoding="utf-8-sig")
    parse(text, width, height, tsr)
    images = set()
    for shot in SHOTS:
        path = folder / ("CP02" + shot + ".png")
        data = path.read_bytes()
        if (data[:8] != b"\x89PNG\r\n\x1a\n" or data[12:16] != b"IHDR" or
                struct.unpack(">II", data[16:24]) != (width, height) or data[-8:-4] != b"IEND"):
            raise ValueError("Invalid image " + str(path))
        images.add(sha256(data).digest())
    if len(images) != len(SHOTS):
        raise ValueError("Repeated screenshot")
    print(text.strip(), "Distinct PNGs:", len(images), folder)


def run(windows, width, height, tsr):
    if sys.platform != "win32":
        raise RuntimeError("This replay needs the Win64 build")
    dev = (windows / "BBAEBIUS/Binaries/Win64/BBAEBIUS.exe").is_file()
    saved = (windows if dev else Path(os.environ["LOCALAPPDATA"])) / "BBAEBIUS/Saved"
    paths = [saved / REPORT] + [saved / ("CP02" + name + ".png") for name in SHOTS]
    stamps = {p: p.stat().st_mtime_ns if p.is_file() else -1 for p in paths}
    evidence = Path(tempfile.mkdtemp(prefix="BBAEBIUS-Pause-"))
    flags = ["-ArenaPauseTest", "-RenderOffscreen", "-NoSteam", "-NoSplash", "-NoSound", "-unattended",
             "-NoCrashDialog", "-NoCrashReportClient", "-windowed", "-ForceRes", "-NoVSync",
             f"-ResX={width}", f"-ResY={height}", "-abslog=" + str(evidence / "Run.log")]
    if tsr:
        flags.append("-ArenaNoDLSS")
    print("Evidence:", evidence, flush=True)
    child = subprocess.run([str(windows / "BBAEBIUS.exe"), *flags], cwd=windows,
                           creationflags=subprocess.CREATE_NO_WINDOW, timeout=360, check=False)
    for p, stamp in stamps.items():
        if not p.is_file() or p.stat().st_mtime_ns <= stamp:
            raise ValueError("Missing fresh file: " + str(p))
        shutil.copyfile(p, evidence / p.name)
    verify(evidence, width, height, tsr)
    child.check_returncode()


class PauseChecks(unittest.TestCase):
    sample = "ARENA_PAUSE checks=39 failures=0 frames=446 width=1280 height=720 dlss=0 failed=none"

    def test_replay_gate(self):
        self.assertEqual(parse(self.sample, 1280, 720, True)["checks"], "39")
        for bad in ("dlss=1", "checks=38", "width=640", "failures=2", "frames=20", "failed=none_74"):
            key = bad.partition("=")[0]
            text = " ".join(bad if item.startswith(key + "=") else item for item in self.sample.split())
            with self.subTest(bad=bad), self.assertRaises(ValueError):
                parse(text, 1280, 720, True)
        with self.assertRaises(ValueError):
            parse(self.sample + " dlss=0", 1280, 720, True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    group = parser.add_mutually_exclusive_group()
    group.add_argument("--windows", type=Path)
    group.add_argument("--evidence", type=Path)
    parser.add_argument("--width", type=int, default=1920)
    parser.add_argument("--height", type=int, default=1080)
    parser.add_argument("--tsr", action="store_true")
    args = parser.parse_args()
    if args.windows:
        run(args.windows.resolve(), args.width, args.height, args.tsr)
    elif args.evidence:
        verify(args.evidence, args.width, args.height, args.tsr)
    else:
        unittest.main(argv=[sys.argv[0]])

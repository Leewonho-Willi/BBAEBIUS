"""Check fresh Development -ArenaNoonCheck results. No game data is embedded."""
import argparse
import hashlib
from pathlib import Path
import re
import struct

MARKS = (
    r'CP03_BOSS active=1 clock=0\.0+\b',
    r'CP03_SHOP room=1 catalog=1 lodging=1\b',
    r'CP03_DEFEAT film=1 won=0 line=1 tracked=1\b',
    r'CP03_END film=1 won=1 actor=1\b',
    r'CP03_EXIT film=0 closed=1 phase=3\b',
)
SHOTS = ("Boss", "Goods", "Bed", "Defeat", "Ending", "Supper", "Plea")


def verify(folder):
    log = (folder / "Run.log").read_text(encoding="utf-8-sig", errors="replace")
    if re.search("Fatal error:|: Error:|Ensure condition failed:|Default Material will be used", log):
        raise ValueError("Unreal error or invalid material in Run.log")
    pos = -1
    for marker in MARKS:
        matches = list(re.finditer(marker, log))
        if len(matches) != 1 or matches[0].start() <= pos:
            raise ValueError(f"Missing, repeated or out of order: {marker}")
        pos = matches[0].end()
    hashes, sizes = set(), set()
    for scene in SHOTS:
        data = (folder / f"CP02{scene}.png").read_bytes()
        if len(data) < 8192 or not data.startswith(b"\x89PNG\r\n\x1a\n") or data[-8:-4] != b"IEND":
            raise ValueError(f"Missing or invalid shot: {scene}")
        hashes.add(hashlib.sha256(data).hexdigest())
        sizes.add(struct.unpack(">II", data[16:24]))
    if len(hashes) != len(SHOTS) or len(sizes) != 1:
        raise ValueError("Repeated capture or unexpected change of viewport")
    print(f"CP03 verified {len(MARKS)} transitions and {len(hashes)} distinct captures at {sizes.pop()}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("folder", type=Path)
    verify(parser.parse_args().folder)

"""Verify one clean, pinned BBAEBIUS checkout, then build or run it locally.

Never switches branches, resets work, copies credentials or uploads reports.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True
import Studio

ROOT = Path(__file__).resolve().parents[1]
PROFILE = ROOT / "Docs/Integration.json"
SAVED = ROOT / "Saved/Integration"
ENGINE = Path("C:/Program Files/Epic Games/UE_5.9/Engine")
MOVIE = "Content/Movies/BbaebiusPrologue.mp4"
FOLEY = "Source/Studio/Foley/Close.fol"
BINARY = "BBAEBIUS/Binaries/Win64/BBAEBIUS.exe"
SOUND = "BBAEBIUS/Binaries/Win64/Close.fol"


def git(*args):
    return subprocess.check_output(["git", *args], cwd=ROOT, text=True, encoding="utf-8").strip()


def check_revision(revision, wanted):
    if wanted and (not re.fullmatch("[a-f0-9]{12,64}", wanted) or not revision.startswith(wanted)):
        raise ValueError(f"Expected {wanted}, found {revision}. Keep this checkout and use a new folder.")


def check_engine(engine, expected):
    version = json.loads((engine / "Build/Build.version").read_text(encoding="utf-8-sig"))
    actual = f"{version['MajorVersion']}.{version['MinorVersion']}"
    if actual != expected:
        raise ValueError(f"This build uses UE {expected}, found UE {actual}")
    return f"{actual}.{version['PatchVersion']}-{version['Changelist']}"


def existing(root, entries):
    missing = []
    for name, entry in entries.items():
        file = root / name
        if file.resolve() != file or not file.is_relative_to(root):
            raise ValueError("Invalid target " + name)
        if not file.exists():
            missing.append(name)
        elif (not file.is_file() or file.stat().st_size != entry["size"]
              or Studio.digest(file) != entry["sha256"]):
            raise ValueError("Preserving modified asset " + name + ". Use a separate checkout.")
    return missing


def manifest(source, expected):
    raw = source.read_bytes().replace(b"\r\n", b"\n")
    if hashlib.sha256(raw).hexdigest() != expected:
        raise ValueError("Wrong Studio manifest " + source.name)
    return json.loads(raw)["files"]


def studio(profile, cache, verify):
    # Repeated checks read the saved, hash-pinned manifests and stay offline.
    if Studio.INDEX != profile["studio"]:
        raise ValueError("Studio installer and integration profile do not agree.")
    packages = {}
    with tempfile.TemporaryDirectory(prefix="arena-studio-") as folder:
        work = Path(folder)
        pending = {}
        for name, expected in profile["studio"].items():
            lock = SAVED / (name + ".json")
            if lock.is_file():
                entries = manifest(lock, expected)
                if not existing(ROOT, entries):
                    packages[name] = len(entries)
                    continue
            if cache:
                source = cache / name
            elif verify:
                raise ValueError("Missing local Studio index or asset. Run JoinArena.py once without --verify.")
            else:
                source = work / name
                subprocess.run(["git", "-c", "core.autocrlf=false", "clone", "--depth", "1",
                                "--single-branch", "--branch", "codex/studio-" + name,
                                Studio.URL, str(source)], check=True)
            entries = manifest(source / "Studio.json", expected)
            missing = existing(ROOT, entries)
            if verify and missing:
                raise ValueError(f"{name} missing {len(missing)} assets, first is {missing[0]}")
            if missing:
                files = Studio.verified(source, name, work)
                pending.update({path: files[path] for path in missing})
            if not verify and not lock.exists():
                shutil.copyfile(source / "Studio.json", lock)
            packages[name] = len(entries)
        if pending:
            Studio.install(pending, ROOT)
    return packages


def media(profile, verify):
    for name, expected in profile["media"].items():
        path = ROOT / name
        if path.resolve() != path or not path.is_relative_to(ROOT):
            raise ValueError("Refusing redirected media " + name)
        if path.is_file() and path.stat().st_size < 1024:
            pointer = path.read_bytes().replace(b"\r\n", b"\n")
            oid = b"oid sha256:" + expected.encode("ascii")
            if verify or oid not in pointer.splitlines() or pointer != subprocess.check_output(
                    ["git", "show", "HEAD:" + name], cwd=ROOT):
                raise ValueError("Missing media or changed LFS pointer " + name)
            git("lfs", "install", "--local")
            git("lfs", "pull", "--include=" + name, "origin")
        if not path.is_file() or Studio.digest(path) != expected:
            raise ValueError("Missing or modified media " + name)


def package_files(windows, profile):
    """Hash the game and its cooked data together. Keep local QA captures out."""
    folders = windows / "BBAEBIUS/Content/Paks"
    names = ["BBAEBIUS.exe", BINARY, SOUND, "BBAEBIUS/" + MOVIE]
    for ext in ("pak", "ucas", "utoc"):
        matches = sorted(folders.rglob("*." + ext))
        if not matches:
            raise ValueError("Missing cooked content ." + ext)
        names.extend(p.relative_to(windows).as_posix() for p in matches)
    result = {}
    for name in names:
        path = windows / name
        if path.resolve() != path or not path.is_file() or not path.stat().st_size:
            raise ValueError("Invalid package file " + name)
        result[name] = Studio.digest(path)
    for name, src in ((SOUND, FOLEY), ("BBAEBIUS/" + MOVIE, MOVIE)):
        if result[name] != profile["media"][src]:
            raise ValueError("Staged media does not match " + src)
    return result


def check_modules(profile):
    for key, data in profile["modules"].items():
        for name in (f"Source/BBAEBIUS/{data['module']}.h", f"Tests/{data['test']}.cpp",
                     f"Docs/Jobs/{data['module']}.md"):
            if not (ROOT / name).is_file():
                raise ValueError(f"{key} missing {name}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--revision", help="Expected integration commit (12 or more hex digits)")
    parser.add_argument("--cache", type=Path, help="Folder with existing fbx and ue59 Studio clones")
    parser.add_argument("--engine", type=Path, default=ENGINE, help="UE 5.9 Engine directory")
    parser.add_argument("--verify", action="store_true", help="Offline inspection only, with no asset writes")
    parser.add_argument("--build", action="store_true", help="Build the Windows Development package")
    parser.add_argument("--play", action="store_true", help="Launch this exact Windows build")
    parser.add_argument("--smoke", action="store_true", help="Run the native entry and controls check")
    args = parser.parse_args()
    if args.verify and (args.build or args.play or args.smoke):
        parser.error("--verify is a read-only check")
    profile = json.loads(PROFILE.read_text(encoding="utf-8"))
    project = json.loads((ROOT / "BBAEBIUS.uproject").read_text(encoding="utf-8-sig"))
    if project["EngineAssociation"] != profile["engine"]:
        raise ValueError("Project and integration profile use different engines.")
    revision = git("rev-parse", "HEAD")
    check_revision(revision, args.revision)
    check_modules(profile)
    media(profile, args.verify)
    changes = git("status", "--porcelain", "--untracked-files=normal")
    if changes:
        raise ValueError("Keep this working copy intact. Use a new clean checkout for comparison.")
    engine = args.engine.resolve()
    have_engine = (engine / "Build/Build.version").is_file()
    release = check_engine(engine, profile["engine"]) if have_engine else "unavailable"
    if args.build and (os.name != "nt" or not have_engine):
        raise ValueError("Select an installed Windows UE 5.9 Engine folder with --engine.")
    if not args.verify:
        SAVED.mkdir(parents=True, exist_ok=True)
    counts = studio(profile, args.cache.resolve() if args.cache else None, args.verify)
    report = {"revision": revision, "engine": release, "modules": len(profile["modules"]),
              "studio": counts, "media": profile["media"]}
    summary = (f"ARENA_TEAM {revision[:12]} UE={release} modules={report['modules']} "
               f"ue59={counts['ue59']} fbx={counts['fbx']} movie=ok foley=ok")
    print(summary, flush=True)
    if args.verify:
        return
    windows = SAVED / revision[:12] / "Windows"
    app = windows / "BBAEBIUS.exe"
    receipt = windows / "ArenaBuild.json"
    if args.build:
        shell = shutil.which("pwsh") or shutil.which("powershell")
        if not shell:
            raise ValueError("PowerShell is needed for a Windows package.")
        if receipt.exists():
            receipt.unlink()
        subprocess.run([shell, "-NoProfile", "-NonInteractive", "-File", str(ROOT / "Scripts/Package.ps1"),
                        "-EngineRoot", str(engine), "-Destination", str(windows.parent),
                        "-Configuration", "Development", "-Python", sys.executable],
                       cwd=ROOT, check=True)
        if not app.is_file() or git("rev-parse", "HEAD") != revision or git("status", "--porcelain"):
            raise ValueError("Incomplete package or checkout changed while building.")
        files = package_files(windows, profile)
        receipt.write_text(json.dumps(dict(report, files=files), indent=2)+"\n", encoding="utf-8")
    if args.smoke or args.play:
        if not receipt.is_file():
            raise ValueError("This checkout has no verified binary for this commit. Add --build.")
        built = json.loads(receipt.read_text(encoding="utf-8"))
        binary = windows / BINARY
        if built["revision"] != revision or package_files(windows, profile) != built.get("files"):
            raise ValueError("Stale Windows build. Add --build.")
        if args.smoke:
            log = SAVED / "TeamSmoke.log"
            if log.exists():
                log.unlink()
            subprocess.run([str(binary), "-ArenaTeamTest", "-RenderOffscreen", "-nosound", "-unattended",
                            "-NoSteam", "-CoreLimit=8", "-NoCrashDialog", "-ResX=1600", "-ResY=900", "-NoSplash", "-abslog=" + str(log)],
                           cwd=binary.parent, check=True, timeout=1200, creationflags=subprocess.CREATE_NO_WINDOW)
            data = log.read_text(encoding="utf-8-sig", errors="replace")
            if "ARENA_TEAM_END failures=0" not in data or re.search(r": Error:|Ensure condition failed|Fatal error", data):
                raise ValueError("The native acceptance test failed. Inspect Saved/Integration/TeamSmoke.log.")
            report["smoke"] = "pass"
            summary += " entry=pass"
        if args.play:
            subprocess.Popen([str(app)], cwd=windows)
    (SAVED / "Report.json").write_text(json.dumps(report, indent=2)+"\n", encoding="utf-8")
    print(summary)


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, KeyError, subprocess.SubprocessError) as exc:
        sys.exit(str(exc))

"""Validate and stage a confirmed Studio update before handing off to the helper."""

import os
from pathlib import Path, PureWindowsPath
import shutil
import stat
import subprocess
import sys
import tempfile
import time
import zipfile

import firmware_update as releases
from studio_updater import BUNDLE, EXE, HELPER
from studio_version import STUDIO_VERSION


def unpack(archive, stage):
    total = 0
    with zipfile.ZipFile(archive) as bundle:
        if len(bundle.infolist()) > 20000:
            raise ValueError("Update package contains too many files")
        for entry in bundle.infolist():
            parts = entry.filename.replace("\\", "/").rstrip("/").split("/")
            total += entry.file_size
            if (parts[0] != BUNDLE or (len(parts) > 1 and parts[1] not in (EXE, "_internal"))
                    or any(not s or s.endswith((" ", ".")) or ":" in s or PureWindowsPath(s).is_reserved()
                           for s in parts)
                    or stat.S_ISLNK(entry.external_attr >> 16) or total > 768 * 1024 * 1024):
                raise ValueError("Update package contains an invalid path or exceeds size limit")
            target = stage.joinpath(*parts)
            if entry.is_dir() or entry.filename.endswith("\\"):
                target.mkdir(parents=True, exist_ok=True)
            else:
                target.parent.mkdir(parents=True, exist_ok=True)
                with bundle.open(entry) as src, target.open("xb") as out:
                    shutil.copyfileobj(src, out)
    root = stage / BUNDLE
    for name in (EXE, "_internal/ui/index.html", "_internal/" + HELPER):
        if not (root / name).is_file():
            raise ValueError("Update package is missing required files")
    return root


def prepare(expected, report, helper_dir):
    root = Path(sys.executable).resolve().parent
    if (not getattr(sys, "frozen", False) or sys.platform != "win32"
            or {p.name for p in root.iterdir()} != {EXE, "_internal"}):
        raise ValueError("Please update inside a standalone Studio portable folder after removing extra files.")
    result = releases.release_status(channel="studio", live=True)
    info = result.get("release")
    if (not result["ok"] or not info or (info["version"], info["sha256"]) != expected
            or not releases.is_newer(info["version"], STUDIO_VERSION)):
        raise ValueError("Could not verify the confirmed version. Please check for updates again.")
    stage = Path(tempfile.mkdtemp(prefix=".studio-update-", dir=root.parent))
    helper = None
    try:
        archive = releases.download_studio(info, stage, lambda n, t: report(f"Downloading client {n * 100 // t}%"))
        report("Verified. Extracting and running self-check…")
        new = unpack(archive, stage)
        archive.unlink()
        env = dict(os.environ, PYINSTALLER_RESET_ENVIRONMENT="1")
        subprocess.run([str(new / EXE), "--headless-check"], cwd=new, check=True,
                       timeout=60, env=dict(env, PASSPORT_CHECK_VERSION=info["version"]))
        helper_dir.mkdir(parents=True, exist_ok=True)
        path = helper_dir / HELPER
        shutil.copyfile(root / "_internal" / HELPER, path)
        helper = subprocess.Popen([str(path), str(os.getpid()), str(root), str(stage), info["version"]],
                                  cwd=helper_dir, env=env)
        for _ in range(150):
            if helper.poll() is not None:
                break
            if (stage / "waiting").exists():
                return
            time.sleep(.1)
        raise ValueError("Update helper failed to start. Please try again later.")
    except Exception:
        if helper is not None and helper.poll() is None:
            helper.terminate()
        shutil.rmtree(stage, ignore_errors=True)
        raise

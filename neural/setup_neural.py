"""Install an isolated CMX CUDA Worker without modifying the active installation."""
import argparse
import csv
import io
import json
import os
import shutil
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

VERSION = "0.9.4b"
FILES = ("bridge_worker.py", "worker.py", "register_neural_worker.py", "diagnose.py")
def run(args, **kwargs):
    subprocess.run([str(a) for a in args], check=True, **kwargs)

def ensure_player_closed():
    result = subprocess.run(["tasklist.exe", "/FI", "IMAGENAME eq foobar2000.exe", "/FO", "CSV", "/NH"],
                            check=True, capture_output=True, text=True, errors="replace")
    if any(row and row[0].lower() == "foobar2000.exe" for row in csv.reader(io.StringIO(result.stdout))):
        raise RuntimeError("Close foobar2000 before installing or switching the Neural Worker.")

def read_registration(path):
    try:
        return path.read_bytes()
    except FileNotFoundError:
        return None

def atomic_write(path, content):
    with tempfile.NamedTemporaryFile(dir=path.parent, prefix=path.name+".", delete=False) as f:
        temporary = Path(f.name)
        f.write(content)
        f.flush()
        os.fsync(f.fileno())
    try:
        os.replace(temporary, path)
    finally:
        temporary.unlink(missing_ok=True)

def register(config, root, previous):
    path = config / "worker_path.txt"
    if read_registration(path) != previous:
        raise RuntimeError("Registration changed during installation. No switch performed.")
    if previous is not None:
        atomic_write(config / "worker_path.previous.txt", previous)
    atomic_write(path, (str(root.resolve())+"\n").encode("utf-8"))

def install(source, config):
    ensure_player_closed()
    config.mkdir(parents=True, exist_ok=True)
    previous = read_registration(config / "worker_path.txt")
    if previous is not None:
        print("Current Worker:", previous.decode("utf-8", errors="replace").strip())
        print("It will be kept intact. Only the registration will change after successful tests.")
    print("Downloads include PyTorch CUDA and both Demucs models; several GB of disk space may be needed.")
    if input("Proceed with a new side-by-side installation? [y/N] ").strip().lower() not in ("y", "yes"):
        return
    if shutil.disk_usage(config).free < 12 * 1024**3:
        raise RuntimeError("At least 12 GiB of free disk space is required for this installer.")
    installs = config / "installations"
    installs.mkdir(exist_ok=True)
    # A venv contains absolute paths; never relocate this directory after creation.
    root = Path(tempfile.mkdtemp(prefix="worker-"+VERSION+"-", dir=installs))
    print("New Worker:", root, flush=True)
    try:
        atomic_write(root / "cmx-installation.json", (json.dumps({"product": "CMXNeural", "directory": root.name, "version": VERSION})+"\n").encode("utf-8"))
        for filename in FILES:
            shutil.copy2(source / filename, root / filename)
        run([sys.executable, "-m", "venv", root / ".venv"])
        python = root / ".venv" / "Scripts" / "python.exe"
        pip = [python, "-m", "pip", "--disable-pip-version-check", "--isolated"]
        run(pip+["install", "--index-url", "https://download.pytorch.org/whl/cu124",
                 "torch==2.5.1", "torchaudio==2.5.1"])
        run(pip+["install", "--index-url", "https://pypi.org/simple",
                 "demucs==4.0.1", "numpy==1.26.4", "soundfile",
                 "torch==2.5.1", "torchaudio==2.5.1"])
        run(pip+["check"])
        run([python, root / "diagnose.py", "--report", root / "diagnostic.json"], cwd=root)
        run([python, "-m", "pip", "freeze"], stdout=(root / "installed-packages.txt").open("w", encoding="utf-8"))
        ensure_player_closed()
        register(config, root, previous)
    except BaseException:
        print("Installation failed or cancelled. Previous Worker registration was not replaced by the installer.", file=sys.stderr)
        print("New installation directory retained for diagnosis:", root, file=sys.stderr)
        raise
    print("Neural installation verified and registered:", root)
    print("Start foobar2000, open Engine and refresh Neural availability.")

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--check-python", action="store_true")
    parser.add_argument("--manage", action="store_true")
    args = parser.parse_args()
    if os.name != "nt" or sys.version_info[:2] != (3,11) or struct.calcsize("P") != 8:
        raise SystemExit("Windows Python 3.11 x64 required.")
    if args.check_python:
        return
    config = Path(os.environ["LOCALAPPDATA"]) / "CMXNeural"
    source = Path(__file__).resolve().parent
    if not all((source / f).is_file() for f in FILES):
        raise SystemExit("Installer files missing. Extract the complete Neural Extension ZIP.")
    config.mkdir(parents=True, exist_ok=True)
    lock = config / "install.lock"
    try:
        fd = os.open(lock, os.O_CREAT | os.O_EXCL | os.O_WRONLY)
    except FileExistsError:
        raise SystemExit("Another installation may be running. Remove install.lock only if no installer is active.")
    try:
        os.close(fd)
        if args.manage:
            from manage_neural import manage
            manage(source, config)
        else:
            install(source, config)
    finally:
        lock.unlink(missing_ok=True)

if __name__ == "__main__":
    main()

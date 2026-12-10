"""Manage CMX registrations; never remove external or legacy user-owned directories."""
import json
import os
import re
import shutil
import stat
import subprocess
import sys
from pathlib import Path

from setup_neural import atomic_write, ensure_player_closed, install, read_registration, register, run

ACTIVE = "worker_path.txt"
PREVIOUS = "worker_path.previous.txt"
DISABLED = "worker_path.disabled.txt"
MARKER = "cmx-installation.json"

def registration_root(data):
    if data is None:
        raise ValueError("No Worker is registered in this slot.")
    value = data.decode("utf-8").rstrip("\r\n")
    if not value or any(c in value for c in "\r\n\0"):
        raise ValueError("Invalid Worker registration.")
    path = Path(value)
    if not path.is_absolute():
        raise ValueError("Worker path must be absolute.")
    return path

def valid_worker(root):
    return (root / "bridge_worker.py").is_file() and (root / ".venv" / "Scripts" / "python.exe").is_file()

def reparse(path):
    s = path.lstat()
    return stat.S_ISLNK(s.st_mode) or bool(getattr(s, "st_file_attributes", 0) & 0x400)

def managed_root(config, root):
    """Only installer-created direct children; never follow directory links or junctions."""
    root = Path(os.path.abspath(root))
    config = Path(os.path.abspath(config))
    installs = config / "installations"
    if root.parent != installs or not re.fullmatch(r"worker-0\.9\.4(?:b)?-[a-z0-9_]{8}", root.name):
        return False
    try:
        if not all(p.is_dir() and not reparse(p) for p in (config, installs, root)):
            return False
        if root.resolve().parent != installs.resolve():
            return False
        marker = root / MARKER
        if marker.is_file() and not reparse(marker):
            data = json.loads(marker.read_text(encoding="utf-8"))
            return data.get("product") == "CMXNeural" and data.get("directory") == root.name and data.get("version") == "0.9.4b"
        # 0.9.4 predates the marker. Recognize completed installations only.
        if not root.name.startswith("worker-0.9.4-") or not valid_worker(root):
            return False
        report = root / "diagnostic.json"
        packages = root / "installed-packages.txt"
        if not report.is_file() or not packages.is_file() or reparse(report) or reparse(packages):
            return False
        data = json.loads(report.read_text(encoding="utf-8"))
        models = data.get("models", [])
        return data.get("mock") is False and isinstance(models, list) and {m.get("model") for m in models if isinstance(m, dict)} == {"htdemucs", "htdemucs_6s"}
    except (OSError, ValueError, TypeError, AttributeError):
        return False

def switch(config, slot, expected):
    if slot not in (PREVIOUS, DISABLED):
        raise ValueError("Unsupported registration slot.")
    active = config / ACTIVE
    if read_registration(active) != expected:
        raise RuntimeError("Registration changed. No switch performed.")
    if slot == DISABLED and expected is not None:
        raise RuntimeError("Disable the active Worker before restoring a disabled one.")
    root = registration_root(read_registration(config / slot))
    if not valid_worker(root):
        raise RuntimeError("Saved Worker files are missing. No switch performed.")
    register(config, root, expected)
    return root

def disable(config, expected):
    if expected is None:
        raise RuntimeError("There is no active Worker.")
    active = config / ACTIVE
    if read_registration(active) != expected:
        raise RuntimeError("Registration changed. No switch performed.")
    # One atomic rename removes the active registration and saves it for restoration.
    os.replace(active, config / DISABLED)

def remove_managed(config, expected):
    root = Path(os.path.abspath(registration_root(expected)))
    if not managed_root(config, root):
        raise RuntimeError("Not a recognized managed installation. Use Disable instead; no folder was deleted.")
    if read_registration(config / ACTIVE) != expected:
        raise RuntimeError("Registration changed. No deletion performed.")
    disable(config, expected)
    # Do not follow a changed path; keep the disabled registration if deletion fails.
    if read_registration(config / ACTIVE) is not None or not managed_root(config, root):
        raise RuntimeError("Installation changed after disabling. No folder was deleted.")
    shutil.rmtree(root)
    for slot in (DISABLED, PREVIOUS):
        path = config / slot
        try:
            if registration_root(read_registration(path)).resolve() == root.resolve():
                path.unlink()
        except (ValueError, OSError, UnicodeError):
            pass
    return root

def show_status(config):
    for name, label in ((ACTIVE, "Active"), (PREVIOUS, "Previous"), (DISABLED, "Disabled")):
        try:
            data = read_registration(config / name)
            if data is None:
                print(f"{label}: none")
                continue
            root = registration_root(data)
            print(f"{label}: {root} ({'files detected' if valid_worker(root) else 'files missing'})")
        except (OSError, ValueError, UnicodeError) as exc:
            print(f"{label}: {exc}")

def confirm(prompt, token="y"):
    return input(prompt).strip().lower() == token.lower()

def manage(source, config):
    # Called under setup_neural's per-user lock. All changes require a closed player.
    while True:
        print("\nCMX Neural Extension 0.9.4b — Management")
        show_status(config)
        print("\n1. Install / repair / update (new isolated environment)")
        print("2. Test active Worker")
        print("3. Restore previous Worker")
        print("4. Disable active Worker (keep files)")
        print("5. Reactivate disabled Worker")
        print("6. Uninstall active managed Worker")
        print("0. Exit")
        choice = input("Select: ").strip()
        if choice == "0":
            return
        try:
            if choice not in ("1", "2", "3", "4", "5", "6"):
                continue
            ensure_player_closed()
            current = read_registration(config / ACTIVE)
            if choice == "1":
                install(source, config)
            elif choice == "2":
                root = registration_root(current)
                if not valid_worker(root) or not (root / "diagnose.py").is_file():
                    raise RuntimeError("Diagnostic unavailable. Repair/install the extension first.")
                if confirm("Run real CUDA tests? This may download models. [y/N] "):
                    run([root / ".venv" / "Scripts" / "python.exe", root / "diagnose.py",
                         "--report", root / "diagnostic.json"], cwd=root)
            elif choice in ("3", "5"):
                slot = PREVIOUS if choice == "3" else DISABLED
                root = registration_root(read_registration(config / slot))
                if confirm(f"Register {root}? [y/N] "):
                    ensure_player_closed()
                    print("Registered:", switch(config, slot, current))
            elif choice == "4":
                if current is None:
                    raise RuntimeError("No active Worker.")
                if confirm("Disable active Worker? Files and model cache will be kept. [y/N] "):
                    ensure_player_closed()
                    disable(config, current)
                    print("Worker disabled.")
            else:
                root = registration_root(current)
                if not managed_root(config, root):
                    raise RuntimeError("Not a recognized managed installation. Use Disable; no folder was deleted.")
                print("This will delete the entire managed Worker directory:", root)
                print("Other Workers, foobar2000, Python and shared model caches will be kept.")
                if confirm("Type DELETE to uninstall: ", "DELETE"):
                    ensure_player_closed()
                    print("Removed:", remove_managed(config, current))
        except (OSError, ValueError, RuntimeError, UnicodeError, subprocess.CalledProcessError) as exc:
            print("Operation failed:", exc, file=sys.stderr)

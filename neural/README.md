# Neural Extension 0.9.4b — experimental preview

The main DSP does not require this extension. The current engine uses NVIDIA CUDA, not a CPU or AMD fallback. This installer deliberately retains the previously tested Python 3.11 x64 / PyTorch and TorchAudio 2.5.1 CUDA 12.4 / Demucs 4.0.1 combination. These are compatibility pins, not claims that the packages are the latest or security-current. Review dependency security and model licensing before public distribution.

**Private development only:** PyTorch 2.5.1 is affected by [CVE-2025-32434](https://github.com/pytorch/pytorch/security/advisories/GHSA-53q9-r3pm-6pq6). Do not recommend or distribute this installer publicly. Existing compatible Workers remain usable; the security migration is deferred.

## Install

1. Close foobar2000. Extract the complete Neural Extension archive to a folder.
2. Run `INSTALL.cmd`. It detects Python 3.11 x64; if missing, it offers installation through WinGet (with your consent). You can alternatively install it from python.org. If Windows blocks the downloaded PowerShell script, inspect the source and unblock the trusted archive before extracting; do not change the system-wide execution policy.
3. Confirm the side-by-side installation. Internet access, a compatible NVIDIA driver and at least 12 GiB of free disk space are required. The installer creates a new environment under `%LOCALAPPDATA%\CMXNeural\installations\worker-0.9.4b-...`, installs dependencies, downloads both Demucs models and exercises the actual mapped PCM worker protocol with synthetic six-second audio.
4. Only after both models return finite, correctly aligned output and the original signal reconstructs correctly does the installer register the new Worker for the current user. The previous environment is untouched. Open foobar2000 and refresh the Engine availability indicator.

The test reports GPU, CUDA, VRAM, inference time and reconstruction error in `diagnostic.json` inside the new Worker folder. A successful test is not a guarantee of glitch-free realtime playback. The Engine indicator in v0.9.3b still detects files only.

## Manage, repair, update and uninstall

Close foobar2000 and run `MANAGE.cmd` from the extracted extension package. The menu displays the active, previous and disabled registrations.

- Install / repair / update: creates a fresh, verified environment beside the old one. Does not modify an existing venv.
- Test active Worker: runs its diagnostic script using the registered environment.
- Restore previous: verifies that the previous Worker files still exist and switches the registration. If another Worker was active, the two registrations can be swapped again.
- Disable: moves the active registration to a disabled slot; keeps its files.
- Reactivate: restores a disabled Worker when no other Worker is active.
- Uninstall: explicitly type DELETE to remove the active managed installation. Deletion is limited to recognized installer-created directories directly under `%LOCALAPPDATA%\CMXNeural\installations`; external Workers cannot be removed from this menu. Older 0.9.4 installations must have completed-installation evidence. Links and junctions at the managed directory boundary are refused. If deletion fails, the registration remains disabled and files may be partially removed.

The main DSP, system Python, other Worker environments and shared PyTorch model caches are preserved. The menu does not automatically remove inactive copies; those can be inspected and cleaned manually after verifying they are no longer needed. Keep the extracted extension package for management. `REGISTER.cmd` remains available for legacy development environments. All supported manager/installer changes use the same per-user lock; do not edit registrations or run legacy registration scripts concurrently.

## Tests

`python -m unittest -v test_installer.py test_management.py` from this directory needs NumPy but no Torch or GPU. Tests cover registration safety, rollback, disable/reactivate, managed deletion, external directory protection, and the actual Worker protocol in mock mode. To exercise CUDA on an installed environment, use its Python to run `diagnose.py --report diagnostic.json`. Do not use untrusted model weights or arbitrary dependency indexes.

No Python environment, weights or audio is bundled.

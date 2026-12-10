"""Exercise the actual CMX bridge protocol. --mock needs only NumPy; normal mode needs CUDA."""
import argparse
import json
import mmap
import subprocess
import sys
import tempfile
import time
from pathlib import Path

import numpy as np
from bridge_worker import SIZE, INPUT_BYTES, SOURCES

def wait_file(path, process, deadline):
    while time.monotonic() < deadline:
        error = path.parent / "error.json"
        if error.exists():
            raise RuntimeError(error.read_text(encoding="utf-8"))
        if path.is_file():
            return
        if process.poll() is not None:
            raise RuntimeError(f"Worker exited: {process.returncode}")
        time.sleep(0.05)
    raise TimeoutError(f"Timed out waiting for {path.name}")

def check_model(model, mock=False, timeout=900):
    rate = 44100
    frames = rate * 6
    t = np.arange(frames, dtype=np.float64) / rate
    x = np.stack((0.1*np.sin(2*np.pi*220*t), 0.08*np.sin(2*np.pi*330*t)), axis=1).astype("<f4")
    expected = SOURCES[:6 if model.endswith("6s") else 4] + ["residual"]
    with tempfile.TemporaryDirectory(prefix="cmx-test-") as name:
        root = Path(name)
        pcm = root / "pcm.bin"
        with pcm.open("wb") as f:
            f.truncate(SIZE)
        cmd = [sys.executable, str(Path(__file__).with_name("bridge_worker.py")), str(root),
               "--model", model, "--device", "cuda"]
        if mock:
            cmd += ["--mock"]
        with (root / "worker.log").open("w+b") as log:
            process = subprocess.Popen(cmd, cwd=Path(__file__).resolve().parent, stdout=log, stderr=subprocess.STDOUT)
            try:
                wait_file(root / "ready.json", process, time.monotonic() + timeout)
                ready = json.loads((root / "ready.json").read_text(encoding="ascii"))
                if ready.get("protocol") != 1 or ready.get("sources") != expected or ready.get("mock") != mock:
                    raise RuntimeError(f"Unexpected worker handshake: {ready}")
                with pcm.open("r+b") as f, mmap.mmap(f.fileno(), SIZE) as mm:
                    mm[:x.nbytes] = x.tobytes()
                    request = root / "request.tmp"
                    request.write_text(f"1 {frames} {rate}\n", encoding="ascii")
                    request.replace(root / "request.txt")
                    wait_file(root / "response.txt", process, time.monotonic() + timeout)
                    seq, status, count, seconds = (root / "response.txt").read_text().split()
                    seconds = float(seconds)
                    if (int(seq), int(status), int(count)) != (1, 0, len(expected)) or not np.isfinite(seconds) or seconds < 0:
                        raise RuntimeError("Invalid response")
                    output = np.frombuffer(mm, dtype="<f4", count=len(expected)*frames*2,
                                           offset=INPUT_BYTES).copy().reshape(len(expected), frames, 2)
                    if not np.isfinite(output).all():
                        raise RuntimeError("Non-finite output")
                    error = float(np.max(np.abs(output.sum(axis=0, dtype=np.float64)-x)))
                    if error > 1e-5:
                        raise RuntimeError(f"Reconstruction error: {error}")
                (root / "stop").touch()
                if process.wait(timeout=15) != 0:
                    raise RuntimeError("Worker shutdown failed")
                return {"model": model, "sources": expected, "seconds": seconds,
                        "max_reconstruction_error": error, "realtime": seconds < 6, "mock": mock}
            except Exception:
                if process.poll() is None:
                    process.kill()
                    process.wait()
                log.seek(0)
                print(log.read().decode("utf-8", errors="replace")[-16000:], file=sys.stderr)
                raise
            finally:
                if process.poll() is None:
                    process.kill()
                    process.wait()

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--mock", action="store_true")
    parser.add_argument("--report", type=Path)
    args = parser.parse_args()
    info = {"mock": args.mock}
    if not args.mock:
        import torch
        import torchaudio
        import importlib.metadata
        if not torch.cuda.is_available():
            raise RuntimeError("CUDA unavailable: update the NVIDIA driver or use Hybrid.")
        if torch.__version__.split("+")[0] != "2.5.1" or torchaudio.__version__.split("+")[0] != "2.5.1" or torch.version.cuda != "12.4":
            raise RuntimeError("Expected the tested PyTorch/TorchAudio 2.5.1 CUDA 12.4 stack.")
        info.update(gpu=torch.cuda.get_device_name(0), torch=torch.__version__,
                    cuda=torch.version.cuda, demucs=importlib.metadata.version("demucs"),
                    vram_gib=round(torch.cuda.get_device_properties(0).total_memory/2**30, 2))
        if info["demucs"] != "4.0.1":
            raise RuntimeError("Unexpected Demucs version")
        torch.cuda.synchronize()
    results = []
    for model in ("htdemucs", "htdemucs_6s"):
        print(f"Testing {model} (first use may download model weights)...", flush=True)
        result = check_model(model, args.mock)
        print(json.dumps(result), flush=True)
        results.append(result)
    info["models"] = results
    if args.report:
        args.report.write_text(json.dumps(info, indent=2)+"\n", encoding="utf-8")
    print("Both bridge tests passed.", flush=True)

if __name__ == "__main__":
    main()

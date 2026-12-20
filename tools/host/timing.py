"""Run the paced Mac callback check against a staged Release build."""
import math
import os
from pathlib import Path
import struct
import subprocess
import sys
import wave

root = Path(sys.argv[1] if len(sys.argv) > 1 else "build/full").resolve()
out = root / "timing"
out.mkdir(exist_ok=True)
if "CMAKE_BUILD_TYPE:STRING=Release" not in (root / "CMakeCache.txt").read_text():
    raise SystemExit("Release build required")
for i in range(6):
    with wave.open(str(out / f"{i}.wav"), "wb") as w:
        w.setparams((2, 2, 96000, 2880000, "NONE", ""))
        cycle = [int(2000 * math.sin(math.tau * (i + 1) * n / 960)) for n in range(960)]
        w.writeframes(b"".join(struct.pack("<hh", a, -a) for a in cycle) * 3000)
env = dict(os.environ, DYLD_INSERT_LIBRARIES=str(root / "tests/libslow_disk.dylib"))
cmd = [root / "tests/callback_timing", out]
trial = subprocess.run(cmd, env=env)
if trial.returncode:
    subprocess.run([*cmd, "control"], env=env, check=True)
    raise SystemExit(trial.returncode)

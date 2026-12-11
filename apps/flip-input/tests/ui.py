"""Exercise all results and navigation on the production add-in."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from PIL import Image

emu, binary = (Path(arg).resolve() for arg in sys.argv[1:3])
work = Path(__file__).resolve().parents[3] / ".phase1/flip-input"
work.mkdir(parents=True, exist_ok=True)
out = Path(tempfile.mkdtemp(dir=work, prefix="ui."))
print(out, flush=True)
shots = []
lines = ["wait 500"]

def shot(name):
    shots.append(name)
    lines.extend(("wait 200", f"shot {out}/{name}.png"))

shot("types")
lines.append("9")
shot("invalid-type-key")
for kind in range(1, 6):
    lines.append(str(kind))
    shot(f"transition-{kind}")
    if kind == 1:
        lines.append("5")
        shot("invalid-transition-key")
    for transition in range(1, 5):
        lines.append(str(transition))
        shot(f"result-{kind}-{transition}")
        lines.append("EXE" if transition % 2 else "EXIT")
        if kind == 1 and transition == 1:
            shot("returned-to-transition")
    lines.append("EXIT")

# The type menu retains SR active low. DOWN wraps to D, UP restores SR low.
lines.append("DOWN")
shot("wrapped-type")
lines.append("UP")
shot("last-type")
lines.extend(("EXE", "UP"))
shot("last-transition")
lines.append("EXE")
shot("arrow-result")
lines.append("EXIT")
shot("exited-result")
lines.append("EXIT")
shot("exited-transition")
lines.append("EXIT")

script = out / "run.script"
script.write_text("\n".join(lines) + "\n")
run = subprocess.run(
    [emu, "--headless", "--clock", "2026-01-01 12:00", "--script", script, binary],
    cwd=out, timeout=90, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
)
(out / "emulator.log").write_text(run.stdout)
assert run.returncode == 0 and "add-in exited" in run.stdout, run.stdout
assert "stopped with an error" not in run.stdout, run.stdout
# The emulator can count the final EXIT as unused when the app ends before
# the simulated key is released. The preceding screenshots verify both backs.
assert all(line == "script: 1 key left unused (the add-in ended first)"
           for line in run.stdout.splitlines() if "left unused" in line), run.stdout

hashes = {}
for name in shots:
    with Image.open(out / f"{name}.png") as image:
        assert image.size == (792, 448)
        hashes[name] = hashlib.sha256(image.convert("RGB").tobytes()).hexdigest()
for a, b in (
    ("types", "invalid-type-key"),
    ("types", "wrapped-type"),
    ("transition-1", "invalid-transition-key"),
    ("transition-1", "returned-to-transition"),
    ("result-5-4", "arrow-result"),
    ("last-transition", "exited-result"),
    ("last-type", "exited-transition"),
):
    assert hashes[a] == hashes[b], (a, b)
assert len({hashes[name] for name in shots if name.startswith("result-")}) == 20
(out / "pixels.json").write_text(json.dumps(hashes, indent=2, sort_keys=True) + "\n")
if "--review" not in sys.argv:
    assert hashes == json.loads(Path(__file__).with_name("pixels.json").read_text()), out
print(f"PASS: {len(shots)} screenshots, 20 distinct results, navigation and normal exit")

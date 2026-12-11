"""Replay the native Add-in and compare original FlipIn screens."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from PIL import Image

emu, binary = (Path(arg).resolve() for arg in sys.argv[1:3])
root = Path(__file__).resolve().parents[3]
work = root / ".phase1/flipfsm-native"
work.mkdir(parents=True, exist_ok=True)
out = Path(tempfile.mkdtemp(dir=work, prefix="ui."))
print(out, flush=True)
actions = """
@home 1 @mode 1 0 EXE @bad-count DEL 2 EXE EXE @empty
2 @bad-bit 1 0 0 1 EXE @second EXIT @retained EXE 1 1 1 1 EXE @sample EXIT @back
1 1 1 EXE 0101010101010101 0 @full EXE @long-first LEFT @first-edge
RIGHT @long-second RIGHT @long-third RIGHT @last-edge LEFT @long-second-back EXIT
1 DOWN EXE @moore-entry 1 EXE 1111 EXE @moore-single EXIT
1 2 2 EXE 1001 EXE 1111 EXE @moore-first RIGHT @moore-second
RIGHT @moore-last LEFT @moore-back EXIT
1 2 1 EXE 0 EXE @moore-empty EXIT
2 @types
"""
for kind in range(1, 6):
    actions += f" {kind}"
    for step in range(1, 5):
        actions += f" {step} @result-{kind}-{step} EXIT"
    actions += " EXIT"
actions += " EXIT @flip-home 1 2 EXIT @cancel 1 EXIT @cancel-mode EXIT"
lines = ["wait 500"]
shots = []
for token in actions.split():
    if token.startswith("@"):
        shots.append(token[1:])
        lines.extend(("wait 200", f"shot {out}/{token[1:]}.png"))
    elif token.isdigit():
        lines.extend(token)
    else:
        lines.append(token)
script = out / "run.script"
script.write_text("\n".join(lines) + "\n")
run = subprocess.run(
    [emu, "--headless", "--clock", "2026-01-01 12:00", "--script", script, binary],
    cwd=out, timeout=90, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
)
(out / "emulator.log").write_text(run.stdout)
assert run.returncode == 0 and "add-in exited" in run.stdout, run.stdout
assert "stopped with an error" not in run.stdout, run.stdout
assert all(line == "script: 1 key left unused (the add-in ended first)"
           for line in run.stdout.splitlines() if "left unused" in line), run.stdout

hashes = {}
for name in shots:
    with Image.open(out / f"{name}.png") as image:
        assert image.size == (792, 448)
        hashes[name] = hashlib.sha256(image.convert("RGB").tobytes()).hexdigest()

for a, b in (
    ("home", "back"), ("home", "cancel"), ("home", "cancel-mode"),
    ("long-first", "first-edge"), ("moore-first", "moore-back"), ("moore-second", "moore-last"),
    ("long-third", "last-edge"), ("long-second", "long-second-back"),
):
    assert hashes[a] == hashes[b], (a, b)
assert len({hashes[f"long-{p}"] for p in ("first", "second", "third")}) == 3

flipin = json.loads((root / "apps/flip-input/tests/pixels.json").read_text())
for name in ("types", *(n for n in shots if n.startswith("result-"))):
    assert hashes[name] == flipin[name], name

(out / "pixels.json").write_text(json.dumps(hashes, indent=2, sort_keys=True) + "\n")
if "--review" not in sys.argv:
    assert hashes == json.loads(Path(__file__).with_name("pixels.json").read_text()), out
print(f"PASS: {len(shots)} screenshots, pagination, original FlipIn pixels and exit")

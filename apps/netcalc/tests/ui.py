"""Replay the production add-in. Compare decoded pixels to reviewed screens."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from PIL import Image

emu, binary = (Path(x).resolve() for x in sys.argv[1:3])
root = Path(__file__).resolve().parents[3]
work = root / ".phase1/netcalc"
work.mkdir(parents=True, exist_ok=True)
out = Path(tempfile.mkdtemp(dir=work, prefix="ui."))
print(out, flush=True)
cases = {
    "ip": """@home 4 @help EXIT 1 1 @match F1 8.8.8.8 EXE @default DEL @miss
             F2 8.8.8.8/32 EXE 9 EXE @hostroute EXIT
             2 1.2.3.4/33 EXE @badip EXIT 0.0.0.0/0 EXE @zero EXIT
             2 10.1.2.3/31 EXE @pair EXIT 2 10.1.2.3/32 EXE @single EXIT
             3 EXE EXE @cover EXIT EXIT EXIT""",
    "forward": """2 1 @editor F2 @graph F6 @step F1 @history RIGHT @history2 EXIT RIGHT @step2 F6 @final EXIT EXIT EXIT EXIT
                  3 1 F6 @round0 RIGHT @round1 F1 @via F6 @stable F1 @matrix EXIT
                  F1 8 EXE F3 EXE 9999 EXE F6 F2 @wide F1 F6 @isolated EXIT EXIT EXIT EXIT""",
    "tree": """2 2 EXE EXE EXE 2 EXE 1 EXE DOWN EXE 3 EXE 2 EXE DOWN EXE 5 EXE 3 EXE
               @parents F6 @tree F6 F6 @treefinal EXIT EXIT EXIT EXIT EXIT""",
    "trace": """2 3 3 EXE EXE EXE 2 EXE DOWN EXE 6 EXE @trace RIGHT
                EXE 7 EXE F6 @badtrace EXIT EXE 3 EXE @improve F6 @inferred
                F6 RIGHT @replay EXIT EXIT EXIT EXIT EXIT""",
    "columns": """3 4 3 EXE EXE EXE 2 EXE DOWN EXE 3 EXE @colB RIGHT
                  EXE 6 EXE UP EXE 7 EXE @colC F6 @colgraph F6 F6 F1 @colreplay
                  EXIT EXIT EXIT EXIT EXIT""",
    "inverse": """3 2 3 EXE EXE 2 EXE DOWN EXE 6 EXE DOWN EXE 1 EXE F6 @direct EXIT EXIT
                  3 3 EXE EXE 2 EXE DOWN EXE 4 EXE DOWN EXE 1 EXE F6 @contradiction EXIT
                  UP EXE 3 EXE @metric F6 @minimal F6 F6 @recomputed EXIT EXIT EXIT EXIT EXIT""",
}
hashes = {}
for name, actions in cases.items():
    lines = ["wait 500"]
    for token in actions.split():
        if token.startswith("@"):
            lines.extend(["wait 200", f"shot {out}/{token[1:]}.png"])
        elif token[0].isdigit():
            lines.extend({".": "DP", "/": "DIV"}.get(c, c) for c in token)
        else:
            lines.append(token)
    script = out / (name + ".script")
    script.write_text("\n".join(lines) + "\n")
    run = subprocess.run([emu, "--headless", "--clock", "2026-01-01 12:00",
                          "--script", script, binary], cwd=out, timeout=90,
                         stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    (out / (name + ".log")).write_text(run.stdout)
    if run.returncode or "add-in exited" not in run.stdout or "stopped with an error" in run.stdout:
        raise RuntimeError(run.stdout[-500:])
    for line in lines:
        if line.startswith("shot "):
            path = Path(line[5:])
            img = Image.open(path).convert("RGB")
            assert img.size == (792, 448)
            hashes[path.stem] = hashlib.sha256(img.tobytes()).hexdigest()
assert hashes["final"] == hashes["treefinal"]
assert hashes["step"] != hashes["step2"] != hashes["final"]
assert hashes["round0"] != hashes["round1"] != hashes["matrix"]
(out / "pixels.json").write_text(json.dumps(hashes, indent=2, sort_keys=True)+"\n")
if "--review" in sys.argv:
    print("Review required", len(hashes))
elif hashes != json.loads(Path(__file__).with_name("pixels.json").read_text()):
    raise AssertionError("Screen mismatch. Inspect " + str(out))
else:
    print("PASS", len(hashes), "reviewed screens")

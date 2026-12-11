"""Verify the exact calculator file and optionally replay it on MicroPython."""
from contextlib import redirect_stdout
from itertools import combinations, product
from io import StringIO
from pathlib import Path
from runpy import run_path
import re
import subprocess
import sys
from unittest.mock import patch

SCRIPT = Path(__file__).resolve().parents[1] / "flipfsm.py"
with patch("builtins.input", return_value="0"), redirect_stdout(StringIO()):
    app = run_path(str(SCRIPT))


def check_fsm():
    small = ["".join(bits) for n in (1, 2, 3) for bits in product("01", repeat=n)]
    cases = [(p,) for p in small] + list(combinations(small, 2))
    cases += [("1001", "1111"), ("01", "010", "01"), ("0", "00", "000")]
    checks = 0
    for patterns in cases:
        states, indexes = app["build_states"](patterns)
        assert states[0] == ""
        assert len(indexes) == len(states)
        for bits in product("01", repeat=8):
            position = 0
            seen = ""
            for bit in bits:
                seen += bit
                position, z = app["transition"](states[position], bit, patterns, indexes)
                matches = [p for p in patterns if seen[-len(p):] == p]
                possible = {""}
                for p in patterns:
                    for i in range(1, min(len(p) - 1, len(seen)) + 1):
                        if p[:i] == seen[-i:]:
                            possible.add(p[:i])
                assert z == bool(matches)
                assert states[position] == max(possible, key=len)
                checks += 1

    wide = ["{:04b}".format(i) + "01" * 6 for i in range(16)]
    states, indexes = app["build_states"](wide)
    assert len(states) > 200
    assert len({app["state_name"](i) for i in range(len(states))}) == len(states)
    for i, state in enumerate(states):
        assert indexes[state] == i
        assert len(app["state_name"](i) + " = " + state) <= 21
        for bit in "01":
            target, output = app["transition"](state, bit, wide, indexes)
            assert 0 <= target < len(states) and output in (0, 1)
    assert [app["state_name"](i) for i in (0, 25, 26, 51, 52, 240)] == [
        "A", "Z", "AA", "AZ", "BA", "IG",
    ]
    return len(cases), checks


def check_flip():
    for kind, table in enumerate(app["FLIP_INPUTS"]):
        for step, answer in enumerate(table):
            q, desired = divmod(step, 2)
            values = [item.split("=")[1] for item in answer.split()]
            for signals in product("01", repeat=len(values)):
                a = int(signals[0])
                if kind == 0:
                    result = a
                elif kind == 1:
                    result = a ^ q
                else:
                    b = int(signals[1])
                    if kind == 2:
                        result = ((not q) and a) or (q and (not b))
                    else:
                        if kind == 4:
                            a, b = 1 - a, 1 - b
                        result = {(0, 0): q, (1, 0): 1,
                                  (0, 1): 0, (1, 1): None}[a, b]
                allowed = all(v == s or v == "X" for v, s in zip(values, signals))
                assert allowed == (result == desired), (kind, step, signals)


def check_cli(interpreter):
    # Import the file as the calculator Shell can do when running it.
    args = [interpreter, "-c", "import flipfsm"]
    keys = [
        "9", "1", "0", "1", "17", "2", "2", "1001", "1111", "", "",
        "1", "1", "10101010101010101", "101", "", "",
        "2", "3", "2", "1", "3", "0",
        "2", "5", "2", "0", "0",
    ]
    output = subprocess.run(
        args, cwd=SCRIPT.parent, input="\n".join(keys) + "\n", check=True,
        stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, timeout=20,
    ).stdout
    expected = [
        "Choose a listed key.", "Enter 1-16 or 0.", "Use 1-16 bits (0/1).",
        "State Assignment\nA = Empty\nB = 1\nC = 10\nD = 100\nE = 11\nF = 111",
        "A A/0 B/0\nB C/0 E/0\nC D/0 B/0\nD A/0 B/1\nE C/0 F/0\nF C/0 F/1",
        "A A/0 B/0\nB C/0 B/0\nC A/0 B/1",
        "J=1 K=X", "J=X K=1", "X = either 0 or 1", "/S=0 /R=1",
    ]
    output = re.sub(r" +", " ", output).replace("\r", "")
    for block in expected:
        assert block in output, (block, output)
    assert output.count("Use 1-16 bits (0/1).") == 2

    wide = ["{:04b}".format(i) + "01" * 6 for i in range(16)]
    states, _ = app["build_states"](wide)
    pages = (len(states) + 5) // 6
    keys = ["1", "16"] + wide + [""] * (2 * pages) + ["0"]
    output = subprocess.run(
        args, cwd=SCRIPT.parent, input="\n".join(keys) + "\n", check=True,
        stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, timeout=20,
    ).stdout
    assert output.count("State Assignment") == pages
    assert output.count("State  w=0   w=1") == pages
    assert output.count("EXE: next") == 2 * (pages - 1)
    last = app["state_name"](len(states) - 1)
    assert last + " = " + states[-1] in output
    assert re.search(r"\b" + last + r" +[A-Z]+/[01] +[A-Z]+/[01]", output)
    print("PASS: input, sample table, multi-page output, FlipIn, quit on", interpreter)


source = SCRIPT.read_bytes().decode("ascii")
lines = source.splitlines()
assert len(lines) <= 300 and max(map(len, lines)) <= 255 and "\t" not in source
for prompt in re.findall(r'(?:input|choose)\("([^"]*)"', source):
    assert len(prompt) <= 16, prompt
case_count, step_count = check_fsm()
check_flip()
print("PASS: %d FSM cases, %d stream steps, 20 FlipIn cases" % (case_count, step_count))
for interpreter in sys.argv[1:] or [sys.executable]:
    check_cli(interpreter)

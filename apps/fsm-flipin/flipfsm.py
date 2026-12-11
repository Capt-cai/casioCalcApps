# FlipFSM 1.0 - Casio fx-CG50 Python mode
MAX_PATTERNS = 16
MAX_BITS = 16
PAGE_ROWS = 6


def binary(text):
    if not text or len(text) > MAX_BITS:
        return False
    for bit in text:
        if bit not in "01":
            return False
    return True


def read_patterns():
    print("1-16 patterns; 0 back")
    while True:
        text = input("# patterns: ").strip()
        if text == "0":
            return []
        try:
            count = int(text)
            if 1 <= count <= MAX_PATTERNS:
                break
        except ValueError:
            pass
        print("Enter 1-16 or 0.")

    patterns = []
    for i in range(count):
        while True:
            pattern = input("P%d: " % (i + 1)).strip()
            if binary(pattern):
                if pattern not in patterns:
                    patterns.append(pattern)
                break
            print("Use 1-16 bits (0/1).")
    return patterns


def build_states(patterns):
    # Keep first appearance order, from shortest to longest for each pattern.
    prefixes = [""]
    indexes = {"": 0}
    for pattern in patterns:
        for end in range(1, len(pattern)):
            prefix = pattern[:end]
            if prefix not in indexes:
                indexes[prefix] = len(prefixes)
                prefixes.append(prefix)
    return prefixes, indexes


def transition(prefix, bit, patterns, indexes):
    candidate = prefix + bit
    output = 0
    for pattern in patterns:
        if candidate.endswith(pattern):
            output = 1
            break
    # The whole candidate can also be a prefix of a longer pattern.
    while candidate not in indexes:
        candidate = candidate[1:]
    return indexes[candidate], output


def state_name(index):
    alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
    name = alphabet[index % 26]
    if index >= 26:
        name = alphabet[index // 26 - 1] + name
    return name


def cell(prefix, bit, patterns, indexes):
    target, output = transition(prefix, bit, patterns, indexes)
    return "%s/%d" % (state_name(target), output)


def pattern_tool():
    patterns = read_patterns()
    if not patterns:
        return
    prefixes, indexes = build_states(patterns)
    count = len(prefixes)
    for start in range(0, count, PAGE_ROWS):
        end = min(start + PAGE_ROWS, count)
        print("State Assignment")
        for i in range(start, end):
            print("%s = %s" % (state_name(i), prefixes[i] or "Empty"))
        if end == count:
            input("EXE: table")
        else:
            input("EXE: next")

    for start in range(0, count, PAGE_ROWS):
        end = min(start + PAGE_ROWS, count)
        print("State  w=0   w=1")
        for i in range(start, end):
            prefix = prefixes[i]
            w0 = cell(prefix, "0", patterns, indexes)
            w1 = cell(prefix, "1", patterns, indexes)
            print("%-5s  %-4s  %s" % (state_name(i), w0, w1))
        if end == count:
            input("EXE: menu")
        else:
            input("EXE: next")


# Rows are 0->0, 0->1, 1->0, 1->1, as in the original FlipIn solver.
FLIP_INPUTS = (
    ("D=0", "D=1", "D=0", "D=1"),
    ("T=0", "T=1", "T=1", "T=0"),
    ("J=0 K=X", "J=1 K=X", "J=X K=1", "J=X K=0"),
    ("S=0 R=X", "S=1 R=0", "S=0 R=1", "S=X R=0"),
    ("/S=1 /R=X", "/S=0 /R=1", "/S=1 /R=0", "/S=X /R=1"),
)


def choose(prompt, options):
    while True:
        value = input(prompt).strip()
        if len(value) == 1 and value in options:
            return int(value)
        print("Choose a listed key.")


def flip_tool():
    print("1 D  2 T  3 JK")
    print("4 SR high  5 SR low")
    print("0 Back")
    kind = choose("Type: ", "012345")
    if not kind:
        return
    while True:
        print("1 0->0   2 0->1")
        print("3 1->0   4 1->1")
        print("0 Back")
        step = choose("Q -> next Q: ", "01234")
        if not step:
            return
        answer = FLIP_INPUTS[kind - 1][step - 1]
        print(answer)
        if "X" in answer:
            print("X = either 0 or 1")
        if choose("1 again 0 menu: ", "01") == 0:
            return


def main():
    while True:
        print("1 FSM patterns")
        print("2 FlipIn")
        print("0 Quit")
        choice = choose("Select: ", "012")
        if choice == 0:
            return
        if choice == 1:
            pattern_tool()
        else:
            flip_tool()


# The calculator can run a file through the Shell's import command.
main()

import sys


def parse_testcase(testcase: str) -> tuple[list[int], list[int]]:
    cps: list[int] = []
    lens: list[int] = []
    curr_len = 0

    for part in testcase.split():
        if part == "÷":
            if curr_len > 0:
                lens.append(curr_len)
                curr_len = 0
        elif part == "×":
            continue
        else:
            cps.append(int(part, 16))
            curr_len += 1

    assert curr_len == 0, f"testcase must end with '÷': {testcase}"
    assert sum(lens) == len(cps), f"length mismatch: {testcase}"
    return cps, lens


def parse_file(path: str) -> list[tuple[list[int], list[int], str, str]]:
    cases: list[tuple[list[int], list[int], str, str]] = []
    with open(path, "r", encoding="utf-8") as file:
        for line in file:
            line = line.strip()
            if not line or line.startswith("#"):
                continue

            testcase, comment = (s.strip() for s in line.split("#", 1))
            cps, lens = parse_testcase(testcase)
            cases.append((cps, lens, testcase, comment))
    return cases


def cpp_string(s: str) -> str:
    s = s.replace("\\", "\\\\").replace('"', '\\"')
    return f'"{s}"'


def cpp_cps(cps: list[int]) -> str:
    return "{" + ", ".join(f"0x{cp:04X}" for cp in cps) + "}"


def cpp_lens(lens: list[int]) -> str:
    return "{" + ", ".join(map(str, lens)) + "}"


def cpp_each_test(case: tuple[list[int], list[int], str, str]) -> str:
    cps, lens, testcase, comment = case
    return (
        "    {\n"
        f"        {cpp_cps(cps)},\n"
        f"        {cpp_lens(lens)},\n"
        f"        {cpp_string(testcase)},\n"
        f"        {cpp_string(comment)},\n"
        "    },\n"
    )


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(f"Usage: {sys.argv[0]} <file>")

    cases = parse_file("unicode/GraphemeBreakTest.txt")

    with open(sys.argv[1], "w", encoding="utf-8") as file:
        file.write("static const EachTest kTests[] = {\n")
        for case in cases:
            file.write(cpp_each_test(case))
        file.write("};\n")

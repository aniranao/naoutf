import io
import textwrap
from collections.abc import Callable

_INT_TYPES = [
    ("uint8_t", 0, 2**8 - 1),
    ("int8_t", -(2**7), 2**7 - 1),
    ("uint16_t", 0, 2**16 - 1),
    ("int16_t", -(2**15), 2**15 - 1),
    ("uint32_t", 0, 2**32 - 1),
    ("int32_t", -(2**31), 2**31 - 1),
    ("uint64_t", 0, 2**64 - 1),
    ("int64_t", -(2**63), 2**63 - 1),
]


def _pick_type(table: list[int]) -> str:
    lo, hi = min(table), max(table)
    for name, tmin, tmax in _INT_TYPES:
        if tmin <= lo and hi <= tmax:
            return name
    raise ValueError(f"no C++ integer type fits range [{lo}, {hi}]")


def write_cpp_table(
    file: io.TextIOBase,
    name: str,
    table: list[int],
    *,
    ctype: str | None = None,
    fmt: Callable[[int], str] = str,
    width: int = 80,
    pad: int = 2,
):
    ctype = _pick_type(table) if ctype is None else ctype

    body = textwrap.fill(
        ", ".join(map(fmt, table)),
        width=width,
        initial_indent=" " * pad,
        subsequent_indent=" " * pad,
        break_on_hyphens=False,
    )
    file.write(f"static constexpr {ctype} {name}[] = {{\n{body},\n}};\n")


# steal from libgrapheme gen/util.c
def build_major_minor(
    values: list[int],
) -> tuple[list[int], list[int]]:
    block_size = 1 << 8
    assert len(values) % block_size == 0
    num_blocks = len(values) // block_size

    major: list[int] = []
    minor: list[int] = []

    for block_idx in range(num_blocks):
        start = block_idx * block_size
        block = values[start : start + block_size]

        matched_offset = -1
        max_j = len(minor) - block_size
        for j in range(max_j + 1):
            if minor[j : j + block_size] == block:
                matched_offset = j
                break

        if matched_offset != -1:
            major.append(matched_offset)
        else:
            new_offset = len(minor)
            minor.extend(block)
            major.append(new_offset)

    return major, minor


def write_static_constants(
    file,
    constants: dict[str, int],
    hex_digits: int | None = None,
    ctype: str | None = None,
) -> None:
    for name, value in constants.items():
        t = ctype or _pick_type([value])
        lit = f"0x{value:0{hex_digits}X}" if hex_digits else str(value)
        file.write(f"static constexpr {t} {name} = {lit};\n")

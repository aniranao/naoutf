#!/bin/env python3

import sys

from cpp_gen import build_major_minor, write_cpp_table, write_static_constants
from parse_format import (
    MAX_CODEPOINT,
    load_binary_property,
    parse_ucd_simple,
    parse_unicode_data,
)

A_MASK = 0x4  # 0b100
WIDE_MASK = 0x3  # 0b11


# note: 1, 2, or 0b1xx (ambigous)
def _get_width() -> list[int]:
    ZERO_WIDTH_CATEGORIES = {"Mn", "Me", "Zl", "Zp", "Cc", "Cf", "Cs"}

    eaw = parse_ucd_simple("unicode/EastAsianWidth.txt")
    unicode_data = parse_unicode_data()
    ignorable = load_binary_property(
        "unicode/DerivedCoreProperties.txt", "Default_Ignorable_Code_Point"
    )

    ret = [0] * (MAX_CODEPOINT + 1)

    for cp in range(MAX_CODEPOINT + 1):
        width = 2 if eaw[cp][0] in ("W", "F") else 1

        if (
            unicode_data[cp].general_category in ZERO_WIDTH_CATEGORIES
            or ignorable[cp]
        ):
            width = 0
        if cp == 0x00AD:  # so special ...
            width = 1

        if eaw[cp][0] == "A" and width != 0:
            width |= A_MASK
        ret[cp] = width
    return ret


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise RuntimeError(f"Invalid argument: {sys.argv[0]} <file>")

    data = _get_width()
    major, minor = build_major_minor(data)

    with open(sys.argv[1], "w", encoding="utf-8") as file:
        write_static_constants(
            file,
            {"kAMask": A_MASK, "kWMask": WIDE_MASK},
            hex_digits=2,
            ctype="uint8_t",
        )
        write_cpp_table(file, "kMajorCharWidth", major)
        write_cpp_table(file, "kMinorCharWidth", minor)

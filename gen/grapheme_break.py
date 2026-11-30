import sys
from enum import IntEnum
from cpp_gen import build_major_minor, write_cpp_table
from parse_format import parse_ucd_simple, load_binary_property, MAX_CODEPOINT


class GraphemeProperty(IntEnum):
    def __new__(cls, value: int, prop_name: str):
        obj = int.__new__(cls, value)
        obj._value_ = value
        obj.prop_name = prop_name
        return obj

    Other = (0, "")
    CR = (1, "CR")
    LF = (2, "LF")
    Control = (3, "Control")
    Extend = (4, "Extend")
    ZWJ = (5, "ZWJ")
    RI = (6, "Regional_Indicator")
    Prepend = (7, "Prepend")
    SpacingMark = (8, "SpacingMark")
    HangulL = (9, "L")
    HangulT = (10, "T")
    HangulV = (11, "V")
    HangulLV = (12, "LV")
    HangulLVT = (13, "LVT")

    @classmethod
    def from_prop_name(cls, prop_name: str) -> GraphemeProperty:
        if not hasattr(cls, "_prop_name_map"):
            cls._prop_name_map = {member.prop_name: member for member in cls}
        try:
            return cls._prop_name_map[prop_name]
        except KeyError as exc:
            return GraphemeProperty.Other


class InCB(IntEnum):
    InCBNone = 0
    Linker = 1
    Extend = 2
    Consonant = 3


kInCBPropMask = 0x30
kExtendedPictographicMask = 0x80
kGraphemePropMask = 0x0F


def get_prop() -> list[int]:
    grapheme_props = parse_ucd_simple("unicode/GraphemeBreakProperty.txt")
    incb_consonants = load_binary_property(
        "unicode/DerivedCoreProperties.txt", "InCB", "Consonant"
    )
    incb_linkers = load_binary_property(
        "unicode/DerivedCoreProperties.txt", "InCB", "Linker"
    )
    incb_extends = load_binary_property(
        "unicode/DerivedCoreProperties.txt", "InCB", "Extend"
    )
    ext_pics = load_binary_property(
        "unicode/emoji-data.txt", "Extended_Pictographic"
    )
    result: list[int] = [0] * (MAX_CODEPOINT + 1)

    for cp in range(MAX_CODEPOINT + 1):
        prop = grapheme_props[cp][0]
        incb_linker = incb_linkers[cp]
        incb_extend = incb_extends[cp]
        incb_con = incb_consonants[cp]
        ext_pic = ext_pics[cp]

        assert (incb_extend + incb_con + incb_linker) < 2

        ret = GraphemeProperty.from_prop_name(prop)

        if incb_linker:
            ret |= InCB.Linker.value << 4
        elif incb_extend:
            ret |= InCB.Extend.value << 4
        elif incb_con:
            ret |= InCB.Consonant.value << 4

        if ext_pic:
            ret |= kExtendedPictographicMask

        result[cp] = ret

    return result


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise RuntimeError(f"Invalid argument: {sys.argv[0]} <file>")

    table = get_prop()
    major, minor = build_major_minor(table)

    with open(sys.argv[1], "w", encoding="utf-8") as file:
        write_cpp_table(file, "kGraphemePropertiesMajor", major)
        write_cpp_table(file, "kGraphemePropertiesMinor", minor)

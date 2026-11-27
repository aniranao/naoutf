from dataclasses import dataclass
from pathlib import Path

MAX_CODEPOINT: int = 0x10FFFF
Fields = tuple[str, ...]


def _apply(table: list[Fields], line: str) -> None:
    first_s, _, rest = line.partition(";")
    lo_s, sep, hi_s = first_s.strip().partition("..")
    lo: int = int(lo_s, 16)
    hi: int = int(hi_s, 16) if sep else lo
    fields: Fields = tuple(p.strip() for p in rest.split(";"))
    table[lo : hi + 1] = [fields] * (hi - lo + 1)


def parse_ucd_simple(path: Path | str) -> list[Fields]:
    with open(path, encoding="utf-8") as f:
        lines: list[str] = f.read().splitlines()

    table: list[Fields] = [()] * (MAX_CODEPOINT + 1)

    for raw in lines:
        s: str = raw.strip()
        if s.startswith("#") and s[1:].strip().startswith("@missing:"):
            _apply(table, s[1:].strip().removeprefix("@missing:"))

    for raw in lines:
        data: str = raw.partition("#")[0].strip()
        if data:
            _apply(table, data)

    return table


@dataclass(slots=True)
class UnicodeDataEntry:
    general_category: str


def parse_unicode_data() -> list[UnicodeDataEntry]:
    final: list[UnicodeDataEntry] = [
        UnicodeDataEntry(general_category="Cn")
        for _ in range(MAX_CODEPOINT + 1)
    ]

    first: int | None = None
    with open("unicode/UnicodeData.txt", encoding="utf-8") as f:
        for line in f:
            params = line.split(";")
            cp = int(params[0], 16)
            name = params[1]
            cate = params[2]

            if first is not None and name.endswith("Last>"):
                for cp_ in range(first, cp + 1):
                    final[cp_].general_category = cate
                first = None
                continue
            elif first is not None:
                raise RuntimeError("Expected 'Last>'")

            if name.endswith("Last>") and first is None:
                raise RuntimeError("Unexpected 'Last>'")

            if name.endswith("First>"):
                first = cp

            final[cp].general_category = cate

    return final


def load_binary_property(
    path: Path | str, prop: str, subprop: str | None = None
) -> list[bool]:
    out = [False] * (MAX_CODEPOINT + 1)
    with open(path, encoding="utf-8") as f:
        for line in f:
            line = line.split("#", 1)[0].strip()
            if not line:
                continue
            cols = [p.strip() for p in line.split(";")]
            rng, name = cols[0], cols[1]
            subname = cols[2] if len(cols) > 2 else None
            if name != prop:
                continue
            if subprop is not None and subname != subprop:
                continue
            lo_s, sep, hi_s = rng.strip().partition("..")
            lo: int = int(lo_s, 16)
            hi: int = int(hi_s, 16) if sep else lo
            for c in range(lo, hi + 1):
                out[c] = True
    return out


if __name__ == "__main__":
    test = load_binary_property(
        "unicode/DerivedCoreProperties.txt", "InCB", "Consonant"
    )
    for cp, t in enumerate(test):
        print(f"{cp:04X} -> {t}")

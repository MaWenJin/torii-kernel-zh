#!/usr/bin/env python3
"""Cut the Chinese pack's WenQuanYi Bitmap Song subsets from the pinned BDFs.

usage: wenquanyi.py [--src DIR] [--out DIR]

The zh-CN language pack brings WenQuanYi Bitmap Song for the characters the
menu's built-in Latin fonts don't draw: the 9 pt BDF on the body line (12 px)
and the 12 pt BDF on the heading line (16 px). Both files here are cut with
tools/font.py's subset_bdf from larryli/u8g2_wqy's BDFs (their SHA-256 is
checked before anything is read from them):
  - every non-Latin-1 code point lang/zh-CN.ini uses,
  - all 3,755 GB2312 level-1 Hanzi,
  - all GB2312 punctuation and symbol glyphs (U+FF01 fullwidth exclamation
    mark and the rest of rows 1-9), and
  - the other punctuation, CJK symbols and fullwidth forms (U+2000-U+206F,
    U+3000-U+303F and U+FF00-U+FFEF) the source has.
The source lacks U+2015 (horizontal bar), which GB2312 maps its em dash to;
it is added as an alias of U+2014 (em dash), whose bitmap it shares.

--src DIR   the two source BDFs (default: fetched into dist/wenquanyi-full)
--out DIR   where to write wenquanyi_9pt.zh-CN.bdf and
            wenquanyi_12pt.zh-CN.bdf (default assets/fonts/wenquanyi)

The output depends only on the sources' bytes, so it can be made again to
check the committed files. The glyph bitmaps are unchanged; only the subset
is cut and named for the language pack.
"""

import hashlib
import sys
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(Path(__file__).resolve().parent))
import font

URL = "https://raw.githubusercontent.com/larryli/u8g2_wqy/master/bdf/"
# Source BDF -> the subset's file name, with the source's SHA-256
SOURCES = {
    "wenquanyi_9pt.bdf": (
        "wenquanyi_9pt.zh-CN.bdf",
        "dcf916124ab0d3d520b5994482ebc84d93dcd7cd19299b83f8fb696855cdb201",
    ),
    "wenquanyi_12pt.bdf": (
        "wenquanyi_12pt.zh-CN.bdf",
        "b4bc0413cee9fb865b6f4bbd0a8e3923c057f0a55e414c7c5ccc0a62a4247a28",
    ),
}
OUT = ROOT / "assets" / "fonts" / "wenquanyi"
CACHE = ROOT / "dist" / "wenquanyi-full"
# GB2312 rows: level-1 Hanzi (16-55) and punctuation/symbols (1-9)
LEVEL1_ROWS = range(0xB0, 0xD8)
SYMBOL_ROWS = range(0xA1, 0xAA)
PUNCTUATION = ((0x2000, 0x206F), (0x3000, 0x303F), (0xFF00, 0xFFEF))
# Code points the source lacks, drawn with a code point it has
ALIASES = {0x2015: 0x2014}


def gb2312(rows: range) -> set[int]:
    """The code points of GB2312's glyph rows (high byte in rows)."""
    out = set()
    for high in rows:
        for low in range(0xA1, 0xFF):
            try:
                out.add(ord(bytes((high, low)).decode("gb2312")))
            except UnicodeDecodeError:
                continue
    return out


def source_bytes(path: Path) -> bytes:
    if not path.exists():
        path.parent.mkdir(parents=True, exist_ok=True)
        with urllib.request.urlopen(URL + path.name) as r:
            path.write_bytes(r.read())
    data = path.read_bytes()
    want = SOURCES[path.name][1]
    got = hashlib.sha256(data).hexdigest()
    if got != want:
        raise SystemExit(f"wenquanyi.py: {path} has SHA-256 {got}, not {want}")
    return data


def add_aliases(text: str, aliases: dict[int, int]) -> str:
    """The BDF with aliases' code points copying their source glyph blocks."""
    lines = text.splitlines()
    out = []
    i = 0
    while i < len(lines):
        if not lines[i].startswith("STARTCHAR "):
            out.append(lines[i])
            i += 1
            continue
        end = i
        while end < len(lines) and lines[end].strip() != "ENDCHAR":
            end += 1
        block = lines[i : end + 1]
        out.extend(block)
        enc = next(
            (int(line.split()[1]) for line in block if line.startswith("ENCODING ")),
            -1,
        )
        for cp, old in aliases.items():
            if enc != old:
                continue
            copy = [
                f"STARTCHAR U_{cp:04X}"
                if line.startswith("STARTCHAR ")
                else f"ENCODING {cp}"
                if line.startswith("ENCODING ")
                else line
                for line in block
            ]
            out.extend(copy)
        i = end + 1
    return "\n".join(out) + "\n"


def keep_set(ini: str, raw: dict) -> set[int]:
    # Every non-Latin-1 character the pack's text uses, its source comments
    # included, and the whole GB2312 symbol set plus the other CJK punctuation
    # blocks the source has.
    used = {ord(c) for c in ini if ord(c) >= 0x100}
    symbols = gb2312(LEVEL1_ROWS) | gb2312(SYMBOL_ROWS)
    extra = {cp for a, b in PUNCTUATION for cp in raw if a <= cp <= b}
    return used | symbols | extra


def main(argv: list[str]) -> int:
    src, out = CACHE, OUT
    if "--src" in argv:
        src = Path(argv[argv.index("--src") + 1])
    if "--out" in argv:
        out = Path(argv[argv.index("--out") + 1])
    ini = (ROOT / "lang" / "zh-CN.ini").read_text(encoding="utf-8")
    out.mkdir(parents=True, exist_ok=True)
    for name, (target, _) in SOURCES.items():
        text = source_bytes(src / name).decode("latin-1")
        raw, _ = font.read_bdf(text)
        keep = keep_set(ini, raw)
        # U+2015's bitmap is an alias of U+2014's, so add it before cutting
        text = add_aliases(
            text, {cp: old for cp, old in ALIASES.items() if cp not in raw}
        )
        (out / target).write_bytes(font.subset_bdf(text, keep).encode("latin-1"))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

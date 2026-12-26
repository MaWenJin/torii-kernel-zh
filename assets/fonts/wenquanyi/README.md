# WenQuanYi Bitmap Song

The Simplified Chinese (`zh-CN`) pack uses WenQuanYi Bitmap Song for the
characters the menu's built-in Latin fonts do not draw. The 9 pt BDF supplies
the 12 px body glyphs and the 12 pt BDF supplies the 16 px heading glyphs.

- Source: [larryli/u8g2_wqy](https://github.com/larryli/u8g2_wqy), BDF files
  `bdf/wenquanyi_9pt.bdf` and `bdf/wenquanyi_12pt.bdf`, from WenQuanYi
  Bitmap Song 0.9.9.8.
  Source SHA-256: `wenquanyi_9pt.bdf`
  `dcf916124ab0d3d520b5994482ebc84d93dcd7cd19299b83f8fb696855cdb201`;
  `wenquanyi_12pt.bdf`
  `b4bc0413cee9fb865b6f4bbd0a8e3923c057f0a55e414c7c5ccc0a62a4247a28`.
- The files here are cut with `tools/wenquanyi.py` (using `tools/font.py`'s
  `subset_bdf`) to 4,479 glyphs in the 9 pt font and 4,480 in the 12 pt one:
  every non-Latin-1 code point `lang/zh-CN.ini` uses, all 3,755 GB2312
  level-1 Hanzi, all 682 GB2312 punctuation and symbol glyphs (the fullwidth
  forms U+FF01-U+FF5E and U+FFE0-U+FFE5 included), and the other punctuation,
  CJK symbols and fullwidth forms in U+2000-U+206F, U+3000-U+303F and
  U+FF00-U+FFEF that the source has. The source lacks U+2015, so that code
  point is added as an alias of U+2014's glyph. The glyph bitmaps are
  unchanged and the files are renamed for the language pack. Subset SHA-256:
  `wenquanyi_9pt.zh-CN.bdf`
  `2e69da9d0cb5354e42909b5019cbe4866cebbde7a1f74c9339f2a0361591f437`;
  `wenquanyi_12pt.zh-CN.bdf`
  `e091d09d8f035b5d318e9a2a8471df2c648869230835581cc5f1abb73b4bb216`.
- Licence: GPL v2 with the font embedding exception. See `LICENSE.txt` in this
  directory and `licenses/GPL-2.0.txt` at the repository root.

`tools/lang.py` reads these BDFs when it builds `dist/lang/zh-CN.lng`, placing
their glyphs on the menu's existing body and heading baselines. The two font
records take 324,548 bytes in the pack, under the kernel's 327,680-byte
`SCRIPT_MAX` limit. Characters outside GB2312 and the other punctuation blocks
above still draw the kernel's replacement box.

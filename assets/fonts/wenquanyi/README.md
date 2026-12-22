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
- The files here are cut with `tools/font.py`'s `subset_bdf` to 4,345 glyphs:
  every non-Latin-1 code point `lang/zh-CN.ini` uses, all 3,755 GB2312
  level-1 Hanzi, and the other GB2312 punctuation and symbol glyphs present in
  the source (U+2015 is absent upstream). The glyph bitmaps are unchanged and
  the files are renamed for the language pack. Subset SHA-256:
  `wenquanyi_9pt.zh-CN.bdf`
  `bfd5b06cc86c76ad5dfefa20cf6e119c892fb3011feaa421597918d908f6974b`;
  `wenquanyi_12pt.zh-CN.bdf`
  `17644ecff88145da8812dd8d0b319f3d534b7d3cbc9de5d39475eb0ad8153e15`.
- Licence: GPL v2 with the font embedding exception. See `LICENSE.txt` in this
  directory and `licenses/GPL-2.0.txt` at the repository root.

`tools/lang.py` reads these BDFs when it builds `dist/lang/zh-CN.lng`, placing
their glyphs on the menu's existing body and heading baselines. The two font
records take 318,440 bytes in the pack, under the kernel's 327,680-byte
`SCRIPT_MAX` limit. Characters outside GB2312 (and the one source-missing
symbol) still draw the kernel's replacement box.

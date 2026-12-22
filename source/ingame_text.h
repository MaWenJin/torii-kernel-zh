// The in-game menu's 1bpp text renderer: menu strings into the line bitmaps
// the overlay reads from cart SRAM. Hardware-free, so tests/host runs it.
#ifndef TORII_INGAME_TEXT_H
#define TORII_INGAME_TEXT_H

#include <gba_base.h>

// len bytes of UTF-8 at s in the body font into the INGAME_TEXT_ROWS rows
// of row_bytes at out from their left edge; cut to max_w pixels (at most
// row_bytes * 8), ending in "..." when cut. The pixels inked; 1 in
// *was_cut if it was. Byte by byte, so out may be cart SRAM.
u32 ingame_bits_draw(vu8 *out, u32 row_bytes, const char *s, u32 len, u32 max_w, u32 *was_cut);

#endif

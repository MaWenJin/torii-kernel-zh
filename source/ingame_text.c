// See ingame_text.h. The layout uses text_next_glyph, so a launch's small
// script font (lang_before_launch) gives the in-game menu its CJK glyphs
// after PSRAM's pack has gone.
#include "ingame_text.h"

#include <string.h>

#include "engine/text.h"
#include "ingame_abi.h"

u32 ingame_bits_draw(vu8 *out, u32 row_bytes, const char *s, u32 len, u32 max_w, u32 *was_cut)
{
	for (u32 i = 0; i < INGAME_TEXT_ROWS * row_bytes; i++)
		out[i] = 0;
	u32 pos = 0, w = 0, keep = 0, cut = 0, prev = TORII_FONT_REPLACEMENT;
	u32 dots = 3 * font_body.glyphs['.' - TORII_FONT_FIRST].advance;
	while (pos < len) {
		int gi = text_next_glyph(&font_body, s, len, &pos);
		if (gi < 0)
			continue;
		u32 g = (u32)gi;
		const struct torii_glyph *gl = torii_font_glyph(&font_body, g);
		w += gl->advance;
		if (torii_kern(&font_body, prev, g))
			w--;  // a kerned pair, as text_layout has it
		prev = g;
		if (w > max_w) {
			cut = 1;
			break;
		}
		if (w + dots <= max_w)
			keep = pos;
	}
	u32 end = cut ? keep : len, x = 0;
	prev = TORII_FONT_REPLACEMENT;
	for (pos = 0; pos < end + (cut ? 3 : 0);) {
		u32 g;
		if (pos < end) {
			int gi = text_next_glyph(&font_body, s, len, &pos);
			if (gi < 0)
				continue;
			g = (u32)gi;
		} else {
			pos++;
			g = '.' - TORII_FONT_FIRST;
		}
		const struct torii_glyph *gl = torii_font_glyph(&font_body, g);
		if (torii_kern(&font_body, prev, g))
			x--;
		prev = g;
		const u8 *bits = font_body.bits + gl->offset;
		if (g >= TORII_FONT_SCRIPT) {
			const struct torii_script *sc = script_of(&font_body);
			if (sc)
				bits = sc->bits + (u32)gl->offset * 4;
		}
		for (u32 r = 0; r < gl->rows && gl->top + r < INGAME_TEXT_ROWS; r++) {
			u32 row = 0;
			u32 stride = torii_glyph_row_bytes(gl);
			for (u32 b = 0; b < stride; b++)
				row |= (u32)bits[r * stride + b] << (8 * b);
			for (u32 i = 0; row >> i; i++)
				if ((row >> i & 1) && x + i < max_w)
					out[(gl->top + r) * row_bytes + ((x + i) >> 3)] |= (u8)(1u << ((x + i) & 7));
		}
		x += gl->advance;
	}
	*was_cut = cut;
	return x < max_w ? x : max_w;
}

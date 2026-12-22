// The in-game menu's 1bpp text renderer (source/ingame_text.c): the body
// font's Latin-1 glyphs, and the script glyphs a launch's small font keeps.
#include <string.h>

#include "../../source/engine/font.h"
#include "../../source/engine/script.h"
#include "../../source/engine/text.h"
#include "../../source/ingame_abi.h"
#include "../../source/ingame_text.h"
#include "../kernel/torii_test.h"
#include "tests.h"

static u32 row_bytes(void)
{
	return INGAME_TEXT_W / 8;
}

// The glyph text_next_glyph picks for s, checked against what
// ingame_bits_draw put into out: the width is its advance, the inked pixels
// are its bitmap at its top, and no other pixel is set.
static void check_draw(const char *s, u32 max_w)
{
	vu8 out[INGAME_TEXT_ROWS * INGAME_TEXT_W / 8];
	u32 pos = 0, cut = 0;
	int gi = text_next_glyph(&font_body, s, (u32)strlen(s), &pos);
	CHECK(gi >= 0);
	if (gi < 0)
		return;
	const struct torii_glyph *g = torii_font_glyph(&font_body, (u32)gi);
	u32 width = ingame_bits_draw(out, row_bytes(), s, (u32)strlen(s), max_w, &cut);
	CHECK(!cut);
	CHECK_EQ(width, g->advance);
	if (width != g->advance)
		return;
	const u8 *bits = font_body.bits + g->offset;
	if ((u32)gi >= TORII_FONT_SCRIPT)
		bits = script_of(&font_body)->bits + (u32)g->offset * 4;
	u32 stride = torii_glyph_row_bytes(g);
	u32 want = 0, got = 0;
	for (u32 r = 0; r < INGAME_TEXT_ROWS; r++)
		for (u32 x = 0; x < row_bytes() * 8; x++) {
			u32 bit = x < g->width && r >= g->top && r < g->top + g->rows
					  ? (bits[(r - g->top) * stride + (x >> 3)] >> (x & 7)) & 1
					  : 0;
			got += (out[r * row_bytes() + (x >> 3)] >> (x & 7)) & 1;
			want += bit;
			CHECK_EQ((out[r * row_bytes() + (x >> 3)] >> (x & 7)) & 1, bit);
		}
	CHECK_EQ(got, want);
}

void test_ingame_text(void)
{
	// No pack font: the kernel's own extra glyphs already draw a Polish L
	// as a script glyph, not folded to L (the old Latin-1-only bits_draw).
	script_drop();
	u32 pos = 0;
	CHECK(text_next_glyph(&font_body, "\xC5\x81", 2, &pos) >= (int)TORII_FONT_SCRIPT);
	check_draw("A", INGAME_TEXT_W);
	check_draw("\xC5\x81", INGAME_TEXT_W);

	// The launch subset's rebuilt glyphs also draw: active pack font, keep
	// only Ł, make a small blob, use that, and draw.
	static u8 font[512] ALIGN(4);
	CHECK_EQ(script_use((const u8 *)font_body_extra, font_body_extra_bytes), 1);
	struct script_keep keep;
	script_keep_init(&keep);
	script_keep_add(&keep, "\xC5\x81");
	u32 bytes = script_keep_blob(&keep, font, sizeof(font));
	CHECK(bytes > 0);
	CHECK_EQ(script_use(font, bytes), 1);
	pos = 0;
	CHECK(text_next_glyph(&font_body, "\xC5\x81", 2, &pos) >= (int)TORII_FONT_SCRIPT);
	check_draw("\xC5\x81", INGAME_TEXT_W);
	script_drop();
}

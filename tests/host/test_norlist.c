// The game NOR list's copies and completion marks (source/norlist.c).
#include <stdlib.h>
#include <string.h>

#include "../../source/norlist.h"
#include "../../source/gbk936.h"
#include "../kernel/torii_test.h"
#include "tests.h"

static u8 *new_copy(u32 seq, u32 count)
{
	u8 *record = malloc(NOR_LIST_RECORD);
	memset(record, 0, NOR_LIST_RECORD);
	for (u32 i = 0; i < count; i++)
		record[i * NOR_ENTRY_SIZE] = 'a' + i;
	nor_list_seal(record, seq, count);
	return record;
}

void test_nor_list_copies(void)
{
	u8 *a = new_copy(7, 2), *b = new_copy(8, 3);
	u32 seq = 0;
	CHECK(nor_list_check(a, &seq));
	CHECK_EQ(seq, 7);
	CHECK_EQ(nor_list_pick(a, b), NOR_COPY_B);  // the newer
	CHECK_EQ(nor_list_pick(b, a), NOR_COPY_A);

	// A copy cut off before its trailer, or with a changed byte, isn't whole
	b[NOR_LIST_RECORD - 1] ^= 0xFF;
	CHECK(!nor_list_check(b, &seq));
	CHECK_EQ(nor_list_pick(a, b), NOR_COPY_A);
	b[NOR_LIST_RECORD - 1] ^= 0xFF;
	b[5] ^= 1;
	CHECK_EQ(nor_list_pick(a, b), NOR_COPY_A);
	memset(b, 0xFF, NOR_LIST_RECORD);  // erased
	CHECK_EQ(nor_list_pick(b, a), NOR_COPY_B);
	CHECK_EQ(nor_list_pick(b, b), NOR_COPY_NONE);

	// The same number in both after a save: either will do, A it is
	free(b);
	b = new_copy(7, 2);
	CHECK_EQ(nor_list_pick(a, b), NOR_COPY_A);
	// Numbers wrap
	free(a);
	free(b);
	a = new_copy(0xFFFFFFFF, 1);
	b = new_copy(0, 1);
	CHECK_EQ(nor_list_pick(a, b), NOR_COPY_B);
	// An older kernel's list: entries, no trailer
	free(b);
	b = new_copy(1, 1);
	memset(b + NOR_LIST_BYTES, 0xFF, NOR_LIST_RECORD - NOR_LIST_BYTES);
	CHECK_EQ(nor_list_pick(b, b), NOR_COPY_NONE);
	free(a);
	free(b);
}

void test_nor_list_legacy_names(void)
{
	CHECK_EQ(gbk936_unicode(0x80), 0x20AC);
	CHECK_EQ(gbk936_unicode(0xA1A1), 0x3000);
	CHECK_EQ(gbk936_unicode(0xFFFF), 0);

	// The official EZ-Flash kernel kept these names in CP936/GBK. Torii's
	// list has UTF-8 names, so old bytes need converting once.
	static const char gbk_fire[] = "\xBB\xF0\xD1\xE6\xCE\xC6\xD5\xC2.gba";
	static const char utf_fire[] = "\xE7\x81\xAB\xE7\x84\xB0\xE7\xBA\xB9\xE7\xAB\xA0.gba";
	static const char gbk_gem[] = "\xB1\xA6\xBF\xC9\xC3\xCE \xC2\xCC\xB1\xA6\xCA\xAF.gba";
	static const char utf_gem[] = "\xE5\xAE\x9D\xE5\x8F\xAF\xE6\xA2\xA6 \xE7\xBB\xBF\xE5\xAE\x9D\xE7\x9F\xB3.gba";
	// C2 B7 is both a GBK character and valid two-byte UTF-8 ("路" vs "·").
	static const char gbk_lu[] = "\xC2\xB7.gba";
	static const char utf_lu[] = "\xE8\xB7\xAF.gba";
	static const char ascii[] = "Advance Wars.gba";
	static const char bad[] = "\xC0.gba";
	static const char replacement[] = "\xEF\xBF\xBD.gba";
	u8 entries[NOR_ENTRY_SIZE * 4];
	char *name = (char *)entries;

	memset(entries, 0, sizeof(entries));
	memcpy(entries + 0 * NOR_ENTRY_SIZE, gbk_fire, sizeof(gbk_fire));
	memcpy(entries + 1 * NOR_ENTRY_SIZE, gbk_gem, sizeof(gbk_gem));
	memcpy(entries + 2 * NOR_ENTRY_SIZE, gbk_lu, sizeof(gbk_lu));
	memcpy(entries + 3 * NOR_ENTRY_SIZE, ascii, sizeof(ascii));
	CHECK_EQ(nor_list_names_utf8(entries, 4, 1), 1);
	CHECK(strcmp(name + 0 * NOR_ENTRY_SIZE, utf_fire) == 0);
	CHECK(strcmp(name + 1 * NOR_ENTRY_SIZE, utf_gem) == 0);
	CHECK(strcmp(name + 2 * NOR_ENTRY_SIZE, utf_lu) == 0);
	CHECK(strcmp(name + 3 * NOR_ENTRY_SIZE, ascii) == 0);

	// A Torii list's valid UTF-8 names stay as they are. A list Torii saved
	// before this fix can still hold old bytes: convert those, too.
	memset(entries, 0, sizeof(entries));
	memcpy(entries, utf_fire, sizeof(utf_fire));
	CHECK_EQ(nor_list_names_utf8(entries, 1, 0), 0);
	CHECK(strcmp(name, utf_fire) == 0);
	memcpy(entries, gbk_fire, sizeof(gbk_fire));
	CHECK_EQ(nor_list_names_utf8(entries, 1, 0), 1);
	CHECK(strcmp(name, utf_fire) == 0);
	memcpy(entries, bad, sizeof(bad));
	CHECK_EQ(nor_list_names_utf8(entries, 1, 0), 1);
	CHECK(strcmp(name, replacement) == 0);
}

void test_nor_mark(void)
{
	u8 header[0x20], entry[NOR_ENTRY_SIZE];
	struct nor_mark mark;
	memset(header, 'h', sizeof(header));
	memset(entry, 'e', sizeof(entry));
	nor_mark_make(&mark, 0x40000, 0x60000, header, entry);
	CHECK(nor_mark_check(&mark, 0x40000, 0xA0000, header));
	CHECK(memcmp(mark.entry, entry, sizeof(entry)) == 0);
	// Another game's place, size or header
	CHECK(!nor_mark_check(&mark, 0x20000, 0xA0000, header));
	CHECK(!nor_mark_check(&mark, 0x40000, 0x80000, header));
	header[0x1F] = 'x';
	CHECK(!nor_mark_check(&mark, 0x40000, 0xA0000, header));
	header[0x1F] = 'h';
	// Cut off while programmed: its last word still erased
	mark.crc = 0xFFFFFFFF;
	CHECK(!nor_mark_check(&mark, 0x40000, 0xA0000, header));
	// Not a whole number of blocks
	nor_mark_make(&mark, 0x40000, 0x10000, header, entry);
	CHECK(!nor_mark_check(&mark, 0x40000, 0x50000, header));
}

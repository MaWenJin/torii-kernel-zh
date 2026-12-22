#include "norlist.h"

#include <string.h>

#include "crc32.h"
#include "gbk936.h"

// 1 if s is well-formed UTF-8 (no overlong sequences, surrogates or code
// points past Unicode).
static u32 utf8_valid(const u8 *s)
{
	u32 i = 0;
	while (s[i]) {
		u32 c = s[i++];
		u32 need, cp, k;
		if (c < 0x80)
			continue;
		if (c >= 0xC2 && c <= 0xDF) {
			need = 1;
			cp = c & 0x1F;
		} else if (c >= 0xE0 && c <= 0xEF) {
			need = 2;
			cp = c & 0x0F;
		} else if (c >= 0xF0 && c <= 0xF4) {
			need = 3;
			cp = c & 0x07;
		} else {
			return 0;
		}
		for (k = 0; k < need; k++) {
			c = s[i++];
			if ((c & 0xC0) != 0x80)
				return 0;
			cp = (cp << 6) | (c & 0x3F);
		}
		if (cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF) || (need == 2 && cp < 0x800) ||
		    (need == 3 && cp < 0x10000))
			return 0;
	}
	return 1;
}

// Writes cp as UTF-8 into out (room for three bytes); returns its length.
static u32 utf8_put(u8 *out, u32 cp)
{
	if (cp < 0x80) {
		out[0] = (u8)cp;
		return 1;
	}
	if (cp < 0x800) {
		out[0] = (u8)(0xC0 | (cp >> 6));
		out[1] = (u8)(0x80 | (cp & 0x3F));
		return 2;
	}
	out[0] = (u8)(0xE0 | (cp >> 12));
	out[1] = (u8)(0x80 | ((cp >> 6) & 0x3F));
	out[2] = (u8)(0x80 | (cp & 0x3F));
	return 3;
}

// A CP936/GBK file name to UTF-8 in place. Unknown or invalid codes become
// U+FFFD. A result longer than the field keeps as many whole characters as
// fit. 1 if the name changed.
static u32 convert_name(u8 *name)
{
	static u8 out[NOR_ENTRY_NAME_BYTES];
	u32 i = 0, o = 0;
	while (i < NOR_ENTRY_NAME_BYTES - 1 && name[i]) {
		u32 c = name[i], n = 1, cp;
		u8 enc[3];
		u32 k;
		if (c < 0x80) {
			cp = c;
		} else if (c == 0x80) {
			cp = 0x20AC;
		} else if (c >= 0x81 && c <= 0xFE && i + 1 < NOR_ENTRY_NAME_BYTES - 1 && name[i + 1] >= 0x40 &&
			   name[i + 1] <= 0xFE && name[i + 1] != 0x7F) {
			n = 2;
			cp = gbk936_unicode((c << 8) | name[i + 1]);
			if (!cp)
				cp = 0xFFFD;
		} else {
			cp = 0xFFFD;
		}
		k = utf8_put(enc, cp);
		if (o + k > NOR_ENTRY_NAME_BYTES - 1)
			break;
		memcpy(out + o, enc, k);
		o += k;
		i += n;
	}
	out[o] = 0;
	if (!memcmp(name, out, o + 1))
		return 0;
	memcpy(name, out, o + 1);
	return 1;
}

u32 nor_list_names_utf8(u8 *entries, u32 count, u32 legacy)
{
	u32 changed = 0;
	for (u32 i = 0; i < count; i++) {
		u8 *name = entries + i * NOR_ENTRY_SIZE;
		name[NOR_ENTRY_NAME_BYTES - 1] = 0;
		if (legacy || !utf8_valid(name))
			changed |= convert_name(name);
	}
	return changed;
}

_Static_assert(sizeof(struct nor_list_trailer) == 32, "the trailer is one buffer write");
_Static_assert(sizeof(struct nor_mark) % 32 == 0 && sizeof(struct nor_mark) <= NOR_MARK_SPACE,
	       "the mark is whole buffer writes and fits its space");

void nor_list_seal(void *record, u32 seq, u32 count)
{
	struct nor_list_trailer *t = (struct nor_list_trailer *)((u8 *)record + NOR_LIST_BYTES);
	memset(t, 0, sizeof(*t));
	t->magic = NOR_LIST_MAGIC;
	t->seq = seq;
	t->count = count;
	t->crc = crc32(record, NOR_LIST_RECORD - sizeof(t->crc));
}

u32 nor_list_check(const void *record, u32 *seq)
{
	const struct nor_list_trailer *t = (const struct nor_list_trailer *)((const u8 *)record + NOR_LIST_BYTES);
	if (t->magic != NOR_LIST_MAGIC || t->count > NOR_LIST_ENTRIES ||
	    t->crc != crc32(record, NOR_LIST_RECORD - sizeof(t->crc)))
		return 0;
	*seq = t->seq;
	return 1;
}

u32 nor_list_pick(const void *a, const void *b)
{
	u32 seq_a, seq_b;
	u32 has_a = nor_list_check(a, &seq_a);
	u32 has_b = nor_list_check(b, &seq_b);
	if (has_a && has_b)  // the newer; a save leaves both with the same number
		return (s32)(seq_b - seq_a) > 0 ? NOR_COPY_B : NOR_COPY_A;
	return has_a ? NOR_COPY_A : has_b ? NOR_COPY_B : NOR_COPY_NONE;
}

void nor_mark_make(struct nor_mark *mark, u32 offset, u32 size, const u8 *header, const void *entry)
{
	memset(mark, 0, sizeof(*mark));
	mark->magic = NOR_MARK_MAGIC;
	mark->offset = offset;
	mark->size = size;
	memcpy(mark->header, header, sizeof(mark->header));
	memcpy(mark->entry, entry, sizeof(mark->entry));
	mark->crc = crc32(mark, sizeof(*mark) - sizeof(mark->crc));
}

u32 nor_mark_check(const struct nor_mark *mark, u32 offset, u32 end, const u8 *header)
{
	return mark->magic == NOR_MARK_MAGIC && mark->offset == offset && mark->size == end - offset && mark->size &&
	       !(mark->size & 0x1FFFF) && memcmp(mark->header, header, sizeof(mark->header)) == 0 &&
	       mark->crc == crc32(mark, sizeof(*mark) - sizeof(mark->crc));
}

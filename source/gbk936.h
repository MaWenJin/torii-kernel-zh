// CP936/GBK to Unicode, for the NOR list's old file names (tools/gbk936.py).
#ifndef TORII_GBK936_H
#define TORII_GBK936_H

#include <gba_base.h>

// The Unicode character of a CP936 code: 0x80 (the euro sign), or a double-byte
// code. 0 if the code is invalid or unmapped.
u32 gbk936_unicode(u32 code);

#endif

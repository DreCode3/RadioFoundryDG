// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// The glyph reader (core/ui/fonts.c font_row) on every font: each glyph's rows, read through the rows it borrows from
// glyphs before it (tools/fontconv.py compose), hash to what the converter hashed from the rows before it stored them
// (NAME_ROWS_FNV in each core/ui/fonts/NAME.inc). Built with every font and the Latin-1 glyphs (FONT_BOTH, a language)
#include <stdio.h>
#include "ui/fonts.c"

static int fails;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)

static uint32_t mix(uint32_t h, uint8_t v) { return (h ^ v) * 0x01000193u; }

// As fontconv.py's fnv(): every slot in order, its first row, its row count, its rows
static uint32_t rows_fnv(const font_t *f, unsigned *borrowing)
{
	unsigned slots = 95u + GLYPH_EXTRA_COUNT + (f->latin1 ? 96u : 0u), bytes = (f->w * f->bpp + 7u) / 8u;
	uint32_t h = 0x811C9DC5u;
	*borrowing = 0;
	for (unsigned s = 0; s < slots; s++) {
		const uint8_t *g = f->bits + f->index[s];
		int n = g[1] & 0x7F;
		*borrowing += (g[1] & 0x80u) != 0;
		h = mix(mix(h, g[0]), (uint8_t)n);
		for (int r = 0; r < n; r++) {
			const uint8_t *row = font_row(f, g, r);
			for (unsigned b = 0; b < bytes; b++)
				h = mix(h, row[b]);
		}
	}
	return h;
}

int main(void)
{
	static const struct {
		const char *name;
		const font_t *f;
		uint32_t fnv;
	} fonts[] = {
		{ "spleen_5x8", &font_5x8, SPLEEN_5X8_ROWS_FNV },
		{ "spleen_6x12", &font_6x12, SPLEEN_6X12_ROWS_FNV },
		{ "spleen_8x16", &font_8x16, SPLEEN_8X16_ROWS_FNV },
		{ "spleen_12x24", &font_12x24, SPLEEN_12X24_ROWS_FNV },
		{ "spleen_16x32", &font_16x32, SPLEEN_16X32_ROWS_FNV },
		{ "jbmono_6x12", &font_aa_6x12, JBMONO_6X12_ROWS_FNV },
		{ "jbmono_8x16", &font_aa_8x16, JBMONO_8X16_ROWS_FNV },
		{ "jbmono_9x18", &font_aa_9x18, JBMONO_9X18_ROWS_FNV },
		{ "jbmono_12x24", &font_aa_12x24, JBMONO_12X24_ROWS_FNV },
		{ "jbmono_16x32", &font_aa_16x32, JBMONO_16X32_ROWS_FNV },
	};
	unsigned borrowing_fonts = 0;
	for (size_t i = 0; i < sizeof fonts / sizeof fonts[0]; i++) {
		unsigned borrowing;
		uint32_t h = rows_fnv(fonts[i].f, &borrowing);
		if (h != fonts[i].fnv) {
			printf("FAIL %s: rows hash to 0x%08X, the converter's 0x%08X\n", fonts[i].name, (unsigned)h,
			       (unsigned)fonts[i].fnv);
			fails++;
		}
		borrowing_fonts += borrowing > 0;
	}
	CHECK(borrowing_fonts >= 8);	// the test reads borrowed rows, not only plain glyphs
	// A glyph through font_glyph is the one at its slot: an accented letter, an extra and ASCII
	int top, rows;
	CHECK(font_glyph(&font_aa_16x32, 0xE9, &top, &rows) == font_aa_16x32.bits + font_aa_16x32.index[95 + GLYPH_EXTRA_COUNT + 0xE9 - 0xA0]);
	CHECK(rows == (font_aa_16x32.bits[font_aa_16x32.index[95 + GLYPH_EXTRA_COUNT + 0xE9 - 0xA0] + 1] & 0x7F));
	CHECK(font_glyph(&font_8x16, 0x82, &top, &rows) == font_8x16.bits + font_8x16.index[95 + 2]);
	CHECK(font_glyph(&font_5x8, 'A', &top, &rows) == font_5x8.bits + font_5x8.index['A' - 0x20]);
	if (fails) {
		printf("fontRowsTest: %d failures\n", fails);
		return 1;
	}
	printf("fontRowsTest: ok\n");
	return 0;
}

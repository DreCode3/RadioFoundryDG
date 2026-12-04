// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// CS120D bring-up screen: the drawing (bringup_screen.h). Text is the core's 5x8 font, four lines of 25 characters
#include "bringup_screen.h"
#include "cs120d.h"
#include "ui/font.h"
#include "ui/fmt.h"

#include <string.h>

#define LINE_H		8u
#define COLS_TEXT	(BRINGUP_W / 5u)

static const char *const key_name[KEY_COUNT] = {
	"0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "*", "#",
	"F1", "F2", "F3", "F4", "F5", "F6", "SK1", "SK2", "Top", "PTT",
};

static void pixel(uint8_t *fb, unsigned x, unsigned y)
{
	if (x < BRINGUP_W && y < BRINGUP_H) {
		fb[y * (BRINGUP_W / 8u) + x / 8u] |= (uint8_t)(0x80u >> (x & 7u));
	}
}

static void fill(uint8_t *fb, unsigned x, unsigned y, unsigned w, unsigned h)
{
	for (unsigned j = 0; j < h; j++) {
		for (unsigned i = 0; i < w; i++) {
			pixel(fb, x + i, y + j);
		}
	}
}

static void text(uint8_t *fb, unsigned x, unsigned y, const char *s)
{
	const font_t *f = &font_5x8;
	for (; *s != '\0' && x + f->w <= BRINGUP_W; s++, x += f->w) {
		int top, rows;
		const uint8_t *g = font_glyph(f, (uint8_t)*s, &top, &rows);
		if (g == NULL) {
			continue;
		}
		for (int r = 0; r < rows; r++) {
			for (unsigned c = 0; c < f->w; c++) {
				if (g[r] & (0x80u >> c)) {
					pixel(fb, x + c, y + (unsigned)(top + r));
				}
			}
		}
	}
}

void cs120d_bringup_pattern(uint8_t fb[BRINGUP_FB_BYTES])
{
	memset(fb, 0, BRINGUP_FB_BYTES);
	fill(fb, 0, 0, BRINGUP_W, 1);
	fill(fb, 0, BRINGUP_H - 1u, BRINGUP_W, 1);
	fill(fb, 0, 0, 1, BRINGUP_H);
	fill(fb, BRINGUP_W - 1u, 0, 1, BRINGUP_H);
	fill(fb, 2, 2, 6, 6);
	text(fb, 11, 1, "TOP LEFT");
	text(fb, 11, 12, "RadioFoundry bring-up");
	for (unsigned x = 16; x < BRINGUP_W; x += 16) {
		unsigned h = (x % 64u) == 0 ? 7u : 3u;
		fill(fb, x, BRINGUP_H - 1u - h, 1, h);
	}
}

void cs120d_bringup_key_names(uint32_t mask, char *out, uint8_t len)
{
	sbuf_t b;
	sb_init(&b, out, len);
	bool any = false;
	for (uint8_t k = 0; k < KEY_COUNT; k++) {
		if (mask & (1u << k)) {
			if (any) {
				sb_chr(&b, ' ');
			}
			sb_str(&b, key_name[k]);
			any = true;
		}
	}
	if (!any) {
		sb_chr(&b, '-');
	}
}

void cs120d_bringup_readings(uint8_t fb[BRINGUP_FB_BYTES], const cs120d_bringup_t *s)
{
	char line[COLS_TEXT + 1u];
	sbuf_t b;
	memset(fb, 0, BRINGUP_FB_BYTES);

	sb_init(&b, line, sizeof line);
	sb_str(&b, "Key ");
	cs120d_bringup_key_names(s->keys, line + 4, (uint8_t)(sizeof line - 4u));
	text(fb, 1, 0 * LINE_H, line);

	sb_init(&b, line, sizeof line);
	sb_str(&b, "Raw ");
	sb_hex(&b, s->raw, 7);
	sb_str(&b, " Sw ");
	sb_hex(&b, s->sw, 1);
	text(fb, 1, 1 * LINE_H, line);

	sb_init(&b, line, sizeof line);
	sb_str(&b, "Bat ");
	sb_u32(&b, s->batt, 4);
	sb_str(&b, " Pwr ");
	sb_u32(&b, s->pwr, 4);
	text(fb, 1, 2 * LINE_H, line);

	sb_init(&b, line, sizeof line);
	sb_str(&b, "Flash ");
	sb_hex(&b, s->flash_id, 6);
	sb_str(&b, s->flash_ok ? " ok" : " none");
	text(fb, 1, 3 * LINE_H, line);
}

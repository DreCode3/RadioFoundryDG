// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// The CS120D bring-up screen's drawing (bringup_screen.c): the pattern's border, corner square and ruler, the key
// names, and the four reading lines, each in its own eight rows
#include "bringup_screen.h"
#include "cs120d.h"

#include <stdio.h>
#include <string.h>

static int fails;

#define CHECK(c, ...)                                   \
	do {                                            \
		if (!(c)) {                             \
			printf("FAIL %s:%d: ", __FILE__, __LINE__); \
			printf(__VA_ARGS__);            \
			printf("\n");                   \
			fails++;                        \
		}                                       \
	} while (0)

static int px(const uint8_t *fb, unsigned x, unsigned y)
{
	return (fb[y * (BRINGUP_W / 8u) + x / 8u] >> (7u - (x & 7u))) & 1;
}

static unsigned ink(const uint8_t *fb, unsigned x0, unsigned y0, unsigned w, unsigned h)
{
	unsigned n = 0;
	for (unsigned y = y0; y < y0 + h; y++)
		for (unsigned x = x0; x < x0 + w; x++)
			n += (unsigned)px(fb, x, y);
	return n;
}

static void test_pattern(void)
{
	uint8_t fb[BRINGUP_FB_BYTES + 1];
	fb[BRINGUP_FB_BYTES] = 0xA5;
	cs120d_bringup_pattern(fb);
	CHECK(fb[BRINGUP_FB_BYTES] == 0xA5, "wrote past the frame");
	for (unsigned x = 0; x < BRINGUP_W; x++)
		CHECK(px(fb, x, 0) && px(fb, x, BRINGUP_H - 1), "border row at column %u", x);
	for (unsigned y = 0; y < BRINGUP_H; y++)
		CHECK(px(fb, 0, y) && px(fb, BRINGUP_W - 1, y), "border column at row %u", y);
	CHECK(ink(fb, 2, 2, 6, 6) == 36, "the corner square");
	CHECK(ink(fb, 11, 1, 40, 8) > 30, "TOP LEFT has ink");
	CHECK(ink(fb, BRINGUP_W - 40, 2, 38, 8) == 0, "nothing in the top right but the border");
	CHECK(px(fb, 16, BRINGUP_H - 4) && !px(fb, 16, BRINGUP_H - 5), "a short tick at 16");
	CHECK(px(fb, 64, BRINGUP_H - 8) && !px(fb, 64, BRINGUP_H - 9), "a tall tick at 64");
	CHECK(!px(fb, 17, BRINGUP_H - 2), "no tick between");
}

static void test_key_names(void)
{
	char s[32];
	cs120d_bringup_key_names(0, s, sizeof s);
	CHECK(strcmp(s, "-") == 0, "no key: '%s'", s);
	cs120d_bringup_key_names((1u << KEY_1) | (1u << KEY_F2) | (1u << KEY_PTT), s, sizeof s);
	CHECK(strcmp(s, "1 F2 PTT") == 0, "three keys: '%s'", s);
	cs120d_bringup_key_names((1u << KEY_STAR) | (1u << KEY_HASH) | (1u << KEY_TOP), s, sizeof s);
	CHECK(strcmp(s, "* # Top") == 0, "symbols: '%s'", s);
	char small[8];
	memset(small, 'x', sizeof small);
	cs120d_bringup_key_names((1u << KEY_COUNT) - 1u, small, 6);
	CHECK(strlen(small) == 5 && small[6] == 'x', "cut to fit: '%s'", small);
}

static void test_readings(void)
{
	cs120d_bringup_t s = { .keys = 1u << KEY_5, .raw = 0x1000020u, .sw = 0x9, .batt = 812, .pwr = 1023,
			       .flash_id = 0xEF4018u, .flash_ok = true };
	uint8_t a[BRINGUP_FB_BYTES + 1], b[BRINGUP_FB_BYTES + 1];
	a[BRINGUP_FB_BYTES] = 0xA5;
	cs120d_bringup_readings(a, &s);
	CHECK(a[BRINGUP_FB_BYTES] == 0xA5, "wrote past the frame");
	for (unsigned line = 0; line < 4; line++)
		CHECK(ink(a, 0, line * 8u, BRINGUP_W, 8) > 20, "line %u has text", line);

	// each reading changes its own line and no other
	struct {
		cs120d_bringup_t t;
		unsigned line;
	} cases[4];
	for (unsigned i = 0; i < 4; i++)
		cases[i].t = s;
	cases[0].t.keys = 1u << KEY_F6, cases[0].line = 0;
	cases[1].t.sw = 0x3, cases[1].line = 1;
	cases[2].t.batt = 7, cases[2].line = 2;
	cases[3].t.flash_ok = false, cases[3].line = 3;
	for (unsigned i = 0; i < 4; i++) {
		cs120d_bringup_readings(b, &cases[i].t);
		for (unsigned line = 0; line < 4; line++) {
			bool same = memcmp(a + line * 8u * 16u, b + line * 8u * 16u, 8u * 16u) == 0;
			CHECK(same == (line != cases[i].line), "case %u: line %u %s", i, line,
			      same ? "unchanged" : "changed");
		}
	}
}

int main(void)
{
	test_pattern();
	test_key_names();
	test_readings();
	if (fails) {
		printf("cs120dBringupTest: %d failure(s)\n", fails);
		return 1;
	}
	printf("cs120dBringupTest: all passed\n");
	return 0;
}

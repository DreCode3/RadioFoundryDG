// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// The panels icon masks a switch leaves out (core/ui/themes/panels/panels_icons.h, tools/profile_icons.py). An icon
// only Settings > groups or roaming draws is built only with CONFIG_UI_SETTINGS or CONFIG_DMR_ROAMING, so a build
// without the feature carries none of its bytes; every other icon keeps its ID and draws the same pixels.
// tests/host/Makefile builds this file once per switch-off configuration (-DVARIANT=<name>, the tables of that
// build) and once with every switch on (the reference and the checks).
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "config.h"
#include "ui/ui_screens.h"
#include "ui/themes/panels/panels_icons.h"

typedef struct {
	const uint8_t *bits;
	size_t size;
	const panels_icon_t *icons;
	const void *scan, *roam_dot;	// referenced, so the build has no unused table
} icon_set_view_t;

typedef struct {
	bool settings, roaming;		// the switches it was built with
	icon_set_view_t full, compact;
} icon_tables_t;

#if CONFIG_DMR_ROAMING
#define ROAM_DOT(s)	panels_roam_dot##s
#else
#define ROAM_DOT(s)	NULL
#endif
#define TABLES	{ CONFIG_UI_SETTINGS, CONFIG_DMR_ROAMING, \
	{ panels_icon_bits, sizeof panels_icon_bits, panels_icons, panels_scan_steps, ROAM_DOT() }, \
	{ panels_icon_bits_s, sizeof panels_icon_bits_s, panels_icons_s, panels_scan_steps_s, ROAM_DOT(_s) } }

#ifdef VARIANT
const icon_tables_t VARIANT = TABLES;
#else
extern const icon_tables_t no_settings, no_roaming, neither;
static const icon_tables_t all_on = TABLES;

static int fails;
#define CHECK(c, ...) do { if (!(c)) { printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); \
	printf("\n"); fails++; } } while (0)

// The icons only one feature draws: Settings > groups and Find (ui_menus.c) and the roaming mark (panels.c)
static bool settings_only(int id)
{
	switch (id) {
	case UI_MENU_ICON_AUDIO: case UI_MENU_ICON_DISPLAY: case UI_MENU_ICON_CALL: case UI_MENU_ICON_KEYS:
	case UI_MENU_ICON_RADIO: case UI_MENU_ICON_TONES: case UI_MENU_ICON_POWER: case UI_MENU_ICON_FIND:
	case UI_MENU_ICON_RECEIVE:
		return true;
	default:
		return false;
	}
}

static bool roaming_only(int id)
{
	return id == PANELS_ICON_RING || id == PANELS_ICON_DOT || id == PANELS_ICON_HALO;
}

static size_t mask_bytes(const panels_icon_t *ic)
{
	return (size_t)(ic->w + 3) / 4u * ic->h;
}

static void check_set(const char *name, const icon_tables_t *t, const icon_set_view_t *v, const icon_set_view_t *ref)
{
	size_t built = 0;
	for (int id = UI_MENU_ICON_AUDIO; id < PANELS_ICON_COUNT; id++) {
		const panels_icon_t *ic = &v->icons[id], *r = &ref->icons[id];
		bool out = (settings_only(id) && !t->settings) || (roaming_only(id) && !t->roaming);
		if (out) {
			CHECK(ic->w == 0 && ic->h == 0, "%s: icon %d is built without its feature", name, id);
			continue;
		}
		CHECK(ic->w == r->w && ic->h == r->h && ic->dx == r->dx && ic->dy == r->dy, "%s: icon %d's box", name, id);
		CHECK(ic->at + mask_bytes(ic) <= v->size, "%s: icon %d past the masks", name, id);
		if (ic->at + mask_bytes(ic) <= v->size && ic->w == r->w && ic->h == r->h)
			CHECK(!memcmp(v->bits + ic->at, ref->bits + r->at, mask_bytes(r)), "%s: icon %d's pixels", name, id);
		built += mask_bytes(ic);
	}
	CHECK(built == v->size, "%s: %zu mask bytes, %zu of them drawn", name, v->size, built);
}

static void check(const char *name, const icon_tables_t *t)
{
	char set[48];
	snprintf(set, sizeof set, "%s, 24 px", name);
	check_set(set, t, &t->full, &all_on.full);
	snprintf(set, sizeof set, "%s, 20 px", name);
	check_set(set, t, &t->compact, &all_on.compact);
}

int main(void)
{
	CHECK(all_on.settings && all_on.roaming, "the reference is built with every switch on");
	check("all on", &all_on);
	check("UI_SETTINGS=0", &no_settings);
	check("DMR_ROAMING=0", &no_roaming);
	check("both off", &neither);
	// Both switches off leave out every byte either leaves out
	CHECK(all_on.full.size - neither.full.size == (all_on.full.size - no_settings.full.size) +
	      (all_on.full.size - no_roaming.full.size), "the switches' bytes add up");
	printf("panelsIconsTest: %d fails (24 px masks %zu B, %zu B without Settings, %zu B without roaming)\n", fails,
	       all_on.full.size, no_settings.full.size, no_roaming.full.size);
	return fails != 0;
}
#endif

// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// The panels theme (CONFIG_UI_THEME_PANELS): one status strip of drawn marks on every screen, rows as rounded panels
// of one height, a soft key bar of two labels, Day and Night palettes, the Commercial and Amateur Home layouts. Its ops
// (ui_theme.h) are at the end; what they share with the reference theme's comes from ui_screens.c. Its files, by area:
// this one has the layouts' metrics, the palettes, the panes, the ops and the descriptor; panels_strip.c the status
// strip, Home's mode bar, titles and the banner; panels_bar.c the soft key bar and the hint row; panels_home.c Home;
// panels_list.c the lists, grid tiles and Quick; panels_int.h what they share
#include "config.h"
#if CONFIG_UI_THEME_PANELS
#include "panels_int.h"

#if !PANELS_ONE_LAYOUT
bool panels_small(void)
{
	return GFX_MAX_ROWS < UI_TALL_PX ||
		(PANELS_COMPACT_BUILT && (gfx_height() < UI_TALL_PX || gfx_width() < PANELS_FULL_W));
}

const panels_metrics_t *panels_m(void)
{
	return panels_small() ? &panels_compact : &panels_full;
}
#endif

color_t panels_bar_fg;	// the bottom row's text
color_t panels_row_bg, panels_row_focus, panels_accent;
color_t panels_gutter;	// Home's background, around its panes
color_t panels_neg;	// a destructive choice (UI_ITEM_NEG): bright red
color_t panels_changed;	// a value changed from the one stored (UI_ITEM_CHANGED): bright green

// The profile look's Day and Night palettes, and its colors outside the shared tokens (index: night)
typedef struct {
	color_t row_bg, row_focus, accent, bar_fg, gutter, neg, changed;
} panels_extra_colors_t;
static const ui_colors_t panels_palettes[] = {	// by UI_PALETTE_*
	{ .bg = RGB565(220, 234, 244), .fg = RGB565(23, 40, 53), .dim = RGB565(53, 78, 101),
	  .line = RGB565(171, 195, 216), .tx = RGB565(189, 41, 41), .rx = RGB565(20, 101, 59),
	  .warn = RGB565(122, 86, 0), .idle = RGB565(53, 78, 101), .pill_fg = RGB565(255, 255, 255),
	  .pill_dark_fg = RGB565(255, 255, 255), .focus = RGB565(194, 217, 237), .hint_bg = RGB565(36, 79, 136),
	  .priv = RGB565(29, 97, 165), .idle_fg = RGB565(255, 255, 255), .focus_fg = RGB565(23, 40, 53),
	  .chnum = RGB565(53, 78, 101), .strip_bg = RGB565(244, 248, 252), .strip_warn = RGB565(122, 86, 0),
	  .edit = RGB565(36, 79, 136) },
	{ .bg = RGB565(17, 26, 36), .fg = RGB565(237, 242, 247), .dim = RGB565(180, 194, 209),
	  .line = RGB565(74, 97, 121), .tx = RGB565(255, 119, 119), .rx = RGB565(116, 216, 153),
	  .warn = RGB565(245, 198, 104), .idle = RGB565(180, 194, 209), .pill_fg = RGB565(0, 0, 0),
	  .pill_dark_fg = RGB565(0, 0, 0), .focus = RGB565(38, 61, 85), .hint_bg = RGB565(29, 54, 86),
	  .priv = RGB565(130, 188, 255), .idle_fg = RGB565(0, 0, 0), .focus_fg = RGB565(237, 242, 247),
	  .chnum = RGB565(180, 194, 209), .strip_bg = RGB565(25, 38, 52), .strip_warn = RGB565(245, 198, 104),
	  .edit = RGB565(152, 191, 231) },
};
// The reds and greens read at least 4.8:1 (Day) and 5.9:1 (Night) on the screen's ground, the greens more than the
// reds on the rows and the focus too: Day #007018 5.1:1 on the ground, 4.5 on a row, 3.8 on the focus (#CC0000:
// 4.8, 4.3, 3.5); Night #60E070 10.8, 8.7, 5.4 (#FF6060: 6.1, 4.9, 3.1)
static const panels_extra_colors_t panels_extra_colors[] = {
	{ RGB565(205, 223, 237), RGB565(174, 204, 231), RGB565(36, 79, 136), RGB565(255, 255, 255),
	  RGB565(155, 183, 207), RGB565(204, 0, 0), RGB565(0, 112, 24) },
	{ RGB565(30, 46, 63), RGB565(48, 76, 102), RGB565(152, 191, 231), RGB565(237, 242, 247), RGB565(8, 15, 23),
	  RGB565(255, 96, 96), RGB565(96, 224, 112) },
};

// The colors outside the shared tokens go with the palette (UI_PALETTE_*), the only option the op takes
static void panels_colors(ui_colors_t *c, uint8_t palette)
{
	(void)c;
	panels_row_bg = panels_extra_colors[palette].row_bg;
	panels_row_focus = panels_extra_colors[palette].row_focus;
	panels_accent = panels_extra_colors[palette].accent;
	panels_bar_fg = panels_extra_colors[palette].bar_fg;
	panels_gutter = panels_extra_colors[palette].gutter;
	panels_neg = panels_extra_colors[palette].neg;
	panels_changed = panels_extra_colors[palette].changed;
}

// A color display (monochrome has no color for the panes) with a drawable area of at least 158 x 127 (a 160 x 128 panel
// whose bezel hides a row and two columns): three list rows under the strip, the title and the soft key bar in the
// compact layout, where the build has it; else at least 220 x 200, the full layout's
static bool panels_fits(void)
{
	return CONFIG_UI_COLOR && gfx_bpp() > 1 && gfx_width() >= 158 && gfx_height() >= 127 &&
		(PANELS_COMPACT_BUILT || (gfx_width() >= PANELS_FULL_W && gfx_height() >= UI_TALL_PX));
}

void panels_pane(int y, int h, color_t ink)
{
	static const uint8_t corner[] = { 5, 3, 2, 1, 1 };
	const int x = panels_m()->inset, w = gfx_width() - 2 * x;
	const int r = sizeof corner;
	gfx_fill(x, y + r, w, h - 2 * r, ink);
	for (int i = 0; i < r; i++) {
		int inset = corner[i], top = y + i, bottom = y + h - 1 - i;
		gfx_hline(x + inset, top, w - 2 * inset, ink);
		gfx_hline(x + inset, bottom, w - 2 * inset, ink);
		gfx_coverage_pixel(x + inset - 1, top, ink, 1);
		gfx_coverage_pixel(x + w - inset, top, ink, 1);
		gfx_coverage_pixel(x + inset - 1, bottom, ink, 1);
		gfx_coverage_pixel(x + w - inset, bottom, ink, 1);
	}
}

int panels_footer_top(void)
{
	const panels_metrics_t *m = panels_m();
	return gfx_height() - m->inset - m->footer_h;
}

// The reference theme's fonts, none smaller than 8x16 (the screens the shared code draws use tiny for their smallest
// text), its own strip, and the bottom row from the hint row's top: what a screen lays out stays clear of both. The
// compact layout's text is all 8x16 but Home's channel name (12x24): the reference theme's fonts for the display class
// are smaller there
static void panels_layout(ui_layout_t *L)
{
	ui_layout_fonts(L, true);	// the anti-aliased glyphs, also where the original look keeps the bitmap ones
	if (panels_small()) {
		L->tiny = L->small = L->medium = &font_aa_8x16;
		L->large = &font_aa_12x24;
	}
	if (L->tiny->h < L->small->h)
		L->tiny = L->small;
	ui_layout_regions(L, panels_m()->band_h, panels_hint_y());
	// With Hint row off a compact screen's rows may run to the bar, as its lists do (panels_list_end); the full
	// layout keeps the row's room either way
	if (panels_small())
		L->free_y = panels_footer_top() - panels_m()->bar_gap;
}

// The compact layout's strip has no room for the GPS clock (panels_clock): it never draws it, so Settings > Display
// leaves out its row there
static bool panels_shows(uint16_t opt)
{
	return opt != UI_THEME_OPT_GPS_CLOCK || !panels_small();
}

// The ops left NULL are the reference theme's
static const ui_theme_ops_t panels_ops = {
	.layout = panels_layout,
	.colors = panels_colors,
	.top = panels_top,
	.bottom = panels_bottom,
	.banner = panels_banner,
	.home = panels_home,
#if CONFIG_DUAL_WATCH
	.home_dual = panels_home_dual,
#endif
	.quick = panels_quick,
	.list_head = panels_list_head,
	.list_geom = panels_list_geom,
	.cell = panels_cell,
	.scroll = panels_scroll,
	.animate = panels_animate,
};

const ui_theme_t ui_theme_panels = {
	.palettes = panels_palettes,
	.palette_count = sizeof panels_palettes / sizeof panels_palettes[0],
	.id = UI_THEME_ID_PANELS,
	.name = TRN(SET_VALUE_THEME_PANELS, "Panels"),
	// Its talk line leads with a talkgroup's name ("USA · TG 3100"), so a radio that starts in it starts so
	// Its bottom row names the soft keys, so it stays with Hint row off (only the hint line goes)
	// A confirmation too long for its screen shows its whole text first: no text smaller than 8x16 here
	.options = UI_THEME_OPT_DAY_NIGHT | UI_THEME_OPT_LAYOUT | UI_THEME_OPT_GPS_CLOCK | UI_THEME_OPT_NAME_FIRST |
		UI_THEME_OPT_SOFT_KEYS | UI_THEME_OPT_BODY_FIRST,
	.ops = &panels_ops,
	.fits = panels_fits,
	.shows = panels_shows,
};
#endif

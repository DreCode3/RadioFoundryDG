// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// The panels theme (CONFIG_UI_THEME_PANELS): one status strip of drawn marks on every screen, rows as rounded panels
// of one height, a soft key bar of two labels, Day and Night palettes, the Commercial and Amateur Home layouts. Its ops
// (ui_theme.h) are at the end; what they share with the reference theme's comes from ui_screens.c
#include "config.h"
#if CONFIG_UI_THEME_PANELS
#include <string.h>
#include "board.h"
#include "ui/ui_screens.h"
#include "ui/ui_theme.h"
#include "ui/fmt.h"
#include "ui/i18n.h"
#include "ui/ui_svc.h"
#include "ui/cjk_font.h"
#include "codeplug/codeplug_modes.h"
#include "panels_icons.h"

#define PANELS_ACCENT_W 4	// the focus's accent bar
#define PANELS_MODE_H 24	// Home's mode bar

// The metrics of the two layouts. The full one is the 310 x 240 display's, for a display at least PANELS_FULL_W across
// and UI_TALL_PX high (220 x 310 holds it). The compact one is for the others (158 x 127 to 220 x 176), where the full
// one leaves no list rows or cuts its tiles' labels: an 18 px strip with its marks at 0.8x
// (the 16 px icons, panels_icons.h) and its words in 8x16, every list, title, bar and hint in 8x16, rows and the bar
// 18 px, 6 px margins, no mode bar on Home (its mode in the strip) and no GPS clock
typedef struct {
	uint8_t band_h;		// the status strip, the same on every screen
	uint8_t pane_y;		// ... its pane's top
	uint8_t strip_x;	// its marks from the screen's edges: inside its pane's rounded ends
	uint8_t scale;		// its marks, in eighths of their drawn size
	uint8_t battery_scale;	// the battery's: its 18 units high fit inside the strip's pane
	uint8_t inset;		// the panes from the screen's edges
	uint8_t footer_h;	// the soft key bar
	uint8_t bar_gap;	// between the hint row and the bar
	uint8_t bar_margin;	// the bar's labels from its ends
	uint8_t title_pad, title_pad_below;	// above and below a title, in its row of the medium font's height
	uint8_t margin;		// text from the screen's edges: titles, the hint row, Home's lines
	uint8_t row_h;		// one row height for every list
	uint8_t row_gap;	// between a row's panel and the next one's
	uint8_t list_x;		// a list's rows from the screen's edges
	uint8_t text_x;		// a row's text from its left edge: clear of the accent bar
	uint8_t home_gap;	// Home's channel pane above the bar
} panels_metrics_t;
static const panels_metrics_t panels_full = { 29, 2, 10, 12, 10, 4, 32, 2, 11, 3, 3, 15, 26, 2, 7, 10, 3 };
static const panels_metrics_t panels_compact = { 18, 1, 6, 8, 7, 2, 18, 1, 6, 1, 0, 6, 18, 1, 3, 8, 2 };

// The compact layout: on a display under UI_TALL_PX high or narrower than PANELS_FULL_W, and always in a build whose
// frame buffer has fewer rows (GFX_MAX_ROWS), which then leaves the full layout's code and icons out; never in a build
// whose panel has at least that many (GFX_MIN_ROWS), which leaves the compact one's out
#define PANELS_FULL_W		220
#define PANELS_COMPACT_BUILT	(GFX_MIN_ROWS < UI_TALL_PX)
static bool panels_small(void)
{
	return GFX_MAX_ROWS < UI_TALL_PX ||
		(PANELS_COMPACT_BUILT && (gfx_height() < UI_TALL_PX || gfx_width() < PANELS_FULL_W));
}

static const panels_metrics_t *panels_m(void)
{
	return panels_small() ? &panels_compact : &panels_full;
}

static color_t panels_bar_fg;	// the bottom row's text
static color_t panels_row_bg, panels_row_focus, panels_accent;
static color_t panels_gutter;	// Home's background, around its panes
static color_t panels_neg;	// a destructive choice (UI_ITEM_NEG): bright red
static color_t panels_changed;	// a value changed from the one stored (UI_ITEM_CHANGED): bright green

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

typedef struct { int x, y, scale; } panels_mark_pos_t;

static unsigned panels_mask_coverage(const uint8_t *mask, int stride, int x, int y)
{
	return (mask[y * stride + x / 4] >> (2 * (x % 4))) & 3u;
}

static void panels_mask(int x, int y, const uint8_t *mask, int w, int h, color_t ink)
{
	int stride = (w + 3) / 4;
	for (int dy = 0; dy < h; dy++)
		for (int dx = 0; dx < w; dx++) {
			unsigned coverage = panels_mask_coverage(mask, stride, dx, dy);
			if (coverage)
				gfx_coverage_pixel(x + dx, y + dy, ink, coverage);
		}
}

// The icon family (panels_icons.h, from tools/profile_icons.py) in the layout's size: the 24 px set, or the 16 px one
// (on a 20 px canvas) in the compact layout. Each a separate constant, so a build with one layout keeps one set
typedef struct {
	const uint8_t *bits;
	const panels_icon_t *icons;
	const uint8_t *scan_steps;
#if CONFIG_DMR_ROAMING
	const int8_t (*roam_dot)[2];
#endif
	uint8_t canvas;
} panels_icon_set_t;
static const panels_icon_set_t panels_icons_full = { panels_icon_bits, panels_icons, panels_scan_steps,
#if CONFIG_DMR_ROAMING
	panels_roam_dot,
#endif
	PANELS_ICON_CANVAS };
static const panels_icon_set_t panels_icons_compact = { panels_icon_bits_s, panels_icons_s, panels_scan_steps_s,
#if CONFIG_DMR_ROAMING
	panels_roam_dot_s,
#endif
	PANELS_ICON_CANVAS_S };

static const panels_icon_set_t *panels_set(void)
{
	return panels_small() ? &panels_icons_compact : &panels_icons_full;
}

// One icon of the family: the strip's marks and the menus' icons, in one ink. Its canvas at x, y
static void panels_icon(int id, int x, int y, color_t ink)
{
	const panels_icon_set_t *set = panels_set();
	const panels_icon_t *ic = &set->icons[id];
	panels_mask(x + ic->dx, y + ic->dy, set->bits + ic->at, ic->w, ic->h, ink);
}

// ... in the status strip: its ink from x, the item's left edge, its canvas centered on the pane's center cy
static void panels_strip_icon(int id, int x, int cy, color_t ink)
{
	const panels_icon_set_t *set = panels_set();
	panels_icon(id, x - set->icons[id].dx, cy - set->canvas / 2, ink);
}

static int panels_icon_w(int id)
{
	return panels_set()->icons[id].w;
}

static int panels_px(int n, int scale) { return n * scale / 8; }

static void panels_block(panels_mark_pos_t at, int x, int y, int w, int h, color_t ink)
{
	int dx = panels_px(x, at.scale), dy = panels_px(y, at.scale);
	gfx_fill(at.x + dx, at.y + dy, panels_px(x + w, at.scale) - dx, panels_px(y + h, at.scale) - dy, ink);
}

static void panels_round_fill(int x, int y, int w, int h, color_t ink)
{
	gfx_round_fill(x, y, w, h, ink);
	if (w >= 3 && h >= 3) {
		gfx_coverage_pixel(x, y, ink, 1);
		gfx_coverage_pixel(x + w - 1, y, ink, 1);
		gfx_coverage_pixel(x, y + h - 1, ink, 1);
		gfx_coverage_pixel(x + w - 1, y + h - 1, ink, 1);
	}
}

static void panels_pane(int y, int h, color_t ink)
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

static int panels_footer_top(void)
{
	const panels_metrics_t *m = panels_m();
	return gfx_height() - m->inset - m->footer_h;
}

static void panels_round_block(panels_mark_pos_t at, int x, int y, int w, int h, color_t ink)
{
	int dx = panels_px(x, at.scale), dy = panels_px(y, at.scale);
	panels_round_fill(at.x + dx, at.y + dy, panels_px(x + w, at.scale) - dx, panels_px(y + h, at.scale) - dy, ink);
}

#ifdef GFX_FIT_TRACE
// 1-bit marks scaled with rounded corners: the simulator's examples (Bluetooth, recording, the TA arrow)
typedef struct { uint32_t left, right; } panels_subrow_t;

// Round the four subpixels of a mask corner only when the edge turns in both directions.
// Straight stems, isolated points, and the gaps between parallel strokes keep their coverage.
static panels_subrow_t panels_subrow(const uint32_t *rows, int h, int sample)
{
	int y = sample / 2;
	uint32_t above = y > 0 ? rows[y - 1] : 0;
	uint32_t below = y + 1 < h ? rows[y + 1] : 0;
	uint32_t center = rows[y];
	uint32_t left = center >> 1, right = center << 1;
	uint32_t adjacent = (sample & 1) ? below : above;
	uint32_t corners = (above ^ below) & (left ^ right) & (center ^ adjacent);
	return (panels_subrow_t){ center ^ (corners & ~(left ^ adjacent)),
		center ^ (corners & ~(right ^ adjacent)) };
}

static unsigned panels_coverage(panels_subrow_t upper, panels_subrow_t lower, int a, int b, int w)
{
	uint32_t bit_a = 1u << (w - 1 - a / 2), bit_b = 1u << (w - 1 - b / 2);
	unsigned hits = ((a & 1 ? upper.right : upper.left) & bit_a) != 0;
	hits += ((a & 1 ? lower.right : lower.left) & bit_a) != 0;
	hits += ((b & 1 ? upper.right : upper.left) & bit_b) != 0;
	hits += ((b & 1 ? lower.right : lower.left) & bit_b) != 0;
	return (hits * 3 + 2) / 4;
}

static void panels_bitmap(int x, int y, const uint32_t *rows, int w, int h, int width, int height, color_t ink)
{
	for (int dy = 0; dy < height; dy++) {
		panels_subrow_t upper = panels_subrow(rows, h, (4 * dy + 1) * h / (2 * height));
		panels_subrow_t lower = panels_subrow(rows, h, (4 * dy + 3) * h / (2 * height));
		for (int dx = 0; dx < width; dx++) {
			int a = width == w ? 2 * dx : (4 * dx + 1) * w / (2 * width);
			int b = width == w ? 2 * dx + 1 : (4 * dx + 3) * w / (2 * width);
			unsigned coverage = panels_coverage(upper, lower, a, b, w);
			if (coverage)
				gfx_coverage_pixel(x + dx, y + dy, ink, coverage);
		}
	}
}

#define PANELS_HEIGHT(mark) (sizeof(mark) / sizeof((mark)[0]))
#define PANELS_SCALED_PIXELS(x, y, mark, w, width, height, ink) \
	panels_bitmap(x, y, mark, w, PANELS_HEIGHT(mark), width, height, ink)
#define PANELS_PIXELS(x, y, mark, w, ink) \
	PANELS_SCALED_PIXELS(x, y, mark, w, w, PANELS_HEIGHT(mark), ink)
#endif

enum {
	PANELS_DIRECT_W = 19, PANELS_BT_W = 24,
	PANELS_DUAL_W = 26,	// dual watch's two boxes
};

#if CONFIG_DMR_ROAMING
// The roaming ring with its dot at any of its places: the canvas's live width
static int panels_orbit_w(void)
{
	return panels_set()->canvas - 4;
}
#endif

static void panels_native_caps(const font_t *font, int x, int cy, const char *label, color_t ink);

#if CONFIG_DUAL_WATCH
// Dual watch: A and B in 8x16 capitals, each in a rounded box 20 px high (16 in the compact strip), the selected pane's
// filled
static void panels_dual_mark(int x, int cy, const ui_state_t *s, color_t ink)
{
	int h = panels_small() ? 16 : 20;
	for (int i = 0; i < 2; i++) {
		int bx = x + i * 14;
		bool sel = i == s->dual.sel;
		panels_round_fill(bx, cy - h / 2, 12, h, ink);
		if (!sel)
			panels_round_fill(bx + 2, cy - h / 2 + 2, 8, h - 4, ui_col.strip_bg);
		panels_native_caps(&font_aa_8x16, bx + 2, cy, i ? "B" : "A", sel ? ui_col.strip_bg : ink);
	}
}
#endif

#ifdef GFX_FIT_TRACE
static const uint32_t panels_direct_art[] = {
	0x3F0C0, 0x3F0C0, 0x0C330, 0x0C330, 0x0C3F0, 0x0C3F0, 0x0C330, 0x0C330,
	0x0C330, 0x0C330, 0x00000, 0x00000, 0x00010, 0x00018, 0x0001E, 0x7FFFF,
	0x7FFFE, 0x00018, 0x00010,
};
static const uint32_t panels_bt_art[] = {
	0x0380, 0x03C0, 0x03F0, 0x03B8, 0x439E, 0xE387, 0x7B9E, 0x1FB8,
	0x0FF0, 0x07E0, 0x03C0, 0x07E0, 0x0FF0, 0x1FB8, 0x7B9E, 0xE387,
	0x439E, 0x03B8, 0x03F0, 0x03C0, 0x0380,
};
static const uint32_t panels_record_ring[] = {
	0x007C0, 0x01FF0, 0x03838, 0x0600C, 0x0C006, 0x0C006, 0x18003, 0x18003,
	0x18003, 0x18003, 0x18003, 0x0C006, 0x0C006, 0x0600C, 0x03838, 0x01FF0,
	0x007C0,
};
static const uint32_t panels_record_center[] = {
	0x038, 0x0FE, 0x0FE, 0x1FF, 0x1FF, 0x1FF, 0x0FE, 0x0FE,
	0x038,
};

static void panels_recording(int x, int cy, int size, const ui_state_t *s)
{
	int y = cy - size / 2;
	PANELS_SCALED_PIXELS(x, y, panels_record_ring, 17, size, size, ui_col.tx);
	if (!(s->now_ms / 400u % 2u)) {
		int inset = 4 * size / 17;
		int dot_size = 13 * size / 17 - inset;
		PANELS_SCALED_PIXELS(x + inset, y + inset, panels_record_center, 9, dot_size, dot_size, ui_col.tx);
	}
}

static void panels_bluetooth(int x, int cy, int height, const ui_state_t *s)
{
	color_t ink = s->gui_sim_bt == 2 ? ui_col.priv : ui_col.rx;
	PANELS_SCALED_PIXELS(x + 4, cy - height / 2, panels_bt_art, 16, 16, height, ink);
	if (s->gui_sim_bt == 2) {
		panels_round_fill(x + 1, cy - 1, 3, 3, ink);
		panels_round_fill(x + 21, cy - 1, 3, 3, ink);
	}
}
#endif


// The scan zigzag, a small gap moving along its stroke and then over the arrowhead: the pixels of step (0 to
// PANELS_SCAN_STEPS - 1, panels_scan_steps) left out. Its ink from x, centered on cy
static void panels_scan(int x, int cy, unsigned step, color_t ink)
{
	const panels_icon_set_t *set = panels_set();
	const panels_icon_t *ic = &set->icons[UI_MENU_ICON_SCAN];
	const uint8_t *bits = set->bits + ic->at;
	int stride = (ic->w + 3) / 4, pairs = (ic->w + 1) / 2, y = cy - set->canvas / 2 + ic->dy;
	for (int dy = 0; dy < ic->h; dy++)
		for (int dx = 0; dx < ic->w; dx++) {
			unsigned coverage = panels_mask_coverage(bits, stride, dx, dy);
			if (coverage && (set->scan_steps[dy * pairs + dx / 2] >> (4 * (dx % 2)) & 15u) != step)
				gfx_coverage_pixel(x + dx, y + dy, ink, coverage);
		}
}

#if CONFIG_DMR_ROAMING
// Roaming: a ring with a dot on it, the dot at the upper right, stepping round (step 0 to 7) while the radio searches
// or surveys. Its ink from x, centered on cy
static void panels_roaming(int x, int cy, unsigned step, color_t ink)
{
	const panels_icon_set_t *set = panels_set();
	int ox = x - 2, oy = cy - set->canvas / 2;	// the canvas: its live area from x
	int dx = set->roam_dot[step % 8u][0], dy = set->roam_dot[step % 8u][1];
	panels_icon(PANELS_ICON_RING, ox, oy, ink);
	panels_icon(PANELS_ICON_HALO, ox + dx, oy + dy, ui_col.strip_bg);	// the ring parted around the dot
	panels_icon(PANELS_ICON_DOT, ox + dx, oy + dy, ink);
}
#endif

// A slash across a mark (the privacy key without a usable key): 3 px high from its box's lower left to its upper right
static void panels_slash(int x, int y, int w, int h, color_t c)
{
	for (int i = 0; i < w; i++)
		gfx_fill(x + i, y + h - 2 - i * (h - 3) / (w - 1), 1, 3, c);
}

static bool panels_clock(const ui_state_t *s, char *out, size_t cap)
{
	uint32_t date = s->gps_utc_ymd, time = s->gps_utc_hms;
	uint32_t month = date / 100u % 100u, day = date % 100u;
	// Never in the compact layout: the strip has no room for it, and Home no mode bar
	if (panels_small() || !s->gps_clock || !s->gps_fix || date == 0 || month == 0 || month > 12 || day == 0 || day > 31 ||
	    time / 10000u > 23 || time / 100u % 100u > 59 || time % 100u > 60)
		return false;
	static const tr_id_t months[] = {
		TRN(CLOCK_MONTH_JAN, "Jan"), TRN(CLOCK_MONTH_FEB, "Feb"), TRN(CLOCK_MONTH_MAR, "Mar"),
		TRN(CLOCK_MONTH_APR, "Apr"), TRN(CLOCK_MONTH_MAY, "May"), TRN(CLOCK_MONTH_JUN, "Jun"),
		TRN(CLOCK_MONTH_JUL, "Jul"), TRN(CLOCK_MONTH_AUG, "Aug"), TRN(CLOCK_MONTH_SEP, "Sep"),
		TRN(CLOCK_MONTH_OCT, "Oct"), TRN(CLOCK_MONTH_NOV, "Nov"), TRN(CLOCK_MONTH_DEC, "Dec"),
	};
	sbuf_t b;
	sb_init(&b, out, cap);
	sb_u32(&b, day, 1);
	sb_chr(&b, ' ');
	sb_str(&b, tr(months[month - 1]));
	sb_chr(&b, ' ');
	sb_u32(&b, time / 10000u, 2);
	sb_chr(&b, ':');
	sb_u32(&b, time / 100u % 100u, 2);
	sb_chr(&b, 'Z');
	return true;
}

static void panels_battery(const radio_view_t *v, const ui_state_t *s, panels_mark_pos_t at, color_t ink)
{
	bool low = v->battery != RADIO_BATT_OK || (s->battery_pct &&
		s->battery_pct <= (s->low_batt_pct ? s->low_batt_pct : 15));
	color_t c = low ? ui_col.tx : ink;
	panels_round_block(at, 3, -5, 5, 3, c);
	panels_round_block(at, 0, -3, 11, 16, c);
	panels_round_block(at, 1, -2, 9, 14, ui_col.strip_bg);
	unsigned segments = (s->battery_pct + 33u) / 34u;
	for (int i = 0; i < 3; i++)
		panels_block(at, 2, 8 - i * 4, 7, 3, (unsigned)i < segments ? c : ui_col.line);
}

static unsigned panels_power_level(const radio_view_t *v)
{
	unsigned level = v->power * 3u / board.power_count;
	return level < 3 ? level : 2;
}

// The status strip's items in the order they get room, the first first (panels_draw_status): what a crowded strip
// gives up goes last (gui-plan.md, decided Nov 26): battery, TX/NO TX, signal, mode, lock, privacy, scan, monitor and
// unread, then the GPS clock, then GPS, the USB network, power, receive-only, VOX, dual watch and roaming
enum {
	PANELS_SI_BATTERY, PANELS_SI_ACTIVITY, PANELS_SI_SIGNAL, PANELS_SI_MODE, PANELS_SI_LOCK, PANELS_SI_KEY,
	PANELS_SI_SCAN, PANELS_SI_MONITOR, PANELS_SI_UNREAD, PANELS_SI_CLOCK, PANELS_SI_GPS, PANELS_SI_IP,
	PANELS_SI_POWER, PANELS_SI_RX_ONLY, PANELS_SI_VOX, PANELS_SI_DUAL, PANELS_SI_ROAM,
#ifdef GFX_FIT_TRACE
	PANELS_SI_RECORDING, PANELS_SI_TALKAROUND, PANELS_SI_BT,	// the simulator's examples
#endif
	PANELS_SI_COUNT
};

// What the strip shows at a frame: its states, worked out once for the measure and the draw
typedef struct {
	const char *mode, *activity, *algorithm;
	color_t activity_ink;
	const font_t *word_font;	// the words' (the mode, TX, IP, RX, VOX): 12x24 where everything fits, else 8x16; the
					// power letter's in the compact strip
	char clock[24];
	uint8_t strength;
	bool encrypted, warning;
} panels_strip_t;

// The privacy key: in the theme's ink while DMR privacy is configured (with AES on an AES channel); dimmed under a red
// slash on encrypted receive activity without a usable key (panels_strip draws it)
static void panels_strip_key(const radio_view_t *v, const ui_state_t *s, panels_strip_t *t)
{
#if CONFIG_DMR
	if (v->ch.mode == RADIO_MODE_DMR) {
		t->encrypted = v->dmr.privacy;
		bool aes = CONFIG_DMR_AES && v->ch.kind == CODEPLUG_KIND_DMR_AES;
		bool receiving = v->state == RS_RX &&
			(v->dmr.state == RDMR_RX || v->dmr.state == RDMR_RX_OTHER);
		t->warning = receiving && v->dmr.call.encrypted &&
			(!t->encrypted || (v->dmr.call.pi_header && !aes) || v->dmr.call.privacy_blocked);
		if (t->encrypted && aes && !t->warning)
			t->algorithm = "AES";
	}
#else
	(void)v;
#endif
#if CONFIG_AIR
	// A P25 or NXDN call: encrypted and played (a key), or encrypted and muted
	ui_air_call_t air;
	if (v->state == RS_RX && ui_air_call(v, &air) && air.enc) {
		t->encrypted = air.played;
		t->warning = !air.played;
	}
#endif
#ifdef GFX_FIT_TRACE
	if (s->gui_sim_crypt && !t->warning) {
		t->algorithm = s->gui_sim_crypt == 1 ? "ARC4" : "AES";
		t->encrypted = true;
	}
#else
	(void)s;
#endif
}

static const char *panels_status_mode(const radio_view_t *v, const ui_state_t *s)
{
	const char *mode = ui_mode_word(v);
#if CONFIG_DUAL_WATCH
	if (s->dual.on)
		mode = ui_dual_mode_word(&s->dual.pane[s->dual.sel]);
#endif
#ifdef GFX_FIT_TRACE
	if (s->gui_sim_dstar)
		mode = "D-STAR";
#endif
	if (v->aprs_tx)
		mode = "FM";
	return mode;
}

static const char *panels_status_activity(const radio_view_t *v, radio_state_t st, color_t *color)
{
	const char *activity = NULL;
	*color = ui_col.dim;
	if (st == RS_TX) {
		activity = v->aprs_tx ? "TX APRS" : "TX";
		*color = ui_col.tx;
	} else if (st == RS_TX_DENIED) {
		activity = TR(TOP_STATE_NO_TX, "NO TX");
		*color = ui_col.warn;
	}
	return activity;
}

static uint8_t panels_signal_bars(const radio_view_t *v, const ui_state_t *s)
{
	if (v->state == RS_TX || v->state == RS_TX_DENIED)
		return 0;
#if CONFIG_DUAL_WATCH
	if (s->dual.on && s->dual.rx < 2) {
		const ui_dual_pane_t *pane = &s->dual.pane[s->dual.rx];
		return pane->rx && pane->rssi_dbm ? ui_rssi_bars(pane->rssi_dbm) : 0;
	}
#else
	(void)s;
#endif
	// The receiver samples background RSSI even after the squelch closes.
	return v->state == RS_RX && v->rssi_dbm ? ui_rssi_bars(v->rssi_dbm) : 0;
}

static bool panels_scanning(const ui_state_t *s)
{
#if CONFIG_DUAL_WATCH
	return s->scanning && !s->dual.on;
#else
	return s->scanning;
#endif
}

#define PANELS_STRIP_GAP 4	// between two items of the strip

// The width an item's mark or text takes in the strip, 0 where it has nothing to show
static int panels_strip_mark_w(int item, const radio_view_t *v, const ui_state_t *s, const panels_strip_t *t)
{
	const panels_metrics_t *m = panels_m();
	const int scale = m->scale;
	const font_t *f = &font_aa_8x16;
	bool small = panels_small();
	switch (item) {
	case PANELS_SI_BATTERY: return s->no_battery ? 0 : panels_px(11, m->battery_scale);
	case PANELS_SI_ACTIVITY: return t->activity ? gfx_text_width(t->word_font, t->activity) : 0;
	case PANELS_SI_SIGNAL: return t->strength ? panels_px(18, scale) : 0;
	case PANELS_SI_MODE: return t->mode != NULL ? gfx_text_width(t->word_font, t->mode) : 0;
	case PANELS_SI_LOCK: return s->locked ? panels_icon_w(UI_MENU_ICON_LOCK) : 0;
	case PANELS_SI_KEY:
		if (!t->encrypted && !t->warning)
			return 0;
		return t->algorithm && !(small && t->warning) ? gfx_text_width(f, t->algorithm) :
			panels_icon_w(UI_MENU_ICON_PRIVACY);
	case PANELS_SI_SCAN: return panels_scanning(s) ? panels_icon_w(UI_MENU_ICON_SCAN) : 0;
	case PANELS_SI_MONITOR: return (v->monitor || s->hear_all) && !v->aprs_tx ? panels_icon_w(PANELS_ICON_MONITOR) : 0;
	case PANELS_SI_UNREAD: return s->unread ? panels_icon_w(UI_MENU_ICON_MESSAGES) : 0;
	case PANELS_SI_GPS: return s->gps_fix || s->gps == UI_GPS_SEARCH ? panels_icon_w(UI_MENU_ICON_LOCATION) : 0;
	case PANELS_SI_IP: return s->usb_net != UI_USB_NET_OFF ? gfx_text_width(t->word_font, "IP") : 0;
	case PANELS_SI_POWER: return board.power_count ? (small ? t->word_font : &font_aa_12x24)->w : 0;
	case PANELS_SI_RX_ONLY: return v->ch.rx_only || v->am || v->bcast ? gfx_text_width(t->word_font, "RX") : 0;
	case PANELS_SI_VOX: return v->vox_on ? gfx_text_width(t->word_font, "VOX") : 0;
	case PANELS_SI_CLOCK: return t->clock[0] ? gfx_text_width(f, t->clock) + 8 : 0;	// kept apart from both sides
#if CONFIG_DUAL_WATCH
	case PANELS_SI_DUAL: return s->dual.on ? PANELS_DUAL_W : 0;
#endif
#if CONFIG_DMR_ROAMING
	case PANELS_SI_ROAM: return v->roam.state != RROAM_STATE_OFF && !v->aprs_tx ? panels_orbit_w() : 0;
#endif
#ifdef GFX_FIT_TRACE
	case PANELS_SI_RECORDING: return s->gui_sim_recording ? (small ? 13 : 17) : 0;
	case PANELS_SI_TALKAROUND: return s->gui_sim_talkaround ? (small ? 15 : PANELS_DIRECT_W) : 0;
	case PANELS_SI_BT: return s->gui_sim_bt ? PANELS_BT_W : 0;
#endif
	default: return 0;
	}
}

// ... with the gap that follows it
static int panels_strip_w(int item, const radio_view_t *v, const ui_state_t *s, const panels_strip_t *t)
{
	int w = panels_strip_mark_w(item, v, s, t);
	return w ? w + PANELS_STRIP_GAP : 0;
}

// The items that get room, in their order: each while what is taken so far leaves room for it, never over another
static uint32_t panels_strip_fit(const radio_view_t *v, const ui_state_t *s, const panels_strip_t *t, int room)
{
	uint32_t shown = 0;
	for (int i = 0; i < PANELS_SI_COUNT; i++) {
		int w = panels_strip_w(i, v, s, t);
		if (w && w <= room) {
			shown |= 1u << i;
			room -= w;
		}
	}
	return shown;
}

// A word in the strip, centered on cy, its font's cell inside the pane: a 12x24 cell ends above the text of Home's mode
// bar, which starts in the strip's last rows (the compact layout has no mode bar)
static void panels_strip_word(const font_t *f, int x, int cy, const char *text, color_t c)
{
	int y = cy - f->h / 2, bottom = panels_m()->band_h - 3;
	gfx_text(f, x, y + f->h > bottom && !panels_small() ? bottom - f->h : y, text, c);
}

// One item at x (its left edge), the strip's marks centered on cy
static void panels_strip_item(int item, int x, int cy, const radio_view_t *v, const ui_state_t *s,
	const panels_strip_t *t, color_t ink)
{
	const panels_metrics_t *m = panels_m();
	const int scale = m->scale;
	bool small = panels_small();
	int y = cy - panels_px(9, scale) / 2;	// the top of a mark drawn at the strip's scale
	switch (item) {
	case PANELS_SI_BATTERY:
		// Its cap's top to its body's bottom is -5 to 13 of its units: centered on cy
		panels_battery(v, s, (panels_mark_pos_t){ x, cy - panels_px(4, m->battery_scale), m->battery_scale }, ink);
		break;
	case PANELS_SI_ACTIVITY:
		panels_strip_word(t->word_font, x, cy, t->activity, t->activity_ink);
		break;
	case PANELS_SI_SIGNAL: {
		panels_mark_pos_t signal = { x, y - panels_px(4, scale), scale };
		for (int bar = 0; bar < t->strength; bar++) {
			int height = 3 + bar * 2;
			panels_round_block(signal, bar * 5, 13 - height, 3, height, ink);
		}
		break;
	}
	case PANELS_SI_MODE:
		panels_strip_word(t->word_font, x, cy, t->mode, ink);
		break;
	case PANELS_SI_LOCK:
		panels_strip_icon(UI_MENU_ICON_LOCK, x, cy, ink);
		break;
	case PANELS_SI_KEY: {
		// The key in the ink, over its algorithm's name (8x16, the strip's smallest text) where it has one; on encrypted
		// receive activity without a usable key, dimmed under a red slash. The compact strip has room for one of them:
		// the name where there is one, else the key
		const font_t *f = &font_aa_8x16;
		const panels_icon_set_t *set = panels_set();
		const panels_icon_t *key = &set->icons[UI_MENU_ICON_PRIVACY];
		if (small && t->algorithm && !t->warning) {
			gfx_text(f, x, cy - f->h / 2, t->algorithm, ink);
			break;
		}
		const char *algorithm = small ? NULL : t->algorithm;
		int key_w = algorithm ? gfx_text_width(f, algorithm) : key->w, over = small ? 1 : 3;
		int kx = x + (key_w - key->w) / 2, ky = algorithm ? cy - 11 : cy - key->h / 2;
		panels_mask(kx, ky, set->bits + key->at, key->w, key->h, t->warning ? ui_col.dim : ink);
		if (algorithm)
			gfx_text(f, x + (key_w - gfx_text_width(f, algorithm)) / 2, cy - 2, algorithm, ink);
		if (t->warning)
			panels_slash(kx, ky - over, key->w, key->h + 2 * over, ui_col.tx);
		break;
	}
	case PANELS_SI_SCAN:
		panels_scan(x, cy, s->now_ms / 100u % PANELS_SCAN_STEPS, ink);
		break;
	case PANELS_SI_MONITOR:
		panels_strip_icon(PANELS_ICON_MONITOR, x, cy, ink);
		break;
	case PANELS_SI_UNREAD:
		panels_strip_icon(UI_MENU_ICON_MESSAGES, x, cy, ink);
		break;
	case PANELS_SI_GPS:
		panels_strip_icon(UI_MENU_ICON_LOCATION, x, cy, s->gps_fix ? ink : ui_col.dim);
		break;
	case PANELS_SI_IP:
		panels_strip_word(t->word_font, x, cy, "IP", s->usb_net == UI_USB_NET_UP ? ink : ui_col.dim);
		break;
	case PANELS_SI_POWER: {
		char level[] = { "LMH"[panels_power_level(v)], 0 };
		panels_strip_word(small ? t->word_font : &font_aa_12x24, x, cy, level, ink);
		break;
	}
	case PANELS_SI_RX_ONLY:
		panels_strip_word(t->word_font, x, cy, "RX", ink);
		break;
	case PANELS_SI_VOX:
		panels_strip_word(t->word_font, x, cy, "VOX", ink);
		break;
	case PANELS_SI_CLOCK:
		gfx_text(&font_aa_8x16, x + 4, cy - font_aa_8x16.h / 2, t->clock, ui_col.dim);
		break;
#if CONFIG_DUAL_WATCH
	case PANELS_SI_DUAL:
		panels_dual_mark(x, cy, s, ink);
		break;
#endif
#if CONFIG_DMR_ROAMING
	case PANELS_SI_ROAM: {
		bool moving = v->roam.state == RROAM_STATE_SEARCH || v->roam.state == RROAM_STATE_SURVEY;
		panels_roaming(x, cy, moving ? s->now_ms / 125u : 7u, ink);
		break;
	}
#endif
#ifdef GFX_FIT_TRACE
	case PANELS_SI_RECORDING:
		panels_recording(x, cy, small ? 13 : 17, s);
		break;
	case PANELS_SI_TALKAROUND:
		if (small)
			PANELS_SCALED_PIXELS(x, cy - 7, panels_direct_art, PANELS_DIRECT_W, 15, 15, ink);
		else
			PANELS_PIXELS(x, cy - 10, panels_direct_art, PANELS_DIRECT_W, ink);
		break;
	case PANELS_SI_BT:
		panels_bluetooth(x, cy, small ? 15 : 21, s);
		break;
#endif
	default:
		break;
	}
}

// Where the items go: from the left, signal and mode first; from the right edge, battery first
static const uint8_t panels_strip_left[] = {
	PANELS_SI_SIGNAL, PANELS_SI_MODE, PANELS_SI_ROAM, PANELS_SI_ACTIVITY, PANELS_SI_MONITOR, PANELS_SI_DUAL,
	PANELS_SI_VOX,
};
static const uint8_t panels_strip_right[] = {
	PANELS_SI_BATTERY,
#ifdef GFX_FIT_TRACE
	PANELS_SI_BT,
#endif
	PANELS_SI_POWER, PANELS_SI_LOCK, PANELS_SI_GPS, PANELS_SI_IP,
#ifdef GFX_FIT_TRACE
	PANELS_SI_RECORDING,
#endif
	PANELS_SI_UNREAD, PANELS_SI_KEY,
#ifdef GFX_FIT_TRACE
	PANELS_SI_TALKAROUND,
#endif
	PANELS_SI_RX_ONLY, PANELS_SI_SCAN,
};

// The compact layout's focused list row whose label is too long for it: the label rests shortened at its end for
// PANELS_MARQUEE_PAUSE_MS, then slides left PANELS_MARQUEE_STEP_PX every PANELS_MARQUEE_STEP_MS until its end shows,
// rests there as long, and starts again (panels_marquee_pos). The row is drawn whole each time; only the lines that
// changed go to the panel (gfx_flush)
#define PANELS_MARQUEE_PAUSE_MS	1000u
#define PANELS_MARQUEE_STEP_MS	100u
#define PANELS_MARQUEE_STEP_PX	2
static struct {
	ui_item_fn item;	// the list and its focused entry the label is, and how wide (a new one starts again)
	uint16_t focus, width;
	uint16_t max;		// how far it slides: its width less the room
	uint32_t since;		// when it started resting
	bool live, was_live;	// the frame being drawn has one; the one before had
} panels_marquee;
static uint32_t panels_now;	// the time of the frame being drawn (panels_draw_status)
static bool panels_large;	// ... Large text is on for it: the full layout's list rows (panels_row_pitch)
// The full layout's grid on screen (the Menu, Settings): its title, for the bar's middle, and its page of pages there
// (panels_list_head, panels_grid_full); NULL from each frame's strip on (panels_draw_status) until a grid sets it
static const char *panels_grid_title;
static uint8_t panels_grid_page, panels_grid_pages;
#ifdef GFX_FIT_TRACE
char ui_bar_seen[96];	// the simulator's: the full layout's bar as the frame drew it (expect:bar)
#endif
#ifdef GFX_FIT_TRACE
static bool panels_still;	// the simulator holds the label at its start (ui_state_t gui_sim_still)
#endif

// How far the label has slid at now_ms: -1 while it rests shortened, else 0 to max
static int panels_marquee_pos(uint32_t now_ms)
{
	unsigned steps = (panels_marquee.max + PANELS_MARQUEE_STEP_PX - 1u) / PANELS_MARQUEE_STEP_PX;
	uint32_t t = (now_ms - panels_marquee.since) % (2u * PANELS_MARQUEE_PAUSE_MS + steps * PANELS_MARQUEE_STEP_MS);
	if (t < PANELS_MARQUEE_PAUSE_MS)
		return -1;
	unsigned step = (t - PANELS_MARQUEE_PAUSE_MS) / PANELS_MARQUEE_STEP_MS;
	return step < steps ? (int)(step * PANELS_MARQUEE_STEP_PX) : panels_marquee.max;
}

// The status strip, a rounded pane at the top of every screen, the same marks at the same size on every one: signal
// bars, the mode, roaming, TX or NO TX and the monitor, dual watch and VOX marks from the left; battery, power, lock,
// GPS, the USB network and the operating marks (unread mail, the privacy key, a receive-only channel, scanning) from
// the right; the GPS clock in the room between. Home has no mode word in it: its mode bar has the mode. Nothing
// overlaps: a crowded strip gives up items in the reverse of their order (PANELS_SI_*), and the words take the 8x16
// font before anything else goes (the compact strip's are always in it). under: the screen's color around the pane.
// home: Home's strip, which has no mode word where Home has a mode bar (not in the compact layout). Returns whether the
// GPS clock is due but had no room (Home then has it in its mode bar)
static bool panels_draw_status(const radio_view_t *v, radio_state_t st, const ui_state_t *s, color_t under, bool home)
{
	ui_strip_draws++;
	panels_large = s->large_text;
	panels_grid_title = NULL;
#ifdef GFX_FIT_TRACE
	ui_bar_seen[0] = 0;
#endif
	if (panels_small()) {
		// Every frame starts with the strip: the focused row's sliding label is the list's, if it draws one
		panels_now = s->now_ms;
		panels_marquee.was_live = panels_marquee.live;
		panels_marquee.live = false;
#ifdef GFX_FIT_TRACE
		panels_still = s->gui_sim_still;
#endif
	}
	const panels_metrics_t *m = panels_m();
	int w = gfx_width(), h = ui_layout.strip_h;
	color_t ink = ui_col.fg;	// the marks in the palette's ink, Day and Night (Day's were black: an entry of their own)
	gfx_fill(0, 0, w, h, under);
	panels_pane(m->pane_y, h - m->pane_y, ui_col.strip_bg);
	panels_strip_t t = { 0 };
	t.mode = home && !panels_small() ? NULL : panels_status_mode(v, s);
	t.activity = panels_status_activity(v, st, &t.activity_ink);
	t.strength = panels_signal_bars(v, s);
	panels_strip_key(v, s, &t);
	int room = w - 2 * m->strip_x;
	if (!panels_clock(s, t.clock, sizeof t.clock))
		t.clock[0] = 0;
	// The words in the large font where every item, the clock included, fits beside them; the compact layout's are
	// always the small one, with nothing to measure
	t.word_font = &font_aa_8x16;
	if (!panels_small()) {
		t.word_font = &font_aa_12x24;
		int need = 0;
		for (int i = 0; i < PANELS_SI_COUNT; i++)
			need += panels_strip_w(i, v, s, &t);
		if (need > room)
			t.word_font = &font_aa_8x16;
	}
	uint32_t shown = panels_strip_fit(v, s, &t, room);
	int cy = m->pane_y + (h - m->pane_y) / 2;	// the pane's center: every mark inside it, clear above and below
	int left = m->strip_x, right = w - m->strip_x;
	for (unsigned i = 0; i < sizeof panels_strip_left; i++) {
		int item = panels_strip_left[i];
		if (shown & (1u << item)) {
			panels_strip_item(item, left, cy, v, s, &t, ink);
			left += panels_strip_w(item, v, s, &t);
		}
	}
	for (unsigned i = 0; i < sizeof panels_strip_right; i++) {
		int item = panels_strip_right[i];
		if (shown & (1u << item)) {
			right -= panels_strip_w(item, v, s, &t);
			panels_strip_item(item, right + PANELS_STRIP_GAP, cy, v, s, &t, ink);
		}
	}
	if (shown & (1u << PANELS_SI_CLOCK)) {
		int cw = panels_strip_mark_w(PANELS_SI_CLOCK, v, s, &t);
		panels_strip_item(PANELS_SI_CLOCK, left + (right + PANELS_STRIP_GAP - left - cw) / 2, cy, v, s, &t, ink);
	}
	return t.clock[0] && !(shown & (1u << PANELS_SI_CLOCK));
}

// Into line the longest of text's alternates that fits room whole (true), else its first (to be shortened)
static bool panels_alt(const font_t *f, const char *text, int room, char *line, size_t cap)
{
	bool more = true, whole = false;
	for (int level = 0; more && !whole; level++) {
		gfx_text_alt(text, level, line, cap, &more);
		whole = line[0] && gfx_text_width(f, line) <= room;
	}
	if (!whole)
		gfx_text_alt(text, 0, line, cap, &more);
	return whole;
}

// A screen's title below the strip, in the medium font (8x16 where it is too long), left-aligned, reserve pixels left
// free at its right for the scroll position. Returns the y below its row, the same whichever font it took. The strip
// is drawn before, by the caller: under this function's buffers it would deepen the UI task's deepest path
static int panels_title(const char *prefix, const char *name, int reserve, bool draw)
{
	const ui_layout_t *L = &ui_layout;
	const panels_metrics_t *m = panels_m();
	int y = L->strip_h + m->title_pad;
	if (draw) {
		char title[48], fit[40];	// on the UI task's deepest path (make stack-check): no larger
		sbuf_t b;
		sb_init(&b, title, sizeof title);
		if (prefix)
			sb_str(&b, prefix);
		if (prefix && name)
			sb_chr(&b, ' ');
		if (name)
			sb_str(&b, name);
		int room = gfx_width() - 2 * m->margin - reserve;
		const font_t *f = gfx_text_width(L->medium, title) <= room ? L->medium : &font_aa_8x16;
		const char *line = fit;
		if (!panels_small()) {
			gfx_text_fit(f, title, room, fit, sizeof fit);
		} else if (!panels_alt(f, title, room, fit, sizeof fit)) {
			// The compact layout shortens a title at its end
			ui_fit_end(f, fit, room, title, sizeof title);
			line = title;
		}
		gfx_text(f, m->margin, y + (L->medium->h - f->h) / 2, line, ui_col.fg);
	}
	return y + L->medium->h + m->title_pad_below;
}

// Its strip, and a title as a list's. Measuring returns before the strip's drawing and its buffers
static int panels_top(const radio_view_t *v, radio_state_t st, const ui_state_t *s, const char *prefix,
	const char *name, bool draw)
{
	if (draw)
		panels_draw_status(v, st, s, ui_col.bg, false);
	if (prefix == NULL && name == NULL)
		return ui_layout.strip_h;
	if (draw) {
		// The title row in the screen's background: a screen drawn without clearing it first (a page over a page)
		const panels_metrics_t *m = panels_m();
		gfx_fill(0, ui_layout.strip_h, gfx_width(), ui_layout.medium->h + m->title_pad + m->title_pad_below,
			 ui_col.bg);
	}
	return panels_title(prefix, name, 0, draw);
}

// The bottom of the screen: the soft key bar, a rounded pane with two labels, one over each soft key. The full layout's
// labels name what OK and Back do on the screen (UI_BAR_KEYS, panels_bar_full), with the hint's other groups between
// them; the compact layout's say "OK" and "Back", with the hint row above the bar in the 8x16 font, as follows.
// A hint (groups separated by two spaces, ui_hint_split) declares its keys by structure:
// a group starting with the OK key's name ("OK", which no catalog translates) is the OK key's, one starting with the
// Back key's name (HINT_BACK, as ui_hint_split finds it) the Back key's. The bar names the two soft keys, OK and
// Back (Home: Menu and its assigned key), where the hint declares them; the bar stays with Hint row off
// (UI_THEME_OPT_SOFT_KEYS). The hint row has only what the bar can't say: the other keys' groups (#, *, the digits,
// PTT, Up/Down, a key held), sentences, and what OK and Back do where it isn't their usual job. In a list OK opens or
// picks the focused row and Back leaves, so each of its OK and Back groups is left out unless that key means more
// (UI_BAR_OK_ACTS, UI_BAR_BACK_ACTS: the list declares it, "OK send", "Back keep editing", or the row's value editor
// is open, "OK save  Back cancel"); elsewhere they stay ("Back undo", "Back stop scan"). Nothing compares text
// a translation chose, so the bar and the row are the same in every language. The theme's own flags, above UI_BAR_*:
#define PANELS_BAR_MENU 0x100u	// Home, where OK opens the menu (ui_home_ok_menu): Menu on the left
#define PANELS_BAR_KEYS 0x200u	// ... a screen of the theme's own where OK and Back both act (Quick)
#define PANELS_BAR_IDLE 0x400u	// ... Home's idle hint, whose first group is the menu's (the label says it)
#define PANELS_BAR_TITLE 0x800u	// ... the full layout's grid: the text is its title, for the bar's middle

// The words of the full layout's labels, by what the key does (ui_key_t): the theme's own, never compared. A word with
// a shorter form ({a|b}) takes it where the bar has no room for the long one at 12x24
static const tr_id_t panels_key_words[UI_KEY_COUNT] = {
	[UI_KEY_OPEN] = TRN(KEY_OPEN, "Open"),
	[UI_KEY_SELECT] = TRN(KEY_SELECT, "Select"),
	[UI_KEY_CHANGE] = TRN(KEY_CHANGE, "Change"),
	[UI_KEY_SAVE] = TRN(KEY_SAVE, "Save"),
	[UI_KEY_TALK] = TRN(KEY_TALK, "Talk"),
	[UI_KEY_GO] = TRN(KEY_GO, "Go"),
	[UI_KEY_SEND] = TRN(KEY_SEND, "Send"),
	[UI_KEY_ADD] = TRN(KEY_ADD, "Add"),
	[UI_KEY_USE] = TRN(KEY_USE, "Use"),
	[UI_KEY_EDIT] = TRN(KEY_EDIT, "Edit"),
	[UI_KEY_NEXT] = TRN(KEY_NEXT, "Next"),
	[UI_KEY_DONE] = TRN(KEY_DONE, "Done"),
	[UI_KEY_SET] = TRN(KEY_SET, "Set"),
	[UI_KEY_TUNE] = TRN(KEY_TUNE, "Tune"),
	[UI_KEY_WATCH] = TRN(KEY_WATCH, "Watch"),
	[UI_KEY_TRACK] = TRN(KEY_TRACK, "Track"),
	[UI_KEY_STOP] = TRN(KEY_STOP, "Stop"),
	[UI_KEY_ACKNOWLEDGE] = TRN(KEY_ACKNOWLEDGE, TEXT_ALT_OPEN "Acknowledge" TEXT_ALT_NEXT "Confirm" TEXT_ALT_CLOSE),
	[UI_KEY_KEEP] = TRN(KEY_KEEP, "Keep"),
	[UI_KEY_MENU] = TRN(FIND_CHIP_MENU, "Menu"),
	[UI_KEY_BACK] = TRN(HINT_BACK, "Back"),
	[UI_KEY_CANCEL] = TRN(KEY_CANCEL, "Cancel"),
	[UI_KEY_DELETE] = TRN(KEY_DELETE, "Delete"),
	[UI_KEY_KEEP_EDITING] = TRN(KEY_KEEP_EDITING, TEXT_ALT_OPEN "Keep editing" TEXT_ALT_NEXT "Resume" TEXT_ALT_CLOSE),
	[UI_KEY_HIDE] = TRN(KEY_HIDE, "Hide"),
	[UI_KEY_UNDO] = TRN(KEY_UNDO, "Undo"),
	[UI_KEY_END_REPLY] = TRN(KEY_END_REPLY, "End reply"),
	[UI_KEY_STOP_SCAN] = TRN(KEY_STOP_SCAN, "Stop scan"),
	[UI_KEY_MONITOR_OFF] = TRN(KEY_MONITOR_OFF, TEXT_ALT_OPEN "Monitor off" TEXT_ALT_NEXT "Stop" TEXT_ALT_CLOSE),
	[UI_KEY_DEFAULT] = TRN(KEY_DEFAULT, "Default"),
};

static const char *panels_key_word(unsigned key)
{
	tr_id_t id = key < UI_KEY_COUNT ? panels_key_words[key] : TR_NONE;
	return id != TR_NONE ? tr(id) : NULL;
}

static bool panels_group_ok(const char *g, size_t n)
{
	return n >= 2 && g[0] == 'O' && g[1] == 'K' && (n == 2 || g[2] == ' ');
}

static bool panels_group_back(const char *g, size_t n)
{
	const char *back = TR(HINT_BACK, "Back");
	size_t bn = strlen(back);
	return n >= bn && strncmp(g, back, bn) == 0;
}

// One form of a hint (the key names in) taken apart: the soft keys it declares (bit 0 OK, bit 1 Back), and into row
// (NULL: only the keys) the groups the bar can't say (see above). Returns the keys, and 4 when the row has a group
static unsigned panels_hint_parts(const char *form, unsigned flags, char *row, size_t cap)
{
	unsigned keys = 0;
	size_t rn = 0, bn = strlen(TR(HINT_BACK, "Back"));
	bool first = true;
	for (const char *g = form; *g;) {
		const char *end = strstr(g, "  ");
		size_t n = end != NULL ? (size_t)(end - g) : strlen(g);
		bool ok = panels_group_ok(g, n), back = panels_group_back(g, n);
		keys |= (ok ? 1u : 0u) | (back ? 2u : 0u);
		bool usual = (flags & UI_BAR_LIST) &&
			((ok && !(flags & UI_BAR_OK_ACTS)) || (back && !(flags & UI_BAR_BACK_ACTS)));
		bool said = (ok && n == 2) || (back && n == bn) || usual || ((flags & PANELS_BAR_IDLE) && first) ||
			(flags & UI_BAR_NO_HINTS);
		if (!said && n) {
			keys |= 4u;
			if (row != NULL && rn + n + 3 < cap) {
				if (rn) {
					row[rn++] = ' ';
					row[rn++] = ' ';
				}
				memcpy(row + rn, g, n);
				rn += n;
			}
		}
		first = false;
		g += n;
		while (*g == ' ')
			g++;
	}
	if (row != NULL)
		row[rn] = 0;
	return keys;
}

static int panels_hint_top(void)
{
	return panels_footer_top() - panels_m()->bar_gap - font_aa_8x16.h;
}

// Where a screen's content ends above the bottom row (ui_layout_t.hint_y): the compact layout's hint row, or the full
// layout's bar, which has no hint row above it
static int panels_hint_y(void)
{
	return panels_small() ? panels_hint_top() : panels_footer_top() - panels_m()->bar_gap;
}

// Text with Chinese in it: the CJK face's glyphs fill their 16 px cell, the 8x16 font's height
static bool panels_wide(const char *s)
{
#if CONFIG_LANG_ZH
	for (int seq = 1; s != NULL && *s; s += seq)
		if (gfx_utf8_next(s, &seq) > 0xFFu)
			return true;
#else
	(void)s;
#endif
	return false;
}

// The hint has a group for the hint row (for Home, which ends its pane above the row then)
static bool panels_hint_has_row(const char *text, unsigned flags)
{
	char form[64], names[64];
	bool more;
	gfx_text_alt(text, 0, form, sizeof form, &more);
	return (panels_hint_parts(ui_key_names(form, names, sizeof names, true), flags, NULL, 0) & 4u) != 0;
}

// The compact bar's labels in the small font (8x16), left at the left soft key, right at the right one; the full
// layout's are panels_bar_full's
static void panels_bar_labels(const char *left, const char *right, int top, color_t fg)
{
	const font_t *f = ui_layout.small;
	const panels_metrics_t *m = panels_m();
	const int inset = m->inset, margin = m->bar_margin;
	int w = gfx_width() - 2 * inset;
	char fit[32];
	int text_y = top + (m->footer_h - f->h) / 2, rw = 0;
	if (right != NULL) {
		gfx_text_fit(f, right, w - 2 * margin, fit, sizeof fit);
		rw = gfx_text_width(f, fit);
		gfx_text(f, inset + w - margin - rw, text_y, fit, fg);
	}
	if (left != NULL) {
		gfx_text_fit(f, left, w - 2 * margin - (rw ? rw + f->w : 0), fit, sizeof fit);
		gfx_text(f, inset + margin, text_y, fit, fg);
	}
}

// The hint row's text in row as panels_bottom draws it: the longest form that fits room, its last groups dropped,
// whole, while it doesn't. form and names are scratch (64 bytes each). Returns the keys the whole hint declares
static unsigned panels_hint_row(const char *text, unsigned flags, int room, char *row, char *form, char *names)
{
	const font_t *rf = &font_aa_8x16;
	unsigned keys = 0;
	bool more = true;
	for (int level = 0; more; level++) {
		gfx_text_alt(text, level, form, 64, &more);
		unsigned k = panels_hint_parts(ui_key_names(form, names, 64, true), flags, row, 64);
		if (level == 0)
			keys = k;	// the keys the whole hint declares; a shorter form may leave one out
		if (gfx_text_width(rf, row) <= room)
			break;
	}
	while (gfx_text_width(rf, row) > room) {
		char *cut = NULL;
		for (char *p = strstr(row, "  "); p != NULL; p = strstr(p + 1, "  "))
			cut = p;
		if (cut == NULL)
			break;
		*cut = 0;
	}
	return keys;
}

// A hint's groups for the full layout's bar, between its labels (into mid): all but the OK key's and the Back key's,
// whose actions the labels name, and Home's idle menu group; none with Hint row off
static void panels_mid_groups(const char *form, unsigned flags, char *mid, size_t cap)
{
	size_t mn = 0;
	bool first = true;
	for (const char *g = form; *g && !(flags & UI_BAR_NO_HINTS);) {
		const char *end = strstr(g, "  ");
		size_t n = end != NULL ? (size_t)(end - g) : strlen(g);
		if (n && !panels_group_ok(g, n) && !panels_group_back(g, n) && !((flags & PANELS_BAR_IDLE) && first) &&
		    mn + n + 3 < cap) {
			if (mn) {
				mid[mn++] = ' ';
				mid[mn++] = ' ';
			}
			memcpy(mid + mn, g, n);
			mn += n;
		}
		first = false;
		g += n;
		while (*g == ' ')
			g++;
	}
	mid[mn] = 0;
}

// Where the middle's group n (from 0) ends: at the two spaces after it, or the text's end
static char *panels_mid_end(char *mid, int n)
{
	char *p = mid;
	for (int g = 0; g <= n && p != NULL; g++) {
		p = strstr(g ? p + 2 : p, "  ");
		if (p == NULL)
			return mid + strlen(mid);
		if (g == n)
			return p;
	}
	return mid + strlen(mid);
}

// How many of the middle's groups fit room from its first (its last ones dropped, whole, while they don't), in
// 12x24, else in the small font (9x18 where the build has it, never smaller), the font into *f; mid is left whole
static int panels_mid_fit(char *mid, int room, const font_t **f)
{
	// Chinese: the 8x16 font's cell, the CJK glyphs' height, so they sit centered on the bar as the Latin text
	const font_t *fonts[] = { panels_wide(mid) ? &font_aa_8x16 : &font_aa_12x24,
		panels_wide(mid) ? &font_aa_8x16 : ui_layout.small };
	int groups = mid[0] ? 1 : 0;
	for (const char *p = strstr(mid, "  "); p != NULL; p = strstr(p + 2, "  "))
		groups++;
	for (int n = groups; n > 0; n--) {
		char *end = panels_mid_end(mid, n - 1), was = *end;
		*end = 0;
		int i = gfx_text_width(fonts[0], mid) <= room ? 0 : gfx_text_width(fonts[1], mid) <= room ? 1 : -1;
		*end = was;
		if (i >= 0) {
			*f = fonts[i];
			return n;
		}
	}
	return 0;
}

// The two labels in label font f, a character apart within room: the pair of their forms ({a|b}) that fits with the
// most text, else their shortest forms, the right one shortened (into lab, widths into w; NULL: no label, width 0).
// Returns whether they fit whole. cut false: only measure (nothing shortened). shorter false: only their first forms
static bool panels_labels_fit(const font_t *f, const char *const word[2], int room, char lab[2][24], int w[2], bool cut,
	bool shorter)
{
	char form[24];
	int best = -1, pick[2] = { 0, 0 }, levels[2] = { 1, 1 };
	for (int k = 0; k < 2 && shorter; k++) {
		bool more = word[k] != NULL;
		for (int level = 0; more; level++)
			gfx_text_alt(word[k], level, form, sizeof form, &more), levels[k] = level + 1;
	}
	for (int a = 0; a < levels[0]; a++) {
		for (int b = 0; b < levels[1]; b++) {
			bool more;
			int wa = 0, wb = 0;
			if (word[0] != NULL)
				gfx_text_alt(word[0], a, form, sizeof form, &more), wa = gfx_text_width(f, form);
			if (word[1] != NULL)
				gfx_text_alt(word[1], b, form, sizeof form, &more), wb = gfx_text_width(f, form);
			if (wa + wb + (wa && wb ? f->w : 0) <= room && wa + wb > best) {
				best = wa + wb;
				pick[0] = a;
				pick[1] = b;
			}
		}
	}
	if (best < 0) {
		pick[0] = levels[0] - 1;
		pick[1] = levels[1] - 1;
	}
	for (int k = 0; k < 2; k++) {
		bool more;
		lab[k][0] = 0;
		if (word[k] != NULL)
			gfx_text_alt(word[k], pick[k], lab[k], sizeof lab[k], &more);
		w[k] = gfx_text_width(f, lab[k]);
	}
	if (cut && best < 0 && w[0] + w[1] + f->w > room) {
		ui_fit_end(f, lab[1], room - w[0] - f->w, form, sizeof form);	// even the shortest don't: the right one cut
		str_copy(lab[1], sizeof lab[1], form);
		w[1] = gfx_text_width(f, lab[1]);
	}
	return best >= 0;
}

#define PANELS_BAR_GAP	8	// between a label and the middle

// The full layout's bar: OK's action over the left soft key, Back's over the right one (UI_BAR_KEYS; Home's assigned
// key's label there where it has one), in 16x32, else 12x24 where 16x32 doesn't fit or 12x24 keeps more of the middle,
// then at 12x24 a label's shorter form ({Keep editing|Resume}). Between them the hint's other groups
// (panels_mid_groups) in the largest font they fit, the last ones going first (panels_mid_fit), or a grid's title
// (PANELS_BAR_TITLE: text) where it fits whole, centered on the bar where that is clear of the labels, else between
// them. Called from panels_bottom alone, its frame beside the others'
static void __attribute__((noinline)) panels_bar_full(const char *text, unsigned flags, const char *soft_key, int top)
{
	const panels_metrics_t *m = panels_m();
	const int x0 = m->inset + m->bar_margin, room = gfx_width() - 2 * x0, h = m->footer_h;
	uint16_t keys = UI_BAR_KEYS_OF(flags);
	const char *word[2] = { panels_key_word(UI_KEYS_OK(keys)),	// (an assigned key that does nothing: no label)
		soft_key == NULL ? panels_key_word(UI_KEYS_BACK(keys)) : soft_key[0] ? soft_key : NULL };
	// Chinese labels both at the Chinese text's height, the 8x16 font's cell (a CJK glyph is 16 px in any font)
	bool wide = panels_wide(word[0]) || panels_wide(word[1]);
	const font_t *const labels[2] = { wide ? &font_aa_8x16 : FONT_AA_LARGEST, wide ? &font_aa_8x16 : &font_aa_12x24 };
	char lab[2][24], mid[64], form[64];
	int space[2], kept[2] = { 0, 0 };
	const font_t *mf[2] = { &font_aa_12x24, &font_aa_12x24 };
	// The room each label font leaves the middle (-1: 16x32 labels don't fit)
	int lw[2];
	for (int i = 0; i < 2; i++) {
		bool whole = panels_labels_fit(labels[i], word, room, lab, lw, false, i == 1);
		space[i] = i == 0 && !whole ? -1 :
			room - lw[0] - lw[1] - (lw[0] ? PANELS_BAR_GAP : 0) - (lw[1] ? PANELS_BAR_GAP : 0);
	}
	mid[0] = 0;
	if (flags & PANELS_BAR_TITLE) {
		// The title and a grid's page of pages where it has more than one ("Settings 1/2"), else the title alone
		// where that fits and the two don't (a narrow screen), else the title shortened: for each label font, how
		// much of that fits (2, 1, 0), mid holding the title and its page
		sbuf_t b;
		sb_init(&b, mid, sizeof mid);
		sb_str(&b, text);
		size_t title_len = strlen(mid);
		if (text == panels_grid_title && panels_grid_pages > 1) {
			sb_chr(&b, ' ');
			sb_u32(&b, panels_grid_page, 1);
			sb_chr(&b, '/');
			sb_u32(&b, panels_grid_pages, 1);
		}
		int level[2];
		for (int i = 0; i < 2; i++) {
			level[i] = space[i] < 0 ? -1 : panels_mid_fit(mid, space[i], &mf[i]) ? 2 : 0;
			if (level[i] == 0) {
				char was = mid[title_len];
				mid[title_len] = 0;
				level[i] = panels_mid_fit(mid, space[i], &mf[i]) ? 1 : 0;
				mid[title_len] = was;
			}
			if (level[i] == 0)
				mf[i] = panels_wide(mid) ? &font_aa_8x16 : ui_layout.small;
		}
		int i = space[0] >= 0 && level[0] >= level[1] ? 0 : 1;	// 16x32 unless 12x24 keeps more of it
		if (level[i] < 2)
			mid[title_len] = 0;
		kept[0] = kept[1] = level[i] > 0;	// the title, or none where it doesn't fit whole (a cut word says little)
		if (i == 1)
			space[0] = -1;
	} else if (text != NULL) {
		// The longest form of the hint whose groups one of the label fonts leaves room for whole, else the last
		bool more = true;
		for (int level = 0; more; level++) {
			// The form with the key names in, then its groups for the middle, each into the buffer the other
			// doesn't hold, the groups left in mid
			gfx_text_alt(text, level, mid, sizeof mid, &more);
			const char *named = ui_key_names(mid, form, sizeof form, true);
			char *groups = named == mid ? form : mid;
			panels_mid_groups(named, flags, groups, sizeof mid);
			if (groups != mid)
				str_copy(mid, sizeof mid, groups);
			int whole = mid[0] ? 1 : 0;
			for (const char *p = strstr(mid, "  "); p != NULL; p = strstr(p + 2, "  "))
				whole++;
			for (int i = 0; i < 2; i++)
				kept[i] = space[i] >= 0 ? panels_mid_fit(mid, space[i], &mf[i]) : -1;
			if (kept[0] == whole || kept[1] == whole)
				break;
		}
	}
	int i = space[0] >= 0 && kept[0] >= kept[1] ? 0 : 1;	// 16x32 unless 12x24 keeps more of the middle
	const font_t *lf = labels[i], *f = mf[i];
	*panels_mid_end(mid, kept[i] > 0 ? kept[i] - 1 : 0) = 0;
	if (kept[i] <= 0)
		mid[0] = 0;
	panels_labels_fit(lf, word, room, lab, lw, true, lf != labels[0]);	// shorter words only at 12x24
	int ty = top + (h - lf->h) / 2;
	if (lw[0])
		gfx_text(lf, x0, ty, lab[0], panels_bar_fg);
	if (lw[1])
		gfx_text(lf, x0 + room - lw[1], ty, lab[1], panels_bar_fg);
	if (mid[0]) {
		int a = x0 + (lw[0] ? lw[0] + PANELS_BAR_GAP : 0), b = x0 + room - (lw[1] ? lw[1] + PANELS_BAR_GAP : 0);
		ui_fit_end(f, mid, b - a, form, sizeof form);	// a title too long for the room (a translation)
		int mw = gfx_text_width(f, form), mx = x0 + (room - mw) / 2;
		if (mx < a || mx + mw > b)
			mx = a + (b - a - mw) / 2;
		gfx_text(f, mx, top + (h - f->h) / 2, form, panels_bar_fg);
	}
#ifdef GFX_FIT_TRACE
	sbuf_t b;
	sb_init(&b, ui_bar_seen, sizeof ui_bar_seen);
	sb_str(&b, lab[0]);
	sb_chr(&b, '|');
	sb_str(&b, lab[1]);
	sb_chr(&b, '|');
	sb_str(&b, mid[0] ? form : "");
#endif
}

// A toast in the small font, centered on the bar, with a second line above it when it is too long for one; or the
// compact layout's bar and the hint row above it. soft_key: Home's assigned soft key, its label on the right. The
// buffers are the size of the reference theme's (ui_screens.c): the UI task's deepest chain runs through here
static void __attribute__((noinline)) panels_bar_rows(const char *text, unsigned flags, const char *soft_key)
{
	bool toast = flags & UI_BAR_TOAST;
	const ui_layout_t *L = &ui_layout;
	const panels_metrics_t *m = panels_m();
	const int inset = m->inset;
	int top = panels_footer_top();
	const int h = m->footer_h;
	const font_t *f = L->small;
	char fit[64];
	int w = gfx_width() - 2 * inset;
	if (toast) {
		char first[64], second[64];	// second holds the raw alternate until the key names are in first
		const char *line = first;	// the alternate with the key names: first, or second when there were none
		bool more = true;
		// One line in the longest alternate that fits it, else two lines of the first. A text of three forms or more
		// keeps its shortest (the compact bar's, "Hold * to unlock") for where two lines of the first can't hold it
		gfx_text_alt(text, 0, second, sizeof second, &more);
		int forms = 1;
		while (more)
			gfx_text_alt(text, forms++, second, sizeof second, &more);
		int shortest = forms >= 3 ? forms - 1 : forms;
		for (int level = 0; level < shortest; level++) {
			gfx_text_alt(text, level, second, sizeof second, &more);
			line = ui_key_names(second, first, sizeof first, false);
			if (gfx_text_width(f, line) <= w - 2)
				break;
		}
		if (gfx_text_width(f, line) > w - 2) {
			gfx_text_alt(text, 0, second, sizeof second, &more);
			line = ui_key_names(second, first, sizeof first, false);
			if (shortest < forms && gfx_text_width(f, ui_wrap_line(f, line, w - 2, fit, sizeof fit)) > w - 2) {
				gfx_text_alt(text, shortest, second, sizeof second, &more);
				line = ui_key_names(second, first, sizeof first, false);
			}
		}
		if (line != first) {
			memcpy(first, second, sizeof first);	// the rest below may point into it, and second is reused
		}
		const char *rest = ui_wrap_line(f, first, w - 2, fit, sizeof fit);
		int y = top + (h - f->h) / 2;
		second[0] = 0;
		if (*rest) {
			// Two lines: the first ends at a word, the rest goes below it
			size_t n = strlen(rest);
			n = n < sizeof second - 1 ? n : sizeof second - 1;
			memcpy(second, rest, n);
			second[n] = 0;
			y -= f->h;
			// Its top in a gap between lines of the screen under it: the full layout's in the gap between two rows
			// (read from the screen's edges, where a row's panel doesn't reach), over the whole last row
			int edge = panels_small() ? inset + 5 : 0;
			top = ui_overlay_top(y, edge, edge);
			if (!panels_small())
				gfx_fill(0, top, gfx_width(), gfx_height() - top, ui_col.bg);	// the row it lies over, gone
		}
		panels_pane(top, gfx_height() - inset - top, ui_col.fg);
		gfx_text(f, inset + (w - gfx_text_width(f, fit)) / 2, y, fit, ui_col.bg);
		if (second[0]) {
			gfx_text_fit(f, second, w - 2, fit, sizeof fit);
			gfx_text(f, inset + (w - gfx_text_width(f, fit)) / 2, y + f->h, fit, ui_col.bg);
		}
		return;
	}
	panels_pane(top, h, ui_col.hint_bg);
	// The hint row in the longest form that fits it; its last groups go, whole, before it is shortened
	char form[64], row[64];
	const font_t *rf = &font_aa_8x16;
	// From the title's left edge, or across the panes' width where a row needs it before it would lose a group
	int room = gfx_width() - 12;
	unsigned keys = panels_hint_row(text, flags, room, row, form, fit);
	if (row[0]) {
		// A row with no group left to drop: across the screen where it fits there ("Pick a user channel to talk", 216 px
		// on 220 px), else cut at its end, never in its middle
		const int across = gfx_width() - 4, rw = gfx_text_width(rf, row);
		if (rw > room && rw <= across)
			room = across;
		ui_fit_end(rf, row, room, fit, sizeof fit);
		color_t ink = ui_col.dim;
		int y = panels_hint_top();
		if (flags & UI_BAR_ALERT) {
			// Over the alarm color (the emergency screen): on the pane's own ground, in the body text's ink
			panels_pane(y - 2, rf->h + 4, ui_col.bg);
			ink = ui_col.fg;
		}
		int lw = gfx_text_width(rf, fit);
		int x = lw <= gfx_width() - 2 * m->margin ? m->margin : lw <= gfx_width() - 12 ? 6 : 2;
		gfx_text(rf, x, y, fit, ink);
	}
	const char *left = (flags & (PANELS_BAR_MENU | PANELS_BAR_IDLE)) ? TR(FIND_CHIP_MENU, "Menu") :
		(keys & 1u) || (flags & PANELS_BAR_KEYS) || ((flags & UI_BAR_LIST) && (flags & UI_BAR_NUMBERED)) ? "OK" : NULL;
	const char *right = soft_key != NULL ? soft_key :
		(keys & 2u) || (flags & (UI_BAR_LIST | PANELS_BAR_KEYS)) ? TR(HINT_BACK, "Back") : NULL;
	panels_bar_labels(left, right != NULL && right[0] ? right : NULL, top, panels_bar_fg);
}

// The bottom row: a toast, or the soft key bar (the compact layout's with its hint row, panels_bar_rows; the full
// layout's, panels_bar_full). Each in a frame of its own beside the others, not on this one
static void panels_bottom(const char *text, unsigned flags, const char *soft_key)
{
#if CONFIG_VOLUME_BAR
	ui_hint_draws++;
#endif
	if ((flags & UI_BAR_TOAST) || panels_small()) {
		panels_bar_rows(text, flags, soft_key);
		return;
	}
	int top = panels_footer_top();
	panels_pane(top, panels_m()->footer_h, ui_col.hint_bg);
	if ((flags & UI_BAR_LIST) && panels_grid_title != NULL) {
		text = panels_grid_title;	// a grid's title in the middle, Hint row on or off
		flags |= PANELS_BAR_TITLE;
	}
	panels_bar_full(text, flags, soft_key, top);
	panels_grid_title = NULL;	// the grid's bar drawn: no other bottom row takes its title
}

// The bar with one sentence in place of the two labels (Home while the keys are locked: what unlocks them), in the
// largest font one of its forms fits, 8x16 last on a narrow screen (Chinese, and the compact bar: the 8x16 font),
// centered, whether Hint row is on or off
static void panels_bar_sentence(const char *text)
{
	const ui_layout_t *L = &ui_layout;
	const panels_metrics_t *m = panels_m();
	const int inset = m->inset, margin = 4;	// a sentence spans the bar: "Locked: hold * to unlock" in 12x24
	int top = panels_footer_top(), room = gfx_width() - 2 * inset - 2 * margin;
	char form[64], names[64];
	bool wide = panels_wide(text) || panels_small();
	const font_t *fonts[] = { wide ? &font_aa_8x16 : FONT_AA_LARGEST, &font_aa_12x24, L->small, &font_aa_8x16 };
	const char *line = NULL;
	const font_t *f = wide ? fonts[0] : L->small;
#if CONFIG_VOLUME_BAR
	ui_hint_draws++;
#endif
	panels_pane(top, m->footer_h, ui_col.hint_bg);
	// Every form but the shortest in the largest font one fits, then the shortest ("Hold * to unlock", the compact
	// bar's): a sentence keeps its words in a smaller font before it takes its shortest form
	bool more;
	gfx_text_alt(text, 0, form, sizeof form, &more);
	int forms = 1;
	while (more)
		gfx_text_alt(text, forms++, form, sizeof form, &more);
	for (int pass = 0; pass < 2 && line == NULL; pass++)
	for (unsigned i = 0; i < (wide ? 1u : sizeof fonts / sizeof fonts[0]) && line == NULL; i++) {
		for (int level = pass ? forms - 1 : 0; level < (pass || forms == 1 ? forms : forms - 1); level++) {
			gfx_text_alt(text, level, form, sizeof form, &more);
			const char *named = ui_key_names(form, names, sizeof names, false);
			if (gfx_text_width(fonts[i], named) <= room) {
				line = named;
				f = fonts[i];
				break;
			}
		}
	}
	if (line == NULL)
		line = ui_key_names(form, names, sizeof names, false);	// the shortest form, shortened
	char fit[64];
	gfx_text_fit(f, line, room, fit, sizeof fit);
	gfx_text(f, inset + margin + (room - gfx_text_width(f, fit)) / 2, top + (m->footer_h - f->h) / 2, fit,
		 panels_bar_fg);
}

static void panels_center(const font_t *f, int y, const char *text, color_t c)
{
	char fit[64];
	int w = gfx_width();
	ui_fit_end(f, text, w - 2 * panels_m()->margin, fit, sizeof fit);
	gfx_text(f, (w - gfx_text_width(f, fit)) / 2, y, fit, c);
}

static void panels_frequency(sbuf_t *b, uint32_t hz)
{
	if (hz) {
		sb_freq(b, hz);
		sb_str(b, " MHz");
	}
}

static uint32_t panels_talk_id(const radio_view_t *v, bool *private_call, const char **label)
{
	*label = "";
	*private_call = false;
#if CONFIG_DMR
	if (v->ch.mode == RADIO_MODE_DMR && v->dmr.active) {
		const radio_dmr_view_t *d = &v->dmr;
		if (v->state == RS_TX && d->call.dst != 0 && !v->aprs_tx && !ui_sending_data(v)) {
			*label = !d->call.dst_name[0] && d->call.dst == d->target_id && d->call.group != d->target_private ?
				 d->target_name : d->call.dst_name;
			*private_call = !d->call.group;
			return d->call.dst;
		}
		*label = d->target_name;
		*private_call = d->target_private;
		return d->target_id;
	}
#endif
#if CONFIG_P25
	if (v->ch.mode == RADIO_MODE_P25 && !v->ch.rx_only) {
		*private_call = (v->p25.flags & RADIO_P25_TALK_UNIT) != 0;
		return v->p25.talk;
	}
#endif
#if CONFIG_NXDN
	if (v->ch.mode == RADIO_MODE_NXDN && !v->ch.rx_only) {
		*private_call = (v->nxdn.flags & RADIO_NXDN_TALK_UNIT) != 0;
		return v->nxdn.talk;
	}
#endif
	(void)v;
	return 0;
}

static void panels_target(sbuf_t *b, uint32_t id, bool private_call)
{
	if (id == 0xFFFFFFu) {
		sb_str(b, TR(VALUE_ALL_CALL, "All call"));
	} else {
		sb_str(b, private_call ? "ID " : "TG ");
		sb_u32(b, id, 1);
	}
}

// The talk target as Home names it. Talkgroup name first (Settings > Display, a side key; name_first): its name, with
// the number after it where with_number asks; else, as the reference theme's talk line reads, TG or ID and the number,
// then the name. Without a name, the number alone
static void panels_target_text(sbuf_t *b, uint32_t id, bool private_call, const char *label, bool with_number,
	bool name_first)
{
	bool named = id != 0xFFFFFFu && label[0] && !ui_name_is_id(label, id, private_call);
	if (named && !name_first) {
		panels_target(b, id, private_call);
		sb_str(b, " " GLYPH_DOT " ");
		sb_str(b, label);
		return;
	}
	if (named)
		sb_str(b, label);
	if (named && !with_number)
		return;
	if (named)
		sb_str(b, " " GLYPH_DOT " ");
	panels_target(b, id, private_call);
}

// Home's main line: the frequency being typed, the VFO's frequency (the TX one, red, while it transmits), else the
// channel's name from the codeplug, or its frequency when it has none
static const char *panels_home_main(const radio_view_t *v, const ui_state_t *s, char *out, size_t cap, color_t *c)
{
	sbuf_t b;
	sb_init(&b, out, cap);
	*c = ui_col.fg;
	if (s->entry) {
		ui_home_entry_text(s, out, cap);
		*c = ui_col.warn;
		return out;
	}
	if (v->vfo) {
		bool tx = v->state == RS_TX && !v->aprs_tx;
		panels_frequency(&b, tx ? v->ch.tx_hz : v->ch.rx_hz);
		*c = tx ? ui_col.tx : ui_col.fg;
		return out;
	}
	if (v->ch.name[0])
		return v->ch.name;
	panels_frequency(&b, v->ch.rx_hz);
	return out;
}

// Commercial shows the talk target only where it isn't the channel's own: one chosen for now, the reply window's, a
// one-shot call's. In the VFO the main line is a frequency, which names no target, so the VFO's is shown too
static bool panels_target_differs(const radio_view_t *v)
{
#if CONFIG_DMR
	const radio_dmr_view_t *d = &v->dmr;
	return v->ch.mode == RADIO_MODE_DMR && d->active &&
		(v->vfo || d->target_manual || d->reply_active || d->one_shot);
#else
	(void)v;
	return false;
#endif
}

// Home's target line shows the talk target: Amateur always, Commercial where it differs from the channel's own (the
// compact layout gives its room to the call lines while they have something to say)
static bool panels_target_line(const radio_view_t *v, const ui_state_t *s)
{
	return !s->entry && !v->ch.rx_only && (s->gui_profile != 0 || panels_target_differs(v));
}

// Amateur's details: the frequency, the timeslot and color code, a VFO's split, a dot for a temporary change. In the
// small font, or 8x16 where only that holds them whole (a narrow screen); too long for both, shortened in the small font
static void panels_home_details(const radio_view_t *v, const ui_state_t *s, int y)
{
	const font_t *f = ui_layout.small;
	sbuf_t b;
	char buf[64];
	sb_init(&b, buf, sizeof buf);
	if (v->temporary)
		sb_str(&b, GLYPH_DOT " ");
	panels_frequency(&b, v->ch.rx_hz);
#if CONFIG_DMR
	if (v->ch.mode == RADIO_MODE_DMR) {
		sb_str(&b, " " GLYPH_DOT " TS");
		sb_u32(&b, v->dmr.ts ? v->dmr.ts : v->ch.timeslot, 1);
		sb_str(&b, " " GLYPH_DOT " CC");
		sb_u32(&b, v->dmr.active ? v->dmr.cc : v->ch.color_code, 1);
	}
#endif
	if (v->vfo && !s->entry && v->ch.tx_hz && v->ch.tx_hz != v->ch.rx_hz && !v->ch.rx_only) {
		sb_str(&b, " " GLYPH_DOT " TX ");
		sb_freq(&b, v->ch.tx_hz);
	}
	int room = gfx_width() - 2 * panels_m()->margin;
	if (gfx_text_width(f, buf) > room && gfx_text_width(&font_aa_8x16, buf) <= room)
		f = &font_aa_8x16;
	if (buf[0])
		panels_center(f, y, buf, ui_col.dim);
}

// From one line of Home's text to the next in font f: a whole cell, so no line's box overlaps another's
static int panels_pitch(const font_t *f)
{
	return f->h;
}

// Where the lines at the foot of Home's channel pane start (its rule), the pane ending at bottom, the first line in
// font f
static int panels_home_lines_top(int bottom, const font_t *f)
{
	return bottom - 1 - ui_layout.small->h - panels_pitch(f) - 2;
}

// The 160 px compact classes, where a reason a call isn't played too wide for the call line takes its short form
// (panels' own keys: the original look's words stay as they are). The full layouts and the 220 px compact panels keep
// the long one, whatever their bezel leaves of the width
#define PANELS_SHORT_WHY_W	160
static bool panels_why_short_ok(void)
{
	return panels_small() && gfx_width() <= PANELS_SHORT_WHY_W;
}

// A reason on the call lines' first line (*text: why a call isn't played, why PTT was refused): in the smaller font
// small where it is too wide for f; on the 160 px classes then its short form where it has one (why_short, in f where
// it fits); and over both lines in small where none fits (its first part into line, which *text becomes, the rest
// returned; else NULL, the second line free)
static const char *panels_why_line(const font_t *f, const font_t **f1, const char **text, const char *why_short,
	const font_t *small, char *line, size_t cap)
{
	int room = gfx_width() - 2 * panels_m()->margin;
	const char *why = *text;
	if (gfx_text_width(f, why) > room)
		*f1 = small;
	if (gfx_text_width(small, why) <= room)
		return NULL;
	if (why_short != NULL && panels_why_short_ok()) {
		*f1 = gfx_text_width(f, why_short) <= room ? f : small;
		if (gfx_text_width(*f1, why_short) <= room) {
			*text = why_short;
			return NULL;
		}
		*f1 = small;
	}
	*text = line;
	const char *rest = ui_wrap_line(small, why, room, line, cap);
	if (gfx_text_width(small, rest) <= room)
		return rest;
	// The rest too long for the second line: ui_wrap_line counts the space after a word against the width, so a word
	// that ends at the line's end moved to the next line ("Encrypted" / "channels can't..."). Asked for one space more
	// it breaks after that word, and where the line it gives fits the room that is the break ("Encrypted channels" /
	// "can't send text")
	const char *more = ui_wrap_line(small, why, room + gfx_text_width(small, " "), line, cap);
	if (gfx_text_width(small, line) <= room)
		return more;
	return ui_wrap_line(small, why, room, line, cap);
}

#if CONFIG_DMR
// Where a DMR call not played goes, to follow its caller on the call lines' first line: " · World · TG 91", else
// " · TG 91" (group), else " · Private call", in font f where the caller and it fit, else in the smaller font (into
// *f1). NULL where neither fits: the caller alone
static const char *panels_call_tail(const font_t *f, const font_t **f1, const char *caller, bool group, uint32_t dst,
	const char *dst_name, char *out, size_t cap)
{
	const font_t *fonts[2] = { f, ui_layout.small };
	int room = gfx_width() - 2 * panels_m()->margin;
	sbuf_t b;
	for (int i = 0; i < 4; i++) {
		sb_init(&b, out, cap);
		sb_str(&b, " " GLYPH_DOT " ");
		if (group)
			panels_target_text(&b, dst, false, i % 2 == 0 ? dst_name : "", true, true);
		else
			sb_str(&b, TR(ACT_ROW_PRIVATE_CALL, "Private call"));
		const font_t *font = fonts[i / 2];
		if (gfx_text_width(font, caller) + gfx_text_width(font, out) <= room) {
			*f1 = font;
			return out;
		}
	}
	return NULL;
}
#endif

// The two lines at the bottom of Home's channel area, under a rule: during a DMR call who is calling (the talker alias,
// the contact's name or the ID) and to which talkgroup (a call it doesn't play: who and where, then why), during a P25
// or NXDN call who is calling (or why it isn't played) and where; while transmitting SENDING for data, the DMR state before and after the
// speech goes through, else the DTMF digits sent, else where PTT talks to (a private call says so), and the time left;
// otherwise one line of what needs
// attention (a refused PTT, a timed transmission, a missing frequency or target, ...).
// The signal is the strip's bars. The lines keep their place, so nothing above them
// moves when a call comes in (the compact layout gives them room only while they have something to say). draw false:
// only whether they have. Returns whether they have
static bool panels_home_lines(const radio_view_t *v, const ui_state_t *s, int bottom, const font_t *f, bool draw)
{
	const ui_layout_t *L = &ui_layout;
	const font_t *f1 = f, *f2 = L->small, *ft2 = NULL;	// ft2: the second line's text in another font than f2
	const char *text = NULL, *text2 = NULL;
	color_t c = ui_col.warn, c2 = ui_col.dim;
	// buf2: 64 bytes, as the lists' wrapped lines. A reason wraps into it in both layouts, and with another size
	// the link-time build stops sharing its one copy of ui_wrap_line with the lists: 8 bytes more on the UI
	// task's deepest path (ui_list_body_fits; make BOARD=<a link-time build> stack-check)
	char buf[72], buf2[64];
	sbuf_t b, b2;
#if CONFIG_AIR
	ui_air_call_t air;
#endif
#if CONFIG_DMR
	const char *tail = NULL;	// where a DMR call not played goes, after its caller on the first line
#endif
	sb_init(&b, buf, sizeof buf);
	sb_init(&b2, buf2, sizeof buf2);
	if (v->state == RS_TX_DENIED) {
		// Why PTT was refused, whole: in 8x16 where it is too wide (the full layouts' small font can be larger), then
		// over both lines in it ("No codec: voice off"), on the full layouts and the compact layout's 160 px classes:
		// there the second line gives way to it ("Try again on a" / "DMR channel"). What two lines don't hold is
		// cut at its end. The 210 px compact class keeps its one line, cut at its end (decided Nov 28)
		text = ui_deny_text(v, v->tx_deny, buf, sizeof buf);
		if (!panels_small() || gfx_width() <= UI_DENY_WRAP_W) {
			ft2 = &font_aa_8x16;
			text2 = panels_why_line(f, &f1, &text, NULL, ft2, buf2, sizeof buf2);
			c2 = c;
		}
	} else if (v->state == RS_TX) {
		bool voice = !v->aprs_tx && !ui_sending_data(v);
		bool private_call;
		const char *label, *word = NULL;
		uint32_t id = voice ? panels_talk_id(v, &private_call, &label) : 0;
#if CONFIG_DMR
		uint8_t st = v->dmr.state;
		if (voice && v->ch.mode == RADIO_MODE_DMR &&
		    (st == RDMR_TX_WAIT || st == RDMR_TX_PERMIT || st == RDMR_TX_ENDING))
			word = ui_dmr_tx_word(&v->dmr);
#endif
		if (!voice) {
			// Data on the air without PTT (a DMR data burst list, an APRS beacon), as the reference theme says it
			text = TR(STATE_SENDING, "SENDING");
			c = ui_col.tx;
		} else if (word != NULL) {
			// Before and after the speech goes through (waiting for the channel, admitted, ending): that first
			text = word;
			c = ui_col.tx;
		} else if (voice && v->dtmf_digits[0] != 0) {
			// The DTMF digits sent in this transmission, newest last (as the reference theme's activity row)
			sb_str(&b, "DTMF ");
			sb_str(&b, v->dtmf_digits);
			text = buf;
			c = ui_col.fg;
		} else if (id && v->ch.mode == RADIO_MODE_DMR) {
			// The target, unless the target line above has it; a private call says so, in the smaller font where
			// that is too wide, then with the name cut at its end: the call type whole and the rest of the line
			// the target's, so a long name keeps its start ("Private to Christopher...")
			int room = gfx_width() - 2 * panels_m()->margin;
			size_t type_len = 0;
			if (private_call && panels_target_line(v, s) && !panels_small()) {
				text = TR(ACT_ROW_PRIVATE_CALL, "Private call");
			} else {
				if (private_call)
					sb_str(&b, TR(CALL_VALUE_PRIVATE_TO, "Private to "));
				type_len = strlen(buf);
				panels_target_text(&b, id, private_call, label, false, s->label_first);
				text = buf;
			}
			if (private_call && gfx_text_width(f, text) > room)
				f1 = L->small;
			if (type_len != 0 && gfx_text_width(f1, text) > room) {
				char target[sizeof buf];
				str_copy(target, sizeof target, buf + type_len);
				buf[type_len] = 0;
				ui_fit_end(f1, target, room - gfx_text_width(f1, buf), buf + type_len, sizeof buf - type_len);
			}
			c = ui_col.fg;
		}
		if (voice && v->tot_s) {
			uint32_t elapsed = v->tx_elapsed_ms / 1000u;
			sbuf_t *t = text != NULL ? &b2 : &b;
			sb_mmss(t, elapsed < v->tot_s ? v->tot_s - elapsed : 0);
			color_t tc = v->tot_warning ? ui_col.warn : ui_col.tx;
			if (text != NULL) {
				text2 = buf2;
				c2 = tc;
			} else {
				text = buf;
				c = tc;
			}
		}
#if CONFIG_DMR
	} else if (v->state == RS_RX && v->ch.mode == RADIO_MODE_DMR && v->dmr.active &&
		   (v->dmr.state == RDMR_RX || v->dmr.state == RDMR_RX_OTHER)) {
		const radio_dmr_call_t *call = &v->dmr.call;
		const char *why = ui_dmr_call_why(&v->dmr);
		if (s->alias_show && v->dmr.alias[0] && v->dmr.state == RDMR_RX) {
			sb_str(&b, v->dmr.alias);
		} else if (call->src_name[0]) {
			sb_str(&b, call->src_name);
		} else {
			sb_str(&b, "ID ");
			sb_u32(&b, call->src, 1);
		}
		text = buf;
		c = ui_col.priv;
		if (call->group)
			panels_target_text(&b2, call->dst, false, call->dst_name, true, true);
		else
			sb_str(&b2, call->to_us ? TR(ACT_ROW_PRIVATE_CALL, "Private call") : "");
		text2 = buf2[0] ? buf2 : NULL;
		if (why != NULL) {
			// A call it doesn't play (encrypted without the key, another talkgroup, no codec): who calls and where
			// the call goes first, then why it isn't played, in the order of the reference theme's call screen.
			// Where goes after the caller on the first line where both fit, and the reason takes the second
			if (text2 != NULL)
				tail = panels_call_tail(f, &f1, buf, call->group, call->dst, call->dst_name, buf2, sizeof buf2);
			// On the 160 px classes its short form ("Encrypted", the same reasons as ui_dmr_call_why) where the long
			// one is too wide and the short one fits; else the long one, cut at its end
			text2 = why;
			if (panels_why_short_ok() && gfx_text_width(f2, why) > gfx_width() - 2 * panels_m()->margin) {
				const char *why_short = v->dmr.state != RDMR_RX_OTHER ? TR(WHY_NO_CODEC_SHORT, "No codec") :
					call->encrypted ? TR(CALL_WHY_ENCRYPTED_SHORT, "Encrypted") :
					TR(CALL_WHY_OTHER_TG_SHORT, "Other TG");
				if (gfx_text_width(f2, why_short) <= gfx_width() - 2 * panels_m()->margin)
					text2 = why_short;
			}
			c2 = ui_col.warn;
		}
#endif
#if CONFIG_AIR
	} else if (v->state == RS_RX && ui_air_call(v, &air)) {
		// A P25 or NXDN call: who calls, or why it isn't played, then where it goes. A reason too wide for the line
		// takes the smaller font, its short form on the 160 px classes, then both lines, before it is cut
		text = ui_air_call_why(&air);
		c = ui_col.warn;
		const char *rest = text != NULL ? panels_why_line(f, &f1, &text, air.enc ?
			TR(CALL_WHY_ENCRYPTED_SHORT, "Encrypted") : TR(CALL_WHY_OTHER_TG_SHORT, "Other TG"), L->small, buf,
			sizeof buf) : NULL;
		if (rest != NULL) {
			text2 = rest;
			c2 = c;
		} else {
			if (text == NULL && air.src != 0) {
				sb_str(&b, "ID ");
				sb_u32(&b, air.src, 1);
				text = buf;
				c = ui_col.priv;
			}
			ui_air_call_dst(text != NULL ? &b2 : &b, &air);
			if (text != NULL) {
				text2 = buf2;
			} else {
				text = buf;
				c = ui_col.fg;
			}
		}
#endif
	} else if (board_hwopt_pending() != NULL) {
		ui_hwopt_needed(&b);
		text = buf;
	} else if (v->ch.rx_hz && !v->ch.tx_hz && !v->ch.rx_only && !v->am && !v->bcast) {
		text = TR(HOME_STATE_NO_TX_FREQ, "No TX frequency");
#if CONFIG_DMR
	} else if (v->ch.mode == RADIO_MODE_DMR && !v->dmr.active && s->dmr_off) {
		text = TR(HOME_STATE_DMR_MODEM_OFF, "DMR modem off");
	} else if (v->ch.mode == RADIO_MODE_DMR && !v->vfo && v->dmr.active && !v->dmr.target_id &&
		   !v->ch.rx_only && !s->gui_profile) {
		text = TR(HOME_STATE_NO_TARGET, "No talk target");
#endif
	}
	if (!draw)
		return text != NULL || text2 != NULL;
	int y2 = bottom - 1 - f2->h, y = y2 - panels_pitch(f), margin = panels_m()->margin;
	if (text != NULL) {
		gfx_hline(margin, y - 2, gfx_width() - 2 * margin, ui_col.line);
#if CONFIG_DMR
		if (tail != NULL) {
			// The caller, then where the call goes in the dim ink, centered together
			int wc = gfx_text_width(f1, text), x = (gfx_width() - wc - gfx_text_width(f1, tail)) / 2;
			gfx_text(f1, x, y, text, c);
			gfx_text(f1, x + wc, y, tail, ui_col.dim);
		} else
#endif
		panels_center(f1, y, text, c);
	}
	if (text2 != NULL)
		panels_center(ft2 != NULL ? ft2 : f2, y2, text2, c2);
	return text != NULL || text2 != NULL;
}

// A line in the larger fonts, enlarged by quarters where it fits (gfx_text_title), else in the medium font
static void panels_home_title(const font_t *f, int top, int quarters, const char *text, color_t c)
{
	const ui_layout_t *L = &ui_layout;
	int w = gfx_width(), room = w - 2 * panels_m()->margin;
	if (!gfx_text_title(f, w / 2, top + f->ascent * quarters / 4, room, text, c, quarters) &&
	    !gfx_text_title(L->medium, w / 2, top + L->medium->ascent * quarters / 4, room, text, c, quarters))
		panels_center(L->medium, top, text, c);
}

// Text whose capitals are centered on cy, allowing for the font's blank rows
static void panels_native_caps(const font_t *font, int x, int cy, const char *label, color_t ink)
{
	int top, rows;
	font_glyph(font, 'M', &top, &rows);
	int y = cy - rows / 2 - top;
	gfx_text(font, x, y > 0 ? y : 0, label, ink);
}

// Home's frame on the gutter: the strip (no mode word), the mode bar under it (the mode in the largest font, and the
// GPS clock where the strip had no room for it) and the channel pane down to bottom. The compact layout has no mode
// bar: its strip has the mode word. Returns the pane's top
static int panels_home_frame(const radio_view_t *v, const ui_state_t *s, int bottom)
{
	// The panes' and the bar's colors first: on a display with a 16-color palette the text's shades take what is left
	const color_t colors[] = { panels_gutter, ui_col.strip_bg, panels_row_bg, ui_col.bg, ui_col.fg, ui_col.hint_bg,
		panels_bar_fg };
	gfx_clear(panels_gutter);
	gfx_reserve_colors(colors, sizeof colors / sizeof colors[0]);
	bool clock = panels_draw_status(v, v->state, s, panels_gutter, true);
	int y = ui_layout.strip_h + 1;
	if (panels_small()) {
		panels_pane(y, bottom - y, ui_col.bg);
		return y;
	}
	panels_pane(y, PANELS_MODE_H, panels_row_bg);
	panels_native_caps(FONT_AA_LARGEST, 15, y + PANELS_MODE_H / 2, panels_status_mode(v, s), ui_col.fg);
	char time[24];
	if (clock && panels_clock(s, time, sizeof time)) {
		// The GPS clock the crowded strip had no room for, at the mode bar's right end (as in step 2)
		const font_t *f = &font_aa_8x16;
		gfx_text(f, gfx_width() - 15 - gfx_text_width(f, time), y + (PANELS_MODE_H - f->h) / 2, time, ui_col.dim);
	}
	y += PANELS_MODE_H + 2;
	panels_pane(y, bottom - y, ui_col.bg);
	return y;
}

// The flags of Home's bar: what OK and Back do (keys, from ui_home_hint), Menu on the compact bar's left where OK opens
// it (ui_home_ok_menu), and its idle hint (s->home_hint) starts with the menu's group; Hint row off leaves out the hints,
// and so does the compact layout, whose Home has no hint line (its pane keeps the room, so Commercial and Amateur fit
// whole), and a note, which the full layout's Home has at its pane's foot (panels_home_note)
static unsigned panels_home_bar(const ui_state_t *s, const char *hint, uint16_t keys)
{
	return (ui_home_ok_menu(s) ? PANELS_BAR_MENU : 0u) | (hint != NULL && hint == s->home_hint ? PANELS_BAR_IDLE : 0u) |
		(s->hints && !panels_small() && !(keys & UI_KEYS_NOTE) ? 0u : UI_BAR_NO_HINTS) | UI_BAR_KEYS(keys);
}

// Home's hint row is in use: the knob's volume bar shows (ui_draw_volume_bar, in the rows from the hint row's top) in
// the compact layout, whose bar the hint row is above; the full layout's has none, and the volume bar lies over it
static bool panels_home_row(const ui_state_t *s)
{
	return panels_small() && s->volbar >= 0;
}

// Where Home's channel pane ends: above the hint row while it is in use
static int panels_home_bottom(const ui_state_t *s)
{
	return panels_home_row(s) ? panels_hint_top() - 2 : panels_footer_top() - panels_m()->home_gap;
}

// The full layout's note at the foot of Home's pane (UI_KEYS_NOTE: why PTT is refused and the fix, a hardware option's
// path, no codec), the pane ending at bottom: in the small font, the original look's hint font (9x18 where the build has
// it), the longest of its forms that fits one line, else its first on two, broken at the last space or after the last
// '>' (a menu path, "Menu>Programmazione>Hardware") that leaves the first within the room, the second cut at its end
// where even it doesn't fit. Returns where the lines above end (a row into its cell, whose blank top is their gap),
// bottom where there is none. draw false: only where it goes
static int panels_home_note(const ui_state_t *s, const char *hint, uint16_t keys, int bottom, bool draw)
{
	if (panels_small() || !(keys & UI_KEYS_NOTE) || hint == NULL || s->toast != NULL)
		return bottom;
	const font_t *f = ui_layout.small;
	const int room = gfx_width() - 2 * panels_m()->margin;
	char form[64], line[64];
	const char *rest = "";
	size_t brk = 0;
	if (!panels_alt(f, hint, room, form, sizeof form)) {
		for (size_t n = 1; form[n] != 0; n++) {
			size_t end = form[n] == ' ' ? n : form[n - 1] == '>' ? n : 0;
			if (end == 0)
				continue;
			memcpy(line, form, end);
			line[end] = 0;
			if (gfx_text_width(f, line) > room)
				break;
			brk = end;
		}
		if (brk != 0) {
			rest = form + brk;
			while (*rest == ' ')
				rest++;
		}
	}
	int lines = *rest ? 2 : 1, top = bottom - lines * f->h;	// their cells' blank top rows are the gap above
	if (draw) {
		char fit[64];
		for (int k = 0; k < lines; k++) {
			if (k == 0 && *rest) {
				memcpy(line, form, brk);
				line[brk] = 0;
			} else {
				str_copy(line, sizeof line, k ? rest : form);
			}
			ui_fit_end(f, line, room, fit, sizeof fit);
			gfx_text(f, (gfx_width() - gfx_text_width(f, fit)) / 2, top + k * f->h, fit, ui_col.warn);
		}
	}
	return top + 1;
}

// Home's assigned soft key's label for the bar: none where the key does Back's own job in the full layout, whose bar
// then says what Back does on Home (End reply, Stop scan; UI_KEYS)
static const char *panels_home_soft_key(const ui_state_t *s)
{
#if CONFIG_KEY_ASSIGN
	if (!panels_small() && s->home_soft_key_back)
		return NULL;
#endif
	return ui_home_soft_key(s);
}

static void panels_home_footer(const ui_state_t *s, const char *hint, uint16_t keys, int bottom)
{
	// Above the pane's lower edge; what it reads of the screen under it stays clear of the panes' rounded corners
	int inset = panels_m()->inset;
	ui_banner_box(s, bottom, inset + 5, inset + 5, ui_col.strip_bg);
	if (s->toast != NULL)
		ui_draw_hint(s->toast, true);
	else if (s->locked && hint != NULL)
		panels_bar_sentence(hint);	// what unlocks the keys, in large text (as in step 2), Hint row on or off
	else if (hint != NULL)
		panels_bottom(hint, panels_home_bar(s, hint, keys), panels_home_soft_key(s));	// the soft keys stay with Hint row off
}

// Home: the frame, then in the channel pane the zone, the channel's name as the main line (larger in Commercial), the
// talk target where the layout shows it (Commercial: only one that isn't the channel's own; Amateur: always) and
// Amateur's details, with the two lines of a call or of what needs attention at the pane's foot. Large text keeps the
// zone, the main line and the target, larger, without the details. Where the pane is short (the hint row above the bar)
// the main line takes fewer quarters of enlargement, then the details row and the zone line go, before anything
// overlaps. In the compact layout the lines at the foot take room only while they have something to say, and then
// over the target and the details, which go. noinline: inlined in panels_home, its buffers would be in the frame the
// reference Home is drawn from
static void __attribute__((noinline)) panels_draw_home(const radio_view_t *v, const ui_state_t *s)
{
	const ui_layout_t *L = &ui_layout;
	uint16_t keys;
	const char *hint = ui_home_hint(v, s, &keys);
	const int pane_end = panels_home_bottom(s);
	int top = panels_home_frame(v, s, pane_end) + 2;	// the zone's cell clear of the mode's
	int bottom = panels_home_note(s, hint, keys, pane_end, true);	// what is above stays clear of the note
	bool commercial = s->gui_profile == 0, large = s->large_text;
	char buf[64], target[48];
	color_t c;
	const char *main_line = panels_home_main(v, s, buf, sizeof buf, &c);
	bool private_call;
	const char *label;
	uint32_t id = panels_talk_id(v, &private_call, &label);
	sbuf_t b;
	sb_init(&b, target, sizeof target);
	if (!panels_target_line(v, s)) {
		// no target line
	} else if (id) {
		panels_target_text(&b, id, private_call, label, !commercial && !large, s->label_first);
#if CONFIG_DMR
	} else if (!commercial && v->ch.mode == RADIO_MODE_DMR && v->dmr.active) {
		sb_str(&b, TR(HOME_STATE_NO_TARGET, "No talk target"));
#endif
	}
	// The lines at the foot keep their place: what is above fits over them. Where it doesn't, in this order: the main
	// line takes fewer quarters of enlargement, the target, the zone and the foot's first line take the small font,
	// then the details row and the zone line go
	const font_t *tf = large ? L->large : L->medium, *zf = L->medium, *lf = L->medium;
	bool zone = true, details = !commercial && !large && !s->entry;
	int quarters = commercial || large ? 6 : 4;
	bool lines = !panels_small() || panels_home_lines(v, s, bottom, lf, false);
	if (panels_small() && lines) {
		details = false;
		target[0] = 0;
	}
	for (;;) {
		int need = (zone ? panels_pitch(zf) : 0) + L->large->h * quarters / 4 +
			(target[0] ? panels_pitch(tf) : 0) + (details ? L->small->h : 0);
		if (need <= (lines ? panels_home_lines_top(bottom, lf) : bottom - 2) - 1 - top)
			break;
		bool smaller = L->small != L->medium;	// the compact layout's are both 8x16
		if (quarters > 4)
			quarters--;
		else if (target[0] && tf == L->medium && smaller)
			tf = L->small;
		else if (zone && zf == L->medium && smaller)
			zf = L->small;
		else if (lf == L->medium && smaller)
			lf = L->small;
		else if (details)
			details = false;
		else if (zone)
			zone = false;
		else
			break;
	}
	int y = top;
	if (zone) {
		panels_center(zf, y, v->vfo ? "VFO" : v->zone_name, ui_col.dim);
		y += panels_pitch(zf);
	}
	panels_home_title(L->large, y, quarters, main_line, c);
	y += L->large->h * quarters / 4;
	if (target[0]) {
		if (large)
			panels_home_title(L->large, y, 4, target, ui_col.fg);
		else
			panels_center(tf, y, target, ui_col.fg);
		y += panels_pitch(tf);
	}
	if (details)
		panels_home_details(v, s, y);

	panels_home_lines(v, s, bottom, lf, true);
	panels_home_footer(s, hint, keys, pane_end);
}

static bool panels_operational_home(const radio_view_t *v)
{
#if CONFIG_DMR_TRUNK
	if (v->t3.sys != 0)
		return true;
#endif
	if (v->ch.kind == CODEPLUG_KIND_DMR_TRUNK || v->ch.kind == CODEPLUG_KIND_P25_TRUNK ||
	    (v->ch.kind != CODEPLUG_KIND_NONE && !codeplug_kind_built(v->ch.kind)))
		return true;
#if CONFIG_DMR
	return v->ch.mode == RADIO_MODE_DMR && v->dmr.sfr_rpt;
#else
	return v->ch.mode == RADIO_MODE_DMR;
#endif
}
static void panels_row(int x, int y, int w, int h, color_t ink)
{
	// Three stepped bands round off the corners cleanly at native resolution.
	gfx_fill(x + 3, y, w - 6, h, ink);
	gfx_fill(x + 1, y + 1, w - 2, h - 2, ink);
	gfx_fill(x, y + 3, w, h - 6, ink);
}

// The focus's accent bar: the highlight's rounded left end in the accent color, the row's full height, so it reads as
// the edge of the highlight and not as a character before the text
static void panels_accent_bar(int x, int y, int h)
{
	gfx_fill(x, y + 3, 1, h - 6, panels_accent);
	gfx_fill(x + 1, y + 1, PANELS_ACCENT_W - 2, h - 2, panels_accent);
	gfx_fill(x + PANELS_ACCENT_W - 1, y, 1, h, panels_accent);
}

// A row or tile: its panel, the focus as the filled highlight with its accent bar (amber while its editor is open)
static void panels_cell_panel(int x, int y, int w, int h, bool focus, bool edit)
{
	if (!focus) {
		panels_row(x, y, w, h, panels_row_bg);
		return;
	}
	(void)edit;	// the value editor is a focused row; its markers carry the accent (panels_cell)
	panels_row(x, y, w, h, panels_row_focus);
	panels_accent_bar(x, y, h);
}

// The compact layout's row height for every list: 18 px, the 8x16 font in a 16 px panel (the full layout's rows are
// panels_row_pitch's)
static int panels_row_h(void)
{
	return panels_m()->row_h;
}

// --- The theme ---

// Home for a channel whose Home body is the reference theme's: this theme's strip and Home's soft key bar (Menu, the
// unlock sentence while the keys are locked, as its own Home), the body's regions down to the hint row where it is in
// use, else to the bar (the compact layout has no hint line there), a zone name cut at its end. A DMR call there is the
// reference theme's call screen (its transmit states: waiting for the grant, admitted) in the same frame.
// noinline: its caller's frame stays small
static void __attribute__((noinline)) panels_home_operational(const radio_view_t *v, const ui_state_t *s)
{
	uint16_t keys;
	const char *hint = ui_home_hint(v, s, &keys);
	int bottom = panels_home_bottom(s);
	// A note (the full layout's) at the foot of the body's regions, which end above it
	int note = panels_home_note(s, hint, keys, panels_footer_top() - panels_m()->home_gap, false);
	ui_layout_regions(&ui_layout, ui_layout.strip_h, panels_home_row(s) ? panels_hint_top() :
		note < panels_footer_top() - panels_m()->home_gap ? note : panels_footer_top());
#if CONFIG_DMR
	if (ui_dmr_call_screen(v)) {
		ui_reference_call_body(v, s);
	} else
#endif
	{
		gfx_clear(ui_col.bg);
		ui_draw_top(v, s, NULL, NULL);
		ui_reference_home_body(v, s, true);
	}
	panels_home_note(s, hint, keys, panels_footer_top() - panels_m()->home_gap, true);
	ui_layout_regions(&ui_layout, ui_layout.strip_h, panels_hint_y());	// as panels_layout left them
	panels_home_footer(s, hint, keys, bottom);
}

// Home. A trunked or single-frequency repeater channel, or one of a kind this build lacks, keeps the reference theme's
// Home body and call screen, drawn in this theme's strip, regions and Home's bar. The full layout's call screen keeps
// the reference theme's hints ("Release PTT to stop") in this theme's bottom row, except while the keys are locked
static void panels_home(const radio_view_t *v, const ui_state_t *s)
{
	if (!panels_operational_home(v))
		panels_draw_home(v, s);
#if CONFIG_DMR
	else if (!panels_small() && ui_dmr_call_screen(v) && !s->locked)
		ui_reference_home(v, s);	// locked: this theme's bar says what unlocks (its hints would offer keys locked)
#endif
	else
		panels_home_operational(v, s);
}

#if CONFIG_DUAL_WATCH
// Dual watch's Home in Home's frame: its panes inset in the channel pane, the calls heard under them (room for 2 lines
// in the full layout, 1 in the compact one, the panes' padding and gap giving way as the room measured needs), a
// refused PTT's reason centered. Commercial names the talk target where the channel number would be
static const ui_dual_style_t panels_dual[][2] = {
	{
		{ .inset = 12, .deny_margin = 15, .target_label = true, .calls = true, .fallback = true,
		  .list_rows = 2 },								// Commercial
		{ .inset = 12, .deny_margin = 15, .calls = true, .fallback = true, .list_rows = 2 },	// Amateur
	}, {	// the compact layout's narrower margins
		{ .inset = 6, .deny_margin = 6, .target_label = true, .calls = true, .fallback = true, .list_rows = 1 },
		{ .inset = 6, .deny_margin = 6, .calls = true, .fallback = true, .list_rows = 1 },
	},
};

static void panels_home_dual(const radio_view_t *v, const ui_state_t *s)
{
	uint16_t keys;
	const char *hint = ui_dual_hint(v, s, &keys);
	const int pane_end = panels_home_bottom(s);
	int top = panels_home_frame(v, s, pane_end);
	int pad = panels_small() ? 2 : 4;
	int bottom = panels_home_note(s, hint, keys, pane_end, true);
	ui_home_dual_body(v, s, top + pad, bottom - pad, &panels_dual[panels_small()][s->gui_profile != 0]);
	panels_home_footer(s, hint, keys, pane_end);
}
#endif

// The marks that move: the scan mark's highlight every 100 ms, the roaming mark every 125 ms while it searches or
// surveys (and the simulator's recording dot)
static bool panels_animate(const radio_view_t *v, const ui_state_t *s, uint32_t now_ms)
{
	if (v->scan != 0 && v->scan != 3 && now_ms / 100u != s->now_ms / 100u)
		return true;
	bool slides = panels_small() && panels_marquee.live;
#ifdef GFX_FIT_TRACE
	slides = slides && !s->gui_sim_still;
#endif
	if (slides && panels_marquee_pos(now_ms) != panels_marquee_pos(s->now_ms))
		return true;
#if CONFIG_DMR_ROAMING
	if ((v->roam.state == RROAM_STATE_SEARCH || v->roam.state == RROAM_STATE_SURVEY) &&
	    now_ms / 125u != s->now_ms / 125u)
		return true;
#endif
#ifdef GFX_FIT_TRACE
	if (s->gui_sim_recording && now_ms / 400u != s->now_ms / 400u)
		return true;
#endif
	return false;
}

// The palette entries the rows need, taken before anything else is drawn (the icons are in the ink and the accent)
static void panels_list_colors(void)
{
	const color_t row_colors[] = { panels_row_bg, panels_row_focus, panels_accent, ui_col.fg, ui_col.hint_bg,
		panels_bar_fg };
	gfx_reserve_colors(row_colors, sizeof row_colors / sizeof row_colors[0]);
}

static bool panels_titled(const ui_list_t *l)
{
	return l->prefix || l->name;
}

// The scroll position, "n/N" in the 8x16 font: the n-th entry of the list's count. Returns its width
static int panels_badge(const ui_list_t *l, unsigned n, char *out, size_t cap)
{
	sbuf_t b;
	sb_init(&b, out, cap);
	sb_u32(&b, n, 1);
	sb_chr(&b, '/');
	sb_u32(&b, l->count, 1);
	return gfx_text_width(&font_aa_8x16, out);
}

#define PANELS_GRID_ROWS 3	// a grid's rows of tiles, each two lines of text high
#define PANELS_QUICK_CHARS 9	// the full layout's Quick: a tile's room for its name, in characters of the small font
#define PANELS_TILE_CHARS 11	// a grid tile's room for text at the full margins, in characters of the 8x16 font

// The margins of the 3x3 grids (the main menu, Quick): from the screen's edges, between the tiles, and the main menu's
// label from its tile's left edge (its right one 3 px). The full ones where a tile keeps room for PANELS_TILE_CHARS
// characters with them, else narrow ones that give their room to the text (a narrow screen)
typedef struct { int x0, gap, label; } panels_grid_t;

static panels_grid_t panels_grid(void)
{
	const panels_grid_t full = { 5, 3, 7 }, narrow = { 2, 2, 3 };	// the compact layout's Quick
	int tile = (gfx_width() - 2 * full.x0 - 2 * full.gap) / 3;
	return tile - full.label - 3 >= PANELS_TILE_CHARS * font_aa_8x16.w ? full : narrow;
}

#define PANELS_ROW_CHARS 31	// a row's room for text in the small font at the full width, in characters

// A list's font: the small one (9x18 where the build has it) where a row holds PANELS_ROW_CHARS characters of it, else
// 8x16 for the whole list, labels and values (a narrow screen; the rows keep their height)
static const font_t *panels_list_font(void)
{
	const panels_metrics_t *m = panels_m();
	const font_t *f = ui_layout.small;
	int room = gfx_width() - 2 * m->list_x - m->text_x - 5;
	return room / f->w >= PANELS_ROW_CHARS ? f : &font_aa_8x16;
}

// In the compact layout a list takes the hint row's room where the row has nothing to show: Hint row off, or a hint
// whose every group the bar says (ui_list_bar: the flags ui_draw_list draws the list's bottom row with). The full
// layout keeps the row's room either way
static bool panels_rows_free(const ui_list_t *l)
{
	return panels_small() && (l->hint == NULL || !panels_hint_has_row(l->hint, ui_list_bar));
}

// Where a list's cells end: in the full layout above the bar (y_end: it has no hint row). In the compact layout a row's
// panel may run under the hint row's text where the row's text ends above it, a grid's tiles end above the hint row,
// and where the hint row is empty they run to the bar
static int panels_list_end(const ui_list_t *l, int y_end)
{
	if (y_end != ui_layout.hint_y || !panels_small())
		return y_end;
	if (panels_rows_free(l))
		return panels_footer_top() - (l->kind == UI_LIST_PLAIN ? panels_m()->bar_gap : 2);
	// The last row's text ends above the hint row's; its panel may reach under the row's blank top
	int row_text_end = panels_hint_top() + (panels_row_h() - panels_list_font()->h) / 2;
	return l->kind == UI_LIST_PLAIN ? row_text_end : panels_hint_top() - 2;
}

// The full layout's list rows: in 12x24 where a row's label and value fit it, else in the small font (9x18 where the
// build has it), every row PANELS_ROW_PITCH high (5 on 310 x 240) where a row holds PANELS_ROW_CHARS_FULL characters
// of 12x24, else (a narrow screen, where most rows take the small font) PANELS_ROW_PITCH_NARROW; with Large text
// PANELS_ROW_PITCH_LARGE, for 16x32 labels (4 on 310 x 240). The compact layout's rows are its metrics' height
#define PANELS_ROW_PITCH	28
#define PANELS_ROW_PITCH_NARROW	24
#define PANELS_ROW_PITCH_LARGE	35
#define PANELS_ROW_CHARS_FULL	22
static int panels_row_pitch(void)
{
	const panels_metrics_t *m = panels_m();
	if (panels_small())
		return m->row_h;
	if (panels_large)
		return PANELS_ROW_PITCH_LARGE;
	int room = gfx_width() - 2 * m->list_x - m->text_x - 5;
	return room / font_aa_12x24.w >= PANELS_ROW_CHARS_FULL ? PANELS_ROW_PITCH : PANELS_ROW_PITCH_NARROW;
}

// The entries a screen of the list shows (for the room the title keeps for the scroll position)
static int panels_list_page(const ui_list_t *l, int y)
{
	if (l->kind == UI_LIST_HUB)
		return 3 * PANELS_GRID_ROWS;
	if (l->kind == UI_LIST_MENU)
		return 2 * PANELS_GRID_ROWS;
	int rows = (panels_list_end(l, ui_layout.hint_y) - y) / panels_row_pitch();
	return rows < 1 ? 1 : rows;
}

// A list's palette entries, then its heading: the strip and the title, with room kept at its right for the scroll
// position where the list has more entries than a screen shows, or the strip alone for a list without a title
static int panels_list_head(const radio_view_t *v, const ui_state_t *s, const ui_list_t *l, bool draw)
{
	if (draw) {
		panels_list_colors();
		// The strip straight from here, not through the top op: its title's frame would join the deepest path of
		// the UI task (make stack-check)
		panels_draw_status(v, v->state, s, ui_col.bg, false);
	}
	if (!panels_small() && l->kind != UI_LIST_PLAIN) {
		// The full layout's grids: their tiles take the title row's room, and the bar's middle has the title
		if (draw)
			panels_grid_title = l->prefix != NULL ? l->prefix : l->name;
		return ui_layout.strip_h;
	}
	if (!panels_titled(l))
		return ui_layout.strip_h;
	char badge[16];
	int y = panels_title(NULL, NULL, 0, false);
	// A header or a body takes rows from the page, so with one the position may show for any list of two or more
	bool over = l->count > panels_list_page(l, y) || ((l->header != NULL || l->body != NULL) && l->count > 1);
	int reserve = over ? panels_badge(l, l->count, badge, sizeof badge) + 8 : 0;
	// The compact layout's grids name their focused tile in the title row (panels_focus_title)
	bool tiles = panels_small() && l->kind != UI_LIST_PLAIN;
	return panels_title(tiles ? NULL : l->prefix, tiles ? NULL : l->name, reserve, draw);
}

// Rows of one height, inset from the edges, as many as fit. The main menu as a grid of three columns in the keypad's
// order (1 2 3 across), the first level of Settings as one of two columns (1 2 3 down); a grid's tiles are two lines
// of the 8x16 font high, one fixed split of the columns for the whole list, a page at a time
#define PANELS_TILE_PAD	7	// a full layout tile's label from its edges together: clear of the accent bar, 2 px at the right
#define PANELS_TILE_ICON_H	18	// ... the line of its icon and digit over the label (the icon's ink reaches 1 px past it)
#define PANELS_TILE_SIDE_MIN	(30 + 9 * 9)	// ... a tile wide enough for its label beside its icon (Settings' on 310 px)
#define PANELS_TILE_MIN_CHARS	9	// ... the least a Menu column holds, in characters ("y roaming", a value by the digit)

// The widest word of a label's first form in font f: the narrowest a tile can be with every word on a line whole
static int panels_word_w(const font_t *f, const char *label)
{
	char form[40];
	bool more;
	gfx_text_alt(label, 0, form, sizeof form, &more);
	int widest = 0;
	for (char *w = form; *w;) {
		char *end = strchr(w, ' '), was = 0;
		if (end != NULL) {
			was = *end;
			*end = 0;
		}
		int ww = gfx_text_width(f, w);
		widest = ww > widest ? ww : widest;
		if (end == NULL)
			break;
		*end = was;
		w = end + 1;
	}
	return widest;
}

// The full layout's grids, in the room of the title row and the hint row, their labels in the small font (9x18 where the
// build has it). The Menu in the keypad's order (1 2 3 across), three columns where the screen holds three of
// PANELS_TILE_MIN_CHARS, else two (a narrow screen), each column as wide as its widest word needs, then a share of the
// rest (or, where the words need more than the screen, its share of the screen); as many rows as its entries need where a
// tile keeps a line for its label under its icon. Settings in two columns (1 2 3 down), three rows of tiles with the label beside the icon
// where a tile is wide enough, else as many rows as hold the icon over two lines of label. A page at a time
static void __attribute__((noinline)) panels_grid_full(const ui_list_t *l, int y, int y_end, ui_list_geom_t *g)
{
	const font_t *f = ui_layout.small;
	const bool hub = l->kind == UI_LIST_HUB;
	// Settings' wide tiles at the list rows' edges (labels beside the icons), else 2 px from the screen's edges and 3 apart
	const int w = gfx_width(), lx = panels_m()->list_x;
	const bool side = !hub && (w - 2 * lx - 8) / 2 >= PANELS_TILE_SIDE_MIN;
	const int x0 = side ? lx : 2, gap = side ? 8 : 3;
	int need[UI_LIST_COLS] = { 0, 0, 0 }, cols = 2;
	if (hub) {
		// Three columns where the screen has room for three of the least (a translation's longer word then shares
		// what the others leave), else two
		const int least = PANELS_TILE_MIN_CHARS * f->w + PANELS_TILE_PAD;
		cols = w - 2 * x0 - 2 * gap >= 3 * least ? 3 : 2;
		ui_item_t it;
		for (uint16_t i = 0; i < l->count; i++) {
			memset(&it, 0, sizeof it);
			l->item(i, &it);
			int ww = panels_word_w(f, it.label) + PANELS_TILE_PAD;
			ww = ww > least ? ww : least;
			need[i % cols] = ww > need[i % cols] ? ww : need[i % cols];
		}
	}
	int avail = w - 2 * x0 - (cols - 1) * gap, sum = need[0] + need[1] + need[2], used = 0;
	for (int i = 0; i < UI_LIST_COLS; i++) {
		int cw = i >= cols ? 0 : !hub || sum == 0 ? avail / cols : sum <= avail ? need[i] + (avail - sum) / cols :
			need[i] * avail / sum;
		if (i == cols - 1)
			cw = avail - used;	// the last column takes what the divisions left
		g->col_w[i] = (int16_t)cw;
		used += cw;
	}
	int room = y_end - y, rows;
	if (hub) {
		rows = (l->count + cols - 1) / cols;
		while (rows > 1 && room / rows < PANELS_TILE_ICON_H + f->h + 6)
			rows--;
	} else {
		rows = side ? 3 : room / (PANELS_TILE_ICON_H + 2 * f->h + 4);
	}
	g->rows = (uint8_t)(rows < 1 ? 1 : rows);
	g->cols = (uint8_t)cols;
	g->x = (int16_t)x0;
	g->col_gap = (int8_t)gap;
	g->pitch = (int16_t)(room / g->rows);
	g->paged = true;
	g->across = hub;
	g->font = f;
	unsigned per = (unsigned)g->rows * g->cols;
	panels_grid_page = (uint8_t)(l->focus / per + 1u);
	panels_grid_pages = (uint8_t)((l->count + per - 1u) / per);
}

static const font_t *panels_page_font;	// the font of the full layout's rows being drawn (panels_list_geom)
static const font_t *panels_rows_font(const ui_list_t *l, int rows, int w);

static void panels_list_geom(const ui_list_t *l, int y, int y_end, ui_list_geom_t *g)
{
	g->y = (int16_t)y;
	y_end = panels_list_end(l, y_end);
	if (!panels_small()) {
		if (l->kind != UI_LIST_PLAIN) {
			panels_grid_full(l, y, y_end, g);
			return;
		}
		// The full layout's rows: their font is each row's (panels_cell)
		int rows = (y_end - y) / panels_row_pitch();
		// A narrow screen's rows from 2 px of its edges: its room for text goes to the rows' small font
		g->x = (int16_t)(panels_row_pitch() == PANELS_ROW_PITCH_NARROW ? 2 : panels_m()->list_x);
		g->cols = 1;
		g->col_gap = 0;
		g->paged = g->across = false;
		g->font = &font_aa_12x24;
		g->rows = (uint8_t)(rows < 1 ? 1 : rows);
		g->pitch = (int16_t)panels_row_pitch();
		g->col_w[0] = (int16_t)(gfx_width() - 2 * g->x);
		g->col_w[1] = g->col_w[2] = 0;
		panels_page_font = panels_rows_font(l, g->rows, g->col_w[0]);
		return;
	}
	int cols = l->kind == UI_LIST_HUB ? 3 : l->kind == UI_LIST_MENU ? 2 : 1;
	panels_grid_t grid = panels_grid();
	g->x = cols == 3 ? grid.x0 : panels_m()->list_x;
	g->cols = (uint8_t)cols;
	g->col_gap = (int8_t)(cols == 3 ? grid.gap : cols == 2 ? 8 : 0);
	g->paged = cols > 1;
	g->across = cols == 3;
	g->font = cols > 1 ? &font_aa_8x16 : panels_list_font();
	int rows = cols > 1 ? PANELS_GRID_ROWS : (y_end - y) / panels_row_h();
	g->rows = (uint8_t)(rows < 1 ? 1 : rows);
	g->pitch = (int16_t)(cols > 1 ? (y_end - y) / PANELS_GRID_ROWS : panels_row_h());
	int inner_w = gfx_width() - 2 * g->x, col_w = (inner_w - (cols - 1) * g->col_gap) / cols;
	for (int i = 0; i < UI_LIST_COLS; i++)
		g->col_w[i] = (int16_t)(i < cols - 1 ? col_w : i == cols - 1 ? inner_w - (cols - 1) * (col_w + g->col_gap) : 0);
}

// The compact layout's title row over a grid: the focused tile's label, the longest of its alternates that fits, and its
// value after it where that fits too, in the medium font; reserve pixels kept free at its right for the scroll
// position. line and fit: the caller's buffers of cap bytes
static void panels_focus_title(const char *label, const char *value, int reserve, char *line, char *fit, size_t cap)
{
	const panels_metrics_t *m = panels_m();
	const font_t *f = ui_layout.medium;
	int room = gfx_width() - 2 * m->margin - reserve, y = ui_layout.strip_h + m->title_pad;
	if (!panels_alt(f, label, room, line, cap)) {
		ui_fit_end(f, line, room, fit, cap);
		str_copy(line, cap, fit);
	}
	int x = gfx_text(f, m->margin, y, line, ui_col.fg) + 2 * f->w;
	if (value != NULL && value[0] && panels_alt(f, value, m->margin + room - x, fit, cap))
		gfx_text(f, x, y, fit, ui_col.dim);
}

// The compact layout's grid tile: its icon (in the ink, the accent on focus) and its digit, centered in the tile; the title
// row names the focused one, with its value (not the zone's name on Zones' tile: Home shows the zone). The full
// layout's tiles are panels_tile_full's
static void panels_tile_text(const ui_list_t *l, const ui_cell_t *c, const ui_item_t *it, color_t num_ink)
{
	const font_t *f = &font_aa_8x16;
	char line[40], fit[40];
	bool icon = it->icon != UI_MENU_ICON_NONE;
	color_t icon_ink = c->focus ? panels_accent : ui_col.fg;
	const panels_icon_set_t *set = panels_set();
	int live = set->canvas - 4, iw = icon ? live + 2 : 0, cy = c->y + c->h / 2;
	int gx = c->x + (c->w - iw - (it->num ? f->w : 0)) / 2;
	if (icon)
		panels_icon(it->icon, gx - 2, cy - set->canvas / 2, icon_ink);
	if (it->num) {
		char n[2] = { it->num, 0 };
		gfx_text(f, gx + iw, cy - f->h / 2, n, num_ink);
	}
	if (c->focus) {
		int reserve = l->count > panels_list_page(l, 0) ? panels_badge(l, l->count, fit, sizeof fit) + 8 : 0;
		panels_focus_title(it->label, it->icon != UI_MENU_ICON_ZONES ? it->value : NULL, reserve, line, fit,
				   sizeof line);
	}
}

// One line of a tile's label wrapped at a space (ui_wrap_line), a word that ends at the line's end kept on it: asked for
// a character more, ui_wrap_line (which counts the space after a word against the room) keeps "Security &" on a line of
// its width, taken where the line it gives fits
static const char *panels_wrap(const font_t *f, const char *t, int room, char *line, size_t cap)
{
	const char *rest = ui_wrap_line(f, t, room + f->w, line, cap);
	if (gfx_text_width(f, line) > room)
		rest = ui_wrap_line(f, t, room, line, cap);
	if (rest > t && *rest && *rest != ' ' && rest[-1] != ' ') {
		// A word longer than the line, broken inside it: whole on its line, shortened at its end
		const char *end = rest;
		while (*end && *end != ' ')
			end++;
		char word[40];
		size_t n = (size_t)(end - t) < sizeof word - 1 ? (size_t)(end - t) : sizeof word - 1;
		memcpy(word, t, n);
		word[n] = 0;
		ui_fit_end(f, word, room, line, cap);
		rest = end;
		while (*rest == ' ')
			rest++;
	}
	return rest;
}

// The full layout's grid tile in the small font (9x18 where the build has it): Settings' on a wide tile with its icon at
// the left and its digit and label beside it, the label going on to a second line at a word where it is too long for
// one (a first word too long for the room beside the digit starts the second line, under the icon); else, the Menu's
// and a narrow screen's, the icon with its digit (and the entry's value at the right) over the label, wrapped at spaces
// into the lines the tile has, in the longest of its forms they hold whole, its last line shortened where none does.
// The label 1 px clear of the focus's accent bar, focused or not, so the labels of a column line up
static void panels_tile_full(const ui_list_t *l, const ui_cell_t *c, const ui_item_t *it, color_t fg, color_t vfg,
	color_t num_ink)
{
	const font_t *f = ui_layout.small;
	char line[40], form[40];
	bool icon = it->icon != UI_MENU_ICON_NONE;
	color_t icon_ink = c->focus ? panels_accent : ui_col.fg;
	const int top = c->y + 1, h = c->h - 2, lx = c->x + PANELS_ACCENT_W + 1, right = c->x + c->w - 2;
	char n[2] = { it->num, 0 };
	if (l->kind == UI_LIST_MENU && c->w >= PANELS_TILE_SIDE_MIN) {
		int x = c->x + (icon ? 30 : PANELS_ACCENT_W + 1), tx = x + (it->num ? 2 * f->w : 0);
		// A first word too long for the room beside the digit goes whole to the second line
		const char *sp = strchr(it->label, ' ');
		size_t first = sp != NULL ? (size_t)(sp - it->label) : strlen(it->label);
		const char *rest = it->label;
		line[0] = 0;
		if (first < sizeof line) {
			memcpy(line, it->label, first);
			line[first] = 0;
		}
		if (first < sizeof line && gfx_text_width(f, line) <= right - tx)
			rest = panels_wrap(f, it->label, right - tx, line, sizeof line);
		else
			line[0] = 0;
		int y1 = !*rest ? top + (h - f->h) / 2 : top + h / 2 - f->h;
		if (icon)
			panels_icon(it->icon, c->x + 4, top + (h - PANELS_ICON_CANVAS) / 2, icon_ink);
		if (it->num)
			gfx_text(f, x, y1, n, num_ink);
		gfx_text(f, tx, y1, line, fg);
		if (*rest) {
			// The second line from the digit's edge: the tile's room for text, not only the label's
			ui_fit_end(f, rest, right - x, form, sizeof form);
			gfx_text(f, x, y1 + f->h, form, fg);
		}
		return;
	}
	// Stacked: the lines the tile has for its label, and the longest form they hold
	int lines = (h - PANELS_TILE_ICON_H) / f->h, used = 0, room = right - lx;
	lines = lines < 1 ? 1 : lines;
	bool more = true;
	const char *rest = "";
	for (int level = 0; more; level++) {
		gfx_text_alt(it->label, level, form, sizeof form, &more);
		rest = form;
		for (used = 0; *rest && used < lines; used++)
			rest = panels_wrap(f, rest, room, line, sizeof line);
		if (!*rest)
			break;
	}
	// The entry's value (not the zone's name on Zones' tile: Home shows the zone, gui-plan.md, decided Nov 26) beside
	// the digit where its longest form fits there, else on a line of its own under the label where the tile has one,
	// else its form that fits beside the digit
	int dx = c->x + (icon ? 28 : PANELS_ACCENT_W + 1), vx = dx + (it->num ? 2 * f->w : 0);
	bool value = it->value[0] && it->icon != UI_MENU_ICON_ZONES, below = false;
	if (value && used < lines) {
		gfx_text_alt(it->value, 0, line, sizeof line, &more);
		below = gfx_text_width(f, line) > right - vx;
	}
	int y0 = top + (h - PANELS_TILE_ICON_H - (used + below) * f->h) / 2;
	if (icon)
		panels_icon(it->icon, c->x + 3, y0 - 2, icon_ink);
	if (it->num)
		gfx_text(f, dx, y0, n, num_ink);
	if (below) {
		char fit[24];
		ui_fit_end(f, line, room, fit, sizeof fit);
		gfx_text(f, lx, y0 + PANELS_TILE_ICON_H + used * f->h, fit, vfg);
	} else if (value && panels_alt(f, it->value, right - vx, line, sizeof line)) {
		gfx_text(f, right - gfx_text_width(f, line), y0, line, vfg);
	}
	rest = form;
	for (int k = 0; k < used; k++) {
		rest = panels_wrap(f, rest, room, line, sizeof line);
		if (k == used - 1 && *rest) {
			// What the lines don't hold: the last one shortened at its end, the rest of the label after it
			char tail[48];
			sbuf_t b;
			sb_init(&b, tail, sizeof tail);
			sb_str(&b, line);
			sb_chr(&b, ' ');
			sb_str(&b, rest);
			ui_fit_end(f, tail, room, line, sizeof line);
		}
		gfx_text(f, lx, y0 + PANELS_TILE_ICON_H + k * f->h, line, fg);
	}
}

// A label and value pair fits room in font f: one of the label's forms and one of the value's (the longest first) side by
// side, a half character apart as ui_row_text draws them. With an empty value the label alone
// The least gap between a full layout row's label and its value: 3 px in the small font (9x18 where the build has it),
// where the usual one doesn't fit, so a 220 px row holds one character more (panels_row_pair); half a character and a
// pixel in 12x24 and larger, as ui_row_text has it
static int panels_row_gap(const font_t *f)
{
	return f == ui_layout.small && f != &font_aa_12x24 ? 3 : f->w / 2 + 1;
}

static bool panels_row_fits(const font_t *f, const char *label, const char *value, int room)
{
	char lab[sizeof ((ui_item_t *)0)->label], val[sizeof ((ui_item_t *)0)->value];
	bool lmore = true;
	for (int ll = 0; lmore; ll++) {
		gfx_text_alt(label, ll, lab, sizeof lab, &lmore);
		int lw = gfx_text_width(f, lab);
		if (!value[0] && lw <= room)
			return true;
		bool vmore = value[0] != 0;
		for (int vl = 0; vmore; vl++) {
			gfx_text_alt(value, vl, val, sizeof val, &vmore);
			if (val[0] && lw + panels_row_gap(f) + gfx_text_width(f, val) <= room)
				return true;
		}
	}
	return false;
}

// A value that is a number, whatever its unit (146.940, TG 3100, ID 9991234, 60 s, 30s/2m, 16 ch): a digit in it and
// no run of more than three letters
static bool panels_numeric(const char *v)
{
	bool digit = false;
	int run = 0;
	for (; *v; v++) {
		uint8_t c = (uint8_t)*v;
		bool letter = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c >= 0xC0u;
		digit = digit || (c >= '0' && c <= '9');
		run = letter ? run + 1 : 0;
		if (run > 3)
			return false;
	}
	return digit;
}

// A full layout row whose label and value don't fit side by side: a number (panels_numeric) or a value of up to four
// characters (On, Auto) whole and the label shortened at its end; a longer one (a codeplug name) shortened at its end,
// keeping four characters, after the label whole in the longest of its forms that leaves it that: the name keeps its
// start, and the row says what it is. The label in f, the value in vf (Large text)
static void __attribute__((noinline)) panels_row_cut(const font_t *f, const font_t *vf, int x, int ty, int vy, int right,
	const char *label, const char *value, color_t fg, color_t vfg)
{
	char lab[sizeof ((ui_item_t *)0)->label], val[sizeof ((ui_item_t *)0)->value], fit[sizeof val];
	bool more = true;
	val[0] = 0;
	for (int level = 0; value[0] && more; level++)
		gfx_text_alt(value, level, val, sizeof val, &more);
	int gap = panels_row_gap(f), vw = gfx_text_width(vf, val), lw = 0;
	bool whole = vw <= 4 * vf->w || panels_numeric(val);
	int keep = val[0] ? gap + (whole ? vw : 4 * vf->w + vf->w) : 0;	// four characters and the ellipsis
	more = true;
	for (int level = 0; more; level++) {
		gfx_text_alt(label, level, lab, sizeof lab, &more);
		lw = gfx_text_width(f, lab);
		if (x + lw + keep <= right)
			break;
	}
	if (x + lw + keep > right) {
		ui_fit_end(f, lab, right - x - keep, fit, sizeof fit);
		str_copy(lab, sizeof lab, fit);
		lw = gfx_text_width(f, lab);
	}
	gfx_text(f, x, ty, lab, fg);
	if (val[0]) {
		ui_fit_end(vf, val, right - x - lw - gap, fit, sizeof fit);
		gfx_text(vf, right - gfx_text_width(vf, fit), vy, fit, vfg);
	}
}

// A small-font row whose label and value fit side by side: the longest label form with the longest value form beside
// it that fits with the usual gap (half a character and a pixel), shorter forms taken for that ("Timeout warning  On"),
// else with the narrow gap (panels_row_gap: "Position format Degrees"), the value right-aligned. Returns whether it
// drew it (false: nothing fits, panels_row_cut's)
static bool __attribute__((noinline)) panels_row_pair(const font_t *f, int x, int ty, int right, const char *label,
	const char *value, color_t fg, color_t vfg)
{
	char lab[sizeof ((ui_item_t *)0)->label], val[sizeof ((ui_item_t *)0)->value];
	for (int pass = 0; pass < 2; pass++) {
		int gap = pass ? panels_row_gap(f) : f->w / 2 + 1;
		bool lmore = true;
		for (int ll = 0; lmore; ll++) {
			gfx_text_alt(label, ll, lab, sizeof lab, &lmore);
			int lw = gfx_text_width(f, lab);
			bool vmore = value[0] != 0;
			val[0] = 0;
			for (int vl = 0; vmore || vl == 0; vl++) {
				if (vmore)
					gfx_text_alt(value, vl, val, sizeof val, &vmore);
				int vw = gfx_text_width(f, val);
				int end = x + lw + (vw ? gap + vw : 0);
				if (end <= right && (val[0] || !value[0])) {
					gfx_text(f, x, ty, lab, fg);
					if (vw)	// a pixel of margin at the right where it is free, as ui_row_text
						gfx_text(f, right - vw - (end < right ? 1 : 0), ty, val, vfg);
					return true;
				}
				if (!vmore)
					break;
			}
		}
	}
	return false;
}

// The font a full layout row of width w takes on its own: 12x24 where its digit, label and value fit it (each in the
// longest of its forms that does), else the small font (9x18 where the build has it); with Large text 16x32 for the
// label where it fits beside the value in 12x24, else 12x24. An open value editor's value with its markers
static const font_t *panels_row_font(const ui_item_t *it, bool focus, int w)
{
	const font_t *vf = &font_aa_12x24;
	int room = w - panels_m()->text_x - 5 - (it->num ? 2 * vf->w : 0);
	bool edit = focus && (it->flags & UI_ITEM_EDIT);
	const char *value = edit ? "" : it->value;
	if (edit)
		room -= gfx_text_width(vf, it->value) + 2 * vf->w;
	if (panels_large)
		return panels_row_fits(vf, it->label, value, room) && panels_row_fits(FONT_AA_LARGEST, it->label, "",
			room - (value[0] ? gfx_text_width(vf, value) + vf->w : 0)) ? FONT_AA_LARGEST : vf;
	return panels_row_fits(vf, it->label, value, room) ? vf : ui_layout.small;
}

// How many of a value's forms after its first only drop trailing words, up to max: each one a non-empty start of the
// form before it, ending where a word of it ended ({146.940 FM|146.940}, {14m ago|14m}). The rows of a screen share
// only those (panels_rows_font); another shorter form (a shorter unit, the frequency left out before the mode, no value
// at all) stays the row's own. noinline: its buffers stay out of its callers' frames
static int __attribute__((noinline)) panels_tail_forms(const char *value, int max)
{
	char prev[sizeof ((ui_item_t *)0)->value], cur[sizeof prev];
	bool more = value[0] != 0;
	int n = 0;
	if (more)
		gfx_text_alt(value, 0, prev, sizeof prev, &more);
	while (more && n < max) {
		gfx_text_alt(value, n + 1, cur, sizeof cur, &more);
		size_t len = strlen(cur);
		if (len == 0 || strncmp(prev, cur, len) != 0 || prev[len] != ' ')
			break;
		memcpy(prev, cur, len + 1);
		n++;
	}
	return n;
}

// The first of a row's value forms ({146.940 FM|146.940}) that fits room beside one of its label's forms, a gap apart:
// the label in lf, the value in vf. 0 where even its last doesn't (the row is cut, panels_row_cut's, and asks nothing
// of the others)
static int panels_value_need(const font_t *lf, const font_t *vf, const ui_item_t *it, int room, int gap)
{
	char lab[sizeof it->label], val[sizeof it->value];
	bool vmore = it->value[0] != 0;
	for (int vl = 0; vmore; vl++) {
		gfx_text_alt(it->value, vl, val, sizeof val, &vmore);
		int vw = gfx_text_width(vf, val);
		bool lmore = true;
		for (int ll = 0; lmore; ll++) {
			gfx_text_alt(it->label, ll, lab, sizeof lab, &lmore);
			if (gfx_text_width(lf, lab) + (vw ? gap + vw : 0) <= room)
				return vl;
		}
	}
	return 0;
}

// The full layout's rows on screen take one font, the smallest any of them needs (panels_row_font), so a list never
// mixes 12x24 and 9x18 rows (decided Nov 29); and where one row drops a trailing word of its value to keep the rest
// whole beside its label (a frequency's mode, a unit), every row whose value has that word drops it (panels_page_value,
// panels_tail_forms). Their entries from top as ui_draw_list will draw them, rows of them, in cells w
// wide. noinline: its entry stays off the list's frame
static uint8_t panels_page_value;	// the value form of the full layout's rows being drawn (from panels_rows_font)
static uint8_t panels_page_need[2];	// the value form the rows scanned so far need in 12x24, in the small font

// A row's part of panels_page_need. noinline: its locals stay off panels_rows_font's frame, under whose item
// callbacks the UI task's deepest path runs (make stack-check)
static void __attribute__((noinline)) panels_rows_need(const ui_item_t *it, int w)
{
	int room = w - panels_m()->text_x - 5;
	for (int k = 0; k < 2; k++) {
		const font_t *vf = k ? ui_layout.small : &font_aa_12x24;
		int n = panels_value_need(vf, vf, it, room - (it->num ? 2 * vf->w : 0), panels_row_gap(vf));
		n = n ? panels_tail_forms(it->value, n) : 0;
		if (n > panels_page_need[k])
			panels_page_need[k] = (uint8_t)n;
	}
}

static const font_t *__attribute__((noinline)) panels_rows_font(const ui_list_t *l, int rows, int w)
{
	uint16_t top = l->top != NULL ? *l->top : 0;
	if (l->focus < top)
		top = l->focus;
	if (l->focus >= top + rows)
		top = (uint16_t)(l->focus - rows + 1);
	if (top + rows > l->count)
		top = (uint16_t)(l->count > rows ? l->count - rows : 0);
	const font_t *f = panels_large ? FONT_AA_LARGEST : &font_aa_12x24;
	panels_page_need[0] = panels_page_need[1] = 0;
	ui_item_t it;
	for (uint16_t i = top; i < l->count && i < top + rows; i++) {
		memset(&it, 0, sizeof it);
		l->item(i, &it);
		bool focus = i == l->focus && !(it.flags & UI_ITEM_INFO);
		const font_t *rf = panels_row_font(&it, focus, w);
		if (rf->h < f->h)
			f = rf;
		// An open editor's value is whole between its markers; a preview's label is cut
		if (!(focus && (it.flags & UI_ITEM_EDIT)) && !(it.flags & UI_ITEM_PREVIEW))
			panels_rows_need(&it, w);
	}
	panels_page_value = panels_page_need[f == ui_layout.small];
	return f;
}

// A full layout row in its page's font (panels_rows_font): its digit, label and value, each in the longest of its
// forms that fits (the small font's with its narrow gap, panels_row_pair), else as panels_row_cut has it. Large text: the labels in 16x32
// where every row's fits, else 12x24, the values in 12x24 on the labels' baseline. A message's preview
// (UI_ITEM_PREVIEW) is shortened at its end; an open value editor takes the row's font
static void panels_row_full(const ui_cell_t *c, const ui_item_t *it, color_t fg, color_t vfg)
{
	const panels_metrics_t *m = panels_m();
	const font_t *f = panels_page_font != NULL ? panels_page_font : &font_aa_12x24;
	const font_t *vf = f == ui_layout.small ? f : &font_aa_12x24;
	int x = c->x + m->text_x, right = c->x + c->w - 5;
	bool edit = c->focus && (it->flags & UI_ITEM_EDIT);
	const char *value = edit ? "" : it->value;
	char form[sizeof it->value];
	int tail = panels_page_value && value[0] && !(it->flags & UI_ITEM_PREVIEW) ?
		panels_tail_forms(value, panels_page_value) : 0;
	if (tail) {
		// The page's rows without the trailing word (panels_rows_font), where that form is whole beside the label;
		// else the row's own forms
		bool more;
		gfx_text_alt(value, tail, form, sizeof form, &more);
		if (panels_row_fits(vf, it->label, form, right - x - (it->num ? 2 * f->w : 0)))
			value = form;
	}
	int ty = c->y + (c->h - f->h) / 2, vy = ty + f->ascent - vf->ascent;
	if (it->num) {
		char n[3] = { it->num, ' ', 0 };
		x = gfx_text(f, x, ty, n, c->focus ? fg : ui_col.dim);
	}
	if (edit) {
		ui_row_edit(vf, x, vy, right, it->label, it->value, fg, panels_accent, false);
		return;
	}
	bool narrow_gap = panels_row_gap(f) != f->w / 2 + 1;	// the small font's rows (panels_row_pair)
	if (f == vf && ((it->flags & UI_ITEM_PREVIEW) || (!narrow_gap && panels_row_fits(f, it->label, value, right - x)))) {
		ui_row_text(f, x, ty, right, it->label, value, fg, vfg, (it->flags & UI_ITEM_PREVIEW) != 0);
		return;
	}
	if (f == vf && narrow_gap && panels_row_pair(f, x, ty, right, it->label, value, fg, vfg))
		return;
	panels_row_cut(f, vf, x, ty, vy, right, it->label, value, fg, vfg);
}

// The compact layout's focused row whose label (its shortest form) doesn't fit beside its value: the value in its
// shortest form as ui_row_text draws it, and the label resting shortened (false: ui_row_text draws the row) or slid by
// panels_marquee_pos, clipped to its room. noinline: its buffers stay out of the list frame's
static bool __attribute__((noinline)) panels_row_slide(const ui_list_t *l, const ui_cell_t *c, const font_t *f, int x,
	int ty, int right, const char *label, const char *value, color_t fg, color_t vfg)
{
	char val[sizeof ((ui_item_t *)0)->value], lab[sizeof ((ui_item_t *)0)->label];
	bool more = true;
	val[0] = 0;
	for (int level = 0; value[0] && more; level++)
		gfx_text_alt(value, level, val, sizeof val, &more);
	int vw = gfx_text_width(f, val);
	int room = right - x - (vw ? vw + f->w / 2 + 1 : 0);
	// A label with shorter forms slides its shortest one, when not even that fits (ui_row_text draws one that does)
	if (strchr(label, TEXT_ALT_OPEN[0]) != NULL) {
		more = true;
		for (int level = 0; more; level++)
			gfx_text_alt(label, level, lab, sizeof lab, &more);
		label = lab;
	}
	int lw = gfx_text_width(f, label);
	if (lw <= room || room <= 0)
		return false;	// it fits, or there is no room to slide it in (panels_value_fit leaves some)
	bool again = !panels_marquee.was_live || panels_marquee.item != l->item || panels_marquee.focus != l->focus ||
		panels_marquee.width != lw;
#ifdef GFX_FIT_TRACE
	again = again || panels_still;
#endif
	if (again)
		panels_marquee.since = panels_now;
	panels_marquee.item = l->item;
	panels_marquee.focus = l->focus;
	panels_marquee.width = (uint16_t)lw;
	panels_marquee.max = (uint16_t)(lw - room);
	panels_marquee.live = true;
	int pos = panels_marquee_pos(panels_now);
	if (pos < 0)
		return false;	// resting: shortened at its end, as the other rows
	if (vw)
		gfx_text(f, right - vw, ty, val, vfg);
	gfx_clip(x, c->y, room, c->h);
	gfx_text(f, x - pos, ty, label, fg);
	gfx_clip_off();
	return true;
}

// The compact layout's row value where even its shortest form leaves its label no room for a letter and an ellipsis:
// that form shortened at its end into out, leaving the label room for the first word of its shortest form (with an
// ellipsis after it where more follows), at most half the row, so the label stays (a long translated key function
// beside "SK1"). Else the value as it is, and the label is shortened or slides as before. noinline: its buffers stay out
// of the list frame's
static const char *__attribute__((noinline)) panels_value_fit(const font_t *f, const char *label, const char *value,
	int room, char *out, size_t cap)
{
	char val[sizeof ((ui_item_t *)0)->value], lab[sizeof ((ui_item_t *)0)->label];
	bool more = true;
	for (int level = 0; more; level++)
		gfx_text_alt(value, level, val, sizeof val, &more);
	more = true;
	for (int level = 0; more; level++)
		gfx_text_alt(label, level, lab, sizeof lab, &more);
	char *space = strchr(lab, ' ');
	if (space != NULL)
		*space = 0;
	int gap = f->w / 2 + 1, need = gfx_text_width(f, lab) + (space != NULL ? f->w : 0);
	if (need > room / 2)
		need = room / 2;
	if (!val[0] || gfx_text_width(f, val) + gap + 2 * f->w <= room)
		return value;
	ui_fit_end(f, val, room - gap - need, out, cap);
	return out;
}

// Each row or tile a rounded panel, the focus filled with its accent bar; a row has the key's digit, the label and the
// value in the 8x16 font, shortened where it is too long, never in a smaller font; a tile as panels_tile_text
static void panels_cell(const ui_list_t *l, const ui_list_geom_t *g, const ui_cell_t *c, const ui_item_t *it)
{
	color_t disabled = ui_col.dim;
	uint8_t flags = it->flags;
	const char *value = it->value;
	bool focus = c->focus;
	// Red for a destructive choice and green for a changed value win over the amber those rows have for the reference
	// theme, and stay on the focus
	bool neg = (flags & (UI_ITEM_NEG | UI_ITEM_DIM)) == UI_ITEM_NEG;
	bool changed = (flags & (UI_ITEM_CHANGED | UI_ITEM_DIM)) == UI_ITEM_CHANGED;
	color_t fg = (flags & UI_ITEM_DIM) ? disabled : neg ? panels_neg : (flags & UI_ITEM_WARN) ? ui_col.warn : ui_col.fg;
	if (flags & UI_ITEM_INFO)
		fg = ui_col.dim;
	color_t vfg = (flags & UI_ITEM_DIM) ? disabled : ui_col.dim;
	if (flags & UI_ITEM_TEMP)
		vfg = ui_col.warn;
	if (changed)
		vfg = panels_changed;
	// The 3x3 main menu's tiles 2 px apart (39 px high on 310 x 240), room for an icon over a line of text
	// The full layout's narrow rows 1 px apart: room for a row's 12x24 text in its panel
	int gap = l->kind == UI_LIST_HUB || g->pitch == PANELS_ROW_PITCH_NARROW ? 1 : panels_m()->row_gap;
	if (!(flags & UI_ITEM_INFO) || focus)
		panels_cell_panel(c->x, c->y + gap, c->w, c->h - 2 * gap, focus, (flags & UI_ITEM_EDIT) != 0);
	if (focus) {
		fg = neg ? panels_neg : ui_col.focus_fg;
		vfg = changed ? panels_changed : ui_col.focus_fg;
	}
	if (g->cols > 1) {
		if (panels_small())
			panels_tile_text(l, c, it, focus ? fg : ui_col.dim);
		else
			panels_tile_full(l, c, it, fg, vfg, focus ? fg : ui_col.dim);
		return;
	}
	if (!panels_small()) {
		panels_row_full(c, it, fg, vfg);
		return;
	}
	// The compact layout's row (panels_list_geom gives the Menu and Settings, the lists with icons, grids)
	int x = c->x + panels_m()->text_x;
	int right = c->x + c->w - 5;
	const font_t *f = g->font;
	int ty = c->y + (c->h - f->h) / 2;
	if (it->num) {
		char n[3] = { it->num, ' ', 0 };
		x = gfx_text(f, x, ty, n, focus ? fg : ui_col.dim);
	}
	if (focus && (flags & UI_ITEM_EDIT)) {
		ui_row_edit(f, x, ty, right, it->label, value, fg, panels_accent, true);
		return;
	}
	char fit[sizeof it->value];
	if (value[0])
		value = panels_value_fit(f, it->label, value, right - x, fit, sizeof fit);
	if (focus && panels_row_slide(l, c, f, x, ty, right, it->label, value, fg, vfg))
		return;
	// A label too long for the row is shortened at its end, as a preview's (a label with shorter forms takes the
	// longest that fits first)
	ui_row_text(f, x, ty, right, it->label, value, fg, vfg, true);
}

// The scroll position in the title's row, "n/N" for the focused entry, where the list has more entries than its screen
// shows. Before the cells: its shades take their palette entries ahead of the cells' on a 16-color display (gfx.c)
static void panels_scroll(const ui_list_t *l, const ui_list_geom_t *g, uint16_t top, uint16_t count, bool over)
{
	(void)top;
	// The full layout's grids have no title row: their bar has their page (panels_bar_full)
	if (over || count <= g->rows * g->cols || !panels_titled(l) || (!panels_small() && l->kind != UI_LIST_PLAIN))
		return;
	char badge[16];
	const font_t *f = &font_aa_8x16;
	const panels_metrics_t *m = panels_m();
	int w = panels_badge(l, l->focus < count ? l->focus + 1u : count, badge, sizeof badge);
	gfx_text(f, gfx_width() - m->margin - w, ui_layout.strip_h + m->title_pad + (ui_layout.medium->h - f->h) / 2, badge,
		ui_col.dim);
}

// A Quick tile's name: the theme's whole word where Quick's own name is a short one, else the tile's name, each in
// the longest of its text alternates that fits room (the others are a narrow tile's shorter words); before the tile's
// abbreviations, the theme's shorter form where it has one (DMR monitor, TG/Contact)
static const char *panels_quick_word(const font_t *f, uint8_t kind, const char *name, int room, char *out, size_t cap)
{
	const char *word = NULL, *shorter = NULL;
	switch (kind) {
	case QT_BRIGHTNESS:
		word = TR(SET_LABEL_BRIGHTNESS, "Brightness");
		break;
	case QT_CC:
		word = TR(CHAN_LABEL_COLOR_CODE, "Color code");
		break;
	case QT_BANDWIDTH:
		word = TR(CHAN_LABEL_BANDWIDTH, "Bandwidth");
		break;
	case QT_SPLIT:
		word = TR(QUICK_LABEL_TX_FREQUENCY, "TX frequency");
		break;
	case QT_HEAR_ALL:
		shorter = TR(QUICK_LABEL_DMR_MONITOR, "DMR monitor");
		break;
	case QT_TALK_TO:
		shorter = TR(QUICK_LABEL_TG_CONTACT, "TG/Contact");	// the decided name without the spaces: 80 px
		break;
	default:
		break;
	}
	if (word != NULL && gfx_text_width(f, word) <= room)
		return word;
	bool more = true;
	for (int level = 0; more; level++) {
		gfx_text_alt(name, level, out, cap, &more);
		if (gfx_text_width(f, out) <= room)
			break;
		if (level == 0 && shorter != NULL && gfx_text_width(f, shorter) <= room)
			return shorter;
	}
	return out;
}

// The typed TX frequency, in the tile that edits it: with the places still to type ("146.5____"), as the hint row
// has it, or (places false) the typed digits alone ("146.5")
static void panels_quick_entry(const ui_state_t *s, bool places, char *out, size_t cap)
{
	sbuf_t b;
	sb_init(&b, out, cap);
	for (uint8_t i = 0; i < (places ? UI_ENTRY_MAX : s->entry_len); i++) {
		if (i == UI_ENTRY_MHZ)
			sb_chr(&b, '.');
		sb_chr(&b, i < s->entry_len ? s->entry_digits[i] : '_');
	}
}

// Quick settings: the tiles 1-9 as rounded panels in three rows of three under the title, the focus as a list's. Each
// has two lines of the 8x16 font: its name in whole words (panels_quick_word), then its key's digit and its value,
// between arrows while it edits (the TX frequency's typed digits); a value too long for that line takes a third where
// the tile has the height. The bottom row as the reference theme's Quick has it. In the compact layout a tile has one
// line, its value (the tile's place is its key), and the title row names the focused tile; with Hint row off the
// tiles take the hint row's room
static void panels_quick(const radio_view_t *v, const ui_state_t *s)
{
	const font_t *f = &font_aa_8x16;
	char label[24], word[24], value[16], fit[24];
	const char *split;
	bool small = panels_small();
	const panels_metrics_t *m = panels_m();
	gfx_clear(ui_col.bg);
	panels_list_colors();
	panels_draw_status(v, v->state, s, ui_col.bg, false);
	// The compact layout's title row names the focused tile; the full layout's tiles take the title row's room, and
	// its bar has the title
	int top = small ? panels_title(NULL, NULL, 0, true) : ui_layout.strip_h;
	// Quick always has its bottom row, as the reference theme's
	int bottom = (!small || !s->hints ? panels_footer_top() : panels_hint_top()) - 2;
	panels_grid_t grid = panels_grid();
	int cols = 3;
	if (!small) {
		// Three columns where a tile holds PANELS_QUICK_CHARS of its name's small font, else two (a narrow screen)
		grid.x0 = 2;
		grid.gap = 3;
		if ((gfx_width() - 2 * grid.x0 - 2 * grid.gap) / 3 - 10 < PANELS_QUICK_CHARS * ui_layout.small->w)
			cols = 2;
	}
	const int x0 = grid.x0, gap = grid.gap, rows = (UI_QUICK_TILES + cols - 1) / cols;
	int tw = (gfx_width() - 2 * x0 - (cols - 1) * gap) / cols, th = (bottom - top) / rows;
	for (int i = 0; i < UI_QUICK_TILES; i++) {
		int x = x0 + (i % cols) * (tw + gap), y = top + (i / cols) * th;
		bool ok = ui_quick_tile(i, v, s, label, sizeof label, value, sizeof value);
		uint8_t kind = ui_quick_kind(i, v);
		bool focus = i == s->quick_focus, edit = focus && s->quick_edit;
		color_t fg = focus ? ui_col.focus_fg : ok ? ui_col.fg : ui_col.dim;
		panels_cell_panel(x, y + m->row_gap, tw, th - 2 * m->row_gap, focus, edit);
		bool typed = edit && kind == QT_SPLIT && s->entry_len > 0;
		char key[2] = { label[0], 0 };
		int right = x + tw - 4, vx = x + 7 + gfx_text_width(f, key) + 4;
		// The compact tile's value: clear of the focus's accent bar, from 1 px inside the tile's edges
		if (small)
			right = x + tw - 1, vx = x + (focus ? PANELS_ACCENT_W + 1 : 1);
		if (typed) {
			// The digits say it edits: no arrows. With the places to type where they fit, else the digits alone
			// (the hint row has the places)
			panels_quick_entry(s, true, value, sizeof value);
			if (gfx_text_width(f, value) > right - vx)
				panels_quick_entry(s, false, value, sizeof value);
		}
		if (edit && !typed && (!small || gfx_text_width(f, value) + 2 * f->w <= right - vx)) {
			// Editing: arrows around the value say Up/Dn changes it (the compact tile's where they fit; its accent
			// color says it too)
			sbuf_t b;
			sb_init(&b, fit, sizeof fit);
			sb_chr(&b, '<');
			sb_str(&b, value);
			sb_chr(&b, '>');
			str_copy(value, sizeof value, fit);
		}
		color_t vc = edit ? panels_accent : fg;
		if (small) {
			// The value alone, centered; the focused tile's whole name in the title row, and its whole value after
			// it where the tile, beside the accent bar, shortens it at its end ("T100.0")
			bool whole = gfx_text_width(f, value) <= right - vx;
			if (focus) {
				int title_w = gfx_width() - 2 * m->margin;
				const char *name = panels_quick_word(f, kind, label + 1, title_w, word, sizeof word);
				gfx_text_fit(f, name, title_w, fit, sizeof fit);
				int nx = gfx_text(f, m->margin, ui_layout.strip_h + m->title_pad, fit, ui_col.fg) + 2 * f->w;
				if (!whole && nx + gfx_text_width(f, value) <= m->margin + title_w)
					gfx_text(f, nx, ui_layout.strip_h + m->title_pad, value, ui_col.dim);
			}
			if (whole)
				str_copy(fit, sizeof fit, value);
			else
				ui_fit_end(f, value, right - vx, fit, sizeof fit);
			int fw = gfx_text_width(f, fit), cx = x + (tw - fw) / 2;
			gfx_text(f, cx < vx ? vx : cx + fw > right ? right - fw : cx, y + (th - f->h) / 2, fit, vc);
			continue;
		}
		// The full layout's tile, as the original look's: its name in the small font (9x18 where the build has it),
		// then its digit and its value in 12x24, the value in the small font where 12x24 doesn't hold it, else
		// shortened at its end
		const font_t *nf = ui_layout.small, *vf = &font_aa_12x24;
		int nx = x + PANELS_ACCENT_W + 3;
		right = x + tw - 3;
		const char *name = panels_quick_word(nf, kind, label + 1, right - nx, word, sizeof word);
		ui_fit_end(nf, name, right - nx, fit, sizeof fit);
		int y1 = y + (th - nf->h - vf->h) / 2, y2 = y1 + nf->h;
		gfx_text(nf, nx, y1, fit, focus ? fg : ui_col.dim);
		vx = typed ? nx : gfx_text(nf, nx, y2 + vf->ascent - nf->ascent, key, focus ? fg : ui_col.dim) + nf->w;
		if (typed) {
			// The typed TX frequency in the digit's place too, with its places where they fit the tile, else the
			// digits alone
			panels_quick_entry(s, true, value, sizeof value);
			if (gfx_text_width(nf, value) > right - vx)
				panels_quick_entry(s, false, value, sizeof value);
		}
		if (gfx_text_width(vf, value) > right - vx)
			vf = nf;
		ui_fit_end(vf, value, right - vx, fit, sizeof fit);
		gfx_text(vf, vx, y2 + (vf == nf ? font_aa_12x24.ascent - nf->ascent : 0), fit, vc);
	}
	ui_draw_banner(s);
	uint16_t keys = !s->quick_edit ? UI_KEYS(UI_KEY_CHANGE, UI_KEY_BACK) :
		ui_quick_kind(s->quick_focus, v) == QT_SPLIT && s->entry_len > 0 ? UI_KEYS(UI_KEY_SET, UI_KEY_DELETE) :
		UI_KEYS(UI_KEY_DONE, UI_KEY_BACK);
	if (s->toast != NULL)
		ui_draw_hint(s->toast, true);
	else if (!small)
		panels_bottom(TR(QUICK_TITLE, "Quick"), PANELS_BAR_TITLE | UI_BAR_KEYS(keys), NULL);	// its title alone
	else if ((split = ui_quick_split_hint(v, s, label, sizeof label)) != NULL)
		panels_bottom(split, PANELS_BAR_KEYS | (s->hints ? 0 : UI_BAR_NO_HINTS), NULL);
	else
		panels_bottom(TR(QUICK_HINT_ALL_SETTINGS, TEXT_ALT_OPEN "0 All settings  Hold OK save"
			TEXT_ALT_NEXT "0 Settings  Hold OK save" TEXT_ALT_CLOSE),
			PANELS_BAR_KEYS | (s->hints ? 0 : UI_BAR_NO_HINTS), NULL);
}

// The banner on the strip's color. While dual watch runs its screen is read for a gap right of the pane tags, which
// span several lines of text
static void panels_banner(const ui_state_t *s)
{
	int x0 = 0;
#if CONFIG_DUAL_WATCH
	if (s->dual.on)
		x0 = ui_dual_tag_w(ui_layout.large);
#endif
	ui_banner_box(s, ui_layout.hint_y, x0, 0, ui_col.strip_bg);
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

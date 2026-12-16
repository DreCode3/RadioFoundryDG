// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// What the panels theme's files share (panels.c says which file holds what). Included by them only, under
// CONFIG_UI_THEME_PANELS: the theme's internals stay out of core/ui's headers
#ifndef PANELS_INT_H
#define PANELS_INT_H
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

// --- panels.c: the layouts, the colors, the panes ---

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
// A build with one layout has the test, the metrics and the icon set inline in every file, where they fold to constants
// and the other layout's code goes; one with both picks at run time, with one copy of each (panels.c, panels_strip.c)
#define PANELS_ONE_LAYOUT	(GFX_MAX_ROWS < UI_TALL_PX || !PANELS_COMPACT_BUILT)
#if PANELS_ONE_LAYOUT
static inline bool panels_small(void)
{
	return GFX_MAX_ROWS < UI_TALL_PX;
}

static inline const panels_metrics_t *panels_m(void)
{
	return panels_small() ? &panels_compact : &panels_full;
}
#else
bool panels_small(void);
const panels_metrics_t *panels_m(void);
#endif

// The colors outside the shared tokens, set with the palette (panels_colors)
extern color_t panels_bar_fg, panels_row_bg, panels_row_focus, panels_accent, panels_gutter, panels_neg, panels_changed;

void panels_pane(int y, int h, color_t ink);
int panels_footer_top(void);

// --- panels_strip.c: the status strip, Home's mode bar, titles, the banner, the marks that move ---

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

#if PANELS_ONE_LAYOUT
static inline const panels_icon_set_t *panels_set(void)
{
	return panels_small() ? &panels_icons_compact : &panels_icons_full;
}
#else
const panels_icon_set_t *panels_set(void);
#endif
void panels_icon(int id, int x, int y, color_t ink);

// The compact layout's focused list row whose label is too long for it, sliding (panels_marquee_pos)
typedef struct {
	ui_item_fn item;	// the list and its focused entry the label is, and how wide (a new one starts again)
	uint16_t focus, width;
	uint16_t max;		// how far it slides: its width less the room
	uint32_t since;		// when it started resting
	bool live, was_live;	// the frame being drawn has one; the one before had
} panels_marquee_t;
extern panels_marquee_t panels_marquee;
extern uint32_t panels_now;
extern bool panels_large;
extern const char *panels_grid_title;
extern uint8_t panels_grid_page, panels_grid_pages;
#ifdef GFX_FIT_TRACE
extern bool panels_still;
#endif

int panels_marquee_pos(uint32_t now_ms);
bool panels_draw_status(const radio_view_t *v, radio_state_t st, const ui_state_t *s, color_t under, bool home);
bool panels_alt(const font_t *f, const char *text, int room, char *line, size_t cap);
int panels_title(const char *prefix, const char *name, int reserve, bool draw);
int panels_top(const radio_view_t *v, radio_state_t st, const ui_state_t *s, const char *prefix, const char *name,
	bool draw);
int panels_home_frame(const radio_view_t *v, const ui_state_t *s, int bottom);
bool panels_animate(const radio_view_t *v, const ui_state_t *s, uint32_t now_ms);
void panels_banner(const ui_state_t *s);

// --- panels_bar.c: the soft key bar and the hint row ---

// The theme's own bar flags, above UI_BAR_* (panels_bar.c has the rules of the bar)
#define PANELS_BAR_MENU 0x100u	// Home, where OK opens the menu (ui_home_ok_menu): Menu on the left
#define PANELS_BAR_KEYS 0x200u	// ... a screen of the theme's own where OK and Back both act (Quick)
#define PANELS_BAR_IDLE 0x400u	// ... Home's idle hint, whose first group is the menu's (the label says it)
#define PANELS_BAR_TITLE 0x800u	// ... the full layout's grid: the text is its title, for the bar's middle

int panels_hint_top(void);
int panels_hint_y(void);
bool panels_hint_has_row(const char *text, unsigned flags);
void panels_bottom(const char *text, unsigned flags, const char *soft_key);
void panels_bar_sentence(const char *text);

// --- panels_home.c: Home ---

void panels_home(const radio_view_t *v, const ui_state_t *s);
#if CONFIG_DUAL_WATCH
void panels_home_dual(const radio_view_t *v, const ui_state_t *s);
#endif

// --- panels_list.c: the lists, grid tiles and Quick ---

int panels_list_head(const radio_view_t *v, const ui_state_t *s, const ui_list_t *l, bool draw);
void panels_list_geom(const ui_list_t *l, int y, int y_end, ui_list_geom_t *g);
void panels_cell(const ui_list_t *l, const ui_list_geom_t *g, const ui_cell_t *c, const ui_item_t *it);
void panels_scroll(const ui_list_t *l, const ui_list_geom_t *g, uint16_t top, uint16_t count, bool over);
void panels_quick(const radio_view_t *v, const ui_state_t *s);

#endif

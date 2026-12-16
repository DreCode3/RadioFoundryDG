// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// The panels theme's lists: the rows and their panels, the list's head and geometry, grid tiles, the scroll
// position and Quick
#include "config.h"
#if CONFIG_UI_THEME_PANELS
#include "panels_int.h"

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
int panels_list_head(const radio_view_t *v, const ui_state_t *s, const ui_list_t *l, bool draw)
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

void panels_list_geom(const ui_list_t *l, int y, int y_end, ui_list_geom_t *g)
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
void panels_cell(const ui_list_t *l, const ui_list_geom_t *g, const ui_cell_t *c, const ui_item_t *it)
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
void panels_scroll(const ui_list_t *l, const ui_list_geom_t *g, uint16_t top, uint16_t count, bool over)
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
void panels_quick(const radio_view_t *v, const ui_state_t *s)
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
#endif

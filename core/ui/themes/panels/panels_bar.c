// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// The panels theme's bottom row: the soft key bar and its labels, the hint row, a toast, the bar's sentence
#include "config.h"
#if CONFIG_UI_THEME_PANELS
#include "panels_int.h"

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
// a translation chose, so the bar and the row are the same in every language. The theme's own flags, above UI_BAR_*,
// are PANELS_BAR_* (panels_int.h)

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

int panels_hint_top(void)
{
	return panels_footer_top() - panels_m()->bar_gap - font_aa_8x16.h;
}

// Where a screen's content ends above the bottom row (ui_layout_t.hint_y): the compact layout's hint row, or the full
// layout's bar, which has no hint row above it
int panels_hint_y(void)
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
bool panels_hint_has_row(const char *text, unsigned flags)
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
void panels_bottom(const char *text, unsigned flags, const char *soft_key)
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
void panels_bar_sentence(const char *text)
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
#endif

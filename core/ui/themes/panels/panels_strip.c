// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// The panels theme's status strip on every screen, Home's mode bar under it, a screen's title, the banner and the
// marks that move
#include "config.h"
#if CONFIG_UI_THEME_PANELS
#include "panels_int.h"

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

#if !PANELS_ONE_LAYOUT
const panels_icon_set_t *panels_set(void)
{
	return panels_small() ? &panels_icons_compact : &panels_icons_full;
}
#endif

// One icon of the family: the strip's marks and the menus' icons, in one ink. Its canvas at x, y
void panels_icon(int id, int x, int y, color_t ink)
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
panels_marquee_t panels_marquee;
uint32_t panels_now;	// the time of the frame being drawn (panels_draw_status)
bool panels_large;	// ... Large text is on for it: the full layout's list rows (panels_row_pitch)
// The full layout's grid on screen (the Menu, Settings): its title, for the bar's middle, and its page of pages there
// (panels_list_head, panels_grid_full); NULL from each frame's strip on (panels_draw_status) until a grid sets it
const char *panels_grid_title;
uint8_t panels_grid_page, panels_grid_pages;
#ifdef GFX_FIT_TRACE
char ui_bar_seen[96];	// the simulator's: the full layout's bar as the frame drew it (expect:bar)
#endif
#ifdef GFX_FIT_TRACE
bool panels_still;	// the simulator holds the label at its start (ui_state_t gui_sim_still)
#endif

// How far the label has slid at now_ms: -1 while it rests shortened, else 0 to max
int panels_marquee_pos(uint32_t now_ms)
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
bool panels_draw_status(const radio_view_t *v, radio_state_t st, const ui_state_t *s, color_t under, bool home)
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
bool panels_alt(const font_t *f, const char *text, int room, char *line, size_t cap)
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
int panels_title(const char *prefix, const char *name, int reserve, bool draw)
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
int panels_top(const radio_view_t *v, radio_state_t st, const ui_state_t *s, const char *prefix,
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
int panels_home_frame(const radio_view_t *v, const ui_state_t *s, int bottom)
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

// The marks that move: the scan mark's highlight every 100 ms, the roaming mark every 125 ms while it searches or
// surveys (and the simulator's recording dot)
bool panels_animate(const radio_view_t *v, const ui_state_t *s, uint32_t now_ms)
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

// The banner on the strip's color. While dual watch runs its screen is read for a gap right of the pane tags, which
// span several lines of text
void panels_banner(const ui_state_t *s)
{
	int x0 = 0;
#if CONFIG_DUAL_WATCH
	if (s->dual.on)
		x0 = ui_dual_tag_w(ui_layout.large);
#endif
	ui_banner_box(s, ui_layout.hint_y, x0, 0, ui_col.strip_bg);
}
#endif

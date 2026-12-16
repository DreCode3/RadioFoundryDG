// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// The panels theme's Home: Commercial and Amateur, the operational channels' Home and dual watch
#include "config.h"
#if CONFIG_UI_THEME_PANELS
#include "panels_int.h"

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
#if CONFIG_YSF
	if (v->ch.mode == RADIO_MODE_YSF) {	// the DG-ID heard (00: every one)
		sb_str(&b, " " GLYPH_DOT " RX DG ");
		sb_u32(&b, v->ysf.rx_dgid, 2);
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
// or NXDN call who is calling (or why it isn't played) and where, during a YSF call who is calling and how far away (or
// why it isn't played, then who); while transmitting SENDING for data, the DMR state before and after the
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
		// A P25 or NXDN call: who calls, or why it isn't played, then where it goes. YSF: who calls, then how far
		// and which way when its position is known, or why it isn't played, then who calls. A reason too wide for the line
		// takes the smaller font, its short form on the 160 px classes, then both lines, before it is cut
		text = ui_air_call_why(&air);
		c = ui_col.warn;
		const char *why_short =
#if CONFIG_YSF
			air.not_dn ? TR(CALL_WHY_NOT_DN_SHORT, "Not DN voice") :
			air.dgid >= 0 ? TR(CALL_WHY_OTHER_DGID_SHORT, "Other DG-ID") :
#endif
			air.enc ? TR(CALL_WHY_ENCRYPTED_SHORT, "Encrypted") : TR(CALL_WHY_OTHER_TG_SHORT, "Other TG");
		const char *rest = text != NULL ? panels_why_line(f, &f1, &text, why_short, L->small, buf, sizeof buf) : NULL;
		if (rest != NULL) {
			text2 = rest;
			c2 = c;
#if CONFIG_YSF
		} else if (air.call != NULL) {
			if (text == NULL) {
				sb_ysf_caller(&b, air.sub, air.call);
				text = buf;
				c = ui_col.priv;
				if (air.range)
					sb_range(&b2, air.dist_m, air.bearing);
			} else if (air.call[0]) {
				sb_ysf_caller(&b2, air.sub, air.call);
			}
			text2 = buf2[0] ? buf2 : NULL;
#endif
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
#if CONFIG_YSF
	} else if (v->ch.mode == RADIO_MODE_YSF && !v->ch.rx_only && (v->ysf.flags & RADIO_YSF_NO_CALL) != 0) {
		text = TR(HOME_STATE_NO_CALLSIGN, "No callsign");	// PTT is refused until the codeplug has one
#endif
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
#if CONFIG_YSF
	} else if (v->ch.mode == RADIO_MODE_YSF && (v->ysf.flags & RADIO_YSF_NO_CALL) == 0) {
		ui_ysf_talk(&b, v);
#endif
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
void panels_home(const radio_view_t *v, const ui_state_t *s)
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

void panels_home_dual(const radio_view_t *v, const ui_state_t *s)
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

#endif

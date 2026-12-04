// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// CS120D radio: not written yet. The AK1590 synthesizer and AK2365A IF receiver come in the receive step of the
// bring-up (docs/spec/hardware-cs120d.md 6). Until then this accepts a receive frequency in the band without tuning
// anything, refuses every transmission and reports no signal, so the rest of the firmware runs.
#include "cs120d.h"

static void init(void)
{
}

static void set_mode(radio_mode_t mode)
{
	(void)mode;
}

static bool rx(uint32_t hz, radio_bw_t bw, const subtone_t *rx_tone)
{
	(void)bw;
	(void)rx_tone;
	return board_in_band(hz, false);
}

static bool tx(uint32_t hz, radio_bw_t bw, uint8_t power, const subtone_t *tx_tone)
{
	(void)hz;
	(void)bw;
	(void)power;
	(void)tx_tone;
	return false;
}

static void tx_off(void)
{
}

static void status(radio_status_t *st)
{
	st->rssi_dbm = -127;
	st->noise = UINT8_MAX;
	st->carrier = false;
	st->tone_ok = false;
}

static void audio(bool on)
{
	(void)on;
}

const hal_radio_t cs120d_radio = {
	.init = init,
	.set_mode = set_mode,
	.rx = rx,
	.tx = tx,
	.tx_off = tx_off,
	.status = status,
	.audio = audio,
};

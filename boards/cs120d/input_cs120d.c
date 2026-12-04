// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// CS120D keys (docs/spec/hardware-cs120d.md 3.2): every keypad key joins one of the lines K1-K4 to one of K5-K9. This
// build drives K5-K9 low one at a time and reads K1-K4 (low = closed); the direction is our choice, not yet checked on
// the radio. PTT, the accessory jack's PTT, the top key and the two side keys are direct inputs, low = pressed. The
// channel switch's four contacts are read as a code for the diagnostics page; its code-to-position table is measured
// on the radio before it picks channels.
#include "cs120d.h"
#include "pins.h"
#include "platform.h"
#include "hal_time.h"
#include "input/keymatrix/keymatrix.h"

#define N	KEYMATRIX_NONE

static const uint8_t strobe_pins[KEY_STROBES] = { PIN_KEY_K5, PIN_KEY_K6, PIN_KEY_K7, PIN_KEY_K8, PIN_KEY_K9 };
static const uint8_t input_pins[KEY_INPUTS] = { PIN_KEY_K1, PIN_KEY_K2, PIN_KEY_K3, PIN_KEY_K4 };

// [strobe][input], from the front keypad schematic's line pairs
static const uint8_t map[KEY_STROBES * KEY_INPUTS] = {
	KEY_F1, KEY_F2, KEY_F3, KEY_F4,		// K5
	KEY_3, KEY_6, KEY_9, KEY_HASH,		// K6
	KEY_2, KEY_5, KEY_8, KEY_0,		// K7
	KEY_1, KEY_4, KEY_7, KEY_STAR,		// K8
	KEY_F5, KEY_F6, N, N,			// K9
};
static const uint8_t direct[KEY_INPUTS] = { N, N, N, N };
static const keymatrix_t matrix = { .rows = KEY_STROBES, .cols = KEY_INPUTS, .map = map, .direct = direct };

static const struct {
	uint8_t pin, key;
} direct_keys[] = {
	{ PIN_KEY_PTT, KEY_PTT }, { PIN_KEY_EXT_PTT, KEY_PTT }, { PIN_KEY_TOP, KEY_TOP },
	{ PIN_KEY_SK1, KEY_SK1 }, { PIN_KEY_SK2, KEY_SK2 },
};
#define DIRECT_KEYS	(sizeof(direct_keys) / sizeof(direct_keys[0]))

static uint32_t last_raw, stable, raw_matrix;

static uint8_t read_inputs_low(void)
{
	uint8_t low = 0;
	for (uint8_t c = 0; c < KEY_INPUTS; c++) {
		if (!hrc_pin_read(input_pins[c])) {
			low |= (uint8_t)(1u << c);
		}
	}
	return low;
}

static uint32_t scan_matrix(void)
{
	uint8_t row_low[KEY_STROBES];
	raw_matrix = 0;
	for (uint8_t r = 0; r < KEY_STROBES; r++) {
		hrc_pin_write(strobe_pins[r], false);
		hal_delay_us(5);
		row_low[r] = read_inputs_low();
		hrc_pin_write(strobe_pins[r], true);
		raw_matrix |= (uint32_t)row_low[r] << (r * KEY_INPUTS);
	}
	return keymatrix_decode(&matrix, 0, row_low);
}

static void init(void)
{
	for (uint8_t r = 0; r < KEY_STROBES; r++) {
		hrc_pin_out(strobe_pins[r], true);
	}
	for (uint8_t c = 0; c < KEY_INPUTS; c++) {
		hrc_pin_in(input_pins[c]);
	}
	for (uint8_t i = 0; i < DIRECT_KEYS; i++) {
		hrc_pin_in(direct_keys[i].pin);
	}
	for (uint8_t i = 0; i < 4; i++) {
		hrc_pin_in((uint8_t)(PIN_CHSW0 + i));
	}
}

// Called every 10 ms: a change is reported once two scans in a row agree
static uint32_t scan(void)
{
	uint32_t raw = scan_matrix();
	uint32_t pins = 0;
	for (uint8_t i = 0; i < DIRECT_KEYS; i++) {
		if (!hrc_pin_read(direct_keys[i].pin)) {
			pins |= 1u << i;
			raw |= 1u << direct_keys[i].key;
		}
	}
	raw_matrix |= pins << 20;
	if (raw == last_raw) {
		stable = raw;
	}
	last_raw = raw;
	return stable;
}

uint32_t cs120d_keys(void)
{
	return stable;
}

uint32_t cs120d_key_raw(void)
{
	return raw_matrix;
}

uint8_t cs120d_chswitch_raw(void)
{
	uint8_t code = 0;
	for (uint8_t i = 0; i < 4; i++) {
		if (!hrc_pin_read((uint8_t)(PIN_CHSW0 + i))) {
			code |= (uint8_t)(1u << i);
		}
	}
	return code;
}

const hal_input_t cs120d_input = {
	.init = init,
	.scan = scan,
};

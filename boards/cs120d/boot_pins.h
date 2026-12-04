// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// CS120D outputs and their levels at start-up, applied in order by board.c io_init(). The first four are the stock
// firmware's own start-up writes, in its order (docs/spec/hardware-cs120d.md 3.1); the rest are this build's safe levels.
// Pins whose safe level isn't known yet (the RF switches, the synthesizer and IF receiver lines) are left as the loader
// left them. A table so the host test (tests/cs120dPinsTest.c) can check it
#ifndef CS120D_BOOT_PINS_H
#define CS120D_BOOT_PINS_H

#include <stdbool.h>
#include <stdint.h>
#include "pins.h"

typedef struct {
	uint8_t pin;
	bool level;
} cs120d_boot_pin_t;

static const cs120d_boot_pin_t cs120d_boot_pins[] = {
	{ PIN_POWER_HOLD, true },
	{ PIN_SAVE, false },
	{ PIN_TX_RAIL, false },	// transmit rail off
	{ PIN_RX_RAIL, true },
	{ PIN_LED_TX, false },
	{ PIN_LED_RX, false },
	{ PIN_BACKLIGHT, false },
	{ PIN_LCD_CS, true },
	{ PIN_LCD_RESET, true },
	{ PIN_LCD_CLK, true },
};

#define CS120D_BOOT_PIN_COUNT	(sizeof(cs120d_boot_pins) / sizeof(cs120d_boot_pins[0]))

#endif

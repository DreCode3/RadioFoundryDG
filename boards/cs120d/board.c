// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// Connect Systems CS120D (V2 board): board descriptor, IO mux and start-up pin levels, key map
// (docs/spec/hardware-cs120d.md)
#include "board.h"
#include "boot_pins.h"
#include "config.h"
#include "cs120d.h"
#include "pins.h"
#include "platform.h"

// The UHF model this port targets (hardware-cs120d.md 1). Receive only until the radio is written
static const band_t bands[] = {
	{ 400000000, 480000000, true },
};

static const char *const power_names[] = { "L", "H" };

// Provisional: F1-F6 get the navigation roles until their places on the radio are recorded (hardware-cs120d.md 3.2)
static const keymap_entry_t keymap[] = {
	{ KEY_F1, ACT_SELECT, ACT_SELECT, false, false, 0 },
	{ KEY_F2, ACT_BACK, ACT_BACK, false, false, 0 },
	{ KEY_F3, ACT_NAV_UP, ACT_NAV_UP, false, true, 0 },
	{ KEY_F4, ACT_NAV_DOWN, ACT_NAV_DOWN, false, true, 0 },
	{ KEY_F5, ACT_NAV_LEFT, ACT_USER_1, false, true, 0 },
	{ KEY_F6, ACT_NAV_RIGHT, ACT_USER_4, false, true, 0 },
	{ KEY_STAR, ACT_QUICK, ACT_QUICK, false, false, '*' },
	{ KEY_HASH, ACT_CONTEXT, ACT_CONTEXT, false, false, '#' },
	{ KEY_0, ACT_DIGIT_0, ACT_DIGIT_0, false, false, 0 },
	{ KEY_1, ACT_DIGIT_1, ACT_DIGIT_1, false, false, 0 },
	{ KEY_2, ACT_DIGIT_2, ACT_DIGIT_2, false, false, 0 },
	{ KEY_3, ACT_DIGIT_3, ACT_DIGIT_3, false, false, 0 },
	{ KEY_4, ACT_DIGIT_4, ACT_DIGIT_4, false, false, 0 },
	{ KEY_5, ACT_DIGIT_5, ACT_DIGIT_5, false, false, 0 },
	{ KEY_6, ACT_DIGIT_6, ACT_DIGIT_6, false, false, 0 },
	{ KEY_7, ACT_DIGIT_7, ACT_DIGIT_7, false, false, 0 },
	{ KEY_8, ACT_DIGIT_8, ACT_DIGIT_8, false, false, 0 },
	{ KEY_9, ACT_DIGIT_9, ACT_DIGIT_9, false, false, 0 },
	{ KEY_SK1, ACT_MONITOR, ACT_MONITOR, true, false, 0 },
	{ KEY_SK2, ACT_AB, ACT_USER_2, false, false, 0 },
	{ KEY_TOP, ACT_NONE, ACT_EMERGENCY, false, false, 0 },
	{ KEY_PTT, ACT_PTT, ACT_PTT, true, false, 0 },
};

// Reassignable in Settings > Keys and the codeplug (core/input/keyassign.h): the side keys, then the top key
static const uint8_t side_keys[] = { KEY_SK1, KEY_SK2, KEY_TOP };
static const char *const side_key_names[] = { "SK1", "SK2", "Top" };

const board_t board = {
	.name = "CS120D",
	.caps = CAP_KEYPAD,
	.bands = bands,
	.band_count = sizeof(bands) / sizeof(bands[0]),
	.power_count = sizeof(power_names) / sizeof(power_names[0]),
	.power_names = power_names,
	.power_default = 0,
	.display = &cs120d_display,
	.input = &cs120d_input,
	.keymap = keymap,
	.keymap_len = sizeof(keymap) / sizeof(keymap[0]),
	.side_keys = side_keys,
	.side_key_names = side_key_names,
	.side_key_count = sizeof(side_keys),
	.radio = &cs120d_radio,
	.power = &cs120d_power,
	.flash = &hrc_flash_spi0,
#if CONFIG_DIAG
	.diag_line = cs120d_diag_line,
#endif
	.system = &hrc_system,
};

// IO mux: only the fields this firmware needs are changed; the rest stay as the loader left them. Bit = 1 makes a pin
// a GPIO, 0 gives it to its peripheral (docs/spec/hardware-dm32.md 3.9: bits 3-18 the LCD bus, 19 + n ADC channel n)
#define DIPLEX1_SPI0		(0x3Fu << 3)	// SPI0 SCLK / MOSI / MISO
#define DIPLEX2_LCD_BUS		(0xFFFFu << 3)	// the LCD bus pins: here the display's serial lines and the keypad
#define DIPLEX2_ADC(ch)		(1u << (19u + (ch)))

// The power hold is driven high before anything else so the radio stays on
static void io_init(void)
{
	hrc_pin_out(PIN_POWER_HOLD, true);

	IO_DIPLEX1 &= ~DIPLEX1_SPI0;
	IO_DIPLEX2 |= DIPLEX2_LCD_BUS;
	IO_DIPLEX2 &= ~(DIPLEX2_ADC(ADC_BATTERY) | DIPLEX2_ADC(ADC_RSSI) | DIPLEX2_ADC(ADC_POWER_DETECT));

	for (unsigned i = 0; i < CS120D_BOOT_PIN_COUNT; i++)
		hrc_pin_out(cs120d_boot_pins[i].pin, cs120d_boot_pins[i].level);
}

// The data flash (hardware-cs120d.md 7): no range of it is known to be free, so this build may write nothing (the
// floor is the chip's end). The areas below are placeholders in a range the stock firmware isn't known to use, read
// only: a settings ring or codeplug read there that doesn't check out leaves the defaults. They move to free space once
// a read of the chip maps it
static const hal_flash_map_t flash_map = {
	.settings_addr = 0x500000u,
	.settings_size = 0x008000u,
	.journal_addr = 0x508000u,
	.openfw_eeprom = 0x510000u,
	.openfw_flash = 0x530000u,
	.openfw_end = 0x630000u,
	.native_addr = 0x630000u,
	.native_size = 0x100000u,
};
static const hrc_flash_cfg_t flash_cfg = {
	.cs_pin = PIN_FLASH_CS,
	.write_floor = 0x1000000u,
	.map = &flash_map,
};

// Transmitter off from any context (board.h, docs/spec/crash-log.md 8): the transmit rail. RAM code, register writes
// only. This build never transmits; the rail is the one transmit output whose level is known
HRC_RAMFUNC void board_rf_safe(void)
{
	hrc_pin_force(PIN_TX_RAIL, false);
}

void board_early_init(void)
{
	io_init();
}

void board_init(void)
{
	hrc_flash_spi0_configure(&flash_cfg);
	cs120d_power.init();
	hrc_flash_spi0.init();
	if (CS120D_BRINGUP) {
		cs120d_bringup_start();
	}
}

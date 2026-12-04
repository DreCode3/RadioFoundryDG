// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// CS120D start-up pin levels (boards/cs120d/boot_pins.h) against the stock firmware's start-up order, and the pin map
// (boards/cs120d/pins.h) against the schematic's pads (docs/spec/hardware-cs120d.md 3)
#include <stdio.h>
#include "boot_pins.h"

static int failures;

#define CHECK(cond) do { if (!(cond)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); failures++; } } while (0)

// The table index of pin, -1 when it isn't there
static int index_of(uint8_t pin)
{
	for (unsigned i = 0; i < CS120D_BOOT_PIN_COUNT; i++)
		if (cs120d_boot_pins[i].pin == pin)
			return (int)i;
	return -1;
}

static int level_of(uint8_t pin)
{
	int i = index_of(pin);
	return i < 0 ? -1 : cs120d_boot_pins[i].level;
}

int main(void)
{
	// Every pin once
	for (unsigned i = 0; i < CS120D_BOOT_PIN_COUNT; i++)
		for (unsigned j = i + 1; j < CS120D_BOOT_PIN_COUNT; j++)
			CHECK(cs120d_boot_pins[i].pin != cs120d_boot_pins[j].pin);

	// The stock start-up writes, first and in order: power hold high, PTB3 low, the transmit rail low, the receive
	// rail high (hardware-cs120d.md 3.1)
	CHECK(index_of(PIN_POWER_HOLD) == 0 && level_of(PIN_POWER_HOLD) == 1);
	CHECK(index_of(PIN_SAVE) == 1 && level_of(PIN_SAVE) == 0);
	CHECK(index_of(PIN_TX_RAIL) == 2 && level_of(PIN_TX_RAIL) == 0);
	CHECK(index_of(PIN_RX_RAIL) == 3 && level_of(PIN_RX_RAIL) == 1);

	// The LCD's selects idle inactive; nothing the table drives is an input
	CHECK(level_of(PIN_LCD_CS) == 1 && level_of(PIN_LCD_RESET) == 1);
	static const uint8_t inputs[] = { PIN_KEY_PTT, PIN_KEY_EXT_PTT, PIN_KEY_TOP, PIN_KEY_SK1, PIN_KEY_SK2,
		PIN_CHSW0, PIN_CHSW0 + 1, PIN_CHSW0 + 2, PIN_CHSW0 + 3, PIN_PLL_LD, PIN_KEY_K1, PIN_KEY_K2, PIN_KEY_K3,
		PIN_KEY_K4 };
	for (unsigned i = 0; i < sizeof(inputs); i++)
		CHECK(index_of(inputs[i]) < 0);

	// Pads by bank and bit (schematic): a few that are easy to get wrong
	CHECK(PIN_POWER_HOLD == 32 + 0 && PIN_RX_RAIL == 32 + 1 && PIN_TX_RAIL == 32 + 6);
	CHECK(PIN_KEY_PTT == 32 + 15 && PIN_KEY_TOP == 32 + 11 && PIN_KEY_SK1 == 32 + 17 && PIN_KEY_SK2 == 32 + 16);
	CHECK(PIN_IF_CS == 27 && PIN_IF_CLK == 25 && PIN_IF_DATA == 26 && PIN_BACKLIGHT == 16);
	CHECK(PIN_KEY_K1 == 32 + 24 && PIN_KEY_K2 == 64 + 13 && PIN_KEY_K3 == 64 + 14 && PIN_KEY_K4 == 64 + 12);
	CHECK(PIN_KEY_K5 == 64 + 11 && PIN_KEY_K9 == 64 + 7);
	CHECK(PIN_LCD_RESET == 64 + 2 && PIN_LCD_CS == 64 + 3 && PIN_LCD_DATA == 64 + 6);

	if (failures) {
		printf("cs120dPinsTest: %d failures\n", failures);
		return 1;
	}
	printf("cs120dPinsTest: all passed\n");
	return 0;
}

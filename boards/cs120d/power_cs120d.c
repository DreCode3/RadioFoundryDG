// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// CS120D power hold, power switch, battery and status LEDs (docs/spec/hardware-cs120d.md 3.1, 3.3). The battery's
// divider ratio is not yet measured, so no voltage is reported: the diagnostics page shows the raw reading. The power
// switch is read on the POW_DET analog input; its levels are not measured either, so the reading at start-up counts as
// "on" and a change of more than half of it, held for three readings, as "off" (provisional).
#include "cs120d.h"
#include "pins.h"
#include "platform.h"

#define SWITCH_SAMPLES		3
#define SWITCH_MIN_CHANGE	100u	// counts of 1023: below this a change is noise, whatever the start-up level

static uint16_t on_reading;
static uint8_t off_count;

static void init(void)
{
	hrc_adc_init();
	hrc_pin_out(PIN_POWER_HOLD, true);
	on_reading = hrc_adc_read(ADC_POWER_DETECT);
	off_count = 0;
}

static void latch(bool on)
{
	hrc_pin_write(PIN_POWER_HOLD, on);
}

uint16_t cs120d_battery_raw(void)
{
	return hrc_adc_read(ADC_BATTERY);
}

uint16_t cs120d_power_detect_raw(void)
{
	return hrc_adc_last(ADC_POWER_DETECT);
}

static int8_t volume(void)
{
	return -1;	// the volume knob is analog, ahead of the amplifier
}

static bool switch_on(void)
{
	uint16_t now = hrc_adc_read(ADC_POWER_DETECT);
	uint16_t change = now > on_reading ? (uint16_t)(now - on_reading) : (uint16_t)(on_reading - now);
	if (change > SWITCH_MIN_CHANGE && change > on_reading / 2u) {
		if (off_count < SWITCH_SAMPLES) {
			off_count++;
		}
	} else {
		off_count = 0;
	}
	return off_count < SWITCH_SAMPLES;
}

// With CS120D_BRINGUP the bring-up screen cycles the LEDs itself
static void led(uint8_t which, bool on)
{
	if (!CS120D_BRINGUP) {
		hrc_pin_write(which == LED_RED ? PIN_LED_TX : PIN_LED_RX, on);
	}
}

const hal_power_t cs120d_power = {
	.init = init,
	.latch = latch,
	.volume = volume,
	.switch_on = switch_on,
	.led = led,
};

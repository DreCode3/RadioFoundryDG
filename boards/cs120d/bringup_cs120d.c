// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// CS120D bring-up screen (CS120D_BRINGUP, board.mk; docs/spec/hardware-cs120d.md 9): the first test image's checks on
// the radio, with no PC link. For five seconds after start-up the panel shows the orientation pattern while the
// backlight steps 100, 50, 20 and 100 percent (PWM dimming); then it shows the readings ten times a second. The TX and
// RX LEDs take turns, a second each, then a second off. The rest of the firmware runs as usual; only its drawing,
// backlight and LED settings are dropped (display_cs120d.c, power_cs120d.c)
#include "cs120d.h"
#include "bringup_screen.h"
#include "pins.h"
#include "platform.h"

#include "FreeRTOS.h"
#include "task.h"

#if CS120D_BRINGUP

#define PATTERN_MS	5000u
#define FRAME_MS	100u
#define TASK_STACK	320u	// words
#define TASK_PRIORITY	1u

static const uint8_t backlight_steps[] = { 100, 50, 20, 100 };

static uint8_t frame[BRINGUP_FB_BYTES];

static void read_radio(cs120d_bringup_t *s)
{
	s->keys = cs120d_keys();
	s->raw = cs120d_key_raw();
	s->sw = cs120d_chswitch_raw();
	s->batt = cs120d_battery_raw();
	s->pwr = cs120d_power_detect_raw();
	s->flash_id = hrc_flash_spi0_jedec();
	s->flash_ok = hrc_flash_spi0.size != 0;
}

static void leds(uint32_t ms)
{
	uint32_t phase = (ms / 1000u) % 3u;
	hrc_pin_write(PIN_LED_TX, phase == 0);
	hrc_pin_write(PIN_LED_RX, phase == 1);
}

static void task(void *arg)
{
	(void)arg;
	while (!cs120d_display_ready()) {
		vTaskDelay(pdMS_TO_TICKS(FRAME_MS));
	}
	TickType_t start = xTaskGetTickCount();
	cs120d_bringup_pattern(frame);
	cs120d_display_frame(frame);
	for (;;) {
		uint32_t ms = (uint32_t)(xTaskGetTickCount() - start) * portTICK_PERIOD_MS;
		leds(ms);
		if (ms < PATTERN_MS) {
			cs120d_backlight(backlight_steps[ms * sizeof backlight_steps / PATTERN_MS]);
		} else {
			cs120d_bringup_t s;
			read_radio(&s);
			cs120d_backlight(100);
			cs120d_bringup_readings(frame, &s);
			cs120d_display_frame(frame);
		}
		vTaskDelay(pdMS_TO_TICKS(FRAME_MS));
	}
}

void cs120d_bringup_start(void)
{
	xTaskCreate(task, "bringup", TASK_STACK, NULL, TASK_PRIORITY, NULL);
}

#else

void cs120d_bringup_start(void)
{
}

#endif

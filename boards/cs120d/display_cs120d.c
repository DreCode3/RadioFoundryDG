// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// CS120D display: 128x32 monochrome LCD with an ST7565R-class controller on a write-only serial bus bit-banged on
// bank C (reset PTC2, chip select PTC3, data/command PTC4, clock PTC5, data PTC6; docs/spec/hardware-cs120d.md 5). The
// stock firmware draws from column 0 in four pages with the start line at 0; the panel's orientation is not yet checked
// on the radio. The backlight is on PTA16, which is also the SoC's PWM1 output.
//
// The UI has no 128x32 layouts yet: until it does, the core draws its 128x64 ones and the panel shows their top 32
// rows (the driver sends only the panel's four pages).
#include "cs120d.h"
#include "config.h"
#include "pins.h"
#include "platform.h"
#include "hal_time.h"
#include "display/st7567/st7567.h"

#define DR_C		REG32(GPIOC_BASE + GPIO_DR)
#define CLK_BIT		hrc_gpio_bit(PIN_LCD_CLK)
#define DATA_BIT	hrc_gpio_bit(PIN_LCD_DATA)

static bool ready;

// One byte, MSB first: data set while the clock is low, taken by the panel on the rising edge. Bank C's other pins
// (the keypad lines) are written with interrupts off, so the read-modify-write can't lose them
static void send_byte(uint8_t v)
{
	uint32_t s = hrc_irq_save();
	uint32_t dr = DR_C & ~(CLK_BIT | DATA_BIT);
	for (uint8_t m = 0x80; m != 0; m >>= 1) {
		uint32_t low = dr | ((v & m) ? DATA_BIT : 0u);
		DR_C = low;
		DR_C = low | CLK_BIT;
	}
	DR_C = dr | CLK_BIT;	// the clock idles high
	hrc_irq_restore(s);
}

static void bus_begin(void)
{
	hrc_pin_write(PIN_LCD_CS, false);
}

static void bus_end(void)
{
	hrc_pin_write(PIN_LCD_CS, true);
}

static void bus_cmd(uint8_t c)
{
	hrc_pin_write(PIN_LCD_DC, false);
	send_byte(c);
}

static void bus_data(const uint8_t *d, uint32_t n)
{
	hrc_pin_write(PIN_LCD_DC, true);
	for (uint32_t i = 0; i < n; i++) {
		send_byte(d[i]);
	}
}

static void bus_reset(bool level)
{
	hrc_pin_write(PIN_LCD_RESET, level);
}

static const st7567_bus_t bus = {
	.begin = bus_begin,
	.end = bus_end,
	.cmd = bus_cmd,
	.data = bus_data,
	.reset = bus_reset,
	.delay_ms = hal_delay_ms,
};

// The stock firmware's settings (hardware-cs120d.md 5): column 0, normal segment and common order, bias 1/9, regulator
// ratio 3, electronic volume 0x38
static const st7567_t panel = {
	.bus = &bus,
	.col_offset = 0,
	.seg_reverse = false,
	.com_reverse = false,
	.regulator = 3,
	.contrast = 0x38,
	.bias = 0,
	.pages = 4,
};

static void init(void)
{
	hrc_pin_out(PIN_LCD_CS, true);
	hrc_pin_out(PIN_LCD_CLK, true);
	hrc_pin_out(PIN_LCD_DC, false);
	hrc_pin_out(PIN_LCD_DATA, false);
	hrc_pin_out(PIN_LCD_RESET, true);
	st7567_init(&panel);
	ready = true;
}

// With CS120D_BRINGUP the bring-up screen owns the panel: the core's frames are dropped
static void flush(const void *fb, uint16_t y0, uint16_t y1)
{
	if (CS120D_BRINGUP || !ready || fb == NULL) {
		return;
	}
	st7567_write_rows(&panel, (const uint8_t *)fb, y0, y1);
}

bool cs120d_display_ready(void)
{
	return ready;
}

void cs120d_display_frame(const uint8_t *fb)
{
	if (ready) {
		st7567_write_rows(&panel, fb, 0, st7567_rows(&panel));
	}
}

// PWM1 on PTA16, with the settings another HR_C7000 board already runs on this channel. The stock firmware only
// switches the lamp, so dimming is untested on this radio
static const hrc_backlight_t backlight = { .ch = 1, .cfg = 0x320u, .rpt = 5u, .period = 24000u };

void cs120d_backlight(uint8_t percent)
{
	hrc_backlight_pwm(&backlight, percent);
}

// With CS120D_BRINGUP the bring-up screen sets the backlight, whatever the core's timeout says
static void set_backlight(uint8_t percent)
{
	if (!CS120D_BRINGUP) {
		cs120d_backlight(percent);
	}
}

const hal_display_t cs120d_display = {
	.inset_top = CONFIG_DISPLAY_INSET_TOP, .inset_bottom = CONFIG_DISPLAY_INSET_BOTTOM,
	.inset_left = CONFIG_DISPLAY_INSET_LEFT, .inset_right = CONFIG_DISPLAY_INSET_RIGHT,
	.width = ST7567_WIDTH,
	.height = ST7567_HEIGHT,	// the core's 128x64 layouts until 128x32 ones exist (above)
	.bpp = 1,
	.init = init,
	.flush = flush,
	.set_backlight = set_backlight,
};

// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// Internal interfaces between the CS120D board files
#ifndef CS120D_H
#define CS120D_H

#include <stdint.h>
#include <stdbool.h>
#include "board.h"

// Ops each board file provides
extern const hal_display_t cs120d_display;
extern const hal_input_t cs120d_input;
extern const hal_radio_t cs120d_radio;
extern const hal_power_t cs120d_power;

// Physical key bits returned by cs120d_input.scan(). F1-F6 are the six front keys the schematic names K1-K6; which
// is which on the radio is not yet recorded (docs/spec/hardware-cs120d.md 3.2)
enum {
	KEY_0, KEY_1, KEY_2, KEY_3, KEY_4, KEY_5, KEY_6, KEY_7, KEY_8, KEY_9,
	KEY_STAR, KEY_HASH, KEY_F1, KEY_F2, KEY_F3, KEY_F4, KEY_F5, KEY_F6,
	KEY_SK1, KEY_SK2, KEY_TOP, KEY_PTT,
	KEY_COUNT
};

// The debounced keys, as the last scan reported them
uint32_t cs120d_keys(void);
// Raw key state for the diagnostics page: matrix keys as a bit per strobe * 4 + input, the direct pins in bits 20-24
uint32_t cs120d_key_raw(void);
// The channel switch's four contacts as read now, bit 0 = PTB7, 1 = closed
uint8_t cs120d_chswitch_raw(void);
// The last raw readings of the battery and power-detect ADC channels
uint16_t cs120d_battery_raw(void);
uint16_t cs120d_power_detect_raw(void);

// --- Bring-up (bringup_cs120d.c): CS120D_BRINGUP replaces what the core draws, and its backlight and LED settings,
// with the bring-up screen, until the UI has 128x32 layouts (board.mk) ---
#ifndef CS120D_BRINGUP
#define CS120D_BRINGUP	0
#endif
void cs120d_bringup_start(void);
bool cs120d_display_ready(void);
void cs120d_display_frame(const uint8_t *fb);	// 32 rows in the core's 1 bpp row format
void cs120d_backlight(uint8_t percent);

// --- Diagnostics (diag_cs120d.c) ---
bool cs120d_diag_line(uint8_t i, char *buf, uint8_t len);

#endif

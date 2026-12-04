// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// CS120D bring-up screen (docs/spec/hardware-cs120d.md 9): what the first test image shows on the 128x32 panel, drawn
// into a frame buffer in the core's 1 bpp row format (16 bytes a row, MSB = left), with no platform calls so the host
// tests can draw it. bringup_cs120d.c reads the radio and sends the frames.
#ifndef CS120D_BRINGUP_SCREEN_H
#define CS120D_BRINGUP_SCREEN_H

#include <stdbool.h>
#include <stdint.h>

#define BRINGUP_W		128u
#define BRINGUP_H		32u
#define BRINGUP_FB_BYTES	(BRINGUP_W / 8u * BRINGUP_H)

// One reading of everything the screen shows
typedef struct {
	uint32_t keys;		// debounced keys, bit n = key n of cs120d.h
	uint32_t raw;		// the key lines as read: bits 0-19 the keypad (4 per strobe line), 20-24 the direct keys
	uint8_t sw;		// the channel switch's contacts, bit n = contact n closed
	uint16_t batt, pwr;	// ADC channels 3 and 7, 0-1023
	uint32_t flash_id;	// the data flash's JEDEC ID, manufacturer in bits 23-16
	bool flash_ok;		// the probe found a chip of a known size
} cs120d_bringup_t;

// A frame for orientation and column offset: a one-pixel border on the panel's edges, a filled square in the top left
// corner with "TOP LEFT" beside it, and a ruler along the bottom with a tick every 16 columns (taller every 64)
void cs120d_bringup_pattern(uint8_t fb[BRINGUP_FB_BYTES]);

// Four text lines: the keys held by name, the raw key and switch lines, the raw battery and power-detect readings, the
// data flash's ID
void cs120d_bringup_readings(uint8_t fb[BRINGUP_FB_BYTES], const cs120d_bringup_t *s);

// The names of the keys in mask, space separated ("-" for none), cut to fit len
void cs120d_bringup_key_names(uint32_t mask, char *out, uint8_t len);

#endif

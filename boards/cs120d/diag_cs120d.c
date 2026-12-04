// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// CS120D diagnostics page lines: the raw readings the first bench checks need (docs/spec/hardware-cs120d.md 9): the key
// lines, the channel switch's code and the analog inputs whose scale is not yet measured
#include "cs120d.h"
#include "config.h"
#include "platform.h"
#include "ui/fmt.h"
#include "pins.h"

#if CONFIG_DIAG
bool cs120d_diag_line(uint8_t i, char *buf, uint8_t len)
{
	sbuf_t b;
	sb_init(&b, buf, len);
	switch (i) {
	case 0:
		sb_str(&b, "Keys ");
		sb_hex(&b, cs120d_key_raw(), 7);
		break;
	case 1:
		sb_str(&b, "Switch ");
		sb_u32(&b, cs120d_chswitch_raw(), 2);
		break;
	case 2:
		sb_str(&b, "Batt ");
		sb_u32(&b, cs120d_battery_raw(), 4);
		sb_str(&b, " Pwr ");
		sb_u32(&b, cs120d_power_detect_raw(), 4);
		break;
	case 3:
		sb_str(&b, "RSSI ");
		sb_u32(&b, hrc_adc_read(ADC_RSSI), 4);
		break;
	default:
		return false;
	}
	return true;
}
#endif

// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// The board queries hal/board.h declares that many files ask: out of line here, so the image holds one copy of each
// instead of one in every file that calls them (static inline, the compiler kept a copy per file)
#include "config.h"
#include "board.h"

uint8_t board_band_count(void)
{
#if !CONFIG_RX_EXT
	return board.band_count;	// a build without the switch: the table as it is, no test on every band lookup
#endif
	return (board.rx_ext_count != 0u && !*board.rx_ext_on) ? (uint8_t)(board.band_count - board.rx_ext_count)
							       : board.band_count;
}

bool board_in_band(uint32_t hz, bool need_tx)
{
	for (uint8_t i = 0; i < board_band_count(); i++) {
		const band_t *b = &board_bands()[i];
		if (hz >= b->lo_hz && hz <= b->hi_hz && (b->tx || !need_tx)) {
			return true;
		}
	}
	return false;
}

bool board_has_gps(void)
{
	return (board.caps & CAP_GPS) != 0 && board.gps != NULL &&
	       (board.gps->present == NULL || board.gps->present());
}

/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 The RadioFoundry Authors */
/* Connect Systems CS120D (V2 board), HR_C7000 (CK803S), application behind the Covalue loader
 * (docs/spec/hardware-cs120d.md 2).
 *
 * Program flash (XIP at 0x03000000, an 8 MB chip): the loader below 0x0300C000 (never written), the application from
 * 0x0300C000 (board.mk APP_BASE), the codec slot 0x031E8000..0x03200000 (the codec is merged there on the user's
 * machine; never linked into). The loader writes nothing at or above 0x03200000 (hardware-cs120d.md 2.3), so the slot
 * ends there. What lies between the end of the stock application (0x0308D000) and 0x03200000 is not yet known: the
 * first test images stay below 0x0308C68C, which the install tool checks.
 *
 * SRAM (288 KB at 0x10000): RadioFoundry's region from 0x10000, and at the top the codec window 0x44E00..0x58000 (the
 * codec code is the GD-88's, hardware-cs120d.md 8). The modem SRAM window the codec's tables are copied to,
 * 0x180051B8..0x18007FF0, is reserved.
 *
 * The layout is the platform's (platform/hrc7000/common.ld). */

__codec_slot = 0x031E8000;
__codec_slot_end = 0x03200000;
/* The codec window (platform/hrc7000/codec_slot.h: the slot's code runs at its start; tools/boards.py reads these
 * symbols for the codec tools) and the modem SRAM table window of the stock build */
__codec_run_lo = 0x00044E00;
__codec_run_hi = 0x00058000;
__codec_tab_lo = 0x180051B8;
__codec_tab_hi = 0x18007FF0;

MEMORY
{
	FLASH  (rx)  : ORIGIN = __app_start, LENGTH = __codec_slot - __app_start
	RAM    (rwx) : ORIGIN = 0x00010000, LENGTH = __codec_run_lo - 0x00010000	/* up to the codec window */
}
/* No part of the modem SRAM for RadioFoundry: the cold state (common.ld .modem_bss) stays in RAM */
REGION_ALIAS("MODEM_BSS", RAM);

INCLUDE common.ld

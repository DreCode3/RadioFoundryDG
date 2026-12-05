# SPDX-License-Identifier: MIT
# Copyright (c) 2026 The RadioFoundry Authors
# CS120D feature defaults (config/features.mk lists them all). Bring-up state (docs/spec/hardware-cs120d.md 9): the
# board's pins, display and keys are written from the manufacturer's schematic, nothing is run on the radio yet. The
# radio driver is a stub that refuses to transmit, and the build stores nothing on the data flash
# The SoC's own USB reaches the accessory jacks (hardware-cs120d.md 4): the platform lists USB as not written here
# rather than unsupported. With no USB device driver yet there is no PC link, and nothing that needs one
HRC_USB_PORT := y
CONFIG_HOSTLINK ?= n
# 128x32 monochrome: no room for the large font, and no colors to set
CONFIG_FONT_XL ?= n
CONFIG_UI_COLOR ?= n
# What the radio's hardware can't do, one switch per line with the reason (tools/boards.py checks there is one;
# docs/build-config.md, "Unsupported, not written, unconfirmed"): ci's maximal configuration leaves these off
BOARD_UNSUPPORTED += FONT_XL	# the 128x32 panel is too small for the large font
BOARD_UNSUPPORTED += FONT_BIG	# the 9x18 font is drawn only on panels 220 px and wider; this one is 128x32
BOARD_UNSUPPORTED += UI_COLOR	# the 128x32 panel is monochrome: no colors to set
BOARD_UNSUPPORTED += NAND_STORAGE	# the data flash is SPI NOR (hardware-cs120d.md 7)
# What the hardware can do but this port doesn't yet, the same way: off by default, and off in ci's maximal
# configuration too
BOARD_NOT_WRITTEN += HOSTLINK	# the PC link is the SoC's USB, and the platform has no USB device driver yet
BOARD_NOT_WRITTEN += DMR	# the radio driver (AK1590 and AK2365A) isn't written yet
BOARD_NOT_WRITTEN += DEBUG_MEM	# needs the debug link, which rides the PC link (HOSTLINK above)
# With DMR not written, FM is the one mode every configuration needs, and AFSK APRS's one way on air
BOARD_REQUIRED := FM APRS_AFSK

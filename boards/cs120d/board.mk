# SPDX-License-Identifier: MIT
# Copyright (c) 2026 The RadioFoundry Authors
# Connect Systems CS120D (Covalue DR5810S), V2 board: HR_C7000 SoC (C-SKY CK803S + DMR modem) + AK1590 synthesizer +
# AK2365A IF receiver + 128x32 monochrome ST7565R-class LCD on a bit-banged serial bus (docs/spec/hardware-cs120d.md).
# The PC link is the SoC's own USB on the accessory jacks; the platform has no USB device driver yet, so this build has
# no host link (hardware-cs120d.md 4)
PLATFORM   := hrc7000
# Behind the Covalue loader, at the address its updater writes (hardware-cs120d.md 2)
APP_BASE   := 0x0300C000
# The loader runs the PLL at a rate that isn't established and APB at a quarter of the CPU clock (hardware-cs120d.md
# 2.2): the platform parks on the oscillator and sets the PLL and bus dividers itself
MCU_DEFS   := -DHRC_LOADER_RECLOCK=1
# The open-firmware codeplug's placeholder areas (board.c flash_map): read only until the data flash is mapped
MCU_DEFS   += -DCODEPLUG_OPENFW_EEPROM_BASE=0x510000u -DCODEPLUG_OPENFW_FLASH_BASE=0x530000u
BOARD_DIRS := boards/cs120d drivers/display/st7567 drivers/flash/spi_nor drivers/input/keymatrix drivers/input/chswitch
# The panel is 128x32 at 1 bit per pixel. The UI has no 128x32 layouts yet, so until it does the core draws its 128x64
# ones into a 1 KB frame buffer of 64 rows and the panel shows the top 32 (display_cs120d.c)
MCU_DEFS   += -DGFX_FB_BYTES=1024u -DGFX_MAX_ROWS=64u
# The bring-up screen (bringup_cs120d.c) in place of the core's drawing, the default until the UI has 128x32 layouts:
# a pattern for orientation, then the raw keys, switch, battery and data flash ID. CS120D_BRINGUP=0 shows the core's UI
CS120D_BRINGUP ?= 1
MCU_DEFS   += -DCS120D_BRINGUP=$(CS120D_BRINGUP)

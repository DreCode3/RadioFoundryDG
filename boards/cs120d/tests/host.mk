# SPDX-License-Identifier: MIT
# Copyright (c) 2026 The RadioFoundry Authors
# This board's host tests, included by tests/host/Makefile and run from there. HERE is this directory, read while the
# file is included; recipes use $< (the test, first) and $^ instead, which keep the paths they were given
HERE := $(dir $(lastword $(MAKEFILE_LIST)))

# The start-up pin levels and the pin map (hardware-cs120d.md 3)
TESTS   += cs120dPinsTest
cs120dPinsTest: $(HERE)cs120dPinsTest.c $(HERE)../boot_pins.h $(HERE)../pins.h
	$(CC) $(CFLAGS) -I$(dir $<).. -Wshadow -o $@ $<

# The bring-up screen's drawing (bringup_screen.c), with the core's font and text builders
TESTS   += cs120dBringupTest
cs120dBringupTest: $(HERE)cs120dBringupTest.c $(HERE)../bringup_screen.c $(HERE)../bringup_screen.h $(HERE)../cs120d.h \
		$(CORE)/ui/fmt.c $(CORE)/ui/fonts.c $(CORE)/ui/i18n.c $(CORE)/ui/gfx.c $(LANG_H)
	$(CC) $(CFLAGS) -I$(dir $<).. -I$(ROOT)/hal -Iout/gen -Wshadow -o $@ $< $(dir $<)../bringup_screen.c \
		$(CORE)/ui/fmt.c $(CORE)/ui/fonts.c $(CORE)/ui/i18n.c $(CORE)/ui/gfx.c

run-boards:: cs120dPinsTest cs120dBringupTest
	./cs120dPinsTest
	./cs120dBringupTest

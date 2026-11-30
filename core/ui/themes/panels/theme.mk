# SPDX-License-Identifier: MIT
# Copyright (c) 2026 The RadioFoundry Authors
# The panels theme's part of the build, read by the Makefile before the board's config.mk.
#
# Whether the panels theme fits the board's panel (panels_fits() in panels.c): a drawable area inside the insets of at
# least 158 x 127, or 220 x 200 (PANELS_FULL_W, UI_TALL_PX) on a board whose panel has at least 200 rows (GFX_MIN_ROWS
# in its board.mk), which builds only the full layout. The panel is the board.toml's hardware.gallery class (PANEL_W,
# PANEL_H and PANEL_MIN_ROWS, set by the Makefile). Defined before the board's config.mk, which turns the theme on only
# where it fits (CONFIG_UI_THEME_PANELS ?= $(if $(PANELS_FIT),...)), and worked out where it is used, once the board
# has set its insets: one it hasn't set yet counts as CONFIG_DISPLAY_INSET, then 0 (config/features.mk's defaults)
panels_inset = $(or $(CONFIG_DISPLAY_INSET_$1),$(CONFIG_DISPLAY_INSET),0)
PANELS_MIN := $(if $(shell test "0$(PANEL_MIN_ROWS)" -ge 200 && echo y),220 200,158 127)
PANELS_FIT = $(shell test "0$(PANEL_W)" -ge $$(($(word 1,$(PANELS_MIN)) + $(call panels_inset,LEFT) + \
	$(call panels_inset,RIGHT))) && test "0$(PANEL_H)" -ge $$(($(word 2,$(PANELS_MIN)) + $(call panels_inset,TOP) + \
	$(call panels_inset,BOTTOM))) && echo y)
# Its sources where its switch is on: a deferred +=, expanded once the board and config/features.mk have set it
UI_THEME_DIRS += $(if $(filter y,$(CONFIG_UI_THEME_PANELS)),core/ui/themes/panels)

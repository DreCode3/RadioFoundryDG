<!-- SPDX-License-Identifier: MIT -->
<!-- Copyright (c) 2026 The RadioFoundry Authors -->

# Upstream pull request plan for the GUI work (fork-only)

> **Dec 15, 2026:** the GD-88 bring-up is in upstream `main`, and the work is now one branch on it,
> `feat/gd88-panels` (gui-plan.md step 12). The split below still holds, but re-cut from that branch; the bring-up
> dependency is gone and the sizes are stale.

How `feat/gd88-gui` splits into reviewable pull requests for `radiofoundry/radiofoundry`, after the Discussion post
(posted Nov 30, 2026) has the maintainers' answers. Facts as of Nov 29, 2026 (branch
at `88506560`; the review fixes placed through Codex's eighth round; figures from the full CI at `88506560` unless a
row names another commit). Step 10, the owner's GD-88 device feedback (`9097cd7d`..`4923449d`), is placed in [Where
step 10's commits go](#where-step-10s-commits-go-9097cd7d4923449d); its sizes are from the commits' own builds until
the next full CI. The design is in [gui-plan.md](gui-plan.md).

Separate from the GUI work, one issue waits to go up before the series: the GD-88 codec map gap
([gd88-codec-map-gap.md](gd88-codec-map-gap.md)).

## Rules that shape the split

From `docs/dev/contributing.md`, `.github/PULL_REQUEST_TEMPLATE.md` and CLAUDE.md:

- **One topic per PR**, squash merged: the title becomes the commit subject on `main`.
- **Branch** `<type>/<area>-<short-description>`, lower case, under about 40 characters. **Title** `<Area>: <what
  changed>`, present tense, no period (`UI: ...`, `<Model>: ...` for one radio).
- **Host tests** named in the PR for every code change; `JOBS=8 tools/ci.sh` ends with "all checks passed", skips
  listed.
- **A UI change attaches** the gallery PNGs it changed, before and after, and commits only the PNGs it meant to change
  plus each changed class's contact sheet.
- **Translations** done before merge, or `- [ ] translations: es, it` in the PR; say whether each language still fits
  where the English changed and a translation didn't.
- The template's Testing table, for every PR:

  | Check | Result |
  |---|---|
  | `JOBS=8 tools/ci.sh` ends with "all checks passed" | yes, on the re-cut branch at `<commit>`; skips listed |
  | Host unit tests added or changed | the tests named below |
  | HIL (`tests/hil`) | not run unless the owner runs it (ask; never claim) |
  | On the radio, on air | not tried (UI only), or what the owner tried |

## What must land first

- **`feature/gd88_bringup`** (`c13059ce`, the maintainer's branch) is not in upstream `main`. The fork's branch sits on
  it plus upstream `main` merges (6 commits behind `main` on Nov 29). Only PR 9d (the GD-88's own change) needs it.
  Check its state before each PR: `git ls-remote upstream feature/gd88_bringup`.
- Every other PR is **re-cut onto upstream `main`**, not opened from `feat/gd88-gui`: the branch's history carries the
  bring-up branch, the first prototype (`c08818d0`..`a948b26d`, `CONFIG_UI_PROFILES` branches later replaced) and
  fork-only files. The bring-up branch touches `core/ui` lightly (`gfx.c`/`gfx.h` banded flush, `ui.c`, two `hal`
  fields): a re-cut PR must carry none of those hunks.
- **The space PRs (1 to 3) go first**, so the DM-1701 and MD-UV380 maximal builds keep their margin when the UI PRs add
  shared code.
- **Each PR passes `tools/ci.sh` on its own**, so a board line a PR's code needs goes in that PR, not in the board's own
  PR (decided Nov 29). PR 8 brings the 158 x 127 fit, after which `config/features.mk` no longer lists `UI_THEME_PANELS`
  as unsupported on the 160 px color boards and ci.sh's maximal builds turn it on there. So PR 8 carries the
  MD-UV380's `MAXIMAL_SKIP` of `UI_THEME_PANELS` and `FONT_AA` (`cee9bbcd`, `26dfec49`'s MD-UV380 part) and each
  160 px board's `UI_TASK_STACK_WORDS` line (MD-380, DB25-D and MD-UV380; panels' deepest chain needs 548 words there).
  PRs 9a to 9c keep only each board's default lines and the manual. Likewise PR 7b carries the DM-1701's `FONT_AA`
  skip, since its reader is what overflows that maximal build.
- **The confirmation reader is PR 7b** (decided Nov 29), after PR 7 and before the compact layout: it is shared
  behavior that changes the original look on every radio, so it is not part of a panels PR.

## How to re-cut

- **PR 4 (descriptor):** cherry-pick step 1's commits onto `main` (`61a4d75e`, `48e1e944`, `7013200b`, `26fe0875`,
  `4db45f54`, `3a70ab87`, `3b2fd11c`, `2e46cb85`, `d9dfd89b`), dropping every hunk that belongs to the prototype
  (`CONFIG_UI_PROFILES`, `gui_profiles`). Proof: `make -C tests/host ui-gallery` leaves `docs/ux/screens` unchanged.
- **PR 4b (Quick on a Home key):** cherry-pick `7fa07ae1` onto `main`. It sits in the first-prototype range but is not
  prototype code: drop only its `uiPrototypeTest.py` hunk (PR 7) and, while `feature/gd88_bringup` is not in `main`, its
  `boards/gd88/board.c` and GD-88 `23-radios.md` hunks (PR 9d).
- **PR 5 (menu tree):** cherry-pick step 3's commits (listed below) on top; strip what only a second theme
  reads, now under the capabilities (step 11, `f581addc`), with `unifdef -D<capability>=0` for each of them on the
  hunks that carry one (`/usr/bin/unifdef` is on macOS), and keep the rest.
- **PRs 6 to 8:** from the final tree, by file area, each on top of the one before; the panels code is one directory
  (`core/ui/themes/panels/`) plus blocks in shared files under the capabilities (`UI_THEME_KEYS`, `UI_THEME_MENU_GRID`, `UI_THEME_CHANGED`, `UI_THEME_EDIT_COLOR`, `UI_THEME_DISPLAY_OPTS`, `UI_THEME_GPS_CLOCK`, `UI_THEME_FIT`, `UI_THEME_EXPORTS`, `GFX_COVERAGE`), which a grep for them locates, and panels' switch entry in `core/config.h`.
- **Catalog order:** never cherry-picked. Each re-cut PR that adds or moves a `TR()` ends with `python3 tools/i18n.py
  --sync`, which regenerates the order of `core/ui/lang/*.po` for that PR's code; `--check` then passes. That replaces
  `a259dc8d` (the order after panels' call lines) in PR 7.
- After each re-cut: the full `tools/ci.sh`, the gallery, and a pixel comparison against the fork's baseline
  (`fork-notes/tools/snapshot.py`, `compare.py`; [local-setup.md](local-setup.md)) for the classes the PR must not
  change.

## The series

| # | Branch | Title | Needs |
|---|---|---|---|
| 1 | `ci/maximal-lto-3p` | `Build: the 720 KB radios' maximal builds link the third-party code with LTO` | — |
| 1b | `refactor/hal-board-queries` | `HAL: three board queries out of line` | — |
| 2 | `tools/i18n-stride-16` | `i18n: an offset every 16 strings in the language tables` | — |
| 3 | `refactor/ui-settings-row-20b` | `UI: a Settings row descriptor takes 20 bytes` | — |
| 3b | `refactor/ui-font-shared-rows` | `UI: fonts store rows another glyph already has only once` | — |
| 4 | `refactor/ui-theme-descriptor` | `UI: the reference look behind a theme descriptor` | — |
| 4b | `feat/ui-home-key-quick` | `UI: a Home key can open Quick settings` | — |
| 5 | `feat/ui-menu-tree` | `UI: a keypad-numbered Menu and Settings grouped by topic` | 3, 4, 4b |
| 6 | `feat/ui-narrow-text` | `UI: short forms and whole words for narrow screens` | 5 |
| 7 | `feat/ui-theme-panels` | `UI: the panels theme` | 4, 4b, 5, 6 |
| 7b | `fix/ui-confirm-read-first` | `UI: a confirmation's text is read before its choices act` | 7 |
| 8 | `feat/ui-panels-compact` | `UI: the panels theme's compact layout for small screens` | 7b |
| 8b | `feat/ui-panels-red-green` | `UI: panels draws destructive choices in red and changed values in green` | 8 |
| 9a | `feat/md380-panels-theme` | `MD-380: the panels theme in Settings > Display > Theme` | 8 |
| 9b | `feat/db25d-panels-theme` | `DB25-D PRO: the panels theme in Settings > Display > Theme` | 8 |
| 9c | `feat/mduv380-panels-off` | `MD-UV380: the panels theme stays out of the default image` | 8 |
| 9d | `feat/gd88-panels-theme` | `GD-88: the panels theme by default` | 1, 4b, 8, `feature/gd88_bringup` |
| 10 | `tools/ui-live-sim` (optional) | `Tools: the UI simulator in a browser` | 7 |

PR 1b needs nothing and can go first: `278bdd95` moves `board_band_count`, `board_in_band` and `board_has_gps` from `static inline` in `hal/board.h` to one definition each in `core/app/board_query.c` (944 B less on the C-SKY radios' maximal builds, about 930 B on their defaults; the Arm maximal builds, which use LTO, 16 to 32 B more); tests: the host suite and `boardBandTest`. PR 4b needs none of 1 to 4, and PR 7b goes between 7 and 8. They are numbered 4b and 7b, and step 10's 3b and 8b, so
that the later numbers stay the ones the external review (`reports/codex-review/`) uses. PR 3b needs nothing and
changes no frame; PR 8b goes after 8, since it marks rows on both layouts.

The DM-32UV default goes in PR 7 (below), since the gallery's `240x320i10x5` class shows the theme its radio starts in.

### 1. Build: maximal builds with LTO for the third-party code

- **Scope:** `487576a5` (`MAXIMAL_VARS := LTO=1 LTO_3P=1` in `boards/dm1701/config.mk` and `boards/mduv380/config.mk`),
  and the `LTO=3p` mode with its rebuild fix (`68aec729`, `b932e550`; row below), which PR 9d's maximal build uses.
- **Why:** 3,720 / 3,692 B in those maximal builds, no change to any default image.
- **Not here:** the MD-UV380's `FONT_AA` skip (`cee9bbcd`) moves to PR 8. On upstream `main` that board has
  no panels theme and its maximal build fits with `FONT_AA`, so the skip's reason ("only panels would draw these") would
  be false and it would only drop `FONT_AA` from a maximal build that covers it today.
- **Tests:** none (build configuration); `tools/ci.sh --board dm1701,mduv380 --steps firmware`, `make stack-check`;
  for `LTO=3p`, a full LTO build then `LTO=3p` in one build directory, and back, each matching a clean build.
- **Gallery:** none. **Translations:** none.

### 2. i18n: an offset every 16 strings

- **Scope:** `2895ec3a` (`tools/i18n.py`, `LANG_STRIDE` 16).
- **Why:** 448 B in a build with three languages, about 150 B per language everywhere; lookup steps over up to 15
  strings instead of 7.
- **Tests:** `i18nTest`, `i18nTestNoLang`, `i18nTestDefault`, `tools/i18n_test.py`.
- **Gallery:** none. **Translations:** none (format only).

### 3. UI: a Settings row descriptor takes 20 bytes

- **Scope:** `3150f2a0` (`core/ui/ui_menus.c`: fields reordered, the unit an index into a 4-entry table, a size
  assert). Re-cut against `main`'s row table (the branch has step 3's extra rows).
- **Why:** 400 B, no visible change.
- **Tests:** `uiFlowTest`, the gallery unchanged.
- **Gallery:** none. **Translations:** none.

### 3b. UI: fonts store rows another glyph already has only once

- **Scope:** `3a21428f`, `53b28fbd` (step 10). A glyph whose rows match a run of an earlier glyph's (an accented
  letter and its base, the stems of l, i and !, the bowls of b, d, p and q) borrows that run: bit 7 of its row count,
  then three bytes a run, then the rows no run covers. `font_row()` reads a row, following a borrowed one;
  `tools/fontconv.py` finds the runs and `--reencode` rewrites an existing `.inc` without the font's source; the ten
  fonts re-encoded that way. Files: `core/ui/font.h`, `fonts.c`, `gfx.c`, `core/ui/fonts/*.inc`, `tools/fontconv.py`,
  the host Makefile, `tests/host/fontRowsTest.c` and the three tests that read glyphs. Stands alone: no theme, no
  menu, no frame changes, so it can go first with the other space PRs.
- **Why:** font data from 37,381 to 22,027 B (anti-aliased) and 18,321 to 9,617 B (bitmap). Flash freed on the
  maximal builds, both commits: GD-88 and DM-32 15,208 B, DM-1701 3,956 B, MD-UV380 3,988 B; GD-88 default 15,232 B.
  No RAM, no stack (GD-88 UI 220 B free maximal, 204 B default, unchanged). Measured by the commits' own builds;
  the next full CI gives the PR's figures.
- **Tests:** `fontRowsTest` (`font_row` against each `.inc`'s `NAME_ROWS_FNV` on every font), the host suite;
  2,969 simulator frames identical before and after (`fork-notes/tools/snapshot.py`; upstream: the gallery unchanged).
- **Original look:** unchanged, pixel for pixel. **Gallery:** none. **Translations:** none.

### 4. UI: the reference look behind a theme descriptor

- **Scope:** step 1 (above): `core/ui/ui_theme.h` (reference-only part: the descriptor, the ops, `UI_THEME_SELECT`),
  `core/ui/ui_screens.c` (palettes as const tables, the list frame `ui_draw_list` and its four list ops, the banner
  box, the op call form the stack check follows), `core/config.h` (`UI_THEME_SELECT` 0), `tests/host/uiThemeTest.c`
  (the framework tests only, built with `UI_THEME_SELECT=1`), its `tests/host/Makefile` rule and `run-ui` line,
  `docs/spec/ui.md` 9.1 to 9.5 (framework parts), `docs/dev/ui-themes.md` (framework parts).
- **Cost:** with one theme the op calls fold away; the split costs about 196 B on the DM-1701 maximal build (step 1
  measured +112 B DM-1701, −100 B MD-9600 default).
- **Also (step 11, `7be8d843`):** the generic theme registry, so shared code names no theme: `UI_THEMES(X)` and
  its `UI_THEME_REG_*` slots, each capability defined as 0 (`UI_THEME_KEYS`, `UI_THEME_MENU_GRID`, `UI_THEME_CHANGED`, `UI_THEME_EDIT_COLOR`, `UI_THEME_DISPLAY_OPTS`, `UI_THEME_GPS_CLOCK`, `UI_THEME_FIT`, `UI_THEME_EXPORTS`, `GFX_COVERAGE`) in `core/config.h`,
  `ui_theme_t.name`, the theme list and Theme choices built from the registry (`ui_menus_init`, under
  `CONFIG_UI_SETTINGS`: `6f446bf7`), the Makefile's `$(wildcard core/ui/themes/*/theme.mk)` and `UI_THEME_DIRS`, and
  `docs/dev/ui-themes.md`'s Capabilities table. Panels' own entry goes in 7.
- **Tests:** `uiThemeTest` (a theme with no op draws every frame as the reference; colors; own ops called; strip
  measured where drawn; list frame and out-of-bounds geometry under ASan; theme pick). Stack check on every board.
- **Gallery:** none may change: say so, with `git status docs/ux/screens` clean after `ui-gallery`.
- **Translations:** none.

### 4b. UI: a Home key can open Quick settings

"Right soft key opens Quick" (`7fa07ae1`, Nov 24). The shared code at `59f54ac8` uses its symbols outside any panels
guard (`ui_menus.c` `v_keyfn_press` and `ui_svc_storage.c` `ui_svc_key_offered`, under `CONFIG_KEY_ASSIGN`), and upstream
`main`'s `keyassign.h` has neither, so PRs 5 and 7 don't build without it.

- **Scope:** `core/input/keyassign.h`/`.c` (`KEYFN_QUICK`, value 22, appended; `keyassign_side_allowed`: Quick on a
  Home key's press only, never on a side key), `core/ui/ui_menus.c` (Quick in the press values; a Home key whose own
  action is Back is named "Right soft key", and its Default reads "Back"), `core/ui/ui_svc_storage.c` (a slot holding a
  function its key can't use reads as Default), `core/debuglink/debuglink_view_radio.c` (the `key.home_back.*` view
  keys), the `ui_app.c` comment, the catalogs (`SET_LABEL_RIGHT_SOFT_KEY`; `QUICK_TITLE` now also read in
  `ui_menus.c`), `docs/spec/ui.md` (the key function table's Quick (22) row, the Home keys paragraph),
  `docs/user/17-settings.md` (Keys).
- **The GD-88 wiring:** `boards/gd88/board.c` (`home_keys = { KEY_SOFT_RIGHT }`) and the GD-88's key row in
  `23-radios.md` are part of `7fa07ae1`, but the board exists only on `feature/gd88_bringup`. They go here if that
  branch is in `main` when this PR opens, otherwise in 9d.
- **What `main` gets without it:** the boards that list Home keys (read from `boards/`; at `7c79187f` one, whose Home
  keys are arrows) offer Quick in those keys' press rows. None has a Home key that acts as Back, so the "Right soft key"
  name first shows with the GD-88 wiring.
- **Tests:** `keyassignTest` (the value, allowed on a Home key's press, refused on a side key), `radioCoreTest`
  (offered and saved on a Home key, not on a side key), HIL `test_home_back_key_can_open_quick` (skips `no_hw` where no
  Home key acts as Back). The simulator part (`tests/host/sim/ui_sim.c`: key slots, `ui_svc_key_offered`, a Home key on
  the Back control; `keyassign.c` in the Makefile's `UIAPP`) comes with it. At `7fa07ae1` that Home key exists only on
  the prototype geometry (`gui_profiles`, later `sim_geom_t.home_back`), and the flow that checks it,
  `uiPrototypeTest.py`'s `test_right_soft_key_opens_quick_only_on_home`, runs on `320x240iR10` (PR 7). So the re-cut
  gives a reference class the Back Home key, or adds a `uiFlowTest` flow on its own map: assign Quick, open it from
  Home only, keep it across a reboot.
- **Gallery:** none expected; `git status docs/ux/screens` after `ui-gallery`.
- **Translations:** `SET_LABEL_RIGHT_SOFT_KEY` in every catalog since `7fa07ae1`; native review as in PR 6.

### 5. UI: a keypad-numbered Menu and Settings grouped by topic

The Menu's order is shared and numbered 1 to 9 (9 free), as on the keypad. Panels (PR 7) draws it as a 3x3 grid, the
original look as a numbered list.

- **Scope:** step 3: `7f1299eb` and `2d77b694` (simulator fixes it needs), `c1709842`, `2c8d800c`, `e1bf45bb`, `bfd0f1a6`,
  `f552d775`, `8e391d3b`, `2bdf37a6`, `c50d304a`, `61c21695`, `54699fd5`, `86698792`, `bd8dbab5`, `5d407e31`,
  `4f58a559`, `cb87a9ef`, `9243663e`, `d9d107c1`, `256697ae`, `68f72db2`, `524da753`, `02d18d40`, `63cb8a20`,
  `4dacb579`, `179779ac` (its `uiFlowTest.c` hunk; the `uiPrototypeTest.py` hunk goes in PR 7), `1a8f0e51`,
  `b4196af9`, `5ec36c4b`, `38ce4dac` (the Chinese manual), `16b01687` (the gallery for step 3's follow-up, 151 PNGs)
  and `589ed412` (the glossary's call log name). File areas:
  `core/ui/ui_menus.c`, `ui_app.c`, `ui_find.c`, `ui_nav.h`, `core/debuglink/debuglink_view*.c` (the focused row's
  label), `tests/host/uiFlowTest.c`, `tests/hil/test_ui.py` and the HIL tests that walk menus, `docs/ux/`
  (information architecture, task flows, usability tests), `docs/user/` (every page with a menu path),
  `docs/i18n/zh/user/`, the catalogs.
- **On top of 4b:** `c1709842` (the Keys rows), `2c8d800c` (the HIL test's menu path), `bfd0f1a6` and `9243663e`
  (docs) carry the Quick key's rows and its "Right soft key" name.
- **Not in it:** the Theme row and Talkgroup name first's theme default (`9229c79f`, `9c23b09d`, `55c0de35`,
  `4e9cc7e6`, `c327d532`, `ca0b8bc0`, `e94841a2`): PR 7.
- **Issue first?** The Discussion stands for it: it changes every radio's numbered key paths.
- **Cost:** about +2.9 KB flash, +64 B RAM (step 3 measured on the GD-88).
- **Tests:** `uiFlowTest` (every task flow and press budget on four display and key map pairs, the crawler),
  the pick list's check mark, value editor and deepest Back path (`524da753`), the mutation tests (`179779ac`),
  `radioCoreTest`, `i18nTest`, HIL `test_ui.py` (owner).
- **Gallery:** most menu, settings and title frames of every class (step 3 changed 409, then 44, 151 and 20 PNGs).
  Attach before and after for Menu, Settings, Settings > Display, a settings page, Quick, Find, at 160x120i5 and
  240x320.
- **Translations:** every catalog updated on the branch (1176 `msgctxt` entries in each catalog at `88506560`). Open
  for native speakers: Italian "Opzioni" (Settings, kept to fit the tile), French and Chinese wording.
- **Step 10 (owner's device feedback):** `f6d52299` (Programming becomes Menu 9, Last caller leaves Menu for the call
  log's long OK on radios without CONTEXT, Scan & Roam with no scan value, Settings > Power and the Find row, a row
  with exactly two values switches on OK), `5e2492b4` (rfoundry names Menu > Programming > Hardware) and
  `a0ad665f`'s original-look PNGs. The PR then numbers the Menu 1 to 9 with Programming at 9, not 9 free. Re-cut as
  the rest: `unifdef -D<capability>=0` (as PR 5 above) leaves panels' icon changes (`panels_icons.h`, `tools/profile_icons.py`,
  `panelsIconsTest`) and `uiPrototypeTest.py`'s Display profile, Day/Night, Theme and grid-page cases for PR 7. It
  changes the original look on every radio: Menu 9, Scan & Roam, Settings' Power and Find rows, the two-value rows,
  and on the few-key radios Menu without Last caller. Press budgets: every path through Programming is one press
  shorter, Radio info one longer (task-flows.md).

### 6. UI: short forms and whole words for narrow screens

- **Scope:** shared text work from steps 4, 5b and 7: `54ae6247`, `1a8b76f0`, `c030c5e4`, `691ce09e`, `1359045a`,
  `a0015e0e`, `a954d7c6`, `119f6e91`, `cacaf3cd`, `4ae847ce`, `924df11a` (a wrapped line never starts with French
  punctuation), `7e9e2363`, `42981bde` ("Hold \* to unlock"), `be8c30db` (five hint short forms), `18a55b1d`
  (`{Connections|Links}`). `6f1f2382` ("Hold OK save", 70 PNGs) and `723e5d54` (the GPS sky's empty-state line) are
  separate topics: two small PRs of their own, or named as such in this one.
- **Tests:** `uiSim --ellipsis` and `--layout` at the 160 px classes, `i18nTest`. The wrap test
  (`test_wrap_keeps_punctuation_on_its_word`) runs only in `uiThemeTestPanels` (PR 7), since `ui_wrap_line` is static
  without panels. PR 6 adds a test of its own for `924df11a`: a `uiFlowTest` flow on a reference class whose wrapped
  French text has a space before ':' or '?'.
- **Gallery:** the frames whose hints or labels change at 160x120i5 and 160x128 (be8c30db changed 39 PNGs).
- **Translations:** English short forms approved; French, Spanish and Italian forms written, native review open (the
  list in gui-plan.md step 5b); Chinese short forms added so the group counts match, native review open.

### 7. UI: the panels theme

- **Scope:** the theme and the shared code only it reads, in the full layout, plus the DM-32UV as its first default:
  - `core/ui/themes/panels/` (`panels.c`, `panels_int.h`, `panels_strip.c`, `panels_bar.c`, `panels_home.c`, `panels_list.c`, `theme.mk`) and `panels_icons.h` (full layout and its 24 px icons; the compact parts go in
    PR 8), `tools/profile_icons.py`.
  - `core/ui/ui_theme.h` (`UI_BAR_*`, options, `UI_THEME_SHARED` helpers), the blocks under the capabilities in
    `ui_screens.c`, `ui_screens.h`, `ui_app.c`, `ui_menus.c`, `ui_dual.c`, `ui_svc_*.c`, `gfx.c`/`gfx.h`
    (`gfx_coverage_pixel`, `gfx_reserve_colors`, `gfx_text_title`).
  - The settings: `gui_flags` (offset 406) and `gui_theme` (407) in `core/settings/settings.h`,
    `docs/spec/settings-store.md`, `tests/host/settingsTest.c` offsets (`83ec470d`).
  - The switch: `config/features.mk` (`UI_THEME_PANELS`, `UI_THEME_DEFAULT`, the size rule), panels' entry in
    `core/config.h` (its number, registry slot and capabilities set to 1), `core/ui/themes/panels/theme.mk` (its
    directory and `PANELS_FIT`), `tests/hil/features.toml`.
  - The Theme row and the theme-dependent name-first default (the PR 5 exclusions), Day/Night, Display profile, GPS
    clock, the hint row's OK and Back flags (`SF_OK_ACTS`, `SF_BACK_ACTS`).
  - `boards/dm32/config.mk` (`CONFIG_UI_THEME_PANELS ?= $(if $(PANELS_FIT),$(CONFIG_UI_COLOR),n)`, the fit rule of
    `f702fdae`) and `board.mk` (`GFX_MIN_ROWS=320`),
    `cc296f81`; the simulator's `240x320i10x5` class in panels (`d04d9c40`).
  - Dual watch's calls heard in panels (step 8, shared behavior 6): `ui_dual_style_t.list_rows` and the shared rows
    (`dual_call_listed`) in `ui_dual.c`/`ui_screens.c`, Commercial naming the caller, the full layout's row counts and
    pane offsets: `533cf58f` (code and tests), `808fccd7` (docs), `5ee4d927` (gallery), with `aa84b75a` (the
    two-receivers width check built only with panels). The compact layout's one row and the short form go in PR 8.
  - The gallery: the `320x240iR10-panels` class, the GD-88 look as the radio draws it (`380e0e34`), and the panels
    classes' night pages drawing the Night palette (`cbae19f3`, the `daynight:` script token). Neither needs the
    bring-up branch: the class is a simulator geometry, not the GD-88 board.
  - Docs: `docs/spec/ui.md` section 9, `docs/ux/panels-theme.md`, `docs/dev/ui-themes.md`, `docs/build-config.md`,
    `docs/feature-matrix.md`, `docs/user/05`, `06`, `17`, `23-radios.md` (DM-32UV), `docs/ux/profile-samples/`.
  - Commits: steps 2, 4, 5 and 5b's panels parts (`6590540a`..`70a91cc3`, `94aad766`, `98f73a3c`, `22a46540`..`7ab0bf3f`,
    `42f3557a`, `adafdf7f`..`934d80c5`, `977b6312`, `02480f08`, `0b5fc3b6`, `58c03bb4`, `da089dda`, `ce4b3b3f`), the
    step 3 and 4 theme items (`d82a2621`, `ffeb20e0`, `1e2e2af6`, `730666cc`, `bda35898`, `7d366d1d`, `8b6f4c3f`,
    `057872a3`, `b9c401a2`, `4b4b665a`, `a8d7352b`, `bb6adc36`, `6c121484`), step 7 part A (`c9ae518b`, `ebc900ee`,
    `9ac6ddf1`, `9a0c68cd`, `15ef7932`, `addb9f73`, `3807f176`, `1a034b81`, `34bf700c`), `b87adff8`, step 4's first
    pass at the 310 x 240 layout (`233eaa3c`, `58d369e7`, `3745525a`, `8c07d58d`, `5f52e91e`, `55b2bac8`),
    `5e8fa5f1` (`uiSimZh` as a helper), `179779ac`'s `uiPrototypeTest.py` hunk, and the `docs:` commits from
    `1d514260` to `7b96f892` that no other row names.
- **Not in it:** `docs/ux/wireframes/gd88-home-profiles.html` (an earlier prototype, not the design), the uiLive
  simulator (PR 10), everything fork-only (below).
- **Cost:** the DM-32UV's default image +22,888 B (panels on against off at `88506560`, the review fixes included;
  dual watch's list is about 690 B of it); every other board 0 B of panels code.
- **Tests:** `uiThemeTestPanels`, `uiThemeTestPanelsOriginal`, `uiPrototypeTest.py` (with `uiSimZh`), the `uiSimFr` checks in `run-ui`,
  `uiThemeTest`, `settingsTest` (offsets 406, 407), `radioCoreTest` (talkgroup order default), `uiFlowTest`, the
  layout check over `240x320i10x5` and `320x240iR10-panels`. `uiPrototypeTest.py`'s right soft key cases need 4b.
  `uiFlowTest`'s four flows from `40deafc3` (keys queued as the crash question, a zone offer and Add to zone open) run
  here, with the simulator's `queued:`, `queuedopen:` and `expect:zs_imports=` this PR carries for them (row
  `40deafc3` below).
  The suite's cases that list the compact classes (dual watch rows and short hints, `uiPrototypeTest.py` at
  `59f54ac8` :616-617 and :757-758) go in PR 8, which adds those classes. `uiThemeTestPanels`' dual watch cases (rows per display,
  the 310 x 240 offsets, Commercial's caller). Stack check on the DM-32UV.
- **Gallery:** the `240x320i10x5` class (189 PNGs, the DM-32UV's look changes), the new `320x240iR10-panels` class
  (189 PNGs, the GD-88 look) and the four 310 x 240 profile samples. Attach Home, a call, dual watch with its calls
  heard, Menu, Quick, Settings, Settings > Display, a list, the keys-locked bar and a night page, before (Original, the
  `320x240` class) and after.
- **Translations:** the panels labels (`SET_VALUE_THEME_*`, `SET_LABEL_DAY_NIGHT`, `SET_LABEL_GUI_PROFILE` with
  `{Display profile|Profile}`, Quick's whole words, the month names of the GPS clock) are in every catalog; native
  review open as in PR 6.
- **Step 10:** the full layout's bar that names OK's and Back's actions, its lists and grids: `3eb06b3d` (the
  `i18n.py --check` hint-group rule and the two Chinese hints), `70f5764d` (the screens' keys as ids), `fc495a73`
  (Home's assigned key), `fae3c68f` (the bar, 12x24 lists, the grids' titles, the `KEY_*` words; its
  `check_toast_cover` goes in 7b, which brings the cover and the `rows` token it uses), `435b5fef`, `1aa3dee2`,
  `efc3676b`, `6b7e8af5`, `91eeb2d6`, `4923449d` (one font a screen, whole numbers, the 9x18 gap, shared
  trailing-word drops, the stack fix), and the full classes' PNGs of `4c24bdce`, `4c5f91a0`, `f85281b1`, `2b50e533`,
  `145de6d9`. The compact layout and the original look draw exactly as before. Cost: the owner accepted step 10's
  GD-88 default +5.3 KB (Nov 29, before the font PR 3b); the PR's figure comes from the next full CI.
- **Alternative:** if the maintainers want the DM-32UV default apart, it becomes PR 7a (`feat/dm32-panels-default`),
  and PR 7's gallery shows the full layout in `320x240iR10-panels` and the profile samples until then.

### 7b. UI: a confirmation's text is read before its choices act

Decided Nov 29: the confirmation reader and the consent guards are their own PR, after PR 7 and before the compact
layout. They change the original look on every radio, 128 x 64 mono included, and fix consent gaps in upstream's own
confirmations (the Discussion's "Upstream issues found and fixed"), so they are not part of a panels PR.

- **Scope:** the reader in every look and the guards: `fcccb3c1` (the original look reads a cut warning first; a
  replacement offer's approval is its own), `efbb13b7` (only lines and rows drawn), `7d7121bf`, `1b006126`, `7fd6188e`
  and `6825d991` (the volume bar as a cover), `1bf56108` (a two-line notice as a cover), `0efaf4a5`, `f5b7848f` and
  `25763d65` (uncovered as the key acts), `7f1ba105` (Add to zone imports only the offer whose Import opened it), and
  the shared parts of `03954118` and `7b794a1b` re-cut into those. Rows below say "7b".
- **What it builds on:** `fcccb3c1` makes the compact reader shared, so 7b carries the reader's shared parts, moved
  here from PR 8: `816f3a49`, `37f8d381` and `ecf50d78` (`SF_CONFIRM`, `SF_CONFIRM_ASK`, `UI_THEME_OPT_BODY_FIRST`'s
  definition, `ui_draw_confirm_page`, a page turned only once seen, the simulator's `rows` token and
  `expect:confirmpage`), `f2209888`, `8b05e0fc`, `07f97e68`, `f9c7a60d`, `fee50840`, `71bcef63` and `8fce3bd3` (the
  reading bound to its offer and its screen, one read a draw, the frames kept off the UI task's deepest path), and
  `uiFlowTest`'s confirmation flows (`9398f43b`, `fe7e79d9`, `014d070c`, `ed62414c`'s flows, with the simulator's
  `factoryreset=`, `zoneswap:`, `zonegone:` and `zsreads:`). PR 7 already carries `queued:`, `queuedopen:` and
  `expect:zs_imports=` (row `40deafc3`). Their panels parts stay in PR 8: `UI_THEME_OPT_BODY_FIRST` on the panels
  descriptor, the compact layout and its cases. Until PR 8 the panels theme declares no `BODY_FIRST`, so its full
  layout treats a confirmation that doesn't fit as the original look does: the first frame, then the pages after OK.
- **The DM-1701's maximal build** leaves `FONT_AA` out here (`cfa6fef1`, `26dfec49`'s DM-1701 part, `77ef7e8d`), since
  the reader is what overflows it. The PR says that build stops covering `FONT_AA` on that board.
- **Cost:** shared code, 1.1 to 1.6 KB on the boards without panels (the Discussion's Measured cost gives the steps).
- **Tests:** `uiFlowTest` (the confirmation flows on the original look's classes with their key maps, each page, the
  choices drawn and focused, the exact count and the outcome, Factory reset on 128 x 64 included; the queued choice),
  `uiFlowTestPanels` on PR 7's full-layout classes, `uiPrototypeTest.py`'s reader and cover tests
  (`test_original_look_reads_a_cut_warning_before_its_choices`, `test_covered_replacement_offer_takes_no_key`,
  `test_key_bursts_pick_only_what_was_drawn`, `test_choice_acts_only_when_uncovered`, with `babae820`, `76619b2f`,
  `25e0ca0a`, `d36ba9b9`, `aba64a7b`, `f80a4fd9`), `uiFlowTest`'s `check_capture` (`65d28f17`), `uiSvcZoneTest`
  (`48778a93`, `ed62414c`'s part). A case of these tests that runs on a compact class goes in PR 8, which adds those
  classes. Stack check on the GD-88, MD-380 and MD-9600.
- **Docs:** ui.md's confirmations and covers, the manual's confirmations (05), zone-share.md 5.2, task-flows.md's
  exception for the original look (`1dc905eb`, `45cb3a16`, `cec6a813`, `3823ba10`, `4a554f37`, `8eb27970`, and the
  shared parts of `60038f41`, `d87e36ed`, `b694e36c`, `b2704049` and `887a80c4`).
- **Gallery:** none; every first frame is as before. **Translations:** none (no new words).

### 8. UI: the panels theme's compact layout for small screens

- **Scope:** step 7 part B and the QA fixes: `6f510992`, `348aa65e`, `75020b42`, `7a675e85` (`GFX_MIN_ROWS` leaves the
  compact layout out), `f8ad4b94`, `b51b466e` (the sliding focused row), `edee0597`, `8a024c6b`, `a0b4c059`, `90faf70e`,
  `af02fcd9` (`FONT_AA_THEME_ONLY`), `b9938edf`, `44f4beb3`, `9fc4314a`, the 158 x 127 fit from `aeb73816`; the 20 px
  icon set in `panels_icons.h` (16 px of ink); the gallery classes `160x128-panels`, `160x128iL2T1-panels`, `220x176iR10-panels`; the
  compact parts of ui.md 9.6 to 9.12 and the manual. Dual watch's compact parts from step 8: one call row (the panes'
  padding to 0) and the two-receivers line's short form `{Receiving on A and B|A and B receiving}` (`bbfccbd6`,
  `817fbd5b`).
- **Board lines it needs to pass CI** (decided Nov 29, "What must land first"): the MD-UV380's `MAXIMAL_SKIP` of
  `UI_THEME_PANELS` and `FONT_AA` with their reasons (`cee9bbcd`, `26dfec49`'s MD-UV380 part; without the theme skip its
  maximal build would be about 20.7 KB over by gui-plan.md's Nov 27 estimate), and the `UI_TASK_STACK_WORDS` line of the MD-380, DB25-D and MD-UV380
  (548 words with panels, 516 without; from `aeb73816` and `7e6aa89e`). Not checked yet: whether the MD-380 and
  DB25-D maximal stack checks fail with panels on and 516 words (needs a run).
- **Cost:** the GD-88's panels cost (both layouts, 27,724 B) less the DM-32UV's (full layout, 22,888 B) is 4,836 B
  (at `88506560`). That compares two boards, so it bounds the compact layout's share rather than measuring it alone. A
  compact-only board pays about 21.0 KB for the theme.
- **Tests:** `uiPrototypeTest.py`'s compact-class cases (from PR 7's file), `uiThemeTestPanels`' compact cases (rows with and without the hint row, Home, a call, the reference Home
  body, the grids, the sliding row, the list flags of a measured list), `uiThemeTestPanelsOriginal`, the layout check
  over the three new classes.
- **Gallery:** the three new classes (about 567 PNGs and 3 contact sheets). Attach Home, a call, Menu, Quick,
  Settings, Settings > Display and a long list at 158 x 127.
- **Translations:** `{Keys locked: hold * to unlock|Locked: hold * to unlock|Hold * to unlock}` in every catalog
  (from PR 6). New: "A and B receiving", with es, it, fr and zh short forms written, native review open.

### 8b. UI: panels draws destructive choices in red and changed values in green

- **Scope:** `d211d33a`, `a00856d8` (step 10) and their PNGs in `a0ad665f` and `8ec5ad58`. Two list item flags in
  `ui_screens.h`: `UI_ITEM_NEG` on Yes, discard; Yes, delete; Yes, reset; Remove from zone; Delete zone; Start new;
  a zone offer's Reject, and `UI_ITEM_CHANGED` on a value the channel editor, the contact editor or Programming >
  Hardware changed and hasn't stored. Panels draws them bright red (Day #CC0000, Night #FF6060) and bright green
  (#007018, #60E070), on the focused row too, in both layouts; `expect:ink` in `ui_sim.c`.
- **Original look:** unchanged: the reference theme ignores the new flags and the rows keep their `UI_ITEM_WARN` and
  `UI_ITEM_TEMP`. But the flags are set, and the contact editor keeps the contact it opened with (`ct_orig`, 28 B of
  RAM), in every build with the contact editor, panels or not: guarded since `d1d61410`, now by
  `UI_THEME_CHANGED` (`f581addc`).
- **Tests:** `uiPrototypeTest.py` (each row in red or green on 310 x 240, 160 x 128 and 220 x 176, Day and Night,
  focused or not; the original look's colors unchanged). The compact cases need PR 8's classes.
- **Gallery:** the panels classes' confirmations, the channel editor's changed rows, Hardware options.
  **Translations:** none.

### 9. Per radio

| PR | Scope | Tests | Gallery |
|---|---|---|---|
| 9a MD-380 | `boards/md380/config.mk`'s default lines: panels on, original look by default (`CONFIG_UI_THEME_DEFAULT ?= 1`), `FONT_AA` with it and `FONT_AA_THEME_ONLY` (its UI stack line is in PR 8); `docs/user/23-radios.md`; part of `aeb73816` | MD-380 default and `no-UI_THEME_PANELS` builds, `make stack-check` (316 B free) | none (the class exists from PR 8) |
| 9b DB25-D PRO | `boards/db25d/config.mk`'s default lines as the MD-380's (its UI stack line is in PR 8), `7e6aa89e`; `23-radios.md` | DB25-D builds (C-SKY), stack check | none |
| 9c MD-UV380 | `boards/mduv380/config.mk`'s default lines: panels off by default, the original look as the default for a custom build that turns it on (its `MAXIMAL_SKIP` of `UI_THEME_PANELS` and `FONT_AA` and its UI stack line are in PR 8); `23-radios.md` | MD-UV380 default and maximal | none |
| 9d GD-88 | `boards/gd88/config.mk` (`CONFIG_UI_THEME_PANELS ?= $(if $(PANELS_FIT),$(CONFIG_UI_COLOR),n)`: on where the panels theme fits, `f702fdae`; the maximal build's `LTO=3p` and `BACKLIGHT_TEST` skip, `47600c62`, `17125544`), `23-radios.md`; `boards/gd88/board.c`'s right soft key as a Home key (`home_keys`, from `7fa07ae1`) and its key row, unless 4b carried them. Its look's gallery class (`320x240iR10-panels`) comes with PR 7; the plain `320x240` class stays its Original look | GD-88 default, maximal and switch-off builds, stack check | none |

Translations: none in 9a to 9c; 9d none.

### 10. Tools: the UI simulator in a browser (optional)

- **Scope:** `tests/host/uiLive.py`, `uiLive.html`, `uiLiveTest.py`, the testing.md paragraph. Rename its `gui:prototype`
  button and token to the theme's name first.
- **Tests:** `uiLiveTest.py`.

### Where the review fixes go (`ae986483`..HEAD)

The review rounds' commits (Codex at `59f54ac8`, its re-review and QA at `20a8bce1`, its final check at
`d4fd26f3`, its narrow check at `ae990310`, its verifications at `030d0135`, `4b200bca`, `128909a6` and `08ca6517`, and the Fable checks
between them) are re-cut with the PR whose code they fix. A commit that spans two PRs is split by file area as the rest of the re-cut is; its test goes with the
code it checks. The `fork-notes:` commits stay fork-only. In a row placed in 7b, a test case that runs on a compact
class goes in PR 8, which adds those classes.

| Commit | What | PR |
|---|---|---|
| `4d5238f9` (`docs/dev/translating.md` part) | The translation guide's offset stride | 2 |
| `c4860fb6` | The debug link's focus label as words, empty without a focus (`ui_draw_list`, `uiFlowTest`) | 4 |
| `44157311` | The reference cell's text from the cell's own corner (`uiThemeTest`) | 4 |
| `b07851d2`, `c14c91d4` | Find names Menu 4 Zones; Radio info shows an empty battery's 0% (`uiFlowTest`) | 5 |
| `0c18a359`, `4defc270` | The Menu numbered 1 to 9, a 3x3 grid only in panels (docs, two comments) | 5 |
| `0607a581` | Translated galleries reach every screen named by row (`uiSim`, translating.md) | 6 |
| `f702fdae`, `be271f95` | Panels only where it fits, a hand-set inset included (`Makefile` `PANELS_FIT`, `boards.py check` against the theme's own 220 x 200 and 158 x 127); the DM-32 line here, each board's line in 9a, 9b and 9d | 7 |
| `8ea54258` | A switched-off feature's icon masks left out (`panelsIconsTest`): the 24 px set here, the 20 px set in 8 | 7, 8 |
| `26e56c44` | The Theme choice saved in any build with a theme picker (`radioCoreTestThemeSelect`) | 7 |
| `3d22fcd3` | A start with no usable settings flash counts as a new radio (Talkgroup name first's default, `radioCoreTest`) | 7 |
| `50842af4`, `d66bc8bf`, `20a8bce1`, `f1e49908` | Home's call lines in the original look's words: P25/NXDN, the DMR transmit states, SENDING, DTMF, private calls, a DMR call not played (caller first, then why) and the no-codec hint once (`uiThemeTestPanels`, `uiPrototypeTest.py`) | 7 |
| `f2999150` | A private call line keeps the call type (smaller font, then the name cut); its compact case goes in 8 | 7, 8 |
| `5af663e9` | Readable typed trim and emergency instructions (`expect:contrast`) | 7 |
| `eb0ef4f4`, `53473715` | SFR and trunked Home use Home's bar on the full layout, and keep the unlock sentence during a locked call | 7 |
| `3510de27`, `4523ba9a` | One position read a second for the icon, fix mark and clock; the GPS power per tick only in panels (`posreads`, `powerreads` in `run-ui`) | 7 |
| `ad5edfa7` | Night checked after a theme switch and in the layout check | 7 |
| `da6b6b3c`, `e80ffcfc`, `0708c951`, `60a85395`, `3417e505` | Settings > Display's order meets every budget in both looks; `uiFlowTestPanels`; docs and gallery | 7 |
| `24973170` | Focus back on the Theme row after a theme switch (`uiPrototypeTest.py`) | 7 |
| `78493833`, `5321c612` | No GPS clock row on the compact layout (`ui_theme_t.shows`), and `ui_theme_shows` as a function the stack check follows | 8 |
| `43515f34`, `a57ce05f` | Compact GPS pages keep the position pair and the bars; the text cut only on the compact layout (`expect:cuts`) | 8 |
| `3f4e3340`, `a1f9b7ba`, `0f4f1c2e` | A long value keeps its label; dual watch lines cut at their end; the compact strip's font pass | 8 |
| `816f3a49`, `37f8d381`, `ecf50d78`, `9b0b35ba` | Compact confirmations show their whole text first, a page per OK once seen, the crash question included (`SF_CONFIRM`, `SF_CONFIRM_ASK`, `UI_THEME_OPT_BODY_FIRST`); `uiFlowTestPanels`' exact page counts and task-flows.md's exception. `37f8d381`'s `queued:` hunk in `ui_sim.c` goes in 7 (row `40deafc3`); its `rows` token, `expect:confirmpage` and the shared reader (`SF_CONFIRM`, `SF_CONFIRM_ASK`, the option's definition, `ui_draw_confirm_page`, the page turned once seen, `ecf50d78`) go in 7b; panels' `BODY_FIRST`, its compact page and `9b0b35ba` stay here | 7, 7b, 8 |
| `0c4461dd`, `9be40cb3`, `8b334949`, `225c481a`, `6f9e1616`, `4d5238f9` (the rest) | Docs and gallery for the above, split with their code (the zh radio table: a row per radio PR) | 7, 8, 9 |
| `a259dc8d` | The catalog order after panels' call lines: not picked, regenerated by `i18n.py --sync` in the PR (see How to re-cut) | 7 |
| `cc950cc5`, `bda1473d` | The reason short forms, re-cut as one: their net change is panels' own keys (`CALL_WHY_ENCRYPTED_SHORT`, `CALL_WHY_OTHER_TG_SHORT`, `WHY_NO_CODEC_SHORT`, es/it/fr/zh) taken on the 160 px classes, and `ui_screens.c` and the shared keys unchanged; the refused PTT line whole on the full layouts (its `panels.c` hunk), the `nocodec` PTT refusal in `ui_sim.c` and `uiPrototypeTest.py`'s portrait, refused and original-look cases go in 7; the short keys, their compact cases and `test_home_call_lines_say_what_the_original_look_says`' 160 px cases in 8 | 7, 8 |
| `25e7fa83`, `1d39cd28` | Docs: the reason forms (spec, panels guide, manual) and the caller alone where the caller and talkgroup don't fit (R3-07), split with their code; the `fork-notes/` parts stay fork-only | 7, 8 |
| `f2209888` | The compact confirmation bound to its offer's serial, checked before each key and draw, and its choices drawn before they take a key (R3-01, R3-02; `ui_menus_confirm_serial`, `zoneswap:` in `ui_sim.c`); Add to zone importing only the offer read, which is not panels code, goes in 7b with it. Its `expect:zs_imports=` line in `ui_sim.c` goes in 7 (row `40deafc3`) | 7, 7b |
| `9398f43b` | `uiFlowTestPanels`' confirmation flows check each page, the choices and the outcome, Factory reset included (`factoryreset=`, `zs_imports=`), and task-flows.md says so | 7b, 8 |
| `b34e07bb` | A private call keeps the target's name on the 160 px classes (the type whole, the target cut) | 8 |
| `3929d72d` | The Theme focus repair only after a theme change, in one pass (`UI_SET_TRACE`, `setchecks` in `run-ui`) | 7 |
| `9a6e156e` | Panels' refresh tick reuses the tick's GPS power read (`powerreads=200` in `run-ui`) | 7 |
| `fee50840` | The confirmation's measure and check in frames of their own, off `ui_push`'s (the UI task's deepest path): goes with `f2209888`; without it the GD-88 UI keeps 120 B instead of 204 B, so PR 7b's cut is stack-checked on the GD-88 and the MD-380 (316 B) before it goes up | 7b |
| `cffae110` | The simulator refuses PTT in the radio core's order (SFR, RX only, then DMR and NXDN without the codec; `pttrefuse`, `txdeny=`) | 7 |
| `22860052` | A refused PTT on the full layouts in 8x16 before both lines (`panels.c`, the portrait cases in `uiPrototypeTest.py`) | 7 |
| `c5a8a899` | The reason short forms only on drawables at most 160 px wide (`uiPrototypeTest.py` with a hand-set inset) | 8 |
| `8b05e0fc`, `07f97e68`, `f9c7a60d` | A confirmation's draw reads its offer once (`list_draw_body`, `ui_svc_zone_offer_serial`, `zonegone:`, `zsreads:`); fresh choices wait for their first frame; the reading is its screen's (`confirm_level`) and an action takes the offer drawn (`offer_read`, both looks): with `f2209888`. `07f97e68`'s `queuedopen:` in `ui_sim.c` goes in 7 (row `40deafc3`) | 7, 7b |
| `fe7e79d9` | `uiFlowTestPanels`' confirmation flows check a drawn, focused choice and Use anyway's next change | 7b |
| `60038f41` | ui.md's confirmations and zone-share.md's offer actions, with the code above | 7b |
| `8fce3bd3` | `list_draw` a function again (59 unresolved calls in the stack check): with `8b05e0fc` | 7b |
| `40deafc3` | A screen that decides takes no key before it is drawn, in every look (`top_drawn`, `SF_DRAWN_FIRST` on Add to zone; `SF_CONFIRM` defined in every build): the shared part (`ui_nav.h`, `ui_push`, `ui_pop`, the key guard, `uiFlowTest`'s four flows) goes in PR 7, the panels cases of its test with PR 8. The four flows use `queued:`, `queuedopen:` and `expect:zs_imports=`, so PR 7 carries those simulator pieces, placed before `40deafc3`: `37f8d381`'s `queued:` token, `07f97e68`'s `queuedopen:` (its comment, `open_keys_deliver` and the call in `step()`, re-cut without `8b05e0fc`'s `zs_sim.frames` line), `f2209888`'s `zs_imports` check (upstream's simulator already counts `zs_sim.imports`), and `eed6a909`'s whole-token copy, which those tokens use. Cut onto the upstream base without them, the four flows fail 16 times on four display and key map pairs (Codex round 8, R8-02) | 7, 8 |
| `71bcef63` | A confirmation's page or rows follows the theme at each draw (`confirm_on`, `CF_READ`): with `f2209888` | 7b |
| `e85f66c6`, `159677d0`, `c1b73263` | A repeater channel's refused PTT inside the screen in panels' frame (`ui_screens.c` under `CONFIG_UI_THEME_PANELS`); re-cut as one change, without the wrapped line the middle commit sized and the last removed. `c1b73263` also corrects the offer text's byte counts | 8 |
| `14e691ed` | An offer's longest text whole (192 bytes), `zoneoffer:<src>,long`: a side fix to zone sharing, its own small PR before the series, re-cut onto the base. Its test there is `666306e4`'s `uiFlowTest` flow (no panels: the longest offer on the original look's 240 x 320 and 320 x 240, where it fits above the choices; it fails with the 128-byte buffer), with the `zoneoffer:<src>,long` hunk of `ui_sim.c`. `test_longest_offer_text_is_whole` (`uiPrototypeTest.py`, five panels classes and the paged reader) is panels' regression and goes in 8 | side |
| `ed62414c` | The flows step through every choice; the offer guards' checks; `uiSvcZoneTest` (its Makefile entry and stub): the flows and `uiSvcZoneTest` (with `8b05e0fc`'s `ui_svc_zone_offer_serial`) in 7b, the compact prototype cases in 8 | 7b, 8 |
| `d87e36ed` | ui.md, zone-share.md, task-flows.md, with the code above | 7, 7b |
| `065f05b4` | Panels' short forms for the repeater and hotspot refusals on the compact line (`ui_deny_short`, two panels keys with their translations, `pttrefuse:<n>`): with `bda1473d`'s reason keys; superseded by the next row: re-cut without the two keys | 8 |
| `fa1812ba`, `7bf10936` | On the compact layout a refused PTT's reason wraps onto two lines (`panels_why_line` in both layouts, `home_deny_wrap` in the reference body; the short forms of `065f05b4` removed); `pttrefuse:<n>` and its test | 8 |
| `b2bcbaf6` | The refused PTT's wrap only on the 160 px classes (`UI_DENY_WRAP_W`): with `fa1812ba` | 8 |
| `15a9c451` | A full-layout refusal too wide for 8x16 wraps (`ui_screens.c` under `CONFIG_UI_THEME_PANELS`, tall displays); `uiSimFr` with P25 trunking for its test: with `e85f66c6` | 8 |
| `9c877485` | A wrapped reason keeps a word that ends at the line's end (`panels_why_line`): with `fa1812ba` | 8 |
| `b95a8f40` | The longest offer's last word compared whole: with `test_longest_offer_text_is_whole` | 8 |
| `014d070c` | The confirmation flows check the focus as drawn (`dlfocus`), on the choice acted on too: with `fe7e79d9` | 7b |
| `fcccb3c1` | The original look reads a cut warning before its choices take a key, and a replacement offer's approval is its own (the reader in every look, `CF_PREVIEW`): shared code, an upstream fix (Discussion, Upstream issues). It builds on the reader of `f2209888`, `8b05e0fc`, `71bcef63` and `fee50840`, so PR 7b carries their shared parts (see PR 7b), its `uiFlowTest` flows and `ui_sim.c`'s `confirmpage` in every build included | 7b |
| `efbb13b7` | A confirmation acts only on lines and rows it drew (`confirm_read`, `row_shown`, `ui_list_shown`; `focusrow`, `focusdrawn`, `shownrow<N>` in `ui_sim.c`): with `fcccb3c1`; the row check is shared and fixes the original look too | 7b |
| `666306e4` | `uiFlowTest`'s longest-offer flow: the side PR's test (row `14e691ed`) | side |
| `7d7121bf` | The confirmation measured at its draw only, not also as it opens (`confirm_enter`): no behavior change, checked by size (208 B in the DM-1701's maximal build) and the suite passing before and after; with `fcccb3c1`, after `fee50840` | 7b |
| `cfa6fef1`, `26dfec49` (the DM-1701 part) | The DM-1701's maximal build leaves `FONT_AA` out, with its reason (the original look would draw those fonts; no `FONT_AA_THEME_ONLY`): the PR whose reader overflows that build, with `fcccb3c1` and `efbb13b7` (decided Nov 29); the PR says the maximal build stops covering `FONT_AA` there | 7b |
| `26dfec49` (the MD-UV380 part) | The MD-UV380's `FONT_AA` skip with the same corrected reason, in the PR whose fit turns panels on in that maximal build (decided Nov 29) | 8 |
| `babae820` | The original look's cut-warning pages pass `expect:layout=0` (`uiPrototypeTest.py`): with `fcccb3c1` | 7b |
| `76619b2f`, `25e0ca0a` | A burst on a replacement offer stops at its sender's page; a choice drawn only under a banner takes no OK (`uiPrototypeTest.py`): with `efbb13b7`. The Fable report in `76619b2f` stays fork-only | 7b |
| `7fd6188e`, `6825d991` | The volume bar covers a confirmation like a banner (`covered()`, both looks) and `confirm_draw` out of line so the UI task's frame doesn't grow: with `efbb13b7`; stack-checked on the GD-88, MD-380 and MD-9600 | 7b |
| `d36ba9b9` | A replacement offer's choices drawn only under the volume bar (`uiPrototypeTest.py`): with `7fd6188e` | 7b |
| `1dc905eb`, `45cb3a16` | ui.md and the manual: the volume bar as a cover, the 3 s wait: with `7fd6188e` | 7b |
| `1bf56108` | A two-line toast covers a confirmation like a banner (`ui_toast_two`: `ui_screens.c`'s reference bottom row and `panels.c`'s toast mark it, `covered()` counts it): with `7fd6188e` | 7b |
| `1b006126` | No rendered focus on a confirmation's text page (`ui_draw_confirm_page` clears `ui_focus_drawn`): with `fcccb3c1` | 7b |
| `7f1ba105` | Add to zone imports only the offer whose Import opened it (`offer_chosen_at`): after `f2209888` and `f9c7a60d`, an upstream fix (Discussion, Upstream issues). Accepted, not fixed (Codex round 7, R7-03; decided Nov 29): Add to zone opened again for the same offer from Messages and backed out of sends the first list's OK back to the offer, which imports nothing; Import there opens Add to zone again (no host test). The PR says so, as zone-share.md 5.2 does | 7b |
| `32ed616f` | A build with Chinese breaks an ASCII line where one without it does (`ui_wrap_line`'s CJK path); `uiSimZh` with Italian for its test: with `9c877485`, which relies on the break. The shared function's change is an upstream fix too, and could go up alone before the series with an original-look case | 8 |
| `b870fe42` | Panels' hint row: a row with no group to drop whole across the screen, else cut at its end on every layout (`panels_bottom`); `expect:midcuts` in `ui_sim.c` | 7 |
| `a3b4239d`, `bed42388` | A full-layout hint footer wraps to two lines (`panels_hint_row`, `panels_hint_two_lines`, Home's pane above both); `expect:onepaper`. `bed42388`'s expectation is replaced by `a3b4239d`'s: re-cut as one, after `b870fe42` | 7 |
| `3f99ef47` | The full layout's least height makes room for a two-line footer (`ui_layout_regions` drops the zone line where the activity row would be left under a line; the shared function's condition is unchanged where the bottom row isn't raised) and the footer's lines from one left edge; `expect:sameleft`: with `a3b4239d` | 7 |
| `eed6a909` | The simulator fails a script token it would cut (`copy_whole`), `queued:` 127 bytes, and the burst test checks its last key is pressed: the simulator part in 7 with `queued:` and `queuedopen:` (row `40deafc3`), the burst checks with `efbb13b7` in 7b | 7, 7b |
| `80eef517` | Add to zone's first frame after a queued Down (`uiPrototypeTest.py`). It checks `40deafc3`'s first-frame guard, but its script uses the simulator's `rows` and `queued:` tokens, which arrive with `816f3a49` and `37f8d381`'s shared parts in PR 7b (cut onto the upstream base, it stops at "unknown key rows"; Codex round 7, R7-06). So the whole test goes in 7b, after that harness; in PR 7, `uiFlowTest`'s four flows test `40deafc3`, with the simulator pieces they use (row `40deafc3`) | 7b |
| `aba64a7b` | `expect:joined` and the narrow original look's Chinese ending checked whole: with `fcccb3c1` | 7b |
| `b694e36c` | task-flows.md: where a confirmation's text pages and which test runs it: with `9398f43b` | 7b |
| `03954118`, `7b794a1b` | `ui_overlay_top` marks the frame (`ui_overlay_drawn`), a one-byte focus clear, one measure in `panels_bottom`, `covered()` without the volume screen's test: re-cut into `1bf56108`, `1b006126`, `a3b4239d` and `7fd6188e` (the GD-88 maximal build's 48 B). Nearly no behavior of their own: since a banner's frame is marked too, after Back hides a waiting banner a pick key in the same burst waits one frame, the safe direction, deciding nothing (Fable round 3, note 2) | 7, 7b |
| `77ef7e8d` | The DM-1701's clean overflow (544 B) in its `FONT_AA` note: with `cfa6fef1` | 7b |
| `68aec729`, `b932e550` | `LTO=3p`, link-time optimization of the third-party code alone (the same build as `LTO=1 LTO_3P=1 LTO_EXCLUDE=$(APP_SRC)`; `Makefile`, build-config.md's LTO rows), then the flags stamp naming the `-fno-lto` sources, so a change of LTO mode rebuilds, and a rebuild for new flags removing the old call graphs (`.ci`) with the objects (Codex round 7, R7-02, R7-04). Build rules: no host test; the PR shows MD-380 full LTO then `LTO=3p` in one build directory (300 objects compiled, UI 224 B free as from clean) and GD-88 plain then `LTO=3p` (12 tasks, no duplicate rows) | 1 |
| `47600c62`, `17125544`, `88506560` (its `boards/gd88/config.mk` hunk) | The GD-88's maximal build: `MAXIMAL_VARS := LTO=3p` (776 B) and `MAXIMAL_SKIP += BACKLIGHT_TEST` (1,848 B of headroom; with the pages it still fits, about 1.7 KB free; 3,592 B free without them at `3c2543d7`, after `278bdd95`); `88506560` gives the comment's figures as measured, after `68aec729`. If the bring-up branch is in `main` earlier and PR 7 or 8 overflows that build, they move to that PR | 9d |
| `278bdd95` | `board_band_count`, `board_in_band` and `board_has_gps` out of line (`core/app/board_query.c`; the host Makefile's sources, `boards/gd88b/board.mk`, `boards/gd88/tests/host.mk`), 944 B on the DM-32's maximal build | 1b |
| `e9e4a5ad`, `3c2543d7` (its `boards/dm32/config.mk` hunk) | The DM-32's maximal build leaves out `BACKLIGHT_TEST` (with `278bdd95`: 916 B free; 944 B over with the pages). Goes in the first PR whose DM-32 maximal build overflows without it (8 at the latest; a run per PR decides) | 8 |
| `0efaf4a5`, `f5b7848f` | A choice acts only if nothing covers its screen as the key acts (`row_shown` also requires `!covered()`, both looks), and the volume bar covers until a frame without it is drawn (the volume painter marks `ui_overlay_drawn`; `capture:<ms>` in `ui_sim.c`): an upstream fix (Discussion, Upstream issues), after `efbb13b7`, `7fd6188e` and `1bf56108`. `test_choice_acts_only_when_uncovered` fails without either (at `08ca6517`, 16 subtests without `0efaf4a5`'s key-time check and 6 without `f5b7848f`'s painted-bar mark; the count grows as cases are added); stack-checked on the GD-88, MD-380 and MD-9600 | 7b |
| `25763d65` | A digit under a cover doesn't move the focus either (`list_key` returns before it sets the focus; a digit for a row not yet drawn, pressed uncovered, still focuses and shows it first; Codex round 8, R8-01): with `0efaf4a5`. `test_choice_acts_only_when_uncovered`'s digit cases under a banner and the volume bar (8 subtests fail without it, at `25763d65`) | 7b |
| `65d28f17` | The simulator's `shot:` saves the frame on the screen during `capture:`, and `sim_reset` ends a capture and the frame due (R8-03, R8-04); `uiFlowTest`'s `check_capture`, each case failing without its fix: with `f5b7848f` | 7b |
| `cec6a813`, `3823ba10` | ui.md and the manual: a two-line notice is a cover, a row acts only uncovered, and OK or a digit pressed under a cover does nothing, so the user presses it again: with `0efaf4a5` | 7b |
| `4a554f37` | ui.md and the manual: a digit under a cover leaves the focus: with `25763d65`; its Discussion part stays fork-only | 7b |
| `f80a4fd9`, `48778a93`, `8eb27970` | Add to zone imports into the zone picked (`expect:zs_into` in `ui_sim.c`, `uiPrototypeTest.py`), the service hands `zone_import_channel` that zone (`uiSvcZoneTest`, zones 0, 1 and 2), and zone-share.md on Add to zone opened twice for one offer (R7-03): with `7f1ba105`; `uiSvcZoneTest`'s part with `ed62414c`'s, also in 7b | 7b |
| `b2704049` | task-flows.md and ui.md: a full-layout confirmation pages where its text doesn't fit, with the classes measured (R7-07), and ui.md's measure at the draw only (`7d7121bf`): the full layout's paging (panels' `BODY_FIRST`) in 8, the measure at the draw with `7d7121bf` in 7b | 7b, 8 |
| `887a80c4` | ui.md and task-flows.md: the general fit rule, each measured example labeled by fixture and language (R8-05): split as `b2704049`; its Discussion part stays fork-only | 7b, 8 |

### Where step 10's commits go (`9097cd7d`..`4923449d`)

Step 10 is the owner's GD-88 device feedback (gui-plan.md step 10). Each product commit goes with the PR whose code it
changes, split by file area as the rest of the re-cut; a gallery commit's PNGs go with their code, by class (the
original look's classes in 5, `320x240iR10-panels` and `240x320i10x5` in 7, the compact classes in 8). The
`fork-notes:` commits (`a2a8e792`, `cb44f34c`, `afba6d43`, `c9d17358`, `936bd2f3`, `59b6f880`) stay fork-only.

| Commit | What | PR | Original look |
|---|---|---|---|
| `f6d52299` | Programming is Menu 9, Last caller into the call log (long OK on radios without CONTEXT), Scan & Roam, Settings > Power and Find, two values switch on OK; panels' icons and grid-page cases in 7 | 5, 7 | changes |
| `5e2492b4` | rfoundry's hardware warnings name Menu > Programming > Hardware | 5 | — |
| `a0ad665f` | Gallery for the above and for the red choices, by class | 5, 7, 8, 8b | changes (5) |
| `3a21428f`, `53b28fbd` | Fonts store shared rows once (`font_row`, `fontconv.py --reencode`, `fontRowsTest`) | 3b | unchanged |
| `3eb06b3d` | `i18n.py --check`: a translated hint keeps the English's OK and Back groups; two Chinese hints split again; the KEY role in translating.md | 7 | unchanged |
| `70f5764d`, `fc495a73` | Screens declare OK's and Back's actions as ids (`SCR_KEYS`, hint_fn keys, `UI_BAR_KEYS`); Home's assigned key does Back's job | 7 | unchanged |
| `9b2a7c3e` | A confirmation's page gets its hint and keys in a frame of its own (the reader's `confirm_draw`) | 7b | unchanged |
| `fae3c68f` | The full layout's bar (labels from the keys, `KEY_*` words, the middle, grid titles), 12x24 lists, the grids; `check_toast_cover` in 7b | 7, 7b | unchanged |
| `435b5fef`, `1aa3dee2`, `efc3676b`, `6b7e8af5`, `91eeb2d6`, `4923449d` | One font a screen, whole numbers, the 9x18 gap, trailing-word drops shared, the row scan off the list's frame (GD-88 UI stack 204 B free) | 7 | unchanged |
| `0dca74a3`, `9e9d61ad` | Short forms for nine settings labels, Message format's Automatic and Share channel to... (shared strings, every catalog) | 6 | unchanged (the original look's frames didn't change) |
| `d211d33a`, `a00856d8` | Red destructive choices, green changed values | 8b | unchanged (the flags are set in every build: see 8b) |
| `4c24bdce`, `4c5f91a0`, `f85281b1`, `2b50e533`, `8ec5ad58`, `145de6d9` | Gallery for the bar, lists, short forms and colors, by class | 7, 8, 8b | — |

### Where step 11's commits go (`f581addc`..`6f446bf7`)

Step 11 is the theme boundary cleanup (gui-plan.md step 11): shared code names no theme. Split by file area as the
rest; `41561c1e` (fork-notes) stays fork-only.

| Commit | What | PR | Original look |
|---|---|---|---|
| `f581addc` | Shared guards become capabilities named for what they keep; images byte-identical | 4 (the names, defined 0), with each block's PR (5, 7, 7b, 8, 8b) | unchanged |
| `7be8d843` | The theme registry (`UI_THEMES`), capabilities default 0, `ui_theme_t.name`, Theme choices from the registry, `theme.mk` and the fit rule, generic comments | 4 (registry), 7 (panels' entry, `theme.mk`, `.name`) | unchanged |
| `3a890844` (merge `dbede9ab`), `a3423fd6` | `panels.c` split into files by area; the host Makefile, catalogs' locations and docs follow | 7, 8 (compact parts) | — |
| `6f446bf7` | `ui_menus_init` only with `CONFIG_UI_SETTINGS` (the no-UI_SETTINGS builds) | 4 | unchanged |

## Follow-up PR after the series

- **UI: the reference theme in its own folder.** Move the reference theme's ops and palettes from `ui_screens.c` to
  `core/ui/themes/reference/`; `ui_screens.c` keeps shared code only. No behavior change: gallery pixel-identical,
  `uiThemeTest`, sizes measured on every board (helpers that lose inlining without LTO stay put). Proposed in the
  Discussion (question 12); the maintainers may prefer to make the move themselves.

## Side PRs that came up

- **`test/llvm-unused-globals`:** LLVM 23 warns about 19 test counters set and never read (`-Wunused-but-set-global`;
  local-setup.md lists them). Read each in a check or drop it. Not needed for upstream's GCC CI.
- **The pixel baseline tools** (`fork-notes/tools/snapshot.py`, `compare.py`) as `tools/`, if the maintainers want a
  no-visual-change proof beyond the gallery (Discussion question).
- **`test/ppp-fcs-sign-compare`:** `4335d54e` keeps `pppTest`'s FCS check clear of GCC's `-Wsign-compare`. Not GUI
  work; a one-line test fix on its own.

Commits in no PR: `f9019890` and `226ad2d4` are fixes from the bring-up branch's merge with `main`
(`core/hostlink/build_info.c`, the feature matrix's bring-up status) and belong to that merge, not to a GUI PR.
`dc9e29d6` (the grids' column split) was superseded by later grid code.

## Fork-only material: never in an upstream PR

- The fork section of `CLAUDE.md`, `fork-notes/`, the "Fork-only" block at the end of `tools/generic_allow.txt`,
  `docs/superpowers/`, `docs/testing/gd88-gui-ci-*.md`, and the line in `docs/testing/README.md` that links
  `gd88-gui-ci-2026-11-25.md` (from `c1588c42`; upstream it would be a broken link).
- `docs/ux/wireframes/gd88-home-profiles.html` (the earlier prototype; the step 2 renders are the visual reference).

## Open items to settle before PR 7

- The confirmation reader is PR 7b (decided Nov 29). Whether it should go onto `main` ahead of the theme series is
  question 11 in the Discussion; if so, it is re-cut without PR 7's panels parts.
- The gallery's light and high-contrast pages in a panels class repeat the Day frame, since panels ignores Colors (the
  night pages draw panels' Night since `cbae19f3`). Skip them in panels classes? (Discussion question 9.)
- The plain `320x240` class stays the GD-88's Original look; the GD-88's panels look is `320x240iR10-panels`.
- `uiPrototypeTest.py` and `uiLive` still say "profiles" and "prototype" in places (`320x240iR10` is the
  `gui_profiles` geometry): rename before upstream review.

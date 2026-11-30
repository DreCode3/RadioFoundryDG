<!-- SPDX-License-Identifier: MIT -->
<!-- Copyright (c) 2026 The RadioFoundry Authors -->
<!-- Final text for the upstream GitHub Discussions board (Ideas). Fork-only: post the text below the line, not this file.
     This copy is the canonical text (Nov 30, 2026). Facts as of feat/gd88-gui at ae090d6e (step 11, the theme cleanup,
     included). The CI row and the Measured cost table are from the full CI at a3423fd6 (fork-notes/tools/ci-par.sh; its summary and size
     reports in ../rf-work.noindex/ci-a3423fd6/), with 6f446bf7's fix for its four no-UI_SETTINGS builds. Attach the
     images listed at the end; copies with a README are in ../rf-port-out/discussion/. The PR series in detail:
     upstream-pr-plan.md (its PR numbers differ: the post's 2 is the plan's 4). -->

---

**Title:** Proposal: "RadioFoundry Display Framework" (RFDF), a UI theme framework and included theme called Panels. Both the framework and the included theme are consistent with NIST's public safety usability research for communications devices.

## Summary

I'd like feedback from the maintainers before I open pull requests. On my fork I have built, tested on the host, in CI and on my Radioddity GD-88:

1. **A shared theme framework.** Every radio keeps one shared UI stack for behavior: the menu tree, settings, keys, navigation, Find and Quick. A theme only decides how screens look. Today's look becomes the reference theme ("Original") with no visual change.
2. **A reorganized menu tree** that follows logically organized UX conventions commonly found in commercial radios: a Menu whose entries are numbered 1 to 9 in the keypad's order, and Settings in nine groups of one topic each. The order is shared.
3. **An included custom theme, "Panels"**: rounded panes, a soft key bar that names what OK and Back do on each screen, Day and Night palettes, with Commercial and Amateur Home layouts. It fits color displays from 158 x 127 up, in a full layout from 220 x 200 and a compact one below that. What a screen tells the user stays the same: dual watch, for example, lists the calls heard and names the caller in both looks.

The framework is the part I'd most like to get the maintainers' feedback on, because everything in RFDF builds on it.

## The code

The work is on my fork, [DreCode3/RadioFoundryDG](https://github.com/DreCode3/RadioFoundryDG), on the branch [`feat/gd88-gui`](https://github.com/DreCode3/RadioFoundryDG/tree/feat/gd88-gui). Every commit hash in this post refers to that branch.

- **All changes against `main`:** [compare view](https://github.com/radiofoundry/radiofoundry/compare/main...DreCode3:RadioFoundryDG:feat/gd88-gui). It also shows `feature/gd88_bringup`, because the branch is built on it (see [Dependency on `feature/gd88_bringup`](#dependency-on-feature-gd88_bringup)).
- **Where to start reading:** [`docs/dev/ui-themes.md`](https://github.com/DreCode3/RadioFoundryDG/blob/feat/gd88-gui/docs/dev/ui-themes.md) explains how a theme is built, [`core/ui/ui_theme.h`](https://github.com/DreCode3/RadioFoundryDG/blob/feat/gd88-gui/core/ui/ui_theme.h) holds the descriptor, and [`core/ui/themes/panels/`](https://github.com/DreCode3/RadioFoundryDG/tree/feat/gd88-gui/core/ui/themes/panels) holds the Panels theme. [`docs/ux/panels-theme.md`](https://github.com/DreCode3/RadioFoundryDG/blob/feat/gd88-gui/docs/ux/panels-theme.md) gives the design rationale.
- **Fork-only material:** `fork-notes/` (plans, review reports, tools) and the fork section of `CLAUDE.md` stay out of the pull requests.

## The problem

Before this work, a second theme meant `#if` branches across `core/ui`: the first version of the GD-88 profiles added about 110 of them in 12 files. Every further theme would multiply them, and every screen change would have to be made once per look. The pieces a framework needs already existed: `ui_colors_t` is a set of color tokens, `ui_layout_t` holds the fonts and regions, and Dark, Light, High contrast and Night are palettes.

## The research

RFDF and the Panels theme are consistent with NIST's public safety usability research, the "Voices of First Responders" studies (NISTIR 8245, NISTIR 8340 and NIST IR 8443). Their most common complaint about the interface was that it isn't intuitive or consistent and doesn't minimize the steps to accomplish a task.

The framework answers that with one shared behavior stack for every look, a Menu numbered in keypad order, Settings grouped by topic, and strict key press budgets for everyday tasks. The NIST guidelines "improve current technology" and "minimize technology for technology's sake" match the framework's rule that a theme changes how screens look, never what the radio does.

"One size does not fit all" matches the choice of look and Panels' separate Commercial and Amateur Home layouts; different users, different needs. NIST's caution against crowding small screens shows in how the included Panels theme decides what each screen shows: who is talking comes first, and the Home hint and the clock are left off where they don't fit. For legibility, Panels never uses a font smaller than the Original look's for the same element, uses a larger one where it fits, keeps words whole and has Day and Night palettes; NIST names lighting, contrast and glare as the first display problems to fix. "Reduce unintended consequences", with NIST's findings on accidental actions, matches the rule that a confirmation's whole warning is shown, uncovered, before any choice can act. These choices haven't yet been tested with a diverse group of users, which NIST's own method calls for; a short task test with a few operators is the next recommended step to verify optimized usability.

NIST's user interface and user experience publications: https://www.nist.gov/ctl/pscr/user-experience-publications

## The design

### What is shared and what a theme draws

| Shared by every theme (one stack) | A theme provides |
|---|---|
| The menu tree, settings, key meanings, navigation, Find, Quick's tiles and values, the text and its translations, the hints' words, the debug link's view keys | Palettes, fonts, metrics, icons, and how the status strip, titles, the bottom row, banners, list rows and grid tiles, Quick, Home and dual watch's Home are drawn |

A theme never adds, removes or reorders a menu entry, never changes what a key does, and never hides a feature. So the task flows and their press budgets hold in both looks, with one exception: a confirmation whose text doesn't fit above its choices ([task-flows.md](https://github.com/DreCode3/RadioFoundryDG/blob/feat/gd88-gui/docs/ux/task-flows.md#confirmations-whose-text-doesnt-fit-above-their-choices)). Panels shows that text on pages first, one press per page before the choices: for the listed flows on the compact layout, and on the full layout where the text doesn't fit either (on 310 x 240 and 220 x 310 a long zone offer, such as the simulator's longest in English, Spanish, French or Italian or a 17-channel English one; an ordinary English zone offer too near the full layout's smallest size, measured at 220 x 200 to 220 x 240 and at 200 high up to 300 wide; the 17-channel offer and the smallest sizes were measured by hand, not in the suite). The original look keeps its first frame and shows the same pages after one press more: for the listed flows on the narrow classes task-flows.md gives (a zone offer on every class up to 160 px wide, the codeplug question on 128 x 64 and 160 x 120, Factory reset on 128 x 64, where one press opens the text and a second reaches its choices).

`uiFlowTestPanels` checks the budgets on every color class, and for each confirmation in task-flows.md's table its pages one by one, the choices after them, the exact count and the outcome; `uiFlowTest` does the same for the original look on 128 x 64. Shared code never asks which theme is in use; it tests an option the theme declares.

Some behavior is shared even where the two themes draw it differently: during a DMR call Home shows the caller, the talkgroup and the signal; the status strip carries the same set of states; Large text and Talkgroup name first work in every layout; Menu tiles show their values; and dual watch keeps its list of calls heard and names a caller coming in. The theme only decides how much room each gets (dual watch: two calls on 310 x 240, one on 160 x 128).

### The descriptor

As built (`core/ui/ui_theme.h`), in the style of `board_t` and the driver ops tables:

```c
typedef struct ui_theme {
	const ui_colors_t *palettes;	// by palette, before ops->colors
	uint8_t palette_count;		// at least 1
	uint8_t id;			// its stored number: 1 reference, 2 Panels (never reused)
	tr_id_t name;			// builds with a theme choice: its name in Settings > Display > Theme
	uint16_t options;		// UI_THEME_OPT_*: the appearance options it honors
	const ui_theme_ops_t *ops;	// a NULL op is the reference theme's
	bool (*fits)(void);		// can it draw on this display (NULL: every display)
	bool (*shows)(uint16_t opt);	// builds with a theme choice: does this layout show the option's row (NULL: all)
} ui_theme_t;
```

The ops are `layout`, `colors`, `top` (strip and title), `bottom` (hints, soft keys, toasts), `banner`, `home`, `home_dual`, `quick`, the list ops `list_head`, `list_geom`, `cell` and `scroll`, and `animate` for marks that move. `ui_draw_list` keeps a list screen's frame and scrolling for every theme; grids and value editors are lists drawn by the cell op. A new theme lives in `core/ui/themes/<name>/` behind `CONFIG_UI_THEME_<NAME>`, as Panels does.

Shared code names no theme, not even in comments. A theme plugs in through its switch's entry in `core/config.h`: its stored number, its slot in a theme registry (`UI_THEMES`, from which the theme list, the default and the Theme setting's choices are built), and the shared capabilities it reads. Each capability is named for what it keeps: `UI_THEME_KEYS` (each screen's OK and Back actions), `UI_THEME_MENU_GRID` (Menu and Settings as icon grids), `UI_THEME_CHANGED` and `UI_THEME_EDIT_COLOR` (marks for a changed or typed value), `UI_THEME_DISPLAY_OPTS` (Display profile, Day/Night), `UI_THEME_GPS_CLOCK`, `UI_THEME_FIT` (shared screens giving way to a tighter layout), `UI_THEME_EXPORTS` and `GFX_COVERAGE` (anti-aliased drawing). Each defaults to 0. The theme's own `theme.mk` adds its folder to the build and holds its fit rule for the boards. A build without Panels has no trace of it outside that entry; removing the theme is deleting its folder and its entry. The reference theme stays in `ui_screens.c` for now ([Proposed follow-up](#proposed-follow-up-the-reference-theme-in-its-own-folder)).

### Two layers

- **Data**, which most contributors can write: a descriptor with palettes, the options it honors and a fit test, and every op NULL. It draws every screen as the reference theme does, in its own colors (the host test compares eight frames pixel for pixel). Fonts and regions take a `layout` op of a few lines.
- **Ops**, for a full, unique composition of its own: its own strip, Home, list cells or soft key bar. This also lets a radio with a new resolution get a look that fits without reworking the shared UI. Panels gives every op its own. Metrics and icons belong to the ops that draw them; Panels keeps its own tables.

### Panels' full layout: shaped by testing on the radio

I tested the branch on my GD-88 and changed these after using it (the full layout is 220 x 200 and up; the compact layout and the original look keep their bars as they were):

- **The bar names the actions.** There is no hint row. The soft key bar's left label says what OK does on that screen (Select, Change, Open, Talk, Save...) and its right label what Back does (Back, Cancel, Undo, Stop scan, Keep editing...). The middle shows the hints for the other keys ("0-9 find", "# more", "Hold OK save"), or a grid's title ("Settings 1/2"). Hint row Off hides the middle; the labels stay. Each screen declares OK's and Back's actions as ids (`SCR_KEYS(ok, back)`), and Panels owns the words (`KEY_*` translation keys), so nothing compares shown text. `tools/i18n.py --check` now rejects a translated hint that merges the OK or Back group into another.
- **The Menu stays 3x3** with Programming at 9, its tiles taking the title row's and the hint row's room ("Programming" whole on one line); on a 220 px wide screen it is two columns. Settings is 3x2 on two pages: 9 is the new **Power** group (Battery saver, Auto power off, Low battery warning, moved from Display), then Radio info and a **Find** tile (0). Both looks share this tree: the original look's lists change with it.
- **Colors that mean something.** A choice that discards, deletes or resets is bright red (Yes, delete; Remove from zone; Reject...), and a value an editor changed and hasn't saved is bright green, both kept on the focused row. The original look keeps its colors.
- **Fonts never smaller than the original look's** for the same element on that display, and larger where they fit. On the GD-88 and DM-32UV: list rows in 12x24 where every row on the screen fits it, else all in 9x18 (a screen never mixes them), grid labels and Quick's names in 9x18, Quick's values in 12x24, the bar's labels in 16x32 or 12x24. Labels that don't fit take whole-word short forms ("TG name first", "Answer checks"), never a cut word. Numbers stay whole: the label gives way, not the frequency.
- **Settings with two values switch on OK**, as on/off does, in both looks (Display profile, Day/Night, Theme, FM broadcast step); Language always opens its list.

Along the way the fonts got smaller without changing a single frame: a glyph now borrows the rows another glyph already stores (an accented letter borrows its base letter's rows). That frees about 15 KB on the GD-88 and DM-32UV builds and about 4 KB on the 160 px radios, and goes in as its own PR.

### Options, storage, fit

- **Appearance options** the theme declares (`UI_THEME_OPT_*`). Settings > Display shows the rows of the theme in use only: Original has Colors, Highlight color and Filled status bar; Panels has Display profile, Day/Night and GPS clock. Three options are behavior flags: a radio that starts in Panels starts with Talkgroup name first on, the soft key bar stays when Hint row is off, and a confirmation whose text doesn't fit above its choices shows it on pages first.
- **The theme is stored** in the last spare byte of the old `reserved11` (`gui_theme`, page 1 offset 407), 0 meaning the build's default, so older records read as before. A board can name its default (`CONFIG_UI_THEME_DEFAULT`). A stored theme the build lacks or the display doesn't fit falls back to the default, then to Original.
- **Settings > Display > Theme** appears only where at least two themes fit the display.

### The cost rule

A theme switch that is off leaves out all of the theme's code and data: every definition only a theme uses is guarded like its callers. The exception is the language tables. The catalog numbers its keys the same in every build, so each key Panels adds still takes one byte (an empty string) in every linked language's table, about 56 B in a build with English and Spanish. With the reference theme alone `ui_theme_cur()` is a constant, so every op call resolves at build time; a prototype with direct calls instead gave an image of byte-identical size. The split itself costs about 200 B against the code it replaced.

## What is built and tested

| Piece | State |
|---|---|
| Reference theme behind the descriptor | Done with no visual change: every frame identical, compared with the fork's pixel-baseline scripts. Upstream's tools show the same: `make -C tests/host ui-gallery` leaves `docs/ux/screens` unchanged |
| Menu tree, settings groups, naming | Done: a Menu numbered 1 to 9 like the keypad (Contacts, Messages, Call log, Zones, Scan & Roam, Location, Connections, Settings, Programming), a numbered list in Original and a 3x3 grid in Panels, nine Settings groups (Power the ninth) plus Radio info and Find, a page's title is the row that opens it, settings with two values switch on OK. On radios without a context key the last caller is the call log's first row, and long OK on a call opens its actions. Task flows, press budgets, information architecture, HIL tests and translations updated |
| Panels theme | Done: full layout (310 x 240 and 220 x 310), compact layout (158 x 127 to 210 x 176), 24 icons drawn from first principles by a generator script, Day and Night. Dual watch's calls heard under the panes as many as fit (2 on 310 x 240; 3 in Commercial and 2 in Amateur on 220 x 310; 2 on 210 x 176; 1 on 160 px), drawn by the shared dual watch code, and Commercial names a caller coming in |
| Gallery | Five classes in Panels, 189 PNGs each (159 screens and 30 palette and highlight pages): `320x240iR10-panels` (the GD-88 look as the radio draws it), `240x320i10x5` (220 x 310) and the compact `160x128-panels`, `160x128iL2T1-panels` (158 x 127) and `220x176iR10-panels`. Their night pages draw the Night palette |
| Text that fits | Text alternates (`{long|short}`) for narrow screens, whole-word short forms in English, Spanish, Italian, French and Chinese, never a font smaller than the original look's for the same element |
| Host tests | `uiThemeTest` (the framework with test themes), `uiThemeTestPanels` and `uiThemeTestPanelsOriginal` (Panels frames checked by structure), `uiPrototypeTest.py` (Panels at 310 x 240, and dual watch in every Panels class), the layout check (`uiSim --layout`) over every gallery class including the Panels ones, `uiFlowTest` (every task flow and press budget on four display and key map pairs on `main`, five with the bring-up branch's 320 x 240 class, and the crawler, updated for the new menu tree; it runs the reference theme, and a second build with Panels checks the press budgets of the flows through Settings > Display and of the confirmations in both looks on every color display class, each compact confirmation's pages exactly, then that every choice is drawn and focused in its turn; the bar's labels and middle on every screen of the full layout; the crash report's start-up question runs only in the look a class starts in; the original look's confirmations whose text is cut, with their first frame and pages, on its own classes, 128 x 64 included; a choice reached by queued keys) |
| CI | `tools/ci.sh` on every board at `a3423fd6` (Nov 30, run board by board in parallel by a fork-only script): 802 firmware configurations with zero warnings, and the checks step passed. Four failed to link, the `no-UI_SETTINGS` builds of the radios with Panels; `6f446bf7` fixed the guard, and those four then built clean, with no change to any other configuration. Skipped: the similarity scan (it needs the reference trees) and the `uv380_family` board (no `board.mk` yet). The fork's pixel-baseline scripts (not in upstream) compare every rendered frame against a baseline; upstream's equivalent is the gallery diff and `uiSim --layout` |
| Not done | HIL and on-air checks of the new UI beyond my own GD-88; native-speaker review of the French, Italian, Spanish and Chinese wording |

Docs on the branch: a Themes section in `docs/spec/ui.md`, `docs/dev/ui-themes.md` (how to add a theme), `docs/ux/panels-theme.md` (the design rationale), and the user manual.

## External review

Before posting, the branch was reviewed in eight read-only adversarial QA rounds told to break the fixes. Those eight QA rounds were further checked via three challenging adversarial rounds by another reviewer. The first round reported 39 issues, the seven later rounds 64 more and the challenging rounds 21, most in Panels' Home lines, the confirmations and the tests. All are fixed except those under Left open, and each code fix has a host test that fails without it. The reports are in [`fork-notes/reports/codex-review/`](https://github.com/DreCode3/RadioFoundryDG/tree/feat/gd88-gui/fork-notes/reports/codex-review) on the fork. What a maintainer should know from them is in the next section: the rounds found consent gaps in upstream's own confirmations, which RFDF fixes in both looks.

**Press budgets.** With Panels built, Settings > Display first put the theme's rows above Language and the Original look's Colors, which pushed the Language, Backlight and Colors flows past their budgets. The page now lists the look's own rows first, then Brightness and Backlight, then Language and Theme. Every flow through it meets its budget in the original look on every display class, and the Language and Backlight flows meet theirs in Panels on every color class (Panels has no Colors row, and no flow reaches its own rows). Programming at Menu 9 takes one press off the channel and timeslot flows. A confirmation whose text doesn't fit above its choices is the one exception: it adds one press per page, and in the original look one more to open the text.

Left open:

- Findings that are pre-existing in upstream `main` and not fixed here are listed as reported under "Upstream issues found and fixed" below, each for a separate PR.
- The French, Italian, Spanish and Chinese wording, the short forms and the new soft key words included, still needs a native speaker's review.
- Add to zone opened a second time for the same offer (from Messages) and left with Back: OK in the first list then goes back to the offer and imports nothing, and Import there opens Add to zone again. It errs toward importing nothing, never toward the wrong offer, and I've left it so (`docs/spec/zone-share.md` 5.2).

## Upstream issues found and fixed

The review rounds also found problems in upstream's own code, older than the GUI work. Fixed on the branch (each with a host test that fails without it). Where guards overlap (`40deafc3`, `f9c7a60d`), some single lines are individually redundant for a pick: another guard stops the same OK or digit, so removing one alone still passes the pick tests. The first-frame guard is not redundant for navigation: without it a Down queued before Add to zone's first frame moves its focus, which a test checks. The layered guards are tested together:

| Issue | Where | Fixed in |
|---|---|---|
| A confirmation whose text doesn't fit above its choices lets them act with the consequence never shown: Factory reset on a 128 x 64 screen hides "This can't be undone", and a long zone offer is cut on the narrow screens (25 of 55 language and screen runs). The original look now keeps its first frame and shows the whole text on a page before the choices take a key | `ui_app.c` (the list screen's keys), `ui_draw_list` | `fcccb3c1` |
| A replacement zone offer read under its own banner can be imported or rejected by Back and a queued 1 or 3, its choices never seen uncovered | `ui_app.c`, `ui_menus.c` (`offer_select`) | `fcccb3c1` |
| Keys queued faster than the frames pick a choice never drawn: two Downs and OK pick an unseen "Use anyway" (the next save then writes another firmware's codeplug without asking), and 3 rejects an offer whose Reject row was never on screen. Such a key now shows and focuses the row first | `ui_app.c` (`list_key`) | `efbb13b7` |
| The crash report's question takes an OK queued before its first frame and sends the report | `ui_app.c` | `40deafc3` |
| A second OK queued behind Import adds the channel to a zone whose list was never drawn (Add to zone writes the codeplug at once) | `ui_menus.c` (`offer_zone_screen`), `ui_app.c` | `40deafc3` |
| Import and Reject act on the offer waiting when the key arrives, not the one the screen showed: a newer offer can be imported unread. Add to zone likewise imports whatever offer waits, so a channel's Add to zone left under a newer channel offer's screens imports the newer channel into the older list's selection. Each list now imports only the offer whose Import opened it | `ui_menus.c` (`offer_select`, `offer_zone_select`) | `f9c7a60d`, `7f1ba105` |
| The offer's text is built in 128 bytes, so the longest offer (134 bytes in English, 143 in Spanish) loses its end ("system not set up") before it is drawn | `ui_menus.c` (`offer_body`) | `14e691ed` |
| A choice the user has already seen acts under a cover that arrives later: Up and OK reset the radio under a call alert that hides "Yes, reset" (Factory reset on 160 x 128), and 1 imports a zone offer under a message banner. A choice now acts only while nothing covers its screen as the key acts. OK or a digit pressed under the cover does nothing, a digit not even moving the focus to its row, and the user presses it again once the cover has gone. Up and Down still move the focus, and the row they reach is drawn uncovered before OK can pick it | `ui_app.c` (`row_shown`, `list_key`) | `0efaf4a5` (`f5b7848f`: the volume bar covers until a frame without it is drawn; `25763d65`: a digit under a cover leaves the focus) |
| With Chinese built in, word wrap keeps the space it breaks at as the line's last character, where a build without Chinese breaks before the space, so the same English or Italian text wraps differently in the two builds | `ui_screens.c` (`ui_wrap_line`, its CJK path) | `32ed616f` |

Reported, not fixed here (each for a separate PR):

| Issue | Where |
|---|---|
| The layout check undercounts the width of mixed Chinese and Latin text, so it can pass a clipped glyph | `tests/host/sim/ui_sim.c` |
| The call age's French word order comes out backwards ("5s il y a") wherever `sb_age` is used | `core/ui/fmt.c` |
| Word wrap counts the space after a word against the line's width, so a word that ends exactly at the line's end moves to the next line. Panels works around it where a reason would otherwise be cut. The shared function still does this, so the original look's wrapping keeps it; `32ed616f` (above) changed only where a build with Chinese breaks | `ui_screens.c` (`ui_wrap_line`) |
| The original look's dual watch lines and the "Can't transmit" headline aren't fitted to the screen, so Spanish, Italian and French run off it on 160 x 128 and 240 x 320 (Panels fits its own) | `ui_screens.c` |
| The GPS status page's satellite count runs off the original look's 160 x 128 and 160 x 120 screens in Chinese | `ui_gps.c` |
| The French Factory reset question reads only "Réinit. usine ?" on every display: it doesn't say the reset can't be undone, which the English and the other catalogs say. For the native-speaker review | `core/ui/lang/fr.po` (`RESET_ASK`) |
| Add to zone stores the picked zone by its index, as upstream's storage path takes it: when the zone list changes from the computer while the list is open (a zone deleted between the list's last draw and OK), the same index names another zone, so the channel can join the zone after the one shown (which offer is imported is fixed above; this is which zone) | `ui_svc_zone.c` |

## Radios and display sizes

The fit rule is by display class, not by radio: color, at least 158 x 127 drawable inside the insets, the full layout from 220 x 200. `config/features.mk` derives "unsupported" from each board's gallery class, so nothing is listed by hand.

| Radio | Drawable area | Panels |
|---|---|---|
| DM-32UV | 220 x 310 | Default (full layout); Original selectable |
| GD-88 | 310 x 240, or 210 x 176 with the smaller panel | Default (full, or compact on the small panel); Original selectable. Needs the bring-up branch |
| MD-380 | 158 x 127 | Selectable (compact); starts in Original |
| DB25-D PRO | 160 x 128 | Selectable (compact); starts in Original |
| MD-UV380 | 158 x 127 | Fits, but off: the default image has no room for it |
| DM-1701 | 150 x 120 | Too small: Original only |
| DM-1801 Pro, MD-9600 | 128 x 64 mono | Original only |

## Measured cost

Image sizes from the full CI at `a3423fd6` (default builds; "Panels off" is ci's `no-UI_THEME_PANELS` build):

| Radio | Default image | Panels off | Panels costs |
|---|---:|---:|---|
| DM-32UV | 800,008 | 772,320 | 27,688 B (full layout) |
| GD-88 | 796,304 | 761,768 | 34,536 B (both layouts) |
| MD-380 | 616,716 | 582,676 | 34,040 B, of which about 12.0 KB are the anti-aliased fonts Panels draws (the original look keeps the bitmap ones) |
| DB25-D PRO | 765,900 | 731,432 | 34,468 B, of which about 12.1 KB fonts |
| DM-1701 | 709,912 | not built | 0 B of Panels code |
| MD-UV380 | 711,228 | not built | 0 B of Panels code |

These include the font compression, which takes about 15 KB off the GD-88 and DM-32UV images and about 4 KB off the 160 px ones without changing a frame. Dual watch's call list in Panels added about 690 B to each Panels radio (632 B on the MD-380) and no code to the others; its short form "A and B receiving" adds about 20 B of text per language to every radio's language tables. Every radio has room left in its default image: the least is 26,052 B on the MD-UV380, then 27,368 B on the DM-1701 (at `a3423fd6`). The theme registry and the split of Panels into files cost 32 B (GD-88), 80 B (DM-32UV) and 148 B (DB25-D PRO), nothing on the MD-380 (built with LTO) and nothing on the radios without Panels.

On the radios without Panels, what the branch adds over upstream `main` is shared behavior only. Measured on the DM-1701 and MD-UV380 maximal builds (LTO, at `fa8e74cd`): about +7.6 KB, of which 2.6 KB is the bring-up branch and the rest the menu tree, settings rows, text alternates, fit helpers and translations; none of it is Panels code. Three changes then recovered space without changing a frame: language tables with an offset every 16 strings (448 B), 20-byte Settings rows (400 B), and LTO for the third-party code in those two boards' maximal builds (about 3.7 KB). Default images came out 384 to 720 B smaller than before them. That was enough for the DM-1701 (1,016 B free in its maximal build) but left the MD-UV380's 272 B short, so its maximal build also leaves `FONT_AA` out (6,080 B, `cee9bbcd`). That board has no `FONT_AA_THEME_ONLY`, so with `FONT_AA` its original look itself would draw the anti-aliased fonts. The cost is that the maximal build no longer covers `FONT_AA` on that board; the MD-380, DB25-D, DM-32UV and GD-88 builds still do.

The confirmation reader in the original look, which fixes upstream's own consent gaps (above), is shared code. From `014d070c` to `5f89c26f` (the reader and that round's consent changes) it adds 1,076 B to the DM-1701's default image, 1,408 B to the MD-9600's and 1,580 B to the DM-1801 Pro's (32 B, 40 B and 32 B of RAM as the linker reports it, of which 23 B on each are named variables), none of it Panels code, and 196 B and 112 B to the GD-88 and MD-380. The DM-1701's maximal build then overflowed, so it leaves `FONT_AA` out as the MD-UV380's does. With the font compression, the maximal builds now have 7,520 B free on the DM-1701 and 6,292 B on the MD-UV380 (at `d1d61410`). Neither board has `FONT_AA_THEME_ONLY`, so with `FONT_AA` their original look itself would draw the anti-aliased fonts; their maximal builds no longer cover that option, and the other color boards still build the font code.

## Dependency on `feature/gd88_bringup`

My branch sits on your `feature/gd88_bringup` (`c13059ce`) plus upstream `main` merges. Only the GD-88's own board change needs the bring-up branch: the framework, the menu tree and the Panels theme touch `core/ui`, the settings store and other boards, and can be cut onto `main` and go in first. I'd propose that order, with the GD-88 change after the bring-up merges.

## Proposed pull requests

Each one topic, each with its host tests, its gallery PNGs before and after, and its translations:

1. **Space first:** the three size changes above and the fonts' shared rows, one small PR each, so later PRs don't fail the 720 KB boards' maximal builds. The first also adds an `LTO=3p` mode, link-time optimization of the third-party code alone, which the GD-88's maximal build uses later. The MD-UV380's `FONT_AA` skip goes with the PR that needs it, not here: on `main` its maximal build fits with `FONT_AA`.
2. **UI: the reference look behind a theme descriptor,** with the theme registry and the shared capabilities, each off until a theme turns it on. No visual change; `uiThemeTest`.
3. **UI: a Home key can open Quick settings.** A new key function for the keys a board lists as Home keys; on a radio whose right soft key is a Home key, it opens Quick from Home and stays Back in the menus. `keyassignTest`, `radioCoreTest`.
4. **UI: the menu tree, Settings groups and names.** Changes every radio's menus, the original look's included (Programming at Menu 9, Settings > Power and Find, two-value settings switching on OK); updates the task flows, press budgets, HIL tests, information architecture and translations.
5. **UI: text that fits narrow screens.** Short forms and whole-word translations, the wrap fix.
6. **UI: the Panels theme, full layout,** with the bar that names OK's and Back's actions, dual watch's call list, the DM-32UV as its first default, and the `240x320i10x5` and `320x240iR10-panels` gallery classes; `uiThemeTestPanels`, `uiPrototypeTest.py`.
7. **UI: a confirmation's text is read before its choices act.** The reader and the consent guards from "Upstream issues found and fixed": shared code that changes the original look on every radio, with `uiFlowTest`'s confirmation flows as its test, and the DM-1701's maximal build leaving `FONT_AA` out for its room.
8. **UI: the Panels theme's compact layout.** Its own three gallery classes, and the board lines it needs to pass CI on its own: the MD-UV380's `UI_THEME_PANELS` and `FONT_AA` skips in its maximal build, and the larger UI stack on the 160 px radios. Then **UI: red destructive choices and green changed values** in Panels, both layouts (the original look keeps its colors).
9. **Per radio:** MD-380 and DB25-D selectable, MD-UV380 kept off, and the GD-88 after the bring-up. The GD-88's maximal build uses `LTO=3p` and leaves out the backlight test pages for its room.
10. Optionally, the UI simulator in a browser (`tests/host/uiLive.py`).

## Proposed follow-up: the reference theme in its own folder

The reference look is already a theme. `ui_theme_reference` and its ops table reach the shared code only through the descriptor, as Panels does. Its drawing functions still sit in `ui_screens.c`, among the shared list, toast and layout code where they were first written. I left them there on purpose, so this series moves as little of your code as it can and the reference look's pixels stay the same.

Once the series is in, I'd propose one refactoring PR with no change in behavior:

- Move the reference theme's ops (`layout`, `colors`, `top`, `bottom`, `banner`, `home`, `home_dual`, `quick` and the list ops) and its palettes to `core/ui/themes/reference/`.
- Leave only shared code in `ui_screens.c`.
- Test it with the gallery unchanged pixel for pixel, plus `uiThemeTest`.
- Measure every board's size before and after. Today the helpers the reference theme shares with the shared code stay `static` in one file, so they inline on boards built without LTO. A helper that grows a build once it is external stays where it is.

Both looks then sit side by side as peers, a third theme has two examples to start from, and the boundary between shared code and theme shows in the folder layout, not only in comments.

## Questions for the maintainers

1. Is a shared-versus-theme boundary consistent with your direction for RadioFoundry, with options declared on the descriptor rather than tests of the theme in shared code?
2. Are you comfortable with the two layers as built (data: palettes, options, fit; ops for the rest), or would you want shared metrics and icon types in the descriptor?
3. Naming: the whole look is now "Theme" (Original, Panels) and the reference palette row is "Colors". The code still calls the palettes `UI_THEME_DARK` ... and the Colors setting `UI_SET_THEME`. Rename in a follow-up?
4. Would you take the menu tree change for every radio, and before or after the framework?
5. Main first and the GD-88 after the bring-up, as above?
6. Shared code names no theme: a theme registers in its switch's entry in `core/config.h` and turns on the capabilities it reads (The descriptor). Is the switch registry the right home for that entry, or would you rather a generated list?
7. The default per radio: Panels by default on the DM-32UV (and GD-88), selectable on the MD-380 and DB25-D. Agreed?
8. On the 160 x 128 radios Panels brings the anti-aliased fonts beside the bitmap ones (about 12 KB since the font compression). Is that worth it, or should Panels draw the bitmap fonts there?
9. The gallery gains four Panels classes (189 PNGs each) and the DM-32UV class switches to Panels. Is that the review load you want? Their night pages draw the Night palette, but the light and high-contrast pages repeat the Day frame, since Panels has no such palettes: skip those pages in Panels classes?
10. On small screens the focused list row slides a long label sideways (never on Home). Acceptable under P5?
11. The confirmation reader also fixes consent gaps in the original look (Upstream issues found and fixed), and I plan it as its own PR after the Panels theme and before the compact layout. Would you rather take it as a fix onto `main` ahead of the theme series?
12. Would you take the reference theme's move to its own folder as a follow-up PR ([Proposed follow-up](#proposed-follow-up-the-reference-theme-in-its-own-folder)), or would you rather make that move yourselves, since it is your code?

## Images

Attached: Commercial and Amateur Home during a call, the Menu as Panels' 3x3 grid, Settings and Home in Night, and dual watch with its calls heard (310 x 240, the GD-88 look); Home, Quick and Settings > Display on the 220 x 310 screen; Home, a call, the Menu and dual watch on the small screens (158 x 127 and 160 x 128); Home on the 210 x 176 screen; the same Home in the Original look for comparison; and, on the GD-88, Settings > Display with the soft key bar, the channel editor with changed values in green, and the unsaved-changes question with "Yes, discard" in red.

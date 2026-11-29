<!-- SPDX-License-Identifier: MIT -->
<!-- Copyright (c) 2026 The RadioFoundry Authors -->
<!-- Final text for the upstream GitHub Discussions board (Ideas). Fork-only: post the text below the line, not this file.
     Facts as of feat/gd88-gui at bdb27553 (Nov 28, 2026). Image sizes rebuilt natively at bdb27553 (default and
     CONFIG_UI_THEME_PANELS=n, the .bin as ci.sh counts it); the e5104c5e CI size report
     (../rf-work.noindex/ci-e5104c5e/size-report.md) for the figures before step 8. Attach the images listed at the end; copies with a README are in
     ../rf-port-out/discussion/. The PR series in detail: upstream-pr-plan.md.
     The External review section, the press budget sentence under "What is shared" and the Host tests row: as of the
     review fixes on feat/gd88-gui (fix branches merged at d1e380b0, the last fixes after it, and the second round's
     fixes after 7797ede3). The Measured cost table
     is from before those fixes (the UI fixes added about 2 KB to the GD-88): refresh it from the next full CI's size
     report before posting. -->

---

**Title:** Proposal: a UI theme framework, a commercial-style menu tree, and a second look built on them

## Summary

I'd like your feedback before I open pull requests. On my fork I have built, and tested on the host and in CI:

1. **A theme framework.** Every radio keeps one shared UI stack for behavior: the menu tree, settings, keys,
   navigation, Find and Quick. A theme only decides how screens look. Today's look becomes the reference theme
   ("Original") with no visual change.
2. **A reorganized menu tree** that follows the conventions commercial radios share: a Menu whose entries are numbered
   1 to 9 in the keypad's order, and Settings in nine groups of one topic each. The order is shared; panels draws the
   Menu as a 3x3 grid and Original as a numbered list.
3. **A second theme, "panels"**: rounded panes, a two-label soft key bar, Day and Night palettes, and a Commercial and
   an Amateur Home layout. It fits color displays from 158 x 127 up, in a full layout from 220 x 200 and a compact one
   below that. What a screen tells the user stays the same: dual watch, for example, lists the calls heard and names the
   caller in both looks.

The framework is the part I'd most like to agree on, because the rest builds on it.

## The problem

Before this work, a second look meant `#if` branches across `core/ui`: the first version of the GD-88 profiles added
about 110 of them in 12 files. Every further look would multiply them, and every screen change would have to be made
once per look. The pieces a framework needs already existed: `ui_colors_t` is a set of color tokens, `ui_layout_t`
holds the fonts and regions, and Dark, Light, High contrast and Night are palettes.

## The design

### What is shared and what a theme draws

| Shared by every theme (one stack) | A theme provides |
|---|---|
| The menu tree, settings, key meanings, navigation, Find, Quick's tiles and values, the text and its translations, the hints' words, the debug link's view keys | Palettes, fonts, metrics, icons, and how the status strip, titles, the bottom row, banners, list rows and grid tiles, Quick, Home and dual watch's Home are drawn |

A theme never adds, removes or reorders a menu entry, never changes what a key does, and never hides a feature. So
the task flows and their press budgets hold in both looks, with one exception: a confirmation whose text doesn't fit
above its choices ([task-flows.md](../docs/ux/task-flows.md#confirmations-whose-text-doesnt-fit-above-their-choices)).
Panels shows that text on pages first, one press per page before the choices: for the listed flows on the compact
layout, and on the full layout where the text doesn't fit either (on 310 x 240 and 220 x 310 a long zone offer, such
as the simulator's longest in English, Spanish, French or Italian or a 17-channel English one; an ordinary English zone
offer too near the full layout's smallest size, measured at 220 x 200 to 220 x 240 and at 200 high up to 300 wide). The
original look keeps its first
frame and shows the same pages after one press more: for the listed flows on 128 x 64 and 160 x 120 (Factory reset on
128 x 64: one press opens the text, a second reaches its choices), and for the longest offer on every narrow class.
`uiFlowTestPanels` checks the budgets on every color class, and for each confirmation in task-flows.md's table its
pages one by one, the choices after them, the exact count and the outcome; `uiFlowTest` does the same for the original
look on 128 x 64. Shared code never asks which theme is in use; it tests an option the theme declares.

Some behavior is shared even where the two looks draw it differently: during a DMR call Home shows the caller, the
talkgroup and the signal; the status strip carries the same set of states; Large text and Talkgroup name first work in
every layout; Menu tiles show their values; and dual watch keeps its list of calls heard and names a caller coming in.
The theme only decides how much room each gets (dual watch: two calls on 310 x 240, one on 160 x 128).

### The descriptor

As built (`core/ui/ui_theme.h`), in the style of `board_t` and the driver ops tables:

```c
typedef struct ui_theme {
	const ui_colors_t *palettes;	// by palette, before ops->colors
	uint8_t palette_count;		// at least 1
	uint8_t id;			// UI_THEME_ID_*: 1 reference, 2 panels (stored in the settings)
	uint8_t options;		// UI_THEME_OPT_*: the appearance options it honors
	const ui_theme_ops_t *ops;	// a NULL op is the reference theme's
	bool (*fits)(void);		// can it draw on this display (NULL: every display)
} ui_theme_t;
```

The ops are `layout`, `colors`, `top` (strip and title), `bottom` (hints, soft keys, toasts), `banner`, `home`,
`home_dual`, `quick`, the list ops `list_head`, `list_geom`, `cell` and `scroll`, and `animate` for marks that move.
`ui_draw_list` keeps a list screen's frame and scrolling for every theme; grids and value editors are lists drawn by
the cell op. Each theme lives in `core/ui/themes/<name>/` behind `CONFIG_UI_THEME_<NAME>`.

### Two layers

- **Data**, which most contributors can write: a descriptor with palettes, the options it honors and a fit test, and
  every op NULL. It draws every screen as the reference theme does, in its own colors (the host test proves exactly
  that). Fonts and regions take a `layout` op of a few lines.
- **Ops**, for a composition of its own: its own strip, Home, list cells or soft key bar. This also lets a radio with
  a new resolution get a look that fits without reworking the shared UI. Panels gives every op its own.

One difference from my first sketch: there is no shared metrics or icon-set type in the descriptor. Metrics and icons
belong to the ops that draw them; panels keeps its own tables.

### Options, storage, fit

- **Appearance options** the theme declares (`UI_THEME_OPT_*`). Settings > Display shows the rows of the theme in use
  only: Original has Colors, Highlight color and Filled status bar; panels has Display profile, Day/Night and GPS
  clock. Two options are behavior flags: a radio that starts in panels starts with Talkgroup name first on, and the
  soft key bar stays when Hint row is off.
- **The theme is stored** in the last spare byte of the old `reserved11` (`gui_theme`, page 1 offset 407), 0 meaning
  the build's default, so older records read as before. A board can name its default (`CONFIG_UI_THEME_DEFAULT`). A
  stored theme the build lacks or the display doesn't fit falls back to the default, then to Original.
- **Settings > Display > Theme** appears only where at least two themes fit the display.

### The cost rule

A theme switch that is off leaves out all of the theme's code and data: every definition only a theme uses is guarded
like its callers. The exception is the language tables. The catalog numbers its keys the same in every build, so each
key panels adds still takes one byte (an empty string) in every linked language's table, about 56 B in a build with
English and Spanish. With the reference theme alone `ui_theme_cur()` is a constant, so every op call resolves at build
time; a prototype with direct calls instead gave an image of byte-identical size. The split itself costs about 200 B
against the code it replaced.

## What is built and tested

| Piece | State |
|---|---|
| Reference theme behind the descriptor | Done with no visual change: every frame identical, compared with the fork's pixel-baseline scripts. Upstream's tools show the same: `make -C tests/host ui-gallery` leaves `docs/ux/screens` unchanged |
| Menu tree, settings groups, naming | Done: a Menu numbered 1 to 9 like the keypad (Contacts, Messages, Call log, Zones, Scan, Location, Connections, Settings, 9 free), a numbered list in Original and a 3x3 grid in panels, nine Settings groups plus Radio info, a page's title is the row that opens it. Task flows, press budgets, information architecture, HIL tests and translations updated |
| Panels theme | Done: full layout (310 x 240 and 220 x 310), compact layout (158 x 127 to 210 x 176), 23 icons drawn from first principles by a generator script, Day and Night. Dual watch's calls heard under the panes as many as fit (2 on 310 x 240; 3 in Commercial and 2 in Amateur on 220 x 310; 2 on 210 x 176; 1 on 160 px), drawn by the shared dual watch code, and Commercial names a caller coming in |
| Gallery | Five classes in panels, 189 screens each: `320x240iR10-panels` (the GD-88 look as the radio draws it; before the dual watch change, each of its frames with a counterpart in my frozen reference renders, 165 of 189, was pixel-identical to it), `240x320i10x5` (220 x 310) and the compact `160x128-panels`, `160x128iL2T1-panels` (158 x 127) and `220x176iR10-panels`. Their night pages draw the Night palette |
| Text that fits | Text alternates (`{long|short}`) for narrow screens, whole-word short forms in English, Spanish, Italian, French and Chinese, never a font under 8x16 in panels |
| Host tests | `uiThemeTest` (the framework with test themes), `uiThemeTestPanels` and `uiThemeTestPanelsOriginal` (panels frames checked by structure), `uiPrototypeTest.py` (panels at 310 x 240, and dual watch in every panels class), the layout check (`uiSim --layout`) over every gallery class including the panels ones, `uiFlowTest` (every task flow and press budget on five display and key map pairs, and the crawler, updated for the new menu tree; it runs the reference theme, and a second build with panels checks the press budgets of the flows through Settings > Display and of the confirmations in both looks on every color display class, each compact confirmation's pages exactly, then that every choice is drawn and focused in its turn; the crash report's start-up question runs only in the look a class starts in; the original look's confirmations whose text is cut, with their first frame and pages, on its own classes, 128 x 64 included; a choice reached by queued keys) |
| CI | `tools/ci.sh` on every board at `e5104c5e` (Nov 27): all 802 firmware configurations built with zero warnings. The board registry check failed on a comment that named radios; `cee9bbcd` fixed it, and the checks step re-run at `43ffb323` passed. After the dual watch work, ci.sh for the four panels boards (GD-88, DM-32UV, MD-380, DB25-D) at `5ee4d927`: 360 configurations and the checks, passed. The fork's pixel-baseline scripts (not in upstream) compared 2,939 rendered frames with 0 unintended changes; upstream's equivalent is the gallery diff and `uiSim --layout` |
| Not done | HIL and on-air checks of the new UI; native-speaker review of the French, Italian, Spanish and Chinese wording |

Docs on the branch: a Themes section in `docs/spec/ui.md`, `docs/dev/ui-themes.md` (how to add a theme),
`docs/ux/panels-theme.md` (the design rationale), and the user manual.

## External review

Before posting, I had the branch at `59f54ac8` reviewed by a different AI model, read-only and independent of the work.
It reported 39 issues. Separate checks reproduced all 39, some with a lower or higher severity or a different cause.
Fixed since, by area:

- **Panels Home and screens.** Home's call lines now say what the original look says, in its words: a P25 or NXDN
  caller and talkgroup or why the call isn't played; for a DMR call the radio doesn't play, the caller and talkgroup
  first (the caller alone where both don't fit one line), then why ("Encrypted: not played", "Other TG: not played",
  "No codec: voice off"; on the 160 pixel screens panels' own short forms "Encrypted", "Other TG" and "No codec" where
  the long one doesn't fit, while the original look keeps its words; a refused PTT's reason
  wraps onto the second line where one doesn't hold it); SENDING while data goes
  out, the DMR states before and after the speech goes through, the FM DTMF digits sent, and a private call's type on
  every screen size (on the smallest, the contact's name is cut at its end to keep it). The emergency instructions and
  the typed frequency trim are readable (about 1.5:1 before). A locked SFR or trunked Home keeps the unlock
  instruction, also during a call, and then offers no PTT reply. On the compact layout, a confirmation whose text
  doesn't fit above its choices shows it on pages first: OK turns one page at a time, and the choices come only after
  the last page has been shown with nothing over it, so a consequence such as "This can't be undone" is never cut or
  skipped; the GPS pages keep the whole position and the signal bars; a long setting value keeps its label; and the
  GPS clock row is left out, since that layout never draws the clock. A translated dual watch line no longer runs off
  the screen.
- **Press budgets.** With panels built, Settings > Display put the theme's rows above Language and the Original look's
  Colors, which pushed the Language, Backlight and Colors flows past their budgets. The page now lists the look's own
  rows first, then Brightness and Backlight, then Language and Theme, and every task flow through it is within its
  budget in both looks on every color display class. A confirmation whose text doesn't fit above its choices adds
  presses, as an exception to the confirmations' budgets: one per page in panels, on either layout, and in the
  original look, where its text is cut, one to open the text plus one per page. The compact layout pages most
  confirmations, and the full layout pages one wherever its text doesn't fit above the choices. Measured examples on
  310 x 240 and 220 x 310: the simulator's longest zone offer pages in English, Spanish, French and Italian and fits in
  Chinese, and a shorter English offer (17 channels for "County repeaters" from "Regional club") pages too. Near the
  full layout's smallest size (220 x 200 to 220 x 240, or 200 high up to 300 wide), the simulator's ordinary English
  offer pages as well. A `uiFlowTest` build with panels checks both looks on the color classes, and `uiFlowTest`
  the original look on 128 x 64: each listed confirmation's pages one by one, then its choices, its exact count and its
  outcome (Factory reset included).
- **Shared code.** The debug link's focus label is the words on screen, and empty on a list without a focus. A
  theme's inherited list cell draws inside the theme's own geometry. A start without usable settings flash counts as a
  new radio. Find names Menu 4 Zones. Radio info shows an empty battery's 0%.
- **Build and size.** Panels is built only where it fits, also with a hand-set inset, so a board can't carry about
  35 KB of theme and fonts it never draws. A switched-off feature leaves its icons out (about 1.4 KB). The Theme choice
  is saved in any build with a theme picker, panels on or off. The GPS position is read once a second instead of on
  every UI tick, and the compact strip skips a font pass it didn't need.
- **Tests.** Night is checked after a theme switch and in the layout check, and the translated galleries reach every
  screen they name.
- **A second pass.** The same reviewer checked the fixes and found three only partly done (the compact confirmation
  page, the private call type on the smallest screens, a locked trunked call on the full layouts) and 14 issues the
  fixes introduced, among them focus landing on another setting after a theme switch and a GPS change that altered
  the original look's Chinese text. Those are fixed too.
- **A third, narrow check** at `d4fd26f3` found ten more: a newer zone offer could take over the compact choices
  unread, two queued OK presses could send the crash report before its choices were drawn, a long contact's name
  disappeared from a private call on the 160 pixel screens, the exact confirmation counts were checked against
  themselves, the reasons' short forms changed the original look, and smaller items. Each code fix comes with a test
  in the shipped suite that fails without it; the documentation and PR-plan fixes were checked by hand.
- **A fourth, narrow check** at `ae990310` found that a newer offer could still be imported unread by going back to
  an earlier offer screen, that a question fitting above its choices could take a queued key before its first frame,
  that a redraw could read the offer twice, a refused PTT cut on the portrait layout, short reasons on a 196 pixel
  screen, a simulator rule that disagreed with the radio, and gaps in the tests. The confirmation's state now belongs
  to the screen it was read on, an action takes the offer the screen read, fresh choices wait for their first frame
  (in the panels look at that commit; in both looks since the check below), a draw reads the offer once, and the exact-count flows check that a choice is drawn and that Use anyway
  differs from Cancel. Each code fix has a test in the shipped suite that fails without it. The pixel comparison with
  the step 8 baseline and the per-symbol size comparison are checks I run by hand beside the suite. The UI task's stack
  headroom (GD-88 204 B, MD-380 308 B) is measured with the stack check each round, not enforced: the check fails only
  below the board's configured margin.
- **An adversarial check of that round** (a second model, told to break the fixes) at `0f8df171` found the fixes sound
  and four things they left: a theme picked through Quick with a confirmation still open under it left panels' compact
  layout with a cut warning over live choices; a second OK queued behind Import added a channel to a zone whose list
  was never drawn; the original look's crash question still took a queued key; and a repeater channel's refused PTT ran
  off the 220 x 310 screen in Spanish, Italian and French. Now, in both looks, a confirmation's choices and the Add to
  zone list take a key only once they were drawn with nothing over them (that round changed no frame of the original
  look: it was about keys, not pixels); panels decides page or choices each time it draws a confirmation; and that refusal
  fits. It also found the tests weaker than claimed in five places (the exact-count flows passed with only the first
  choice drawn). Four now have a test that fails for that wrong version. The fifth, also reading the offer's serial
  when its screen opens (the read at each draw kept), behaves exactly as the shipped code: the first-frame rule stops
  any key before it could matter, so no test can tell the two apart, and it stays an equivalent change, not a fixed
  one. (Reading it only when the screen opens, not at each draw, is not equivalent: a replacement read in full could
  then be neither imported nor rejected, and the replacement tests fail for it.) An offer's longest text (143 bytes in
  Spanish) is checked to reach the screen to its last word, compared whole, in five languages on the five panels
  classes; the narrow original classes have the same check since the round below, Chinese's last word (设置) as both
  characters in order, also where it wraps over two lines.
- **A fifth check** at `030d0135` found the round's fixes mostly sound and the exact-count flows checking the
  focus kept, not the focus drawn (a reset screen that highlighted No and executed Yes passed). It also found three
  consent gaps older than this work, in upstream's own code (next section): the original look acts on a confirmation
  whose warning is cut ("This can't be undone" on a 128 x 64 Factory reset) and on a replacement offer read under its
  own banner, and keys queued faster than the frames can pick a choice never drawn or skip a page of the text. All
  three are fixed in both looks. The refused PTT's two-line reason now stays on the 160 px classes as decided (210 x
  176 keeps its one line), a P25 system's French refusal keeps its last words on 220 x 310, two reasons cut at their
  end fit two lines with a better break, and the flows check the focus as drawn, on the choice acted on too.
- **The docs and this post.** "3x3 Menu" now says what is shared (the numbered order) and what panels draws (the grid);
  the switch-off cost names the language-table bytes; the proposed PR series gives the key function that lets a Home
  key open Quick settings its own PR, before the menu tree that uses it; and the Chinese settings page, the compact
  call history count, the layout check's description, the translation guide's offset stride and the Large text
  description are corrected.

Left open:

- Findings that are pre-existing in upstream `main` and not fixed here are listed as reported under "Upstream issues
  found and fixed" below, each for a separate PR.
- The French, Italian, Spanish and Chinese wording, the short forms included, still needs a native speaker's review.

## Upstream issues found and fixed

The review rounds also found problems in upstream's own code, older than the GUI work. Fixed on the branch (each with
a host test that fails without it). Where guards overlap (`40deafc3`, `f9c7a60d`), some single lines are individually
redundant for a pick: another guard stops the same OK or digit, so removing one alone still passes the pick tests.
The first-frame guard is not redundant for navigation: without it a Down queued before Add to zone's first frame
moves its focus, which a test checks. The layered guards are tested together:

| Issue | Where | Fixed in |
|---|---|---|
| A confirmation whose text doesn't fit above its choices lets them act with the consequence never shown: Factory reset on a 128 x 64 screen hides "This can't be undone", and a long zone offer is cut on the narrow screens (25 of 55 language and screen runs). The original look now keeps its first frame and shows the whole text on a page before the choices take a key | `ui_app.c` (the list screen's keys), `ui_draw_list` | `fcccb3c1` |
| A replacement zone offer read under its own banner can be imported or rejected by Back and a queued 1 or 3, its choices never seen uncovered | `ui_app.c`, `ui_menus.c` (`offer_select`) | `fcccb3c1` |
| Keys queued faster than the frames pick a choice never drawn: two Downs and OK pick an unseen "Use anyway" (the next save then writes another firmware's codeplug without asking), and 3 rejects an offer whose Reject row was never on screen. Such a key now shows and focuses the row first | `ui_app.c` (`list_key`) | `efbb13b7` |
| The crash report's question takes an OK queued before its first frame and sends the report | `ui_app.c` | `40deafc3` |
| A second OK queued behind Import adds the channel to a zone whose list was never drawn (Add to zone writes the codeplug at once) | `ui_menus.c` (`offer_zone_screen`), `ui_app.c` | `40deafc3` |
| Import and Reject act on the offer waiting when the key arrives, not the one the screen showed: a newer offer can be imported unread. Add to zone likewise imports whatever offer waits, so a channel's Add to zone left under a newer channel offer's screens imports the newer channel into the older list's selection. Each list now imports only the offer whose Import opened it | `ui_menus.c` (`offer_select`, `offer_zone_select`) | `f9c7a60d`, `7f1ba105` |
| The offer's text is built in 128 bytes, so the longest offer (134 bytes in English, 143 in Spanish) loses its end ("system not set up") before it is drawn | `ui_menus.c` (`offer_body`) | `14e691ed` |
| A choice the user has already seen acts under a cover that arrives later: Up and OK reset the radio under a call alert that hides "Yes, reset" (Factory reset on 160 x 128), and 1 imports a zone offer under a message banner. A choice now acts only while nothing covers its screen as the key acts; a key pressed under the cover does nothing, a digit not even moving the focus to its row, and the user presses it again once the cover has gone | `ui_app.c` (`row_shown`, `list_key`) | `0efaf4a5` (`f5b7848f`: the volume bar covers until a frame without it is drawn; `25763d65`: a digit under a cover leaves the focus) |
| With Chinese built in, word wrap keeps the space it breaks at as the line's last character, where a build without Chinese breaks before the space, so the same English or Italian text wraps differently in the two builds | `ui_screens.c` (`ui_wrap_line`, its CJK path) | `32ed616f` |

Reported, not fixed here (each for a separate PR):

| Issue | Where |
|---|---|
| The layout check undercounts the width of mixed Chinese and Latin text, so it can pass a clipped glyph (L-06) | `tests/host/sim/ui_sim.c` |
| The call age's French word order comes out backwards ("5s il y a") wherever `sb_age` is used (L-10) | `core/ui/fmt.c` |
| Word wrap counts the space after a word against the line's width, so a word that ends exactly at the line's end moves to the next line. Panels works around it where a reason would otherwise be cut. The shared function still does this, so the original look's wrapping keeps it; `32ed616f` (above) changed only where a build with Chinese breaks | `ui_screens.c` (`ui_wrap_line`) |
| The original look's dual watch lines and the "Can't transmit" headline aren't fitted to the screen, so Spanish, Italian and French run off it on 160 x 128 and 240 x 320 (L-02, N-03; panels fits its own) | `ui_screens.c` |
| The GPS status page's satellite count runs off the original look's 160 x 128 and 160 x 120 screens in Chinese (L-05) | `ui_gps.c` |
| The French Factory reset question reads only "Réinit. usine ?" on every display: it doesn't say the reset can't be undone, which the English and the other catalogs say. For the native-speaker review | `core/ui/lang/fr.po` (`RESET_ASK`) |
| Add to zone stores the picked zone by its index, as upstream's storage path takes it: when the zone list changes from the computer while the list is open (a zone deleted between the list's last draw and OK), the same index names another zone, so the channel can join the zone after the one shown (which offer is imported is fixed above; this is which zone) | `ui_svc_zone.c` |

## Radios and display sizes

The fit rule is by display class, not by radio: color, at least 158 x 127 drawable inside the insets, the full layout
from 220 x 200. `config/features.mk` derives "unsupported" from each board's gallery class, so nothing is listed by
hand.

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

Image sizes at `bdb27553`, rebuilt natively (default builds; "panels off" is `CONFIG_UI_THEME_PANELS=n`, as ci's
`no-UI_THEME_PANELS` build):

| Radio | Default image | Panels off | Panels costs |
|---|---:|---:|---|
| DM-32UV | 805,312 | 785,716 | 19,596 B (full layout) |
| GD-88 | 799,332 | 775,208 | 24,124 B (both layouts) |
| MD-380 | 619,380 | 583,908 | 35,472 B, of which about 17.3 KB are the anti-aliased fonts panels draws (the original look keeps the bitmap ones) |
| DB25-D PRO | 769,188 | 733,612 | 35,576 B, of which about 17.4 KB fonts |
| DM-1701 | 711,016 | not built | 0 B of panels code |
| MD-UV380 | 712,356 | not built | 0 B of panels code |

Dual watch's call list in panels added about 690 B to each panels radio (632 B on the MD-380) and no code to the
others; its short form "A and B receiving" adds about 20 B of text per language to every radio's language tables. Every radio has room left in its default image: the least is 23,648 B on the MD-UV380, then about 25 KB
on the DM-1701 (at `761de68d`).

On the radios without panels, what the branch adds over upstream `main` is shared behavior only. Measured on the
DM-1701 and MD-UV380 maximal builds (LTO, at `fa8e74cd`): about +7.6 KB, of which 2.6 KB is the bring-up branch and the
rest the menu tree, settings rows, text alternates, fit helpers and translations; none of it is panels code. Three
changes then recovered space without changing a frame: language tables with an offset every 16 strings (448 B),
20-byte Settings rows (400 B), and LTO for the third-party code in those two boards' maximal builds (about 3.7 KB).
Default images came out 384 to 720 B smaller than before them. That was enough for the DM-1701 (1,016 B free in its
maximal build) but left the MD-UV380's 272 B short, so its maximal build also leaves `FONT_AA` out (6,080 B): 5,816 B
free at `e5104c5e`, 4,288 B at `761de68d`, after the dual watch work and the reader below. That board has no
`FONT_AA_THEME_ONLY`, so with `FONT_AA` its original look itself would draw the anti-aliased fonts. The cost is that
the maximal build no longer covers `FONT_AA` on that board; the MD-380, DB25-D, DM-32UV and GD-88 builds still do.

The confirmation reader in the original look, which fixes upstream's own consent gaps (above), is shared code. From
`014d070c` to `5f89c26f` (the reader and that round's consent changes) it adds 1,076 B to the DM-1701's default image,
1,408 B to the MD-9600's and 1,580 B to the DM-1801 Pro's (32 B, 40 B and 32 B of RAM as the linker reports it, of
which 23 B on each are named variables), none of it panels code, and 196 B and
112 B to the GD-88 and MD-380. (From `030d0135` those two boards' 404 B and 304 B also hold 208 B and 192 B of panels'
refused-PTT changes, `030d0135` to `014d070c`, which add nothing to the other three.) From `030d0135` to `4b200bca`
the three boards without panels grew 1,172 B, 1,296 B and 1,624 B. The DM-1701's maximal build then overflowed by
544 B (a clean build at `7d7121bf`; 588 B with the version stamp of a build with uncommitted files), so it leaves
`FONT_AA` out as the MD-UV380's does: 5,552 B free, and 4,288 B on the MD-UV380 (at `761de68d`). Neither board has `FONT_AA_THEME_ONLY`, so with `FONT_AA` their original look itself would draw the
anti-aliased fonts; their maximal builds no longer cover that option, and the other color boards still build the font
code.

## Dependency on `feature/gd88_bringup`

My branch sits on your `feature/gd88_bringup` (`c13059ce`) plus upstream `main` merges (5 commits behind `main` today).
Only the GD-88's own board change needs the bring-up branch: the framework, the menu tree and the panels theme touch
`core/ui`, the settings store and other boards, and can be cut onto `main` and go in first. I'd propose that order,
with the GD-88 change after the bring-up merges.

## Proposed pull requests

Each one topic, each with its host tests, its gallery PNGs before and after, and its translations:

1. **Space first:** the three size changes above, one small PR each, so later PRs don't fail the 720 KB boards'
   maximal builds. The MD-UV380's `FONT_AA` skip goes with the PR that needs it, not here: on `main` its maximal build
   fits with `FONT_AA`.
2. **UI: the reference look behind a theme descriptor.** No visual change; `uiThemeTest`.
3. **UI: a Home key can open Quick settings.** A new key function for the keys a board lists as Home keys; on a radio
   whose right soft key is a Home key, it opens Quick from Home and stays Back in the menus. `keyassignTest`,
   `radioCoreTest`.
4. **UI: the menu tree, Settings groups and names.** Changes every radio's menus; updates the task flows, press
   budgets, HIL tests, information architecture and translations.
5. **UI: text that fits narrow screens.** Short forms and whole-word translations, the wrap fix.
6. **UI: the panels theme, full layout,** with dual watch's call list, the DM-32UV as its first default, and the
   `240x320i10x5` and `320x240iR10-panels` gallery classes; `uiThemeTestPanels`, `uiPrototypeTest.py`.
7. **UI: the panels theme's compact layout.** Its own three gallery classes.
8. **Per radio:** MD-380 and DB25-D selectable, MD-UV380 kept off, and the GD-88 after the bring-up.
9. Optionally, the UI simulator in a browser (`tests/host/uiLive.py`).

## Questions for the maintainers

1. Is the shared-versus-theme boundary the one you have in mind, with options declared on the descriptor rather than
   tests of the theme in shared code?
2. Are you comfortable with the two layers as built (data: palettes, options, fit; ops for the rest), or would you
   want shared metrics and icon types in the descriptor?
3. Naming: the whole look is now "Theme" (Original, Panels) and the reference palette row is "Colors". The code still
   calls the palettes `UI_THEME_DARK` ... and the Colors setting `UI_SET_THEME`. Rename in a follow-up?
4. Would you take the menu tree change for every radio, and before or after the framework?
5. Main first and the GD-88 after the bring-up, as above?
6. The few shared fields only panels reads (`ui_list_t.kind`, the hint row's OK and Back flags, menu icon ids) are
   guarded by `CONFIG_UI_THEME_PANELS`. Widen them to "any second theme" now, or when a third theme comes?
7. The default per radio: panels by default on the DM-32UV (and GD-88), selectable on the MD-380 and DB25-D. Agreed?
8. On the 160 x 128 radios panels brings the anti-aliased fonts beside the bitmap ones (about 17 KB). Is that worth it,
   or should panels draw the bitmap fonts there?
9. The gallery gains four panels classes (189 screens each) and the DM-32UV class switches to panels. Is that the
   review load you want? Their night pages draw the Night palette, but the light and high-contrast pages repeat the Day
   frame, since panels has no such palettes: skip those pages in panels classes?
10. On small screens the focused list row slides a long label sideways (never on Home). Acceptable under P5?
11. The confirmation reader now also fixes consent gaps in the original look (Upstream issues found and fixed). Would
    you take it as a fix PR onto `main` ahead of the theme series, or with the compact layout as planned?

## Images

Attached: Commercial and Amateur Home during a call, the Menu as panels' 3x3 grid, Settings and Home in Night, and dual watch with
its calls heard (310 x 240, the GD-88 look); Home, Quick and Settings > Display on the 220 x 310 screen; Home, a call,
the Menu and dual watch on the small screens (158 x 127 and 160 x 128); Home on the 210 x 176 screen; and the same Home
in the Original look for comparison.

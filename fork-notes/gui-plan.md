<!-- SPDX-License-Identifier: MIT -->
<!-- Copyright (c) 2026 The RadioFoundry Authors -->

# GUI plan and decisions (fork-only)

Decisions made with the user for the GD-88 GUI work. Upstream docs (`docs/ux/`, `docs/spec/ui.md`) are updated
as each piece is built; this file is the working record until then.

## Goal

A shared theme framework: one stack for behavior, themes for presentation, so a developer can add a new look
without touching menus or behavior. The maintainer has wanted this; the proposal goes to the upstream Discussions
board first (posted Nov 30, 2026; the forum thread is the only copy).

| Shared by every theme | A theme provides (presentation only) |
|---|---|
| Menu tree, settings, keys, navigation, Find, Quick, translations | Palettes (day and night), fonts, metrics, icon set, how lists, grids, pickers, the soft key bar, the status strip and Home are drawn (toggle tiles dropped Nov 27, step 9) |

Themes never change the menu structure or behavior. The current look becomes the reference theme ("Original
RadioFoundry"); the user's look is the second theme, with Commercial and Amateur as its two Home layouts. No feature
or menu item is hidden by theme or layout.

### Behavior every theme shares (decided)

The two looks differed in these places; each is now shared behavior, and a theme only decides how it looks:

1. During a DMR call Home shows the caller (name or ID), the destination talkgroup and the signal.
2. The status strip shows the same set of states in every theme: TX/RX, signal, battery, lock, scan, monitor, unread
   messages, GPS (including searching), USB network, privacy. Icon or word is the theme's choice.
3. Large text works in every layout.
4. "Talkgroup name first" (key and setting) works in every theme.
5. Menu tiles show their values (unread count, current zone), as a badge or a second line. Not the scan's state: the
   status strip shows it (decided Nov 29, step 10).
6. Dual watch keeps its call history and the caller's contact name.
7. Each theme declares its own appearance options; Settings > Display shows the active theme's rows (the reference
   theme: Colors, Highlight color, Filled status bar; ours: Day/Night). Appearance options are not features.

Themes are layered (decided): data (palettes, fonts, metrics, icons) that most users can write, and an ops table
for elements whose composition differs (Home, status strip, list cell, soft key bar) for advanced contributors. The
ops table also lets a new radio with a new resolution or new features get a fitting look without reworking the
shared UI.

Technical choices: per-cell list drawing ops; icons as a data table drawn by one shared blitter; the reference code
stays in `ui_screens.c` until upstream agrees on the shape; the theme id goes in the spare settings byte with 0 = the
build's default. Work goes ahead without waiting for the maintainers' reply to the discussion.

## Menu tree (shared by all radios, commercial conventions first)

Main Menu, numbered 1 to 9 in the keypad's order; panels draws it as a 3x3 grid, the original look as a numbered list
(reworded Nov 28, step 9):

| # | Item | Contents |
|---|---|---|
| 1 | Contacts | Talkgroups, People, Listen lists, Manual dial |
| 2 | Messages | Inbox, New, Quick text, Sent, Drafts, Zone offers |
| 3 | Call log | Missed, Incoming, Outgoing, last heard |
| 4 | Zones | Zone picker, the zone's channels |
| 5 | Scan & Roam | Scan on/off, scan lists, Roaming (renamed Nov 29, step 10) |
| 6 | Location | GPS status, APRS, Satellite, Location settings last |
| 7 | Connections | Hotspot, USB network, SFR (with its settings), Data services, PC and network settings |
| 8 | Settings | Below |
| 9 | Programming | Channels (edit, new), zone editing, VFO, Diagnostics, Crash log, Freq trim, RX past bands, Hardware, Factory reset (last): moved from Settings Nov 29, step 10. On radios without a context key, Last caller moves into Call log |

Settings (Settings > group > item, never deeper):

| # | Group | Contents |
|---|---|---|
| 1 | Display | The active theme's rows (reference: Colors, Highlight color, Filled status bar; panels: Display profile (Commercial / Amateur), Day/Night, GPS clock), Brightness, Backlight, Language and Theme (builds with more than one theme that fits), Large text, Hint row, Talkgroup name first, Language (builds with no Theme row) (the order decided Nov 28, step 9; the battery rows moved to Power Nov 29, step 10) |
| 2 | Tones & alerts | Tone volume, Key tones, Voice prompts, Vibrate; sub-pages Alert tones (the on/off tones) and Signaling tones |
| 3 | Audio | Mic gain, Mic AGC, Mic noise reduction |
| 4 | Call settings | Reply window, TX timeout, Show talker alias, DMR monitor at start, Answer radio checks, Answer call alerts, Message format, Accept zone shares |
| 5 | Receive & VFO | Default squelch, VFO step, FM broadcast step, Dual watch talk back, Dual watch delay |
| 6 | Privacy | Encryption: key type, key |
| 7 | Security & keypad lock | Auto lock, PTT when locked, Knob when locked (later: a PIN) |
| 8 | Buttons | Long press time, Key repeat, Up/Down on Home, programmable keys |
| 9 | Power | Battery saver, Auto power off, Low battery warning (Nov 29, step 10); its icon is the status strip's full battery |
| - | Radio info | Read-only: battery, DMR ID and name, versions, GPS, codeplug. No digit; reached by Up/Down |

0 stays Find inside Settings, and Settings' second page shows Find as a tile after Radio info (Nov 29, step 10). Channels leaves the main Menu (Programming has it). Tools is gone (Connections,
Scan, Location and Programming take its items).

## Naming

Call log, Keypad lock, Radio info, Tones & alerts, Call settings, Talkgroup / Contact (not "Talk to"),
Connections. Sentence case everywhere; a screen's title is the text of the row that opens it. Full words, except
common abbreviations (VFO, SFR, DMR, GPS, APRS, TG, CTCSS, DCS).

Decided Nov 26 (user):

- "Talk to" goes everywhere, action rows included ("Talk to TG 91" in Find and caller actions becomes "Use TG 91", "Use Joe").
- "DMR monitor at start" and Quick tile 8 "TG / Contact" are accepted for room; the picker title stays
  "Talkgroup / Contact".
- The theme choice is a Settings > Display row, named **Theme**, after Language (moved there Nov 28, step 9), shown
  only on builds with more than one theme that fits the display. The reference theme's palette row, named Theme until now, becomes **Colors**.
- "Talkgroup name first" works the same in both themes; a radio that starts in the panels theme starts with it on,
  so panels shows the name first by default ("USA · TG 3100"). A radio that starts in the reference theme (its
  display doesn't fit panels) starts with it off, as before. Decided by the theme the radio starts in, not by panels
  being compiled in.
- The Theme row's choices are named "Original" and "Panels".
- Messages' "Zone offers" row shows the offered zone's name, as the Tools row did (menu entries show their values).

## Behavior of settings rows

- On/off: OK flips it, the row shows the new state.
- Two values: OK switches to the other one in place, as on/off does, in both looks (Nov 29, step 10). Language
  always opens its list, also in a build with two languages.
- Several values: a pick list with a check mark on the current value.
- Numbers: a value editor with left and right markers, in the theme's accent color. Amber only for warnings.

## Layout (the second theme, judged on the GD-88)

Decided Nov 26, after step 3's first attempt dropped them:

- **Rounded panes on every screen are the look.** The status strip is a rounded pane, the same on every screen;
  list rows and grid tiles are rounded tinted panes; the soft key bar is a rounded pane; Home keeps its mode bar and
  main pane. The visual reference is the step 2 panels renders (`70a91cc3`, the `profile/` part of the pixel
  baseline). `docs/ux/wireframes/gd88-home-profiles.html` is an earlier prototype, not the reference for the look.
- **The GPS clock stays**, in the status strip on every screen (while GPS time is valid and the GPS clock setting is
  on).
- **No text smaller than 8x16.** A label that doesn't fit gets a shorter word (CLAUDE.md: pick a shorter word, don't
  drop words), never a smaller font.
- **Hints for the other keys** (#, 0-9, PTT, hold OK) go in the hint row when Settings > Display > Hint row is on;
  the soft key bar keeps exactly two labels. The theme picks them from what the hint declares, never by comparing
  shown text (translations).

Decided Nov 26, after step 4's second attempt:

- **Home's strip has no mode word**; Home's mode bar shows the mode (as in step 2). Every other screen keeps the mode
  word in the strip. This is the one exception to "the status strip is the same on every screen".
- **Hint row off hides only the hint line.** The panels soft key bar with its two labels stays on every screen.
- **The hint row shows only what the bar can't**: other keys ("0-9 find", "# more", "PTT talk", "Hold OK save") and
  meanings that differ from the usual ones ("Back undo", "Back stop scan", "OK save  Back cancel" in the value
  editor). A plain "OK open" or "OK choose" is not repeated there.
- **Commercial Home stays as built**: the channel name only, the talk target only when it differs (the rule below).
- **The GPS clock in a crowded strip** (refines "The GPS clock stays" above): the strip can't hold every state plus
  the clock, so the clock ranks right after battery, TX/NO TX, signal, mode, lock, privacy, scan, monitor and unread,
  ahead of GPS, IP, power, receive-only, VOX, dual watch and roaming. On Home, when the strip can't hold it, the clock
  moves into the mode bar (as in step 2). On other screens it can drop in the worst crowd.
- **Keys locked:** Home's soft key bar shows the unlock sentence in large text (as in step 2), not two labels.
- **The Zones tile in the 3x3 Menu shows no zone name**; Home already shows the zone. Messages ("1 new") and Scan
  ("On") keep their values.
- **Home's right soft key stays Back by default** in both layouts (Settings > Right soft key can make it Quick).
- **Quick tile 8 reads "TG/Contact"** in panels (no spaces around the slash; "TG / Contact" is 96 px and a tile
  holds about 88 px at 8x16). **VFO Quick tile 5 keeps "TX freq"**; the hint row says "0-9 TX frequency".
- Forced by the 8x16 rule, accepted: the clock in Home's mode bar is one 8x16 line (step 2: two 6x12 lines).
- The hint row's "only what the bar can't" applies a key at a time: it hides OK's plain open or choose and Back's
  usual job (a plain "Back cancel" on a confirmation included). An OK or Back that does more ("OK send", "OK add",
  "OK in/out", "OK go", "OK use", "OK edit/save", "Back keep editing") keeps its hint, marked by separate OK and Back
  flags on the screen, never by comparing text. So the discard prompt shows "Back keep editing" and not "OK choose",
  and Programming > Channels shows "# go" and not "OK details".
- Text entry, emergency and the hotspot screen keep their hint line with Hint row off (they need their instructions).
- Italian Settings title "Opzioni" (fits the Menu tile) is kept until an Italian speaker reviews it.
- French hints longer than a 160 px row (160 x 128, 160 x 120) go to the port step: their English keys have no short
  forms, so short French forms mean new English alternates too.

- Grids: one fixed column split for the whole list, not per page.
- One row height everywhere; lists show 5 rows on 310 x 240.
- ~~Lists of only on/off rows with short labels: 2-column toggle tiles with a state chip.~~ Dropped Nov 27: plain rows.
- Focus: filled highlight with a drawn accent bar, no "|" character.
- Scroll position: an "n/N" badge in the title.
- Soft key bar: exactly two labels, one per soft key.
- Quick settings in the theme's style, full words.
- The status strip is the same on every screen.
- One 24 px icon family in the theme ink, accent on focus; color only where it means something (TX red, RX green,
  warnings amber).
- Home: the CPS channel name is the main line, zone above it. Commercial shows the talk target only when it
  differs from the channel's own (temporary target, reply window, a call). Amateur always shows it with the details
  row. Home's soft keys: Menu | Back (the right one is Settings > Right soft key).
- A GD-88 starts in the Commercial layout (`gui_flags` 0).

## Process (decided)

Each step is QA-clean before the next starts. An implementer subagent does the work; an independent adversarial
reviewer (QA) reviews it without the implementer's conclusions; findings go back to the implementer and the loop
repeats until QA approves. Work is pushed as it is committed, but a step counts as done, and the next step starts, only
after QA approval. A disagreement between the implementer, QA or
Claude goes to the user, with both positions, and the user decides.

Testing is sized to the risk, not exhaustive (the user wants safe, not past diminishing returns):

| When | Checks |
|---|---|
| Each commit (~5 min) | uiSim builds with zero warnings; pixel comparison against the baseline; `uiThemeTest`, `uiPrototypeTest`; one GD-88 build with zero warnings |
| End of a step | Whole host suite; GD-88, DM-1701, MD-9600 and the relevant switch-off builds; stack check GD-88 and DM-1701; sizes. Other boards only when shared code outside `core/ui` changed |
| QA, once a step (~30 min target) | Read the diff; experiments where the risk is; old-versus-new frames on the baseline set, targeted scripts and one random walk; about a dozen mutations aimed at new code; switch combinations only for switches the step touched |
| QA re-review | The fix and the lines it touched, not a full re-run |
| Milestones only | Full `tools/ci.sh` matrix: at the GD-88 freeze and before an upstream pull request |

Only defects and real latent risks block approval. Test gaps and nits are logged and carried into the next step.

Decided Nov 26, after step 4 took a review and four re-reviews (the user: ensure correctness, but no time or
resources spent on diminishing returns):

- **One QA review per step, and at most one re-review**, limited to the fixes and the lines they touched. Anything QA
  finds outside them is logged, not blocking.
- **A small fix after approval gets one check of that fix only**: it fixes the defect, its test fails without it, and
  nothing nearby broke (reference renders 0 differ, builds clean). Claude may run that check itself.
- **What doesn't block:** wording in languages that aren't a board's default (logged for native speakers), test gaps
  for behavior the renders show working, and nits.
- **Per-commit checks stay as in the table above.** The layout pass in four languages and four variants runs once, at
  the end of a step, not on every commit.

## Order of work

1. Discussion post (draft ready).
2. Framework: extract the reference theme's drawing behind a theme descriptor with no visual change (gallery
   identical), then move the profile look onto it as the second theme.
   - Step 1 (descriptor, list frame, banner box, stack-check-safe dispatch, `uiThemeTest`): QA-approved at
     `2e46cb85`. Cost against `dc9e29d6`: GD-88 +436 B, DM-1701 +112 B, MD-9600 -100 B flash; RAM unchanged.
   - Step 2 starts with two `uiThemeTest` cases QA listed (not blocking step 1): a theme with `top` NULL measures
     through the reference strip (`theme_top`'s fallback passes `draw`), and a list's strip shows the view's state
     while receiving (`reference_list_head` passes `v->state`). Then QA's step-2 notes: the palette in use across
     `ui_theme_use`, and the profile palettes bypassing the theme's palettes and `colors` op.
   - The first firmware build with a second theme is checked with `STACK_CHECK_ARGS=-v` for unresolved theme calls.
   - Decided for step 2: the second theme is named **panels** (`core/ui/themes/panels/`, `CONFIG_UI_THEME_PANELS`).
     The theme id is stored in its **own spare settings byte** (the remaining `reserved11` byte, offset 407; 0 = the
     build's default theme), with `gui_flags` left as it is.
   - Decided for step 2 (Nov 25): the behavior differences that stay until step 4 are **declared theme options**,
     never a test of the theme in shared code. The Display settings rows a theme shows and the talkgroup-name-first
     key are options on the descriptor; "hub tiles show no values, hub titled Menu" moves into the panels list ops.
   - Items 1-4 (rename, move to `core/ui/themes/panels/`, descriptor and pick, `gui_theme` at offset 407) are in
     `6590540a`..`83ec470d`. Theme numbers: 0 the build's default, 1 reference, 2 panels; a stored theme that is
     missing or doesn't fit falls back to the default, then the reference theme.
   - Step 2 (the panels theme: items 1-7, every op moved, appearance options, `UI_THEME_PANELS` only where the
     drawable area is color, >= 310 px wide and 240 px high): QA-approved at `70a91cc3`
     ([review](reports/theme-step2-review.md)). Cost against `3f7ca184`: GD-88 +1912 B flash, +8 B RAM; the switch
     off costs nothing; UI stack unchanged (GD-88 1664 deepest, 204 free).
   - Step 3 starts with what step 2's QA logged (not blocking): a few panels frames or checksums in
     `uiThemeTestPanels`, so the host suite holds the drawing-order rule without the external pixel baseline (finding
     1); restore or pass down `dual_style` instead of a file-static pointer left set (3); a warning at the `UI_THEME_*`
     enum that those palette numbers are the reference theme's only (4). For the menu step (now step 3): no Settings row sets the theme
     yet, so a radio with theme 1 stored can't get back to panels (5).
3. Menu tree, settings row behavior, naming (moved ahead of the layout on Nov 26, so the layout is judged on the
   real labels and the 3x3 keypad grid). First: fix the UI simulator's division by zero on an empty zone
   (`tests/host/sim/ui_sim.c` near the zone stub's `zone_size`; found by QA in step 1, pre-existing, test code only),
   with a test that reproduces it, since this step exercises zone and channel editing. (shared; updates task flows,
   press budgets, IA and translations).
   - QA-approved at `e94841a2` (`7f1299eb`..`e94841a2`; reviews: [step 3](reports/theme-step3-review.md),
     [re-review](reports/theme-step3-rereview.md), [re-review 2](reports/theme-step3-rereview2.md)). Cost against
     `46dad875`: GD-88 about +2.9 KB flash, +64 B RAM; UI stack unchanged (GD-88 1664 deepest, 204 free; DM-1701
     1640, 88 free). The user's decisions are in Naming (Nov 26).
   - Not built, since none exists as a function today: Contacts' Talkgroups / People / Listen lists / Manual dial
     split, Messages' Inbox / New / Quick text / Sent / Drafts pages, the call log's Missed / Incoming / Outgoing
     filters, Scan's scan lists. The VFO stays in Zones as well as in Programming; Volume (radios without a knob) is in
     Tones & alerts.
   - Left for the port step: French labels the 160 x 120 display cuts in the middle ("Sécurité et…rrouillage",
     "Moniteu… départ", "Format…essage", "Tonalités de…gnalisation"); the Chinese user manual pages under
     `docs/i18n/zh/user/` still describe the old menus.
   - For the layout step: the panels grid has no room for Zones' value (the zone's name) beside the label, so it is
     left out there; Messages and Scan show a short form.
4. Layout fixes in the second theme, to the Layout section above.
   - Starts with what step 3's last re-review logged (not blocking): a radio installed over another firmware's
     settings area (`SETTINGS_FOREIGN`, claimed later) never gets the name-first default; on a panels radio the boot now
     saves defaults when the load reports `SETTINGS_DEFAULTS`, which a one-off failed read of the newest slot also
     reports, so a real record could be superseded (keep the bit in RAM until something else saves, or set it only
     when no slot holds a record); and a test that an `UPGRADED` load keeps a stored 0 (number first).
   - Also for this step: the panels value editor's bar shows "Back cancel" (two labels only); the 3x3 Menu grid; room
     for Zones' value in the grid; "Security & keypad lock" shortened in the Settings grid and drawn smaller as a title.
   - A first attempt is on the branch (`596fdd3e`..`55b2bac8`, not QA-approved). Keep: `compare.py`/`cc.sh
     --except`, the step 2 carry-overs (`uiThemeTestPanels` structural checks, `dual_style` restored, the
     `UI_THEME_*` warning), 5 rows of one height, the accent bar, the n/N badge, the channel name as Home's main line.
     Rework: the panes it removed, the GPS clock it moved off the strip, the 6x12 fallbacks, the dropped hints.
   - Defects QA found in it before the review was stopped (evidence in `../rf-qa3-out/`): Quick's TX frequency
     entry no longer shows the typed digits; the soft key bar filters hints by English words, so French shows
     "PTT Parler OK #+"; a banner cuts off the second line of dual watch Home; a busy status strip overlaps its
     icons; Quick in Chinese is unreadable at 6x12.
   - Second attempt on the branch (`d82a2621`..`3cdbc1ba`, not QA-approved): step 3's risks first (the name-first default kept
     in RAM with `ui_svc_setting_default`, new on a foreign area too, an `UPGRADED` test), then the Layout rules on
     the step 2 look. Open questions for the user are in the implementer's report: the mode word in both the strip
     and Home's mode bar; Hint row off still hiding the bar; the Quick and menu labels a third of the screen can't
     hold in 8x16 ("Digital monitor", "TG / Contact", some translations).
   - QA review of the second attempt: [reports/theme-step4-review.md](reports/theme-step4-review.md), not
     approved (the GPS clock dropped from a strip with room, and ranked below VOX, IP and power). The user's answers
     to the open questions are in the Layout section ("Decided Nov 26, after step 4's second attempt").
   - For the port step's translation pass: the older clipped Spanish and Italian hints, now in the panels hint row
     (es "Mant OK guardar", "Atrás fin resp"; it "Tutte impost.", "Tieni OK", "fine risp.", "ferma scan."), and the
     French hints longer than a 160 px row (above).
   - **QA-approved at `7ab0bf3f`**, after the review and four re-reviews in `reports/` (theme-step4-review.md,
     theme-step4-rereview.md to -rereview4.md). Cost against `e0c529a5`: GD-88 +2448 B flash, RAM unchanged; UI stack
     unchanged (GD-88 1664 deepest / 204 free, DM-1701 1640 / 88). Not run: `tools/ci.sh`, `reuse lint`, HIL, on air.
   - Logged for later, not blocking:
     - Port step: `CONFIG_UI_THEME_PANELS=n` costs +316 B flash on the GD-88 (shared code and catalogs), against "a
       switch off costs nothing"; French and Italian cuts on 160 px displays (the reference toast's "…n enregistré");
       the MD-9600 Hardware hint (`HW_HINT`) and the In zones title (`ZONE_TITLE_IN_ZONES`) are untranslated `TRX`.
     - A text fix of its own (it changes 70 reference gallery screens): English "hold OK save" becomes "Hold OK save".
     - Shared wrap: `ui_wrap_line` can start a line with French ":" or "?" (it breaks at the space before them).
     - Native speakers to review: French (the hint rewrites, "Tenir OK"), Italian "Opzioni".
   - After approval, the user found the battery's cap 1 px above the strip's pane (every frame; plain on Home's
     gutter and at night). Fixed in `42f3557a`: marks centered on the pane, the battery at 1.25x (22 px), and a
     uiPrototypeTest check that no strip mark reaches the pane's outer two rows. Checked in one pass, scoped to the fix.
5. Icons and palettes. Also: the VOX and dual watch A/B marks, large on step 2's Home and about 10 px bitmaps since
   step 4; the Settings gear's dark outline at night; Chinese hint row and bar labels touching the bar's edge.
   - Design pass (mock-ups in `../rf-step5-out/`, not committed): inventory, contrast, conflicts with the layout.
   - Decided Nov 26 (user), for the panels theme:
     - **One icon family:** a 24 px canvas (20 px live, 2 px strokes) in the theme ink, the accent on focus, and no
       decorative tints.
     - **Pictures:**
       - Scan: the zigzag with an arrowhead that the strip already draws (`docs/spec/ui.md`), also on the Menu tile.
       - Audio: headphones (a speaker would look too much like the strip's monitor mark). Zones: a folder. Receive & VFO: a tuning dial (a knob with a pointer), not an antenna
         with arcs.
       - Call settings: a handset. Connections: two opposite arrows. Radio info: an "i" in a circle.
       - The rest as in the proposal: contacts, messages, call log clock, location pin, settings gear, display,
         tones bell, privacy key, padlock, buttons keypad, programming sliders.
       - All of them are drawn from first principles (clean room), never copied from another firmware's artwork.
     - **3x3 Menu tiles** are 2 px apart vertically and 39 px high.
     - **The privacy key** is drawn in the theme ink, with a red slash when a call can't be decrypted (no longer green
       while privacy is on).
     - **The soft key bar** is 32 px with a 2 px gap above it, in every language. A bar with Chinese text puts both
       labels at the Chinese text height.
     - **Defaults taken from the proposal, no objection:**
       - Strip words (VOX, RX, TX, IP, the mode) are in 12x24 where the whole strip fits, else in 8x16.
       - The Settings tile icon sits left of the text.
       - Palette fixes: Day strip ink is the palette's fg, not black; Day amber is RGB(122,86,0); the key's grays
         come from the palette.
     - The drawings approved as in `../rf-step5-out/icons_revised.png` (the tuning dial with its ticks outside, as
       drawn). The strip's scan animation is a small gap moving along the stroke, then the arrowhead lit (it stays
       visible with the new Day ink, where the old lighter highlight fades).
     - Built in `934d80c5`, then checked by the user: the scan gap's last step covers the arrowhead (it blinks out
       for one 100 ms step), kept as built. Accepted as side effects: 12x24 strip words 1 px higher (clear of Home's
       mode bar), Home's channel pane 2 px taller (the bar is 2 px shorter), and Home's strip now has room for the
       clock in the states that used to push it into the mode bar.
   - **QA-approved at `934d80c5`** in one review ([reports/theme-step5-review.md](reports/theme-step5-review.md)), no
     blocking findings. Cost against `d51930b7`: GD-88 -1832 B flash, RAM and UI stack unchanged; panels=n 0 B. Not
     run: `tools/ci.sh`, `reuse lint`, HIL, on air.
   - Logged, not blocking: no test reaches the clock's move into Home's mode bar any more (a crowd with
     `rxonly:on pttdown` does); the 12x24 placement fix (`934d80c5`) has no test of its own; the Chinese locked sentence is left-aligned on the bar (older than step 5);
     `panels.c:383`'s comment is stale. Flash sizes on this toolchain change with the build path's length: compare
     sizes from paths of equal length.
     - Logged by the design pass for the build: two roaming animation frames reach the strip pane's outer rows.
5b. Cleanup before the freeze (the user, Nov 26): fix the low-priority issues logged in steps 4 and 5 and fill their
   test gaps, one round and one check. The key under the red slash drawn dim is accepted as built.
   - Done at `5e8fa5f1` (`db0ae971..5e8fa5f1`), checked once. All eleven items and the test gaps are done: panels-only
     list code guarded, the shared wrap never starts a line with ": ; ? !", HW_HINT and the In zones title
     translated, "Hold OK save" (70 gallery PNGs), French, Italian and Spanish short forms and whole words, the
     unlock sentence centered in every language, the bell and scan-speck fixes, the pppTest warning, the zh manual's
     menus, and seven new tests. The panels cell's one-column icon branch was dead and is removed (-84 B).
   - panels=n on the GD-88 is +736 B against `e0c529a5` (same path length). None of it is panels-only code: the
     shared GPS empty-state fix (194 B), translation text (508 B: English short forms, Spanish fixes), the wrap fix
     (26 B). The rule "a switch off costs nothing" holds for the panels code itself.
   - Visible on another display class: 240 x 320 Find now shows "OK open  # more" (was "PTT talk  OK open").
   - Left for the port step: French hints the English also cuts on 160 px (HINT_TYPE_OK_EDIT_SAVE_BACK,
     LOCK_HINT_HOLD_BACK, QUICK_HINT_ALL_SETTINGS, the satellite hints).
   - For native speakers: the French, Spanish, Italian and Chinese wording listed in the round's report, and the
     whole zh manual update. It rewrote some passages; 8 pages have a different heading count from the English
     (04, 06, 07, 10, 13, 15, 19, 23); zh.po's `SET_LABEL_PRIVACY_KEY` and `_KEY_TYPE` may read as a button. Also to
     check: whether `docs/user/18-satellite.md` names the site's Tools menu correctly.
6. Freeze on the GD-88 (the user, Nov 27): frozen at `226ad2d4`.
   - Upstream `main` merged at `66574269` (12 commits, #914 to #1167) with no change to any frame: `cc.sh` against
     `dcf9580a` compared 2203 frames, the 940 profile renders included, 0 differ. Upstream's dual watch digit entry
     (#1154) and volume bar (#1096) show only in states the snapshots don't reach.
   - Two merge fixes: NET_WEBCTL in the version reply's features (`f9019890`) and the feature matrix's bring-up block
     regenerated (`226ad2d4`).
   - Full `tools/ci.sh`: host (Linux image, 187 suites), registry, bench, python, licenses, and firmware for dm1701,
     md380, md9600, mduv380 (Mac) and the whole gd88 matrix (C-SKY image) passed, except two maximal builds that
     already overflowed before the merge: DM-1701 1828 B over, MD-UV380 3140 B over (upstream adds about 170 B).
     Not run: the other C-SKY boards' matrices (db25d, dm1801pro, dm32, gd88b, rt10), `reuse lint`, the
     pytest/numpy checks, the similarity scan, `SANITIZE=1`, HIL, on air.
   - GD-88 default build: flash 791,508 B (88.24%), RAM 205,792 B (95.02%), UI stack free 204 B, 0 warnings.
7. Port to other display classes. The GD-88's frames stay as frozen: compare against a baseline rendered from
   `226ad2d4`. It starts with the CI blockers (the two maximal overflows, the gallery, panels=n's shared bytes) and
   step 5b's leftovers: the French 160 px hints, the native-speaker list, the zh manual's heading counts.
   - Design pass (Nov 27): sheets, facts and options in `../rf-port-out/` (`proposal.md`, `sheets/`). The panels
     theme costs about 17 KB of flash in all (GD-88, on against off: +17,432 B; code 10.4 KB, icons 2.2 KB), about
     23.6 KB with `FONT_AA` on an Arm radio that leaves it off.
   - Decided Nov 27 (user), which radios:
     - **DM-32 (240 x 320, 220 x 310 drawable):** panels, and the default theme. Lists show 7 rows.
     - **MD-380 and DB25-D (160 x 128):** panels selectable in Settings > Display; the reference theme stays the
       default. `FONT_AA` on for the GD-88's glyphs (+6-7 KB).
     - **MD-UV380 (160 x 128):** the same panel, but its default image keeps about 2.4 KB with panels, and its
       maximal build would be about 20.7 KB over. Panels is off in its default image and in `MAXIMAL_SKIP` (the
       rule: off for flash, never `BOARD_UNSUPPORTED`, since the hardware can draw it).
     - **DM-1701 (150 x 120 drawable)** and **128 x 64 mono (MD-9600, DM-1801 Pro):** the reference theme only.
       The fit rule becomes a color drawable area at least 160 x 128 (lists need 3 rows); mono has no color for the
       panes.
   - Decided Nov 27 (user), DM-32: every GD-88 vertical metric kept. Forced by 220 px, accepted: the Connections
     Menu tile reads **"Links"** (a `{Connections|Links}` alternate; titles keep "Connections"); a tile's value (Scan
     "Off") on a third line; Quick tiles use their existing short names; the keys-locked sentence and Amateur's
     details row in 8x16 where 9x18 doesn't fit.
   - Decided Nov 27 (user), after part A's build: on a screen narrower than the GD-88, panels lists use 8x16
     (rows stay 26 px), since their 9x18 labels were cut in the middle; a label still cut goes to the user. Home's
     bar shows only "Menu" on the DM-32 (its Back key isn't a Home soft key; "* Quick" stays in the hint row). The
     focused Menu tile's label starts clear of the accent bar.
   - Decided Nov 27 (user), the last DM-32 cuts: "Display profile" has the short form "Profile" (a `{Display
     profile|Profile}` alternate; the GD-88 and titles keep the long one). A dual watch pane's line that 12x24 cuts
     falls back to 8x16 (a name still too long keeps the shared middle cut). Quick tile 5 shows only the typed digits
     of a TX frequency ("146.1"); the hint row keeps "TX 146.1____".
   - Decided Nov 27 (user), 160 x 128:
     - Strip 18 px with its marks at 0.8x and words in 8x16; margins 6 px; rows and the soft key bar 18 px; every
       list, title, bar and hint in 8x16. The hint row drops its last groups when it runs out of room.
     - Icons: a second, drawn 16 px mask set from `tools/profile_icons.py` (about 1.2 KB), the same pictures.
     - Menu and Quick keep the 3x3 keypad grid: Menu tiles show the icon and digit, Quick tiles the value; the
       title row names the focused tile (and its value).
     - Home: the mode word goes back in the strip on this class only (no mode bar; the GD-88 keeps its exception).
       The call lines take room only during a call, over the target and details rows, so Commercial and Amateur
       both fit whole.
     - A hidden or empty hint row gives its height back on this class only: 4 list rows instead of 3. The GD-88
       keeps the rule as frozen.
     - The GPS clock is off on this class (it never fits the strip, and Home has no mode bar here).
     - Keys locked: a new short form, **"Hold * to unlock"** (128 px, a `{long|short}` alternate, translated).
   - Decided Nov 27 (user), part C: the two maximal overflows (after the merge `a7ae3db2`: DM-1701 2,984 B,
     MD-UV380 4,244 B over; the branch adds 7.1 KB there, about 5 KB shared UI and the rest from the bring-up branch)
     wait: "get the code complete and we'll optimize for storage later". Until then ci.sh's maximal step fails on
     those two boards only. The five English hint short forms in `../rf-port-out/partC/hint-short-forms.md` are
     approved ("0-9 type  OK edit/save", "Hold Back to unlock", "0 Settings  Hold OK save", "OK track  Hold OK arm",
     "OK track  # TLE  Back"), with the French, Spanish and Italian proposed beside them (native review logged).
   - Decided Nov 27 (user), after the hint short forms (`be8c30db`): the GD-88's one changed frame is kept. The
     reference theme's satellite list at 320 x 240 now reads "OK track  # TLE  Back" (it dropped "# TLE" before);
     every panels GD-88 frame is unchanged. zh got short forms too (the alternate count must match): native review.
   - QA review of step 7 at `6acb11a3` ([report](reports/theme-step7-review.md)): not approved. Blocking: B1, the
     compact trunked / SFR Home overlaps (it goes through the reference Home); B2, English cuts in the middle and
     overflow at the MD-380's real 158 x 127, which no sim class covered.
   - QA fixes `edee0597..9fc4314a` (B1, B2, the fit rule from 220 x 200, the 210 x 176 class, the two decisions
     below, `ui_list_bar`, four tests; the compact trunked call keeps WAITING / ADMITTED). **Step 7 QA-approved at
     `9fc4314a`** on the one re-review ([report](reports/theme-step7-rereview.md)). Logged: at 158 x 127 the
     shared last-heard line cuts a name in the middle after a call ("Q1AB…Joe"); the MD-380's 548-word UI stack
     override may be more than panels needs (324 B free), for the storage pass.
   - **Milestone CI at `799fca27`** (`fork-notes/tools/ci-par.sh`, every board natively, 802 configurations, 51 min):
     all passed except the two deferred maximal overflows (DM-1701 3,552 B, MD-UV380 4,812 B over). Host, python
     (now with the HIL collection, the APRS self-test) and `reuse lint` pass. Step 7 is done apart from that deferred
     storage work.
   - Decided Nov 27 (user), after QA: on a narrow screen the Settings page's tiles put the icon above the label, as
     the Menu tiles do, so the label gets the tile's width on up to two lines (no new words; the GD-88 keeps its
     layout). On the MD-380 and DB25-D the original look keeps its bitmap fonts; only panels draws the `FONT_AA`
     glyphs.
   - Decided Nov 27 (user), after part B's build (`d04d9c40..e48913c5`):
     - **The focused row scrolls:** on this class a text cut at the end in the focused list row slides sideways to
       show it whole; other rows stay cut at the end. The GD-88 and DM-32 don't change.
     - **MD-380 and MD-UV380 fit at 158 x 127** (their insets): the fit rule takes that size. Lists show 3 rows there
       even with the hint row hidden. MD-380 selectable (reference default); MD-UV380 off by default and in
       `MAXIMAL_SKIP`. The MD-380's UI stack grows as needed (84 B free with panels forced on).
     - **A GD-88 with the 220 x 176 panel starts in the compact panels layout**, like the rest of the GD-88 (about
       4.4 KB on every GD-88 build).
     - **Home on this class shows no hint line**, so both layouts always fit whole ("* Quick" isn't shown there).
     - Kept as built: Settings' first level uses the Menu rule (icon and digit tiles, the title names the focused
       group); idle "needs attention" lines take Home room only when shown, like call lines; a long Quick value is
       cut in its tile and shown whole in the title row ("Tone  T100.0").
   - Part A (Nov 27, `c9ae518b`..`cc296f81`, not yet QA'd): the fit rule (color, 160 x 128, 240 px high until part B),
     DM-32 panels by default, Links, the third-line value, the 8x16 fallbacks, the title's room for "n/N" beside a
     body. GD-88 frames and profile renders 0 differ. Open for the user: the DM-32 panels gallery and `--layout` (61
     middle cuts: list labels and three Quick values), so the gallery still shows the reference theme on that class.
   - Part B (Nov 27, `7e9e2363`..HEAD, not yet QA'd): the 160 x 128 fit rule, the compact layout under 200 px high
     (strip 18, rows and bar 18, 8x16, the 16 px icon set, icon tiles, no mode bar, call lines only in a call, the hint
     row's room back, no GPS clock), "Hold * to unlock", the 160x128-panels and 220x176-panels gallery sets, DB25-D
     panels selectable with FONT_AA. Follow-up (`f8ad4b94`..`b51b466e`): no hint line on the compact Home, the 158 x 127
     fit (MD-380 selectable with a 548-word UI stack; MD-UV380 off and in `MAXIMAL_SKIP`), the sliding focused row.
   - Part C (Nov 27, `a7ae3db2`, not yet QA'd): upstream `main` merged (#957..#1185). The DB25-D's #769 sits on the
     shared superhet layer (`at1141_level0`), the GD-88 links `plugptt`. 0 frames differ against `d3c0eb7a` (2571), nor
     the GD-88's against the freeze (840). Open for the user: the maximal overflows (DM-1701 2,984 B, MD-UV380
     4,244 B over; the branch costs +7,092 B against upstream `main` there, about 5 KB of it shared UI spread over
     the menu tree, settings rows, text alternates and fit helpers, the rest `feature/gd88_bringup`'s debug link),
     with no shrink found that keeps every frame; and the English short forms for the 160 px hints
     (`../rf-port-out/partC/hint-short-forms.md`). Still logged: the native-speaker list and the zh manual's 8 pages
     with a different heading count (step 5b). Also for the native-speaker list: the zh `17-settings.md` Theme default,
     Day/Night and Large text rows no longer match the English after the Nov 27 docs pass (only its anchor was updated).
     After the external review (`fix/codex-docs`): the Theme default is corrected and zh `06-home-screen.md` has a Panels
     section (its heading count now matches), both written without a native speaker. Also for the list: French call ages
     read "4s il y a", since `sb_age` appends `PART_AGO` after the duration and French needs "il y a" first (L-10). It
     is pre-existing upstream (`7c79187f`), so it gets a separate upstream fix: an age pattern with a placeholder for
     the duration, with English and French formatter tests.
   - QA fixes (Nov 27, `edee0597`..`44f4beb3`, for the re-review): B1, B2 (new class `160x128iL2T1-panels`), the
     220 px full-layout edge, `220x176iR10-panels`, the narrow Settings tiles, the 160x128 original look's bitmap
     fonts, `ui_list_bar`, the mutation tests. GD-88 and profile frames 0 differ; DM-32 only `settings.png`.
   - **The two maximal overflows fixed** (Nov 27, `487576a5..cee9bbcd`; measurement in
     `../rf-port-out/storage/measure.md`): `LTO_3P=1` in both boards' `MAXIMAL_VARS` (3,720 / 3,692 B), language tables
     with an offset every 16 strings (448 B), Settings row descriptors at 20 bytes (400 B), and FONT_AA in the
     MD-UV380's `MAXIMAL_SKIP` (6,080 B; its default image draws no anti-aliased font, and with `FONT_AA` its original
     look would draw them: it has no `FONT_AA_THEME_ONLY`). Maximal now 1,016 B free on the
     DM-1701 and 5,816 B on the MD-UV380; default images 384 to 720 B smaller (gd88b and rt10 the same). Full CI
     (`ci-par.sh`, every board, at the tree of `cee9bbcd` but for one comment, then the registry step again after that comment's fix) passed; 2755 frames, 0
     differ.

8. Upstream preparation (Nov 27). The docs for the framework and panels are written (`1d514260`..), with the
   Discussion post (`fork-notes/discussion-ui-themes.md`) and the PR plan (`fork-notes/upstream-pr-plan.md`).
   - Decided Nov 27 (user), on what the docs pass found the plan and code disagree on:
     - **Dual watch's call history is built into panels** (shared behavior 6): a design pass with mocks for each
       display size first, for approval, then the build and one check.
     - **Toggle tiles are dropped** from the plan: on/off lists stay plain rows (the alert tone labels don't fit 2-column
       tiles even at 310 px).
     - **The gallery gets a 320x240 panels class, and its night pages draw the night palette** (they repeated the day
       frame), so the PRs can attach before/after screenshots of the GD-88 look. Done: `320x240iR10-panels` (the
       profile geometry's panel, Home keys and GPS; the 165 of its 189 frames with a frozen profile render equal it),
       and the night page also sets Day/Night (`daynight:` token). The sim's reset now ticks once at 0 first, so
       ui_app_tick's GPS check (a function static) no longer leaks from the previous gallery screen.

   - Decided Nov 28 (user), dual watch call history in panels (design pass: `../rf-port-out/dualwatch/`, option A, the list
     below the two panes, as the reference theme does):
     - **310 x 240:** 2 rows of 8x16 when idle (the state line plus 1 call while receiving). The panes move up for it
       (pane padding 2 to 0 px, the gap between panes 6 to 2 px: pane A 2 px, pane B 10 px): an accepted change to the frozen look, on dual
       watch Home only.
     - **220 x 310:** Commercial 3 rows, Amateur 2 (Amateur's pane padding 4 to 0 px). **210 x 176:** 2 rows.
     - **160 x 128 and 158 x 127:** 1 row, the newest call (pane padding 1 to 0 px).
     - **Commercial names the caller** in a receiving pane in place of "Receiving" (shared behavior 6).
     - The newest call's age shows in its pane and its list row, as in the reference theme.
     - `#` `4` listing all 4 calls with OK to call back (option C) is a future shared feature for both themes, not now.
   - Built in `533cf58f` (code and tests), `808fccd7` (docs), `5ee4d927` (gallery). The room is measured
     (`ui_dual_style_t.list_rows`: panels asks for 2 lines in the full layout, 1 in the compact one; the panes'
     padding, then their gap, then the 2 px above the lines give way), the rows drawn in the shared dual watch code
     under the style (`dual_call_listed`). Frames: the 20 non-large-text dual watch Home frames of each panels class
     (240x320i10x5, both 160x128 classes, 220x176iR10-panels, 320x240iR10-panels), their sheets and the 4 x 14 profile
     renders; no reference frame. The layout check found "Receiving on A and B" too wide for the compact line: it gives
     the heard pane's line there. Tests: uiThemeTestPanels (rows per display, the 310 x 240 offsets, Commercial's
     caller), uiPrototypeTest (every panels class with the layout check). Flash: GD-88, DM-32, DB25-D +688 B,
     MD-380 +632 B (maximal +648), DM-1701 (no panels) +16 B for the shared width check; RAM unchanged. UI stack
     unchanged (GD-88 1664 deepest, 204 free). Baseline now `../rf-base-step8`. CI: `ci-par.sh --board gd88,dm32,md380,db25d` at `5ee4d927` (360 configurations, the checks included) passed.

   - QA check of dual watch history ([report](reports/dualwatch-qa.md)): one blocking item, fixed by the guard below. Builds
     without panels paid for the "Receiving on A and B" width check only a compact panels screen needs; it is now under
     `CONFIG_UI_THEME_PANELS`, and `cc.sh` against `../rf-base-step8` shows 2939 compared, 0 differ. Logged: on 160 px a
     16-character caller pushes the age out of its row; no test checks the list row's age; the clearing rules in
     `ui_dual.c` have no host test (older code).
   - Decided Nov 28 (user): the short form "A and B receiving" (a `{Receiving on A and B|A and B receiving}`
     alternate, 136 px in 8x16), which the compact panels line picks where the long form doesn't fit; the heard pane's
     line only where neither fits. es, it, fr, zh short forms for native review.

9. External review (Nov 28): Codex ran a read-only adversarial review at `59f54ac8`
   ([findings](reports/codex-review/findings.md)): 39 findings. Three independent checks reproduced all 39
   ([visual](reports/codex-review/verify-visual.md), [build](reports/codex-review/verify-build.md),
   [docs](reports/codex-review/verify-docs.md)); they disagree with Codex only on severity and cause (the DM-32 inset and
   MD-380 below-minimum cases, the "costs nothing" wording, the PR-plan gap and others lower; the P25/NXDN call screen
   higher; the French age order and the CJK auditor width pre-existing upstream).
   - Decided Nov 28 (user):
     - **Compact confirmations show their whole text first, then the choices** (like the message screen's "Full
       message" step), so a consequence such as "This can't be undone" is never cut. No new words.
     - **The press budgets hold:** Language moves above the Theme row in Settings > Display, and a test build with panels
       checks the budgets.
     - **"Right soft key opens Quick" gets its own PR,** before the PRs that use it.
     - **"3x3 Menu" is reworded:** the menu order is shared and numbered 1-9; panels draws it as a 3x3 grid, the
       original look as a list. Panels' behavior doesn't change.
     - **The emergency instructions get readable contrast** (about 1.5:1 now): the frozen GD-88 emergency frame changes.
     - **Panels Home's call lines show what the original look shows:** the P25/NXDN caller and "Encrypted: not
       played", the DMR transmit states, FM DTMF digits sent, the private-call type; the trim editor's typed digits get
       readable color. Existing shared formatters and words; the changed frames go to the owner after.
     - **The GPS clock row is hidden on the compact layout,** where the clock is never drawn: an exception to "no menu
       item is hidden by theme".
   - The panels-UI findings fixed on `fix/codex-ui` (`50842af4`..`9be40cb3`, for the owner to merge): VL-01/02/03/08
     (Home's call lines), VL-04, VL-05, VL-06 (and the unlocked SFR bar), F-A1, L-02 (panels' lines only; the original
     look's unbounded draw is upstream's), VC-03, VC-04, L-05, B-04 (`ui_theme_t.shows`), VC-01 (`SF_CONFIRM`,
     `UI_THEME_OPT_BODY_FIRST`), DOC-01 (Language above the Theme row where one shows; `uiFlowTestPanels`). Builds
     without panels byte-identical (DM-1701 711016 B); GD-88 +2,020 B flash, +8 B RAM. Left then for the owner (decided
     below): the two Backlight flows over budget with panels' Display rows (12 and 15 presses against 10 and 13 on the
     full layout, 11 and 14 on the compact), and the original look's Colors flows two presses over where the Theme row
     shows.
   - Decided Nov 28 (user), the last review fixes:
     - **Every documented press budget holds, in both looks, on every display class**, by putting the rows in an order
       that meets them all ("verify that all parameters are in their budgeted order or place them into an appropriate
       order to comply with budget"). Rows move before a budget rises; a budget rises only if no order can meet them
       all, and then goes to the owner first. Language stays above Theme. `uiFlowTestPanels` and `uiFlowTest` check the
       real budgets, not pinned counts.
     - **Panels Home's call lines also show DMR data transmit (SENDING) and an encrypted DMR call ("Encrypted: not
       played")**, as the original look does, with its words and the approach of `50842af4`.
   - Done: `e80ffcfc` (the order and the test), `d66bc8bf` (the call lines), `0708c951` and `60a85395` (docs, with
     VL-07's last wording in the spec), `3417e505` (gallery); `32367e5b` makes `ci-par.sh` build the checkout it runs
     from. Settings > Display is now: the look's appearance rows (Colors, Highlight color, Filled status bar; or Display
     profile, Day/Night, GPS clock), Brightness, Backlight, Language and Theme (where there is a choice), Large text,
     Hint row, Talkgroup name first, Language (where there is no Theme row), Battery saver, Auto power off, Low battery
     warning. Only Settings > Display was over: every flow of `uiFlowTest` run in both looks on ten classes found no
     other budget broken by a look. With it every flow through the page meets its budget (Backlight 10 and 13, 9 and 12
     compact; Colors 6, 7, 6, 8; Language 9 and 11, 8 and 10 compact, against 12 and 14), no budget raised.
     `uiFlowTestPanels` runs 316 flows (72 fail with the old order). Builds with one theme unchanged in size (DM-1701,
     only the version stamp differs); GD-88 +92 B flash, RAM unchanged. Frames: `settings_display` (every palette) and
     `settings_editor` on the nine classes with the Theme row or panels, `tx_aprs` on the five panels classes.

   - Codex re-review at `20a8bce1` ([report](reports/codex-review/r2-findings.md)): 32 fixed, 2 fixed differently, 3 partly,
     2 deferred upstream; 14 new findings from the fixes. My QA check of the same commit
     ([report](reports/codex-review/qa-fixes.md)) overlaps (the hidden caller, R2-04; the GPS power read, R2-14) and adds
     the cut crash-report prompt. Both lists go into one combined fix round, then one short Codex check pinned to the
     resulting commit, then the full CI.
   - Decided Nov 28 (user): **a compact confirmation adds one press per page of text** before its choices (the full
     layouts and the original look are unchanged). Documented as an exception to the confirmation budgets, tested
     exactly in the panels build, and stated in the Discussion.
   - Combined fix round (`f1e49908`..`a259dc8d`): the caller first on a DMR call panels doesn't play, then the reason,
     the no-codec hint once (QA blocker 1, R2-04, R2-12; P25/NXDN kept: the original look shows only the reason);
     the compact confirmation page turns a page per OK, only from a page drawn uncovered, leaves for "No share
     waiting" when the offer goes (a newer offer is read from its start), and the crash question has it
     (`SF_CONFIRM_ASK`; R2-01/02/03/05, QA blocker 2); `uiFlowTestPanels` checks each compact confirmation's exact
     count, task-flows.md the exception and the Display budgets (R2-07); focus back on Theme by identity (R2-06); a
     locked trunked call keeps the unlock sentence on the full layouts (VL-06); the private call type stays, smaller
     font then the name cut (VL-08, Italian 220 x 310); GPS text cut only on the compact layout (R2-11); GPS power
     per tick only in panels (R2-14); `ui_theme_shows` a function and the body read once, both edges resolved in the
     GD-88 and MD-380 (LTO) stack checks, 59 unresolved each (R2-09); the fit check against 220 x 200 and 158 x 127
     (R2-10); docs, zh Display and radio table (R2-13), the post's External review, attachment 09 (R2-08), the PR
     plan's placement of the fixes and 9d's default. Frames: `crash_prompt` and `tx_private` on both 160 px panels
     classes; `cc.sh` against `rf-base-step8`: 162 differ, the 158 of `20a8bce1` plus those 4. GD-88 802,304 B, ui
     1,664 deepest, 204 free; MD-380 ui 1,548, 308 free; DM-1701 711,048 B (711,064 at `20a8bce1`: only
     `ui_app_tick`, -24 B, the R2-14 read).
   - Decided Nov 28 (user): **short forms for the reason line**, `{long|short}` on the existing keys ("Encrypted",
     "Other TG", "No codec"); panels takes the longest form that fits, so the full layouts keep the long text and the
     original look its own wording. es, it, fr and zh short forms (Encriptada, Sin códec, Otro TG; Cifrata, Niente
     codec, Altro TG; Chiffré, Pas codec, Autre TG; 已加密, 无编解码器, 其他通话组) go to the native-speaker list. (Since
     replaced by panels' own keys, below.)
   - Decided Nov 28 (user): a replaced zone offer is read again from its first page; a withdrawn one closes.

   - Decided Nov 28 (user): the reason line's short forms ("Encrypted", "No codec", "Other TG") are approved. (An
     original-look exception approved with them was withdrawn below.)

   - Codex final check at `d4fd26f3` ([report](reports/codex-review/r3-findings.md)): 14 of 23 items fixed; 10 new findings
     (R3-01 blocker: a replacement zone offer can be imported unread; R3-02, R3-03, R3-04 major; six minor).
   - Decided Nov 28 (user):
     - **Caller alone is acceptable** when the caller and the talkgroup don't fit one line together (the caller comes
       first); the manual, the spec and the Discussion state the condition.
     - **The reason short forms are panels-only texts,** so the original look is byte-identical again. This replaces
       the earlier Chinese idle-hint exception, which is withdrawn.
     - **One more narrow Codex check** follows this fix round, pinned to its commit, before the full CI.
   - Final-check fix round (`f2209888`..`fee50840`, PR placement `46dfbf67`): the compact confirmation bound to its
     offer's body and serial, checked before each key and draw, a withdrawn offer to the empty state, a new one from its
     first page, Add to zone taking only the offer read (R3-01); the choices drawn before they take a key (R3-02); a
     private call's type whole and the target cut on 160 px (R3-03); `uiFlowTestPanels` checks each page, the choices
     and the outcome, Factory reset included (R3-04); the reason short forms as panels' own keys on the 160 px classes
     only, the shared keys and `ui_screens.c` as at `a259dc8d`, the refused PTT whole on the full layouts (R3-05,
     R3-06); the caller-alone condition in the manual, spec and post (R3-07); the PR plan (R3-08); the Theme focus repair
     only after a theme change (R3-09); one GPS power read on panels' refresh ticks (R3-10). Every change has a test that
     fails without it. `cc.sh` against `rf-base-step8`: 162 differ, the same files and pixels as `d4fd26f3` (0 of 2,939
     differ between the two); the original look's no-codec and reason states (240 renders, en, es, it, zh, ten classes,
     switched and native) match `a259dc8d`, panels' full layouts too except the portrait refused line (now whole); gallery
     unchanged. Host suite (host-cc) passes, `uiSim --layout` 0 problems, 271 ellipses as at `d4fd26f3`. GD-88 803,172 B,
     ui 1,664 deepest, 204 free; MD-380 ui 1,548, 308 free; DM-1701 711,064 B (711,128 at `d4fd26f3`: catalogs -63 B, the
     call screen back to before the short forms -28 B, the Add to zone check +16 B linked text and +8 B main RAM, measured
     with it added first and removed last (Codex R4-08; its serial variable alone is 4 B, the rest alignment and the
     LTO link); no panels symbol).
     Logged: the long DMR reason after the caller on 220 x 310 is cut at its end in Italian and Spanish, as before the
     short forms (the decided "as before").

   - Codex narrow check at `ae990310` ([report](reports/codex-review/r4-findings.md)): 4 of 10 fixed, 6 partly; 8 new
     (R4-01, R4-02 major). Original look byte-identical to `a259dc8d` in 2,520 comparisons.
   - Decided Nov 28 (user), the checks from here: fix everything in one round; then Claude's own check plus an adversarial
     verification by a Fable 5.2 subagent, with remediation, repeated until both agree everything is correct; then a
     Codex verification; then the one full CI.
   - Narrow-check fix round (`cffae110`..`60038f41`): the confirmation's reading, choices and offer are its screen's
     (`confirm_level`), and Import, Reject and Add to zone pass the serial of the offer drawn, refused where it no longer
     waits, in both looks (R3-01); fresh choices wait for their first uncovered frame, also where the text fits (R3-02);
     a draw reads the offer once and draws its page or rows from that read, a key only its serial (R4-01, R4-05); the
     exact-count flows check a drawn, focused choice and Use anyway's next change (R4-02); a refused PTT on the full
     layouts in 8x16 before both lines (R4-03); the short reasons only on drawables at most 160 px wide (R3-05); the
     simulator's PTT refusals in the radio core's order (R4-04); the PR plan places `fee50840` and this round (R4-06);
     the post separates the shipped tests from the checks run by hand and calls the stack headroom measured (R4-07); the
     Add to zone cost above (R4-08). Each code change has a test that fails without it. `cc.sh` against `rf-base-step8`:
     162 differ, the same set as `ae990310` (0 of 2,939 differ between the two); gallery unchanged. Host suite (host-cc)
     passes, `uiPrototypeTest.py` passes, `uiSim --layout` 0 problems, 271 ellipses. GD-88 803,356 B (a clean build of
     `0f8df171`; 803,376 here before was a build with uncommitted files, 20 B of version stamp), ui 1,664 deepest,
     204 free; MD-380 ui 1,548, 308 free; DM-1701 711,144 B (+80 against `ae990310`: the offer functions +72 B text with
     their LTO neighbors, `offer_read` 4 B BSS within the alignment; no panels symbol).

   - Adversarial check by a Fable 5.2 subagent at `0f8df171` (report: `../rf-port-out/fable-verify/round1.md`, outside the
     repository): the round's fixes hold (about 2,000 attack scripts, 4,704 sanitizer runs, 15 of 20 mutants
     killed), verdict not correct for what they left: N-01 a theme picked through Quick under an open confirmation
     left panels' compact layout with a cut text over live choices; N-02 a second OK queued behind Import added a
     channel to a zone never drawn; N-03 the SFR repeater refusal off the screen on 220 x 310 in es, it, fr; N-04 the
     budget flows passed with only the first choice drawn; N-05 the original look's crash question took a queued OK;
     N-06 60 unresolved calls in the stack check; N-07, N-08 four more surviving mutants; N-09 the offer text cut at
     127 bytes; N-10 a comment and the size above.
   - Decided Nov 28 (owner and coordinator): the compact reader is decided again whenever its screen resumes or the
     theme or layout changes; **the Add to zone list, and only that list, ignores keys until it has drawn** (it writes
     the codeplug); the SFR refusal fits as the other reasons; the flows assert every choice; **the first-frame guard
     also in the original look** (no pixel change); the offer text is never truncated.
   - Remediation (`8fce3bd3`..`c1b73263`): a screen that decides (a confirmation in any theme, `SF_DRAWN_FIRST` on Add
     to zone) takes a key only once it was drawn uncovered since it came on top, Back excepted (N-02, N-05); a
     confirmation's page or rows follows the theme at every draw and is measured at every draw (`confirm_on`,
     `CF_READ`; N-01); the repeater refusal in 8x16 in panels' frame, then cut at its end (N-03; no second line: no
     catalog text needs one, so nothing could test it); the flows step Down through every choice (N-04); `list_draw`
     a function again (N-06); tests for the banner, the live serial and Reject's serial, and `uiSvcZoneTest` for
     `ui_svc_zone.c` (N-07, N-08; "`offer_read` set at enter" can no longer be told apart, the guard stops the key
     first, and that guard's own mutants fail); the offer text in 192 bytes for 134 in English and 143 in Spanish, with
     the simulator's `zoneoffer:<src>,long` (N-09). 17 mutants of these lines and of the survivors: 16 fail the suite,
     that one is equivalent. `cc.sh` against `rf-base-step8`: 162 differ, 0 of 2,939 differ from `0f8df171`; 1,248
     original-look runtime frames identical. Host suite (host-cc, -j16) exit 0, no warnings; `uiSim --layout` 0
     problems (English, 17,056 screens); in es, it, fr, zh on the five panels classes the same 239 diagnostics as at
     `0f8df171`, the pending localization items. GD-88 803,728 B (+372), RAM +64 B, ui 1,664 deepest, 204 free;
     MD-380 622,740 B, ui 1,548, 308 free; 59 unresolved on both. DM-1701 711,176 B (+32 against `0f8df171`: the
     guard +44 B text in `ui_task`, `ui_push`, `ui_pop` and `offer_zone_select` with their LTO neighbors, the offer
     text +64 B and `top_drawn` 1 B of BSS; no panels symbol). i18n, doc links, generic check, reuse lint clean.
     Logged: on the 158 px class the repeater refusal's one line stays shortened in its middle ("Repeater ...: PTT
     off"), inside the screen, as before. (Decided next.)
   - Decided Nov 28 (user): panels-only short forms "Repeater: PTT off" and "Hotspot: PTT off", on panels' own keys,
     used only where the long form doesn't fit; the original look and the full layouts keep the long text. Any other
     refusal reason that would need a short form is new English and comes back to the owner first.
   - Done in `065f05b4`: `DENY_WHY_REPEATER_SHORT` and `DENY_WHY_HOTSPOT_SHORT` (`ui_deny_short`), on the compact
     layout's one line where the long form doesn't fit (both 160 px classes; 210 x 176 fits the long ones); a reason
     without a short form is cut at its end in panels' frame, never in its middle. es, it, fr short forms (Repetidor:
     sin PTT, Hotspot: sin PTT; Ripetitore: PTT off; Répéteur: PTT off; Hotspot: PTT off) and zh (中继：PTT 关闭,
     热点：PTT 关闭, unused: its long forms fit) go to the native-speaker list. Test:
     `test_refused_ptt_short_forms_only_where_the_long_one_does_not_fit` (five languages; it fails with no short
     forms, with them everywhere, and with the middle cut), with the simulator's `pttrefuse:<n>`. Host suite exit 0,
     `uiSim --layout` 0 problems (English; the other languages' 239 unchanged), `cc.sh` against `rf-base-step8` 162
     differ and 0 of 2,939 differ from `8ede9523` (no gallery frame shows these states on a 160 px class). GD-88
     804,020 B (+292), ui 1,664 deepest, 204 free; MD-380 623,004 B, ui 1,548, 308 free; 59 unresolved on both;
     DM-1701 711,192 B (+16, the two keys' catalog entries; not broken down by symbol).
     For the owner: no other reason is cut in its middle on the compact classes, but 19 of the English reasons don't
     fit panels' 148 px line and are cut at their end there, as before this round ("This channel is...", "TX
     time-out...", "No codec: voice...", "Radio refused to...", "Modem refused to...", "No DMR ID in...", "DMR modem
     not...", "No repeater...", "No TX frequency...", "Mode: not in this...", "Air band: receive...",
     "Broadcast:...", "This mode:...", "AES key or TX...", "AES: saving, try...", "Try again on a...",
     "Encrypted...", the band list, and a trunked channel's "This channel is..."). Short forms for them would be new
     English.
   - Decided Nov 28 (user): on the compact layout a refused-PTT reason wraps onto two lines. The second call line's
     own content gives way while the refusal shows; the long text wrapped takes precedence over the two short forms,
     which stay only where even two lines don't hold it; 210 x 176, the full layouts and the original look unchanged.
   - Done in `fa1812ba` and `7bf10936`: panels' call lines wrap a reason in both layouts (`panels_why_line`), and on a
     repeater or trunked channel (the reference body in panels' frame, one activity line) the reason's first line
     takes the details row (`home_deny_wrap`, `wrap_lines`); what two lines don't hold is cut at its end. **The two
     short forms are removed** (keys, `ui_deny_short`, translations; the catalogs are as before `065f05b4`): wrapped,
     the long text fits two lines in every catalog, so nothing used them. Test:
     `test_compact_refused_ptt_reason_wraps_onto_two_lines`, every reason (`pttrefuse:<n>`) in five languages on both
     160 px classes and both bodies; it fails with one line in either body and with a middle cut. Three texts were
     cut at their end on panels' own call lines (146 px on 158 x 127, 148 px on 160 x 128; "132 px" here before was
     wrong, R5-07): English "Encrypted channels can't send text" (a data refusal, not PTT's), Italian "La radio ha
     rifiutato di trasmettere", and Italian "Canale ripetitore: PTT off" (which a repeater channel shows on the
     reference body's wider lines, whole). Only the Italian generic refusal needs a third line: the other two fit two
     lines with a better break, done in the round below. Host suite exit 0, `uiSim
     --layout` 0 problems (English; the other languages' 239 unchanged), `cc.sh` against `rf-base-step8` 162 differ
     and 0 of 2,939 differ from `48ce059e` (no gallery frame shows a refusal on a 160 px class), 1,248 original-look
     runtime frames identical. GD-88 803,972 B, ui 1,664 deepest, 204 free; MD-380 623,252 B, ui 1,548, 308 free
     (the call lines' second buffer is 64 bytes for it: with 48 the LTO build lost 8 B on the deepest path); 59
     unresolved on both.

   - Codex verification at `030d0135` ([report](reports/codex-review/r5-findings.md)): 20 of 24 fixed, 4 partly; 7 new
     (R5-01 major). It also found consent gaps in the original look's own code, older than this work.
   - Decided Nov 28 (user):
     - **Fix the original look's consent gaps here too** (a destructive decision needs its complete warning seen first,
       on every display including 128 x 64 and narrow screens; a covered replacement offer can't be acted on), and add
       a section to the Discussion post listing every upstream issue this work found and fixed. A deliberate change to
       the original look, approved by the owner.
     - **Fix key bursts in panels' reader:** the decision is allowed only after every warning line and the target
       choice row were actually drawn; ordinary lists keep their behavior.
     - The checks: Claude's check plus the adversarial Fable verification with remediation until both agree, then one
       more Codex check, then the full CI.
   - R5 fix round (`b2bcbaf6`..`cfa6fef1`, docs `6eae51b7` and this entry): the refused PTT's wrap only on the 160 px
     classes, 210 x 176 as before the wrap (R5-02, `b2bcbaf6`); a full-layout refusal too wide for 8x16 wraps on the
     tall displays, so 220 x 310 keeps French "pas de TX" (R5-03, `15a9c451`, d1f49706 before a message fix); a wrapped
     reason keeps a word ending at the line's end where the rest wouldn't fit, so "Encrypted channels" / "can't send
     text" and "Canale ripetitore:" / "PTT off" fit two lines and only Italian's generic refusal is cut (R5-07,
     `9c877485`); the longest offer's last word compared whole, Latin-1 for French (R5-04, `b95a8f40`); the flows check
     `dlfocus` on every choice and on the one acted on (R5-01, `014d070c`; the No-highlighted mutant fails 171 flows);
     the original look reads a cut warning on the reader's pages after its first frame (`CF_PREVIEW`), and an offer's
     approval is its own serial's in both looks (C, `fcccb3c1`); pages scroll no further than the first line not drawn
     uncovered and a deciding screen picks only a row drawn uncovered, both looks (B, `efbb13b7`; R5-01's queued case in
     `uiFlowTest`); `uiFlowTest`'s base-compatible longest-offer flow for the side PR and the PR plan (R5-05, `666306e4`,
     `32d162dc`); the post's equivalent mutant, longest-offer wording and "Upstream issues found and fixed" (R5-06, D,
     `6eae51b7`); the entry measure dropped (`7d7121bf`, -208 B between clean builds; the -164 B here before compared a
     clean build with one carrying uncommitted files' version stamp, Codex R6-10) and the DM-1701's maximal build
     without `FONT_AA` as the MD-UV380's (`cfa6fef1`: it overflowed by 544 B in a clean build, 588 B with that stamp;
     5,568 B free then; for the owner to confirm). Every behavior change has a test that fails without it; `7d7121bf`
     changes no behavior (the suite passes before and after it) and is checked by its size alone. Original-look frames: every first frame as before (gallery unchanged); only the
     frame after OK or a digit on a cut confirmation changes, to the text's page (Factory reset 128 x 64 en, es, it;
     another firmware's codeplug 128 x 64 and 160 x 120, and 158 x 127 switched in Chinese; a zone offer 128 x 64 and
     160 x 120, and in English and Chinese 160 x 128 and the 160 px classes switched; the longest offer on those in every
     language), and
     `expect:layout=0` holds on each confirmation frame of the eleven classes in the original look in five languages.
     Panels frames: 210 x 176's Italian and Spanish generic refusal back to one line; 12 refusals on 220 x 310 now whole;
     two refusals on both 160 px classes. `cc.sh` against `rf-base-step8`: 162 differ, 0 of 2,939 differ from
     `030d0135`; gallery unchanged. Sizes against `030d0135` (default images): DM-1701 711,176 -> 712,252 B, MD-9600
     689,364 -> 690,772, DM-1801 Pro 742,828 -> 744,408 (the reader in the original look: `draw_text_page` with its end
     hint, `confirm_new`, `confirm_fit`, `list_draw_body` out of line, `row_shown`; 23 to 40 B RAM); GD-88 804,376 B, ui
     1,664 deepest, 204 free; MD-380 623,556 B, ui 1,548, 308 free; 59 unresolved on both; MD-9600 ui 88 free as at
     `030d0135` (80 unresolved, unchanged). Host suite (host-cc, -j16) exit 0, no warnings; `uiSim` 0 warnings;
     `uiPrototypeTest.py` passes (83 tests); `uiSim --layout` 0 problems (English, 17,056 screens); 271 ellipses;
     `ci.sh --quick --steps firmware` (default and maximal, stack checks) passed on the MD-9600, DM-1801 Pro, GD-88,
     MD-380 and MD-UV380 at `efbb13b7`, the DM-1701's maximal build failing there, and on the DM-1701 and MD-UV380
     again at `cfa6fef1`; i18n, doc links, generic check, keys, license grep and reuse lint clean.

   - Decided Nov 28 (user): the DM-1701's maximal build leaves out `FONT_AA` (`cfa6fef1`), as the MD-UV380's does. The
     reason given then (only panels draws those fonts) was wrong for both boards (Fable round 2, P-03): neither has
     `FONT_AA_THEME_ONLY`, so with `FONT_AA` the original look itself would draw the anti-aliased fonts. Their maximal
     builds no longer cover that option there; the font code is still built for the other color boards.
   - Decided Nov 28 (user): the FONT_AA skip stays on both boards, with its reason corrected.
   - Adversarial check by a Fable subagent at `5f89c26f` ([report](reports/codex-review/fable-round2.md)): the product
     behavior holds in both looks; not correct for P-01..P-07. Remediation (`76619b2f`..`bed42388`): burst tests for a
     replacement offer (P-01) and for a choice drawn only under a banner (P-02), each failing with the verifier's
     mutant; the FONT_AA reason (P-03, above); `covered()`, a banner or the volume bar off the Volume screen, in place
     of the five banner tests, so a confirmation under the bar isn't read, both looks (P-04, `7fd6188e`; its test fails
     7 subtests without it; `confirm_draw` out of line in `6825d991`, as inlined it cost the UI task's frame 8 B);
     the post's overlapping guards (P-05) and nits (P-07); panels' hint row whole across the screen where it fits,
     else cut at its end on every layout, with the simulator's `expect:midcuts` (P-06, `b870fe42`; 8 failures without
     it, 3 with only the end cut undone). Of `covered()`'s five sites, the reader page's measure, the first frame's
     OK, the first-frame guard and the seen flag of the frame with the choices (a replacement offer drawn only under
     the bar, added after the verifier's confirmation, R-1) each fail the suite alone; the reading OK's test is
     harmless alone (the page was already seen). Logged for the native-speaker list: Italian's repair hint on 220 x 310 is now cut at its
     end ("Scegli un canale utente..."), not in its middle. uiSim 0 warnings; host suite (host-cc, -j16) exit 0;
     `uiPrototypeTest.py` 85 tests; `uiSim --layout` 0 problems (English, 17,056 screens), 271 ellipses; gallery
     unchanged; `cc.sh` against `rf-base-step8` 162 differ, 0 of 2,939 differ from `5f89c26f`. GD-88 804,428 B, ui
     1,664 deepest, 204 free; MD-380 ui 316 free (308 before); MD-9600 96 (88); 59, 59 and 80 unresolved. i18n, doc
     links, generic check, reuse lint clean.
   - Decided Nov 28 (user): a full-layout hint footer wraps to two lines where one doesn't hold it.
   - The verifier's confirmation of that round (`../rf-port-out/fable-verify/round2-confirm.md`) left four items, done in
     `d36ba9b9`..`3bbddfb3`: the choices' seen flag under the volume bar tested (R-1; 4 subtests fail without it); the
     spec and the manual say a page or choices count only with no banner or volume bar over them (R-2); the full-layout
     hint footer on two lines, broken at a space or after a '>', Home's pane above both, `expect:onepaper` (R-3,
     `a3b4239d`; Italian's repair hint whole again); the post's margins at `761de68d` (R-4). Host suite exit 0,
     `uiPrototypeTest.py` 86 tests, `uiSim --layout` 0 problems, 271 ellipses, gallery unchanged, `cc.sh` 162 differ and
     0 of 2,939 from `5f89c26f`; GD-88 804,832 B, ui 204 free; MD-380 316, MD-9600 96; 59, 59, 80 unresolved.

   - The Fable verifier AGREES at `6fb34f0a` ([confirm](reports/codex-review/fable-round2-confirm.md),
     [final](reports/codex-review/fable-round2-final.md)), and so does Claude's check. Next: a Codex verification, then the
     full CI. Noted: the GD-88 maximal build has 108 B left (524 B before the hint wrap), so the next shared UI change on
     that board will likely need room found; the two lines of a wrapped hint can start at slightly different left edges
     (cosmetic).

   - Codex verification at `4b200bca` ([report](reports/codex-review/r6-findings.md)): not ready, R6-01 (blocker) and the
     nested Add to zone (blocker), eight minor. Fixed in `1bf56108`..`77ef7e8d`, each code change with a test that fails
     without it: a two-line toast covers a confirmation like a banner (R6-01, `1bf56108`; Codex's three sequences, 6
     subtests fail without it); Add to zone imports only the offer whose Import opened it (`7f1ba105`, the list's depth
     kept with the serial; 80 subtests on every class, both looks, five languages fail without it); the CJK wrap breaks
     an ASCII line where the plain one does (R6-02, `32ed616f`; `uiSimZh` has Italian; 4 fail; Chinese audits
     unchanged); the full layout's least height drops the zone line for a two-line footer and both lines share a left
     edge (R6-03, `3f99ef47`; 220 x 200..202 fail without it); no rendered focus on a confirmation's text page (R6-04,
     `1b006126`); the simulator fails a token it would cut and the burst's last key is pressed (R6-05, `eed6a909`);
     Add to zone's first frame after a queued Down (R6-06, `80eef517`; the guard's mutant fails 4); Chinese's last word
     whole, in order (R6-07, `aba64a7b`, `expect:joined`); task-flows.md, the post's budgets, serial mutant, guards,
     costs (with revision intervals; DM-1701's clean overflow 544 B) and the nested-picker row (R6-06..R6-08, R6-10,
     R4-07, P-05: `b694e36c`, `748610df`, `77ef7e8d`); the PR plan places every commit (R6-09, `4bed2765`). The GD-88's
     maximal build went 28 B over with these; `ui_overlay_top` marking every overlay, a one-byte focus clear, a measure
     kept in `panels_bottom` and `covered()` without the volume screen's test bring it back: 48 B free. (`03954118` isn't
     quite behavior-neutral: a banner's frame is marked too, so after Back hides a waiting banner a pick key in the same
     burst waits one frame, the safe direction, deciding nothing; Fable round 3, note 2.) Host suite exit 0
     (91 prototype tests), `uiSim --layout` 0 problems, 271 ellipses, gallery unchanged, `cc.sh` 162 differ and 0 of
     2,939 from `5f89c26f`; GD-88 804,900 B, ui 204 free; MD-380 316, MD-9600 96; 59, 59, 80 unresolved; `ci.sh --quick
     --steps firmware` on GD-88, DM-1701 (maximal 5,472 B free), MD-UV380 (4,208 B) passed; i18n, doc links, generic
     check, reuse lint clean.

   - Decided Nov 29 (user): at the full layout's 200-202 px heights the zone-name line gives way to a two-line footer
     (the existing short-screen rule; no shipped screen changes). And room is found on the GD-88's maximal build now
     (48 B left after Codex round 6), before the upstream pull requests, by a measurement pass with no visible change.
   - Decided Nov 29 (user): the GD-88 maximal build uses third-party-only LTO and leaves out BACKLIGHT_TEST
     (measurement: `../rf-port-out/storage/gd88-measure.md`). Done in `68aec729` (`LTO=3p`: the same build as `LTO=1
     LTO_3P=1 LTO_EXCLUDE=$(APP_SRC)`, in build-config.md's LTO rows) and `47600c62` (`MAXIMAL_VARS := LTO=3p`, 776 B;
     `MAXIMAL_SKIP += BACKLIGHT_TEST`, 1,848 B). `ci.sh --quick --steps firmware`: GD-88 maximal 894,352 B, **2,672 B
     free** (48 before), stack check passes (start 84 B free; 59 unresolved and 23 functions without a call graph, as
     in the default build); GD-88 default 804,900 B as before; DM-1701 and MD-UV380 default and maximal unchanged
     (731,808 B and 733,072 B maximal). VIBRATE and the language stride unchanged. FreeRTOS built with LTO hasn't run on
     a radio: only the CI-only maximal image uses it.

   - The Fable verifier agrees with round 6's fixes at `5f42c341` ([report](reports/codex-review/fable-round3.md)), with
     five notes.
   - Decided Nov 29 (user): a choice acts only if its row is uncovered when the key acts.
   - Done in `0efaf4a5`..`56a54287`: `row_shown` also requires `!covered()`, in both looks
     (`test_choice_acts_only_when_uncovered`: Factory reset under a call alert, a zone offer's Import and Reject under a
     message banner, each acting once the cover goes; all 10 subtests fail without it; two tests that picked under a
     cover now wait); the spec and the manual name the two-line notice as a cover and say a row acts only uncovered
     (`cec6a813`); the simulator keeps the import's zone (`expect:zs_into`) and Add to zone imports into the zone picked,
     never A's in the nested case (`f80a4fd9`; 80 subtests fail with a fixed zone); `03954118`'s one behavior change
     noted here and in the PR plan; the French reset question in the post's reported list. Host suite exit 0 (92
     prototype tests), `uiSim --layout` 0 problems, 271 ellipses, gallery unchanged, `cc.sh` 162 differ and 0 of 2,939
     from `5f89c26f`; GD-88 default 804,908 B, maximal 2,664 B free; ui 204 free, MD-380 316, MD-9600 96; 59, 59, 80
     unresolved; DM-1701 maximal 5,456 B and MD-UV380 4,192 B free; i18n, doc links, generic check, reuse lint clean.

   - Codex verification at `128909a6` ([report](reports/codex-review/r7-findings.md)): not ready. R7-01 (blocker): a
     volume bar held on the screen by a screen capture outlasted its timer, so OK reset the radio or 1 imported under
     it. R7-02 (major): a build directory reused across a change of LTO mode linked the other mode's objects. R7-03 to
     R7-09 minor or open: the same offer's Add to zone opened twice restarts the import (R7-03), a press under a cover
     is dropped, which the prompt didn't ask for (R7-05), stale call graphs after a mode change (R7-04), five
     product commits unplaced and `80eef517` ahead of its harness (R7-06), full-layout paging described too narrowly
     (R7-07), the post's reader RAM, fixed-upstream list and the GD-88 backlight comment (R7-08), and the zone
     assertion stopping before the storage job (R7-09). Claude's R7 prompt wrongly said a key pressed under a cover acts
     once the cover goes; the decided and implemented behavior is that it is dropped (below).
   - Decided Nov 29 (user): (a) a key pressed while a cover (a message banner, the volume bar, a notice on two lines)
     is over a choice is dropped, not deferred, and the user presses again once the cover has gone; (b) R7-03, the
     same-offer nested Add to zone restart, is accepted and documented, not fixed; (c) the zone list changing from the
     computer while Add to zone's list is open goes on the post's "Reported, not fixed" list, not fixed.
   - Done in `f5b7848f`..`a987e503`: the volume bar marks its frame as an overlay does, so it covers until
     a frame without it is drawn (R7-01, `f5b7848f`; the simulator's `capture:<ms>`; 6 subtests fail without it); the
     real service gets the zone the UI passed (R7-09, `48778a93`; `uiSvcZoneTest`, 2 checks fail with a fixed zone);
     the flags stamp names the `-fno-lto` sources and a rebuild drops old call graphs (R7-02, R7-04, `b932e550`); the
     manual and spec say a covered key does nothing and is pressed again (R7-05, `3823ba10`); zone-share.md and the PR
     plan document R7-03 (`8eb27970`); full-layout paging by fit, with the classes measured (R7-07, `b2704049`); the
     post's RAM as linker figures, two fixed-upstream rows (a seen choice under a later cover, `0efaf4a5`; the CJK
     space break, `32ed616f`) and the zone index under "Reported, not fixed" (R7-08, (c), `78bcbdc8`); the GD-88
     backlight skip described as headroom (`17125544`); every product commit placed, `80eef517` in PR 8 after its
     harness (R7-06, `a987e503`); the report copied (`2e941ebe`). Host suite exit 0 (92 prototype tests), `uiSim --layout` 0 problems, 271 ellipses, `cc.sh` the same 162 paths differ from step 8 as in Codex's round-7 set; GD-88 default 804,916 B, maximal 2,656 B free; ui 204 free; `ci.sh --quick --steps firmware` on GD-88, DM-1701 (maximal 5,456 B free) and MD-UV380 (4,192 B) passed. LTO mode switch in one build directory: MD-380 LTO=1 then LTO=3p compiles 300 objects, UI 224 B free as from clean; GD-88 plain then LTO=3p, 12 tasks, no duplicate rows.

   - Codex verification at `08ca6517` ([report](reports/codex-review/r8-findings.md)): ready after fixes. From round 7,
     R7-01 (the held volume bar), R7-02 (the LTO mode after reuse), R7-04 (stale call graphs), R7-08 (the post's named
     corrections) and R7-09 (the zone at the storage job) are fixed, R7-03 is documented as decided, and R7-05, R7-06
     and R7-07 are partly done, each finished by a round-8 finding. R8-01 (moderate): a digit under a cover still moved
     the focus, so the OK after the cover picked the row the digit named; fixed in `25763d65` (`list_key` returns before
     it sets the focus; 8 subtests fail without it), with the manual, spec and post in `4a554f37`. R8-02 (moderate): PR
     7's four `40deafc3` flows (not three) used PR 8's `queued:`, `queuedopen:` and `expect:zs_imports=`; the PR plan
     moves those `ui_sim.c` hunks into PR 7 before `40deafc3` (`12f40428`). R8-03 (minor): `shot:` repainted a held
     frame during `capture:`, and R8-04 (minor): a capture outlived `sim_reset`; both fixed in `65d28f17` (`uiFlowTest`
     `check_capture`, each case failing without its fix). R8-05 (minor): the spec and post said only the longest offer
     pages on 310 x 240 and 220 x 310; they now give the general fit rule, with each measured example labeled by fixture
     and language (`887a80c4`, `93164e5e`). R8-06 (minor): the PR plan gave earlier measurements as current; it now says
     808 B free at `08ca6517` (816 B at `128909a6`) and 1,848 B gained, and gives each mutation count with its revision
     (`12f40428`). The report copied (`71a0fcdc`). Checks: host suite exit 0 (92 prototype tests), `uiSim --layout` 0 problems, 271 ellipses, `cc.sh` the same 162 paths differ from step 8 as in Codex's set; GD-88 default 804,920 B, maximal 2,652 B free, ui 204 free; `ci.sh --quick --steps firmware` on GD-88, DM-1701 (maximal 5,440 B free) and MD-UV380 (4,176 B) passed; each new test fails with its fix removed (8 covered-digit subtests; each `check_capture` case).

   - Final docs QA (Fable 5.2, `../rf-port-out/docs-qa/final.md`): ready after fixes, D-01..D-36, applied in `43f76e20`..`5bc6fe64`. Decided Nov 29 (user): PR 8 carries the board lines it needs for CI (D-07); the reader and consent guards are PR 7b (D-08); the post's External review is a short summary (D-13); CLAUDE.md brought current (`4f8c2b16`). The full CI at `88506560` overflowed the DM-32 maximal by 1,888 B. Decided Nov 29 (user): shrink first, else LTO=3p and the skip as on the GD-88. `278bdd95` moves three board queries out of line (944 B on the DM-32) and `e9e4a5ad` leaves `BACKLIGHT_TEST` out of its maximal build: 916 B free, no LTO. Full CI at `3c2543d7`: 802 firmware configurations on 10 boards pass with zero warnings; its checks step warned once that the tracked board registry was older than `boards/gd88b/board.mk` (content byte-identical, a file time only; a fresh clone has none), and passed when re-run after the file was regenerated. GD-88 default 803,980 B, maximal 3,592 B free; DM-32 default 809,652 B; DM-1701 maximal 5,408 B, MD-UV380 4,160 B free.

10. **GD-88 device feedback** (Nov 29). The owner tested the branch on the GD-88; mockups in
    `../rf-port-out/mocks/gd88-feedback-1/` (branch `mock/gd88-feedback-1`, not merged).
   - Decided Nov 29 (user), panels' full layout (220 x 200 and up) only; the compact layout and the original look keep
     their bars:
     - No hint row. The soft key bar's left label is OK's action on the screen (Change, Open, Pick, Talk...) and its right
       label Back's (Back, Cancel, Delete...); a label too long for the 16x32 font steps down to 12x24, then takes a
       shorter word (brought to the owner). Its middle holds the hints for other keys ("Hold OK save", "0-9 find",
       "# more") in the largest of 12x24, 9x18 and 8x16 that fits, dropping trailing groups only where 8x16 doesn't
       hold them. Hint row Off hides the middle hints; the bar keeps its labels and lists don't gain a row.
     - Grids (the Menu, Settings, Quick) show their title in the bar's middle, no hint; their tiles take the room of the
       title row and the hint row. The Menu stays 3x3, Settings 3x2 (two pages).
     - Lists (settings lists, the Menu's pages, content lists, pick lists, editors, action menus) keep their title row
       and show 5 rows of 12x24. Large text gives 4 rows with 16x32 labels and 12x24 values. Confirmations, readers and
       special screens (Volume, Satellite, GPS, Emergency, text entry, Frequency trim) move their hints to the bar and
       keep their bodies.
     - Labels too long for 12x24 rows take an existing short form; new short forms go to the owner, never a cut word.
     - Negative choices in bright red, kept on focus: Yes, discard; Yes, delete; Yes, reset; Remove from zone; Delete
       zone; Start new; a zone offer's Reject. Changed values in bright red in the channel editor, the contact editor and
       Programming > Hardware options. Day #CC0000, Night #FF6060. New item flags, since the amber `UI_ITEM_WARN` and
       `UI_ITEM_TEMP` also mark unread messages and the channel in use.
   - Decided Nov 29 (user), the menu tree and behavior, both looks (the original look's menus change with them):
     - Programming becomes Menu 9 (slot 9's planned favorite moves on). On radios without a context key, where Last
       caller was Menu's ninth entry, Last caller moves into Call log.
     - Scan becomes "Scan & Roam", and its tile shows no scan state.
     - Settings gains Power (digit 9, the full battery icon): Battery saver, Auto power off, Low battery warning, moved
       from Display. The low-battery alert tone stays in Tones & alerts > Alert tones. Radio info keeps no digit.
     - Settings' second page shows a Find tile after Radio info; 0 still opens Find, which searches every setting in
       every group, places, channels and contacts.
     - Any setting with exactly two values switches on OK, in place (Display profile, Day/Night, Theme, FM broadcast
       step, USB address, SFR receive where it has two). Language always opens its list.
   - Decided Nov 29 (user), fonts: never smaller than the original look's font for the same element on that display,
     and slightly larger where it fits. On the 240 px class (GD-88, DM-32) the original look draws lists, labels, the
     hint row and Quick's names in 9x18 (8x16 without FONT_BIG), Quick's values and titles in 12x24, small extras in
     8x16. So: list rows in 12x24 where label and value fit, else that row in 9x18 (no new short forms needed; existing
     ones first); the bar's labels 16x32, else 12x24 (also to keep a middle group); its middle 12x24, else 9x18, then
     dropping trailing groups (never 8x16); grid labels 9x18 (Menu 3x3, Settings 3x2), Quick's names 9x18 and values
     12x24 as the original look's; Large text: 16x32 labels, else 12x24. Applies to the whole full layout (DM-32
     portrait and 220 x 200 included, where most rows stay 9x18). The soft key words: Select for choosing in lists,
     menus and confirmations, Change on settings rows.
   - Decided Nov 29 (user), the DM-32 and the red: on the portrait full layout (220 px wide) the grids change shape to
     hold labels the size of the landscape ones (9x18, Programming whole on one line) comfortably, for example two
     columns where three leave 7 characters; the digits keep opening their entries. The bright red for negative choices
     and changed values applies on every panels screen, the compact layout included (the original look keeps its
     colors).
   - Decided Nov 29 (user), after the bar and list renders (`../rf-port-out/mocks/gd88-feedback-2/`): a screen never
     mixes 12x24 and 9x18 rows (any visible row that needs 9x18 puts them all in 9x18). Soft key short words Resume
     (Keep editing), Confirm (Acknowledge), Stop (Monitor off); Quick's DMon and To VFO on the GD-88; the DM-32's
     Settings title without its page count; cut translations on tiles go to native review; the flash cost (GD-88
     default +5.3 KB) accepted. Short forms where the long label doesn't fit (`{long|short}`): Timeout warning, Monitor
     at start, Answer checks, TG name first, Dual watch reply, Answer GPS, Network at start, Roam in zone, Lock to site.
   - Decided Nov 29 (user), the last value cuts: the full layout's 9x18 rows keep 3 px between label and value (5
     before); Message format's value takes "{Automatic|Auto}"; numbers (frequencies, IDs) stay whole and the label gives
     way, typed names are cut at their end; "⤒ Share channel to..." takes "⤒ Share channel" where it doesn't fit.
   - Decided Nov 29 (user): changed values are bright green, not red (red read as a wrong value); negative choices stay
     bright red. A list whose rows must drop a trailing mode word (FM, DMR) to keep their numbers whole drops it on
     every visible row.
   - Process: hold the Discussion post and the PR plan until this lands, then refresh them from one more full CI.
   - Done in `d211d33a`..`4923449d` (merged on `feat/gd88-gui`): the red and green rows (`d211d33a`, `a00856d8`); the
     menu tree, Power, Find and the two-value switch (`f6d52299`, `5e2492b4`); the fonts' shared rows (`3a21428f`,
     `53b28fbd`); the hint groups check (`3eb06b3d`); the keys as ids and Home's key (`70f5764d`, `fc495a73`,
     `9b2a7c3e`); the full layout's bar, lists and grids (`fae3c68f`); one font a screen (`435b5fef`); the short forms
     (`0dca74a3`, `9e9d61ad`); whole numbers, the 9x18 gap and shared trailing-word drops (`1aa3dee2`, `efc3676b`,
     `6b7e8af5`, `91eeb2d6`); the row scan off the list's frame (`4923449d`); the gallery with each. Docs on
     `docs/step10` (`46a4e759` onward: the profile samples, spec, dev, UX, manual, Chinese manual, site text, the PR
     plan and the post). Latest checks: host suite exit 0, `uiSim --layout` 0 problems, GD-88 UI stack 204 B free,
     GD-88 maximal 9,908 B free, DM-32 maximal 9,204 B free. The post's and the PR plan's sizes wait for the next full
     CI.

   - Full CI at `d1d61410` (step 10 with its docs): 802 firmware configurations on 10 boards pass with zero warnings; the checks step failed only on `reuse lint` flagging an untracked Finder `.DS_Store` in the main checkout (ignored locally in `.git/info/exclude`; `reuse lint` then passes). GD-88 default 796,272 B, maximal 9,928 B free; DM-32 default 799,928 B, maximal 9,224 B free; DM-1701 maximal 7,520 B, MD-UV380 6,292 B free. The owner's own post draft (outside the repo, `RF Forum Post (updated).md`) carries these figures.

11. **Theme boundary cleanup** (Nov 30, 2026, user decisions): shared code names no theme, not even in comments.
   - `f581addc`: the shared code's guards are capabilities named for what they keep (`UI_THEME_KEYS`, `_MENU_GRID`,
     `_CHANGED`, `_EDIT_COLOR`, `_DISPLAY_OPTS`, `_GPS_CLOCK`, `_FIT`, `_EXPORTS`, `GFX_COVERAGE`); every image
     byte-identical.
   - `7be8d843`: each capability defaults to 0; a theme's switch entry in `core/config.h` (the switch registry,
     required upstream) sets its stored number, its slot in the `UI_THEMES` registry and the capabilities it reads.
     The theme list, default and Theme setting's choices come from the registry (`ui_theme_t.name`); the fit rule
     moved to `themes/panels/theme.mk`. Panels is named outside its folder only there, in tools and in docs.
   - `3a890844` (merged `dbede9ab`, follow-ups `a3423fd6`): `panels.c` split into `panels.c`, `panels_int.h`,
     `panels_strip.c`, `panels_bar.c`, `panels_home.c`, `panels_list.c`; gallery and stack check unchanged.
   - Full CI at `a3423fd6`: 802 configurations, zero warnings, checks passed; the four `no-UI_SETTINGS` builds of
     the Panels radios failed to link (`ui_menus_init` guard), fixed in `6f446bf7` and rebuilt clean. Default images:
     DM-32 800,008, GD-88 796,304, MD-380 616,716, DB25-D 765,900; maximal free GD-88 9,892, DM-32 9,144. The post
     proposes moving the reference theme to `themes/reference/` as a follow-up PR.

12. **Rebase onto upstream `main`** (Dec 15, 2026): the GD-88 bring-up is merged upstream, so the GUI work moved to
   `feat/gd88-panels`, one branch from upstream `main` at `3059a85d` with the whole GUI difference applied on top
   (`feat/gd88-gui` at `51df13ef` keeps the step by step history).
   - Upstream's new features take their place in our menus: Default power in Call settings, Hand mic speaker in Audio,
     Bluetooth in Connections > PC & network, Rooms in Connections (key 6).
   - `gui_flags` moved to settings offset 412, because upstream now uses 406 for `bt_off`; `gui_theme` stays at 407. A
     radio that ran an older GUI build starts once with the default profile, Day and the GPS clock off.
   - The Quick key function is number 24 (upstream took 22 for Talkaround/Rev and 23 for Rooms). A key set to Quick on
     an older GUI build must be set again.
   - Panels shows YSF calls (caller, distance, why a call isn't played, the talk line) and two volume bars side by
     side on a radio with two volume knobs.
   - Upstream folded `CONFIG_VOLUME_BAR`, `CONFIG_VFO_FM` and `CONFIG_VFO_DMR`; every use here went with them.
   - Gallery: against `feat/gd88-gui`, only Call settings differs (the Default power row), besides upstream's new
     screens.

   - Full CI with the pinned GCC 15.2 at `5575b174`: 933 configurations on 13 boards, zero warnings; one failed, the
     AT-D578UV maximal build's UI stack (36 bytes over, fixed in `77d7b7c4` and all 58 of its configurations rebuilt).
     The checks then passed at `63cd501a` from a clean test folder, but for three warnings clang gives only on an Arm
     Mac, now silenced in `host-cc.sh`. Maximal free: GD-88 28,996 B, DM-32 15,184 B, DM-1701 17,760 B, MD-UV380
     16,508 B.

   - Upstream `main` merged again at `647b1350` (Dec 18, 2026, 20 commits: DMR talk target fixes, dual watch Busy for
     calls only). GD-88 CI at `164c213f`: 86 configurations and 230 host suites pass; default 868,376 B, maximal
     28,376 B free. After a merge, run `tools/boards.py docs` again once it is committed: the feature table's "needs
     re-run" marks read the git history.
   - Upstream's Tier III fixes merged the same day (`7c303dfc`: the access slot, a talking radio keeps its call).

## Planned, not now

- A user-chosen favorite in main Menu slot 9.
- Dual watch: `#` `4` lists all recent calls, and OK calls one back (both themes).
- A PIN for Programming and settings.
- Menu scope (restricted menus) only if a purely commercial radio is supported.

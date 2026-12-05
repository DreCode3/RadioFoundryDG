<!-- Fork-only record. The screenshots and logs these reports cite (renders/, logs/, verify-renders/,
     verify-logs/) stay outside the repository, in rf-port-out/codex-review/ beside the checkout. -->

# Verification of Codex findings: build, cost, performance and framework set

Pinned at `59f54ac8`, worktree `rf-work.noindex/vfy-build` (removed afterwards). Toolchains: native C-SKY and Arm, `gmake`,
host tests with `fork-notes/tools/host-cc.sh`. Every firmware build used a `build/v-<4 chars>-<4 chars>` path (equal
lengths) and linked with zero warnings. Logs: `verify-logs/build/`. Scripts I wrote for this pass:
`verify-logs/build/scripts/`. Codex's own probe scripts were read, not reused.

| Finding | Verdict | My severity | Supported config affected? | Owner decision |
|---|---|---|---|---|
| B-01 | CONFIRMED-ADJUSTED | minor | no (hand-set inset only) | no for the consistency fix; yes only to build compact for that case |
| B-02 | CONFIRMED-ADJUSTED | minor | no (hand-set inset only) | no |
| B-03 | CONFIRMED | blocker (cost rule), small bytes | ci's switch-off builds only, no default image | no |
| B-05 | CONFIRMED-ADJUSTED | minor (wording) | panels-off builds: 56 B | no (one sentence of the Discussion) |
| P-01 | CONFIRMED-ADJUSTED | nit | every panels default image, negligible cost | no |
| P-02 | CONFIRMED | nit | compact panels (MD-380, DB25-D, 210 x 176) | no |
| F-A2 | CONFIRMED-ADJUSTED | minor | debug link only; no current HIL test hits it | no |
| F-A3 | CONFIRMED-ADJUSTED | minor (latent) | none (no shipped theme inherits the cell) | no |
| F-A5 | CONFIRMED | minor | panels radios with no usable settings flash | no |
| F-A6 | CONFIRMED | minor | every build with Find | no |
| F-A7 | CONFIRMED | minor | every build with a battery, both themes | no |

Root causes are this work in all eleven. Neither upstream `main` (`7c79187f`) nor the bring-up branch (`c13059ce`) has
the panels theme, its icon generator, the debug link's `ui.focus_label`, the Radio info row, `ui_svc_settings_new` or
the theme ops. Two pre-existing mechanisms play a part: the fixed-ID catalog format in B-05, and in B-02 the fact that
`config/features.mk` appends to `BOARD_UNSUPPORTED` after the Makefile has applied its off defaults. Upstream's
`FONT_BIG` rule already does that, which is harmless only because `FONT_BIG` defaults to `n`.

---

### B-01 A one-pixel bezel adjustment removes Panels from the DM-32UV

- **Verdict:** CONFIRMED-ADJUSTED. It reproduces. The severity and the word "supported" are overstated.
- **My severity:** minor.
- **Evidence:**
  - `gmake BOARD=dm32 CONFIG_DISPLAY_INSET_LEFT=11 BUILD=build/v-dm32-in11-y`: `UI_THEME_PANELS=y`, not in
    `print-unsupported`, 805,316 B flash and 200,776 B RAM. The same with `CONFIG_UI_THEME_PANELS=n` gives 785,716 B
    and 200,680 B. So 19,600 B of flash and 96 B of RAM go to a theme the radio can't select (`v-dm32-in11-*.summary.txt`).
  - Runtime (`b01-runtime.log`): I compiled the stock uiSim command plus `-DGFX_MIN_ROWS=320u`, the DM-32's
    `board.mk` value. At `239x320i10x5` (219 x 310) and `240x320i11x5`, Settings > Display opens on Colors, so there is
    no Theme row and the radio falls back to Original. At `240x320i10x5` it opens on Theme. The stock uiSim offers
    Theme at all three sizes.
  - Cause: `panels_fits()` requires 220 x 200 when `PANELS_COMPACT_BUILT` is 0 (`GFX_MIN_ROWS >= 200`).
    `config/features.mk` checks only 158 x 127 less the insets.
- **Caused by this work:** yes.
- **Decided?** Partly. ui.md 9.6 decides that a full-only build "doesn't fit a shorter display". The narrow-but-tall
  case isn't decided. The same section's claim that `features.mk` "applies the same size rule" is incomplete.
- **Severity reasoning:** the fallback is graceful, with no crash and the Original look. Insets are a documented make
  variable, but neither ci.sh, a board default nor the site builder sets one, so only a hand-made build reaches this.
  Not a blocker.
- **Fix sketch:**
  - Make the build-time fit match `panels_fits`. When the board's `MCU_DEFS` carry `GFX_MIN_ROWS` of 200 or more,
    require (220 + L + R) x (200 + T + B).
  - Turn the switch off where it doesn't fit (B-02's fix). This costs 0 B on every default image and about 10 lines of
    make. Risk is low: `tools/boards.py check` and `print-config` on every board.
  - Codex's alternative, building compact for 219 px, costs about 4–5 KB on that configuration and needs an owner
    decision. I don't recommend it.
- **Needs an owner decision:** no for the consistency fix. Yes only for the compact-for-219 px alternative.

### B-02 An out-of-fit board default ships 35,492 B of unreachable theme and font assets

- **Verdict:** CONFIRMED-ADJUSTED. The numbers reproduce exactly. The severity is overstated.
- **My severity:** minor.
- **Evidence:**
  - `BOARD=md380 CONFIG_DISPLAY_INSET_LEFT=3` (157 x 127): `print-unsupported` lists `UI_THEME_PANELS`, yet
    `print-config` says `UI_THEME_PANELS=y FONT_AA=y`. The image is 619,384 B with 110,912 B RAM. With
    `CONFIG_UI_THEME_PANELS=n` it is 583,892 B and 110,752 B, a difference of 35,492 B flash and 160 B RAM.
  - Runtime: uiSim `157x127` opens Display on Colors and `158x127` on Theme (`b02-runtime.log`).
- **Cause:**
  - `boards/md380/config.mk:15` sets `CONFIG_UI_THEME_PANELS ?= $(CONFIG_UI_COLOR)` before `features.mk` computes
    `PANELS_FIT`. The Makefile's `CONFIG_X ?= n` loop for `BOARD_UNSUPPORTED` runs before `features.mk` too.
  - So the late `BOARD_UNSUPPORTED += UI_THEME_PANELS` only labels the switch. It doesn't turn it off.
  - `FONT_AA_THEME_ONLY` and the 548-word UI stack are expanded into `MCU_DEFS` immediately in the board file.
  - The same holds for db25d, dm32 and gd88, whose `config.mk` use the same `?=` form.
- **Caused by this work:** yes. The late-append mechanism is upstream's (`FONT_BIG`), but it is harmless there.
- **Decided?** No. build-config.md says such a switch is unsupported and off, and this build contradicts that.
- **Severity reasoning:** only a hand-set inset beyond the board's own reaches this, and the fallback is graceful.
- **Fix sketch:**
  - Define a recursively expanded `PANELS_FIT` in the Makefile before `boards/$(BOARD)/config.mk` is read, so it sees
    the board's insets lazily.
  - Have each board write `CONFIG_UI_THEME_PANELS ?= $(if $(PANELS_FIT),$(CONFIG_UI_COLOR),n)`. `FONT_AA`, the
    `FONT_AA_THEME_ONLY` define and the stack override then follow the resolved value.
  - Keep a command-line `CONFIG_UI_THEME_PANELS=y` as an explicit override.
  - This changes 4 board files plus the Makefile, adds 0 B to every default image, and B-01's full-only rule goes in
    the same expression. Risk is low: compare `print-config` on all boards before and after.
- **Needs an owner decision:** no.

### B-03 Disabled settings and roaming keep their icon masks in the image

- **Verdict:** CONFIRMED. The byte counts match Codex's exactly.
- **My severity:** blocker by the brief's rubric, because definitions aren't guarded like their callers. The cost is
  small and no default image is affected.
- **Evidence:**
  - `b03-icon-symbols.txt`: `panels_icon_bits` is 1,838 B and `panels_icon_bits_s` 1,205 B, identical in the default,
    `CONFIG_UI_SETTINGS=n` and `CONFIG_DMR_ROAMING=n` ELFs on GD-88, DM-32UV, MD-380 and DB25-D.
    `panels_roam_dot[_s]` (16 B) does go with roaming off, which shows the generator meant to guard roaming data.
  - The `groups[]` table, the only user of the eight Settings-group icons, sits inside `#if CONFIG_UI_SETTINGS` at
    `ui_menus.c:6983-8603`.
  - Per-icon bytes are computed from the generated header, and the totals check against the symbol sizes
    (`b03-mask-bytes.txt`):

    | Switch off | GD-88 (both sets) | DM-32UV (full set) | MD-380 and DB25-D (compact set) |
    |---|---|---|---|
    | `UI_SETTINGS=n` (8 icons) | 1,204 B | 720 B | 484 B |
    | `DMR_ROAMING=n` (3 icons) | 216 B | 132 B | 84 B |

  - Each set also keeps a 6 B descriptor per icon.
- **Caused by this work:** yes (`tools/profile_icons.py`).
- **Decided?** No.
- **Supported config:** ci.sh builds each default-on switch off alone, so these images exist in CI. No board's default
  image is affected.
- **Fix sketch:**
  - Emit the guarded masks last in each array, as `#if CONFIG_DMR_ROAMING` and `#if CONFIG_UI_SETTINGS` blocks.
  - Compute their `at` offsets with macros, so a later block shifts by the earlier block's size when that block is
    out. Keep the descriptor table and the IDs as they are.
  - This adds 0 B to default images and saves 84–1,420 B with the switches off. Effort is about 30–50 lines in the
    generator plus a regenerated header.
  - Check that the gallery stays pixel-identical (`cc.sh`), and add a symbol-size assertion to the switch-off check if
    wanted.
- **Needs an owner decision:** no.

### B-05 The "zero-byte Panels-off" claim overlooks language-table slots

- **Verdict:** CONFIRMED-ADJUSTED. The bytes are real, but they come from the pre-existing fixed-ID catalog format,
  which the generator documents (`tools/i18n.py:767`, also at `7c79187f`). The defect is the unqualified sentence,
  not the code.
- **My severity:** minor (docs precision).
- **Evidence:**
  - `b05-keys.txt`: the panels-off English table drops 27 keys on GD-88 and 28 on MD-380 (the second adds the
    JetBrains font license).
  - 26 of them exist in neither `7c79187f` nor `c13059ce`: 12 `CLOCK_MONTH_*`, `HOME_STATE_NO_TARGET`,
    `HUB_VALUE_OFF`, three `QUICK_LABEL_*`, and the Day/Night, GPS clock, profile and theme names.
  - The four boards link English and Spanish (`print-config`), and the table symbols stay in every panels-off ELF
    (`b05-lang-symbols.txt`).
  - Cost: 26 NULs x 2 tables = 52 B, plus one 2 B offset per table at stride 16 = **56 B** on each of the four boards.
- **Caused by this work:** the 26 keys are. The format is upstream's.
- **Decided?** No. gui-plan step 5 already logged "panels=n 0 B" only for the panels code itself.
- **Fix sketch:**
  - Reword `fork-notes/discussion-ui-themes.md:97` to say that off builds none of its code or data, apart from one
    byte per new key in each linked language table (about 56 B on the four panels radios), which is how the catalog
    numbers keys.
  - No code change.
- **Needs an owner decision:** no.

### P-01 Panels reads the position on every UI tick

- **Verdict:** CONFIRMED-ADJUSTED. The counts reproduce. The impact is negligible.
- **My severity:** nit.
- **Evidence:** my own counter probe (`scripts/perf.py`, `p01-p02-counts.log`) ran a fix plus 10 simulated seconds of
  idle Home.

  | Case | `ui_svc_position` calls |
  |---|---|
  | Original | 10 |
  | Panels at 320x240iR10, 320x240iR10-panels and 160x128-panels | 210 |
  | Panels with the GPS clock toggled | 210 |

  - `gps_clock_tick()` (`ui_app.c:2609`) runs every tick whenever the theme declares `UI_THEME_OPT_GPS_CLOCK`,
    regardless of the setting or a compact layout. Its `ui_st.gps_fix` also feeds the panels strip's GPS mark.
  - On the radio the UI loop waits up to 100 ms when idle (`ui.c:178`), so this is about 10 extra copies a second.
    Each is a `vTaskSuspendAll` with a struct copy of about 40 B. The simulator's 50 ms tick doubles the count.
- **Caused by this work:** yes.
- **Fix sketch:**
  - Fold the clock and fix read into the existing 1 s GPS check (`ui_app.c:2803`), and refresh at once when the GPS
    clock setting changes.
  - This removes 200 of 210 calls, needs no new RAM, and saves a few bytes of flash. Strip behavior changes only in
    timing: the fix mark updates within 1 s instead of within a tick.
- **Needs an owner decision:** no.

### P-02 Compact strip runs a redundant width pass every frame

- **Verdict:** CONFIRMED.
- **My severity:** nit.
- **Evidence:**
  - `panels.c:810-815`: compact sets `t.word_font = &font_aa_8x16` first, and the `need` loop can only select 8x16
    again, so on compact it is dead work (17 production items, 20 in the simulator).
  - Probe, Alert tones > "Timeout warning tone" at 160x128-panels: 60 frames, 2,640 `panels_strip_w` calls and 1,930
    `gfx_text_width` calls in 10 s while sliding. The same state held still gives 10, 440 and 340. That is 44 calls
    per frame, of which the preflight is 20.
- **Caused by this work:** yes.
- **Fix sketch:** `if (!panels_small())` around the preflight loop. A few bytes smaller, frames identical, no risk.
  Width caching is a separate, unmeasured question.
- **Needs an owner decision:** no.

### F-A2 The debug link can publish a stale label or raw alternate markup

- **Verdict:** CONFIRMED-ADJUSTED. It reproduces in both themes. The impact is smaller than "major": no current HIL
  test meets either case.
- **My severity:** minor.
- **Evidence:** my probe (`scripts/focus.py`, `fa2-focus.log`) prints `ui_app_status().focus_label`, the debug link's
  value, beside `ui_app_focus_label()`, which `expect:focus=` reads.

  | Script | Debug link | Simulator |
  |---|---|---|
  | `ok 3` (empty Call log) | `[Contacts]` | `[]` |
  | `ok 8 0` (Find with no results) | `[Display]` | `[]` |
  | `ok 8 1 down` | `[\x1DDisplay profile\x1FProfile\x1E]` | `[Display profile]` |
  | `ok row:Connections` | `[\x1DConnections\x1FLinks\x1E]` | `[Connections]` |

  - Same on 320x240iR10-panels, 320x240iR10 and 160x128.
  - Cause: `focus_drawn(it.label)` (`ui_screens.c:4091`) copies the raw label and runs only when a focused cell is
    drawn.
- **Caused by this work:** yes (`5d407e31`, `b4196af9`). Upstream has no `ui.focus_label`.
- **Practical impact:** `rfoundry_hil.py` `open_setting` is used today for Language, Diagnostics, Colors and Theme,
  none of which has alternates. Its Find loop could match a stale label only if a previous screen's focus equals the
  target.
- **Fix sketch:**
  - Clear `ui_focus_drawn` when a frame draws no focused cell.
  - Expand with `gfx_text_alt(label, 0, ui_focus_drawn, ...)` inside the existing critical section, writing straight
    into the shared buffer so no new stack buffer is needed. Rerun the GD-88 stack check, which has 204 B free.
  - Add a host assertion on `ui_app_status().focus_label`. Cost is tens of bytes, risk low.
- **Needs an owner decision:** no.

### F-A3 Inherited list cells ignore the geometry another op supplies

- **Verdict:** CONFIRMED-ADJUSTED. Real, but latent: both shipped themes either use x = 0 single-column geometry
  (reference) or supply their own cell (panels).
- **My severity:** minor.
- **Evidence:**
  - My harness (`scripts/fa3.c`, built like `uiThemeTest` with `UI_THEME_SELECT=1`) registers a theme with only
    `list_geom`: two columns at x 10 and 80, across.
  - All four labels land at x = 1, so `i0` and `i1` overlap at y 17 and `i2` and `i3` at y 37 (`fa3-cells.log`).
  - Cause: `reference_cell` hard-codes `int x = 1` and the mono spacer at x 0 (`ui_screens.c:3931`, `:3935`), while
    the fill and right edge use `c->x`.
- **Caused by this work:** yes (the ops framework).
- **Decided?** No. ui.md 9.3 promises that "An op left NULL is the reference theme's", while ui-themes.md pairs
  `list_geom` with `cell`.
- **Fix sketch:**
  - Use `int x = c->x + 1` and draw the spacer at `c->x`. The reference frames are unchanged because `c->x` is 0
    there. It adds about 4–8 B to every build, and a one-case `uiThemeTest`.
  - The zero-byte alternative is documenting that a theme with its own geometry must supply `cell`.
- **Needs an owner decision:** no.

### F-A5 A RAM-only cold start skips the Panels talkgroup-name-first default

- **Verdict:** CONFIRMED.
- **My severity:** minor.
- **Evidence:**
  - `scripts/fa5.py` adds one case to `radioCoreTest`'s own harness, a flash with no map. It printed
    `storage_init=0 settings_init=0 (SETTINGS_RAM=0) ui_svc_settings_new=0 label_first=0`, and the rest of the suite
    still passed (`fa5-ram.log`).
  - `ui_svc_storage.c:449` accepts only `DEFAULTS` and `FOREIGN`.
- **Caused by this work:** yes.
- **Decided?** No. QA re-review 2 (`fork-notes/reports/theme-step3-rereview2.md`, item 3) logged that RAM was untested,
  and FOREIGN was added later. RAM wasn't decided either way.
- **Fix sketch:** add `|| ss.load == SETTINGS_RAM`. Nothing can be written in RAM mode, so the guard that "a failed read
  writes nothing over it" still holds. About 4 B, plus the test case above.
- **Needs an owner decision:** no.

### F-A6 Find's direct Zones destination is labeled Channels

- **Verdict:** CONFIRMED.
- **My severity:** minor.
- **Evidence (`fa6-find.log`, `fa6/*.png`):**
  - Typing "zones" (`9 6 6 3 7`) lists only Zones under Programming (zone editing), which opens a group.
  - Typing "channels" lists "Channels / Menu", which opens the screen titled **Zones** (`screen=zones`), and
    "Channels / Programming", which opens the channel list (`screen=channels`).
  - Same on 320x240iR10-panels, 320x240iR10 and 160x128.
  - Cause: the `places[]` entry is still `TITLE_CHANNELS -> SCR_ZONES` (`ui_find.c:40`), as upstream had it when Menu
    had both entries. This work renamed Menu 4 to Zones and moved Channels to Programming.
- **Caused by this work:** yes, through the menu rename.
- **Fix sketch:** `{ TRN(TITLE_ZONES, "Zones"), "channels", SCR_ZONES }`. The key already exists, so the change is about
  0 B. Add a `uiFlowTest` flow for the Find place.
- **Needs an owner decision:** no. It applies the decided Menu name.

### F-A7 A valid 0% battery reading disappears from Radio info

- **Verdict:** CONFIRMED.
- **My severity:** minor.
- **Evidence (`fa7-battery.log`, `fa7/*.png`):**
  - With `battery:0`, Radio info shows "Battery" with no percentage on 320x240iR10-panels, 240x320i10x5,
    160x128iL2T1-panels and 320x240iR10.
  - `battery:1` shows 1% and `battery:50` shows 50%.
  - Cause: `if (ui_st.battery_pct)` at `ui_menus.c:8182` and `:8191`. The reference status strip shows "0%" (it tests
    `no_battery`).
- **Caused by this work:** yes. The Radio info row is new (`c1709842`).
- **Fix sketch:** test `board.power != NULL && board.power->battery_pct != NULL` instead of the value; the row is
  already hidden without a battery. Every battery board supplies the callback; only md9600, a no-battery board, lacks
  it. A few bytes, plus a `battery:0` assertion.
- **Needs an owner decision:** no.

---

Cleanup: the worktree `rf-work.noindex/vfy-build` and all its `build/` trees are removed. The main checkout was not
touched.

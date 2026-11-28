<!-- Fork-only record. The screenshots and logs these reports cite (renders/, logs/, verify-renders/,
     verify-logs/) stay outside the repository, in rf-port-out/codex-review/ beside the checkout. -->

# Verification of Codex findings: docs, submission, translations, tests

Checked at `59f54ac8` (branch `feat/gd88-gui`) against upstream `main` `7c79187f` and the bring-up base `c13059ce`.
Reproductions ran in a disposable worktree (`rf-work.noindex/vfy-docs`, now removed) with Homebrew LLVM
(`fork-notes/tools/host-cc.sh`) and `gmake`. Main checkout untouched (HEAD `59f54ac8`, status clean). One mutation (F-T1)
and one audit variant (T-01) were applied in the worktree only and reverted.

## Summary

| Finding | Verdict | Codex severity | My severity | Owner decision |
|---|---|---|---|---|
| DOC-01 press budgets | CONFIRMED-ADJUSTED | blocker | blocker (Discussion text; small fix) | yes |
| DOC-02 PR plan drops 7fa07ae1 | CONFIRMED | blocker | major (fork-only plan) | yes |
| DOC-03 theme byte storage under the Panels guard | CONFIRMED-ADJUSTED (latent) | blocker | minor | no |
| DOC-04 "3x3 Menu" vs Original list | CONFIRMED | blocker | major | yes |
| DOC-06 zh manual Theme default and anchor | CONFIRMED | minor | minor | no |
| DOC-07 compact call history count | CONFIRMED | minor | minor | no |
| DOC-08 layout auditor wording | CONFIRMED-ADJUSTED (mostly disagree) | minor | nit | no |
| L-03 translated galleries skip screens | CONFIRMED | major | major (translator tooling) | no |
| L-05 compact GPS status off screen in translation | CONFIRMED-ADJUSTED (zh part pre-existing) | minor | minor | no |
| L-06 CJK width in the layout auditor | CONFIRMED, PRE-EXISTING | minor | nit | no |
| L-07 translating.md "offset per 8 keys" | CONFIRMED | minor | minor | no |
| L-10 French "4s il y a" | PRE-EXISTING | minor | minor (separate PR) | no |
| F-T1 Night not checked after a theme switch | CONFIRMED | minor | minor | no |
| T-01 layout audit never selects Panels Night | CONFIRMED | minor | minor | no |

---

### DOC-01 The published press budgets fail on Panels

- **Verdict:** CONFIRMED-ADJUSTED. The budget really fails on firmware that offers the Theme row. The cause is the
  build, not the theme.
- **My severity:** blocker for the Discussion text, by the rubric (a documented budget fails on shipping builds). The fix
  is small.
- **Evidence:**
  - `uiSim --script 'ok 8 1 row:Language ok expect:screen=language'` reports `presses 13` on `240x320i10x5`,
    `320x240iR10-panels`, `160x128-panels` and `160x128iL2T1-panels`. It also reports 13 on the **Original** classes
    `320x240` and `240x320` in the same panels-built simulator. On `160x120i5`, where Panels doesn't fit and the Theme
    row is hidden, it reports 12.
  - The Spanish flow (`... ok down ok expect:set78=25971`) reports 15 on `240x320i10x5` and `320x240`, and 14 on
    `160x120i5`.
  - The budgets are 12 and 14 (`tests/host/uiFlowTest.c:550,552`). `uiFlowTest` is built without
    `CONFIG_UI_THEME_PANELS` (`tests/host/Makefile:797`), so it never runs a build with a Theme row.
  - The extra press is the Theme row. It is Display's first row in any `UI_THEME_SELECT` build, which is a decided item
    (`gui-plan.md:66,91`).
  - `docs/ux/panels-theme.md` section 11 ("the same in both looks") is literally true: both looks take 13.
  - The Discussion (`discussion-ui-themes.md:44`: "the task flows and press budgets (`uiFlowTest`) hold for every theme")
    is wrong for every radio that offers the Theme row (DM-32UV, GD-88, MD-380, DB25-D).
  - Upstream's budgets for the same flows were 5 and 7 (`7c79187f`). The rise to 12 and 14 comes from the decided menu
    tree, not from this finding.
- **Fix sketch and effort:**
  - Scope the Discussion sentence. For example: "a theme changes no flow; a build with more than one theme adds the Theme
    row at the top of Display, one press more to reach the rows below it."
  - Either add a `uiFlowTestPanels` build (`-DCONFIG_UI_THEME_PANELS=1`) with budgets that allow `+UI_THEME_SELECT`, or
    raise the two budgets where the row is built.
  - Effort: about 30 minutes for the text plus a Makefile rule and two budget expressions.
- **Needs an owner decision:** yes. Accept the extra press (raise the budget), or move the Theme row.

### DOC-02 The upstream series drops the input dependency for assigning Quick

- **Verdict:** CONFIRMED.
- **My severity:** major. The PR plan is fork-only, so it misleads no maintainer. Also, the plan's own "full `tools/ci.sh`
  after each re-cut" would catch it. But PRs 5 and 7 as planned won't compile on upstream `main`.
- **Evidence:**
  - `7fa07ae1` ("Let the right soft key open Quick from Home", Nov 24) is one of our commits, inside the first-prototype
    range (`c08818d0..a948b26d`) that the plan says not to carry. It isn't in `7c79187f` or `c13059ce`, and the plan
    never names it.
  - It adds `KEYFN_QUICK` and `keyassign_side_allowed` (`core/input/keyassign.h:46,52`, `keyassign.c`), the GD-88's
    `home_keys` (`boards/gd88/board.c`), `keyassignTest`, `radioCoreTest`, HIL `test_ui.py` and `ui_sim.c` support.
  - At `59f54ac8`, shared code uses these symbols outside any Panels guard: `core/ui/ui_menus.c:6914` (`v_keyfn_press`,
    under `CONFIG_KEY_ASSIGN`) and `core/ui/ui_svc_storage.c:1709`. Upstream `main`'s `keyassign.h` has neither symbol.
  - `tests/host/uiPrototypeTest.py:86` (PR 7) requires Quick to be assignable on Home and to survive a reboot.
  - PR 9d lists `config.mk` and `23-radios.md` but not `board.c`, although `git diff c13059ce 59f54ac8 --
    boards/gd88/board.c` holds the `home_keys` wiring.
  - Secondary point, also correct: `uiPrototypeTest.py:616-617` (dual watch rows) and `:757-758` (short hints) list the
    compact classes that PR 8 adds, while the plan puts the file in PR 7.
- **Fix sketch and effort:** add a PR for the generic part of `7fa07ae1` before PR 5. For example, `feat/ui-right-key-quick`:
  `keyassign.c/h`, `ui_svc_storage.c`, the Keys rows, `keyassignTest`, `radioCoreTest`, HIL and simulator. Move the
  GD-88 `board.c` hunk to 9d. Move the compact-class cases of `uiPrototypeTest.py` to PR 8. Plan edit: about 30 minutes;
  re-cut work later.
- **Needs an owner decision:** yes. Where the right-soft-key Quick feature goes: its own PR, or folded into PR 5. It is
  a new key function on every board with `home_keys`.

### DOC-03 A new theme cannot persist the Theme choice with Panels off

- **Verdict:** CONFIRMED-ADJUSTED. The code is as described, but the defect is latent: no build today has
  `UI_THEME_SELECT` without Panels (`core/config.h:252` defaults it to `CONFIG_UI_THEME_PANELS`).
- **My severity:** minor. It affects no shipped behavior. It is a trap for the next theme author that the guide doesn't
  warn about.
- **Evidence:**
  - `core/ui/ui_svc_storage.c:329-336` (get) and `:530-550` (set): `case UI_SET_GUI_THEME` sits inside
    `#if CONFIG_UI_THEME_PANELS`.
  - The picker (`ui_menus.c:7025-7038,7132`), `set_hidden` (`:7476`), the start-up pick (`ui_app.c:2014`) and the switch
    (`ui_app.c:2144`) are all under `UI_THEME_SELECT`. `settings_t.gui_theme` is unguarded (`settings.h:263`).
  - The RAM fallback can't hold it, because `UI_SET_GUI_THEME` comes after `UI_SET_RAM_COUNT` (`ui_svc.h:442,473`), so
    `ui_svc_ram_set` returns false.
  - `docs/dev/ui-themes.md` step 6 lists the guards to widen and omits these two cases.
  - I did not rerun Codex's selector probe. The code reading is unambiguous.
- **Fix sketch and effort:** guard only the two `UI_SET_GUI_THEME` cases with `UI_THEME_SELECT`, and keep profile, Night
  and clock under Panels. Add a `settingsTest` or `radioCoreTest` case built with `-DUI_THEME_SELECT=1
  -DCONFIG_UI_THEME_PANELS=0` if that combination compiles; otherwise name the cases in guide step 6. About 15 to 30
  minutes, in PR 7.
- **Needs an owner decision:** no.

### DOC-04 The upstream proposal promises a 3x3 Menu that Original renders as a list

- **Verdict:** CONFIRMED.
- **My severity:** major. The keypad numbering (digits 1-8 open the entries) is shared and true. The visual "3x3 grid"
  is Panels-only, yet it is stated as all-radio behavior in the Discussion (items 2 and 106), PR 5's title, `ui.md:142`,
  `05-keys-and-navigation.md:63` and `principles.md:20`. On every Original-only radio a maintainer would see a
  one-column list.
- **Evidence:**
  - `docs/ux/screens/320x240/hub.png` shows seven rows ("1 Contacts" to "7 Connections"); Settings is off screen.
  - `reference_list_geom` (`core/ui/ui_screens.c:3884`) has one column.
  - `ui.md:858` itself says the 3x3 Menu is the Panels column of `list_geom`.
  - Upstream `main` never claimed a 3x3 Menu. Its 3x3 is Quick, which Original does draw as a grid. The wording came
    with this work (`c1709842` and the docs commits).
  - `gui-plan.md:48` ("Main Menu, a 3x3 grid matching the keypad") is ambiguous about Original.
- **Fix sketch and effort:** "Menu: eight entries numbered as the keypad (1-8), drawn as a 3x3 grid in Panels and as a
  numbered list in Original." Apply it to the Discussion, PR 5's title ("UI: a keypad-numbered Menu and Settings grouped by
  topic"), `ui.md:142`, `05-keys-and-navigation.md:63` and `principles.md:20`. About 30 minutes. No code change, unless
  the owner wants Original drawn as a grid.
- **Needs an owner decision:** yes. Reword, or make Original draw a grid (a visible change for every Original radio).

### DOC-06 The Chinese settings manual gives the wrong startup theme and links to a missing section

- **Verdict:** CONFIRMED.
- **My severity:** minor.
- **Evidence:**
  - `docs/i18n/zh/user/17-settings.md:41` gives the default as "Panels when the firmware has Panels and the display fits,
    else Original".
  - `boards/md380/config.mk:16` and `boards/db25d/config.mk:75` set `CONFIG_UI_THEME_DEFAULT ?= 1`, which is Original
    (`ui_theme.h:15`).
  - The English row was corrected in `eb3247e0` ("depends on the radio"); the zh row was not.
  - Line 37 links to `06-home-screen.md#home-in-the-panels-look`, which resolves to the zh page. That page's headings
    are 主屏幕, 区域…, 提示行消息, 接收, 发射 and 大字体; it has no Panels section.
  - `tools/check_doc_links.py` reports 0 broken links, so it doesn't check anchors.
  - This is a factual error, not a wording question, so the known "native review" item doesn't cover it.
- **Fix sketch and effort:**
  - Make the zh default mean "depends on the radio, see 23-radios".
  - Point the link at `../../../user/06-home-screen.md#home-in-the-panels-look`, or add a zh section.
  - Add the zh pages to PR 7's docs list.
  - About 15 minutes.
- **Needs an owner decision:** no.

### DOC-07 The Panels guide understates the call history on the larger compact panel

- **Verdict:** CONFIRMED.
- **My severity:** minor.
- **Evidence:**
  - `docs/ux/panels-theme.md:102-104` says "the newest one in the compact layout".
  - `panels.c:1688-1689` asks `list_rows = 1` for compact, but at 210 x 176 two rows fit in the small font.
  - On `220x176iR10-panels`, the four-call script with `expect:shows=9990002 expect:shows=9990001
    expect:hides=Q4WAB_Eve` passes.
  - `ui.md:1080`, the Discussion (line 106) and `uiPrototypeTest.py:617` all say 2.
- **Fix sketch and effort:** "the newest one on 160 px screens (two on 210 x 176)". About 5 minutes, in PR 8.
- **Needs an owner decision:** no.

### DOC-08 The authoring guide overstates the layout auditor's truncation checks

- **Verdict:** CONFIRMED-ADJUSTED, mostly DISAGREE.
- **My severity:** nit.
- **Evidence:**
  - `ui-themes.md:187` says `--layout` "fails on text outside the safe area, overlaps, cut text and middle ellipses".
    The checker reports "outside the screen", "cut by its box", "overlap", "no space between" and "invisible"
    (`sim/ui_sim.c:300-350`), and middle ellipses through the fit hook (`uiSim.c:350-360,397`).
  - So "cut text" (text cut by its box) is accurate. The guide never claims that end ellipses fail, and they are allowed
    by design (`ui.md:106`, `uiSim.c` comment at 350).
  - What it omits is the qualifier "with ordinary content": the middle-ellipsis hook runs only on the base palette's
    ordinary passes, not on worst-case content.
  - Reproduced: `uiSim --layout 160x128iL2T1-panels` reports 1,664 screens and 0 problems; `--ellipsis` lists 132 end
    cuts. That is consistent with the design, not a contradiction.
- **Fix sketch and effort:** "...cut by its box, and middle ellipses in ordinary content (end ellipses are allowed;
  `uiSim --ellipsis` lists them)". About 5 minutes.
- **Needs an owner decision:** no.

### L-03 Translated galleries skip up to 22 named screens per display class

- **Verdict:** CONFIRMED. Caused by this work.
- **My severity:** major, for the translator workflow `docs/dev/translating.md:264-272` documents. No firmware effect.
- **Evidence:**
  - `row:` was added in `2d77b694` (ours). It compares `ui_app_focus_label()` (the translated label) with the English
    argument (`sim/ui_sim.c:3513-3529`). Upstream's gallery scripts used digits and arrows.
  - `UI_LANG=fr ./uiSimFr --geom 160x128-panels --script 'ok 8 1 row:Brightness ok down'` fails with "row Brightness: not
    in this list" after 67 presses.
  - `UI_LANG=fr ./uiSimFr --sheets <dir> 160x128-panels` gives 21 FAIL lines and exit 1.
  - `--ellipsis 160x128-panels` in French gives 25 FAIL lines and exit 0. After a failure, `run_audit` still flushes
    whatever was cut on the screen where navigation stopped, under the intended screen's name.
  - The exit 0 and the flush after FAIL are upstream behavior (`7c79187f` `uiSim.c:498-504`). This work's `row:` is what
    now triggers them.
  - I did not repeat the es/it/zh counts.
- **Fix sketch and effort:**
  - Match `row:` against the English label as well (a debug accessor that returns `tr_en` of the focused item's key), so
    gallery scripts are language-independent.
  - In `run_audit`, skip `audit_flush()` and count a failure when `sim_run` fails, then return nonzero.
  - About 1 hour, plus a `run-ui` check that runs one French `--sheets` pass.
- **Needs an owner decision:** no.

### L-05 Compact GPS status loses the satellite count wording in every translated catalog

- **Verdict:** CONFIRMED-ADJUSTED. Spanish, Italian and French are new with the compact Panels layout. Chinese is
  pre-existing.
- **My severity:** minor.
- **Evidence:** `gps:fix ok 6 1 expect:layout=0`:

  | Display | Language | Result |
  |---|---|---|
  | `160x128iL2T1-panels` | es | "9 usados, 14 vistos" at x=37, 152 px, outside the screen |
  | `160x128iL2T1-panels` | fr | "9 utilis., 14 vus" at x=37, 136 px, outside |
  | `160x128iL2T1-panels` | it (a `UI_LANG=it` build) | "9 usati, 14 visti" at x=29, 136 px, outside |
  | `160x128-panels` | it | same as above |
  | `160x128iL2T1-panels` | en | passes |
  | `160x128` Original | es, it | pass |
  | `160x128iL2T1-panels`, `160x128-panels` | es, Signal page (`... 6 1 3`) | "9 de 14 en la fijación" 176 px wide |
  | `160x128` Original | es, Signal page | passes |
  | `160x128`, `160x120i5`, `160x128-panels` | zh | count runs off |

  - The Latin-language overflow comes from the compact layout's 8x16 small font.
  - The Chinese overflow also happens on the Original classes `160x128` and `160x120i5`, so it predates Panels (CJK
    already forces 8x16 there). The row code is upstream's plus this work's narrowed gap (`ui_gps.c:168`).
- **Fix sketch and effort:** fit the value with `ui_fit_end` or `{long|short}` alternates in `row()`. Add a compact
  used/seen form (for example "9/14") as a translatable alternate. Fit the Signal heading the same way. Add a
  `uiPrototypeTest` case for es and zh at 158 px. About 1 to 2 hours, in PR 8.
- **Needs an owner decision:** no.

### L-06 Layout auditing undercounts mixed CJK text and can pass clipped glyphs

- **Verdict:** CONFIRMED, PRE-EXISTING. The same `cw = w / n` and `w = (e - a) * cw` lines are in upstream
  `7c79187f` (`sim/ui_sim.c:261,269`).
- **My severity:** nit. It is 1 or 2 px of slack on synthetic widths; the named 158 and 160 classes still flag the row.
- **Evidence:**
  - Chinese GPS Status: on `162x128` the script reports the line outside, 126 px at x=37.
  - On `163x128` and `164x128` it passes, although the true width of 128 px ends at x=165.
  - I did not inspect the ink pixels.
- **Fix sketch and effort:** keep `w` when no spaces are trimmed. When trimming, subtract the font's space advance per
  trimmed ASCII space. Add a boundary test. About 30 minutes. A separate tools PR, not part of this series.
- **Needs an owner decision:** no.

### L-07 The translation guide still budgets an offset per eight keys

- **Verdict:** CONFIRMED. Caused by PR 2 (`2895ec3a` changed `tools/i18n.py:740` only).
- **My severity:** minor. It overstates the offset cost by 2x; the change PR 2 itself sells is left undocumented.
- **Evidence:** `docs/dev/translating.md:280-281` says "an offset per 8 keys" twice. `LANG_STRIDE = 16` (upstream was
  8). `core/ui/i18n.c:6` is already generic.
- **Fix sketch and effort:** change both mentions to 16 and add "a lookup steps over up to 15 strings". About 5 minutes,
  in PR 2.
- **Needs an owner decision:** no.

### L-10 The age formatter forces French word order backwards in new call history

- **Verdict:** PRE-EXISTING.
- **My severity:** minor. It belongs in a separate i18n PR; it doesn't block this series.
- **Evidence:**
  - `sb_age` and `sb_age_long` (`core/ui/fmt.c:165-187`) append `PART_AGO` as a suffix. `fr.po:103` " il y a" is
    identical in `7c79187f`.
  - Upstream already uses `sb_age` in the call log, APRS, messages and Home.
  - Original's French call log on `160x128` shows "TG 91 5s il y a" (`uiSimFr`, `call:... ok 3`). This work only adds
    more call sites (dual watch rows, `ui_screens.c:3171`).
- **Fix sketch and effort:** a pattern key with a placeholder (for example `AGE_PATTERN` "%s ago", French "il y a %s"),
  keeping the unit-only short form. Add English and French formatter tests. About 1 to 2 hours, in its own PR.
- **Needs an owner decision:** no.

### F-T1 The runtime theme-switch tests can miss a visible palette regression

- **Verdict:** CONFIRMED.
- **My severity:** minor.
- **Evidence:** I mutated `core/ui/ui_app.c:2155`, removing `ui_apply_setting(UI_SET_GUI_NIGHT, ...)`.
  - All of these still pass: `uiThemeTest`, `uiThemeTestPanels` and `uiThemeTestPanelsOriginal` (0 failures),
    `uiFlowTest` (PASSED) and `uiPrototypeTest.py` (55 tests, OK).
  - The real route `daynight:night ok 8 1 ok row:Original ok ok row:Panels ok long:back` on `320x240iR10-panels`
    rendered the Day frame on the mutant: SHA-1 `53eac421…`, equal to plain Day.
  - On stock it rendered `08343c2a…`, equal to direct Night.
  - The mutation was reverted.
- **Fix sketch and effort:** a `uiPrototypeTest` case running that route with an assertion on the Night palette (a pixel
  or palette probe, or a debug view key for the palette in use). About 30 minutes, in PR 7.
- **Needs an owner decision:** no.

### T-01 The built-in Panels layout audit never selects the Night palette

- **Verdict:** CONFIRMED. Not covered by the known item in section 5, which is about the gallery's light and
  high-contrast pages.
- **My severity:** minor.
- **Evidence:**
  - `run_layout` builds its prefix as `theme:<name>` only (`tests/host/uiSim.c:391-392`). The gallery adds
    `daynight:night` (`uiSim.c:594-596`, from `cbae19f3`).
  - On `160x128-panels`, `theme:dark ok 8` and `theme:night ok 8` have the same SHA-256 (`b233c030…`);
    `daynight:night ok 8` differs (`05143740…`).
  - With the prefix corrected in the worktree, `--layout` still reports 0 problems out of 1,664 screens on
    `160x128-panels`, `160x128iL2T1-panels` and `240x320i10x5`. The gap hides no current failure.
- **Fix sketch and effort:** share the gallery's prefix logic with `run_layout` (a one-line change), and assert that Day
  and Night produce different control frames in a Panels class. About 20 minutes, in PR 7.
- **Needs an owner decision:** no.

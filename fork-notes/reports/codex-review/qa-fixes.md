<!-- Fork-only record. The screenshots and logs this report cites stay outside the repository, in
     rf-port-out/codex-review/ beside the checkout. -->

# QA check of the Codex review fixes (ae986483..20a8bce1)

**Verdict: NOT APPROVED.** There are two blocking items. Item 1 is a red host suite at the tip, introduced by the last
commit. Item 2 is one compact confirmation the VC-01 fix missed. Of the 39 findings, 37 are fixed and 2 are left open
and named in the post (L-06, L-10). The other decisions are built as decided. The cost rule holds, and all 13 test
mutations were caught.

Pinned at `20a8bce1` (worktree), base `ae986483` (worktree), and `177a8da9` for the bisect and the mutations. Renders are
in `qa-fixes/renders/` and logs in `qa-fixes/logs/`, both next to this file.

## Blocking

### 1. `20a8bce1` breaks uiThemeTestPanels and uiThemeTestPanelsOriginal: Panels Home drops the caller of a DMR call it doesn't play

- **Repro:**
  ```
  gmake -C tests/host CC=$PWD/fork-notes/tools/host-cc.sh uiThemeTestPanels uiThemeTestPanelsOriginal
  ./tests/host/uiThemeTestPanels
  ./tests/host/uiThemeTestPanelsOriginal
  ```
  - Results: `FAILED (2 failures)` and `FAILED (1 failures)`, both at `uiThemeTest.c:1625`
    (`joe >= 0 && zone >= 0 && text_with("TG 91")`).
  - Both pass at `177a8da9`.
  - The test's view has `codec = false`. Home now draws "No codec: voice off" where "Joe" was. On 160 x 128 the reason
    takes both lines, so "TG 91" is gone too (`logs/theme.log`).
  - `run-ui` runs these binaries, so the full CI will fail.
- **Behavior behind it:** `panels_home_lines` puts `ui_dmr_call_why()` in place of the caller and keeps the talkgroup.
  - This happens for "Encrypted", "Other TG" and "No codec".
  - The original look shows the caller and then the reason, as in `renders/ref-dmre.png`, `ref-dmro.png` and
    `ref-nocodec.png`.
  - Before `20a8bce1`, Panels showed the caller and the TG for Other TG and No codec.
  - So on a radio built without the voice codec, Panels Home never shows who is calling (`renders/dmr-nocodec-*.png`,
    `c160-nocodec.png`).
  - Repro: `uiSim --geom 320x240iR10-panels --script "nocodec rx:9991234,91,g,Joe expect:shows=Joe"` fails.
- **Knock-on claims:**
  - `uiPrototypeTest.test_home_call_lines_say_what_the_original_look_says` asserts `hides=Q1ABC` for these calls,
    which is the opposite of what the original look shows.
  - The post's "What is shared" sentence ("during a DMR call Home shows the caller, the talkgroup and the signal") is
    no longer true for these calls.
- **Owner's call:** the encrypted case follows the decided "approach of 50842af4". The Other TG / No codec extension
  was not decided. There are two options:
  - Show the caller, then the reason in the talkgroup's place, which is the original look's order. This makes the
    uiThemeTest pass unchanged.
  - Accept "reason + TG". Then update `test_compact_call`, the prototype test's name, and the post sentence.

### 2. The compact crash-report prompt cuts its question before the choice

- **Repro:** `uiSim --geom 160x128iL2T1-panels --script "crash:ask wait:2500"` (`renders/vc01-crash-160.png`).
  - The body reads "Restarted after a crash. Send the…" above "1 Send report / 2 Not now". The recipient is cut at the
    point of consent.
  - The `crash` screen has a body but no `SF_CONFIRM`. Only zone_offer, discard, zonedel, confirm and codeplug-foreign
    have it.
- **Why it blocks:** the decision says compact confirmations show their whole text first. The code's own comment on
  `crash_body` says the question "has to fit above the two rows on the smallest screens", and it doesn't.
- **Fix:** add `SF_CONFIRM` to the crash screen. `confirm_enter` only adds the page where the body doesn't fit.

## The 39 findings at 20a8bce1

| Finding | State | Evidence |
|---|---|---|
| VC-01 | Fixed (gap: item 2) | Factory reset, Old codeplug, zone delete, discard and zone offer show a page first on both 160 classes. OK goes to the end, then the rows. A digit picks nothing. The full layouts get no page. Mutation M1 caught |
| VL-01 | Fixed | WAITING, ADMITTED, ENDING and SENDING (data, APRS) on 310x240, 220x310 and 160x128 |
| VL-02 | Fixed | P25 and NXDN show "ID n / TG 7" or "Encrypted: not played / TG 7". Unit calls show "Private". The key is slashed on an encrypted P25 call |
| B-01 | Fixed (consistency fix) | With `dm32 INSET_LEFT=11`, panels is off and listed unsupported; with 10 it is on. Building compact for 219 x 310 remains an owner option |
| B-02 | Fixed | With `md380 INSET_LEFT=3`: UI_THEME_PANELS=n and FONT_AA=n. With 2: on. The `boards.py` boundary check catches a board default that ignores the fit (M9) |
| DOC-02 | Fixed | PR 4b "a Home key can open Quick settings" is its own PR. PRs 5, 7 and 9d depend on it |
| DOC-03 | Fixed | `radioCoreTestThemeSelect`; M6 caught |
| B-03 | Fixed | GD-88 UI_SETTINGS=n is −1,308 B and DMR_ROAMING=n is −216 B against the default's delta. MD-380: −588 B and −104 B. The default tables are byte-identical to base (both icon sets, bits and descriptors). panelsIconsTest; M3 caught |
| DOC-01 | Fixed | uiFlowTestPanels runs 316 flows and passes. The old order fails 72 (M2). uiFlowTest passes. No budget changed in the diff |
| DOC-04 | Fixed | Spec, manual, IA and post reworded. Two code comments are left (logged) |
| B-05 | Fixed | The post names the language-table bytes |
| VC-04, VC-03, L-05 | Fixed | Lat and Lon kept as a pair on Status and Grid. Bars kept, labels thinned. es and fr layout check 0 |
| VL-03 | Fixed | "DTMF 5551234#" |
| VL-04 | Fixed | `expect:contrast` ≥ 4.5 in Day and Night on three classes. M7 caught |
| VL-05 | Fixed | Typed digits in `ui_col.edit`, readable Day and Night |
| VL-06 | Fixed | SFR and trunked Home, hints on and off: "Locked: hold * to unlock" on the bar |
| VL-07, DOC-06, DOC-07, DOC-08, L-07 | Fixed (docs) | Spot-checked |
| VL-08 | Fixed on full layouts | "Private call" shows. On compact, the name only (logged) |
| F-A1 | Fixed | fr "Moniteur…" and es keep "SK1", at rest and sliding. Layout check 0 |
| L-02 | Fixed (cut at end) | No overrun in es, it or fr. The cut loses fr ", muted" (logged) |
| F-A2 | Fixed | `dlfocus` is empty on an empty Call log, plain words on alternates. M5 caught |
| F-A3 | Fixed | M12 caught (6 failures) |
| L-03 | Fixed | fr and es `--sheets` exit 0 with no skips. `--ellipsis` exits non-zero on a failed script |
| B-04 | Fixed as decided | The row and its Find entry are hidden on compact and present on full. Done by the `ui_theme_t.shows` op (`panels_small`), with no radio test |
| F-A5, F-A6, F-A7, F-T1, T-01 | Fixed | M13, uiFlowTest Find flows, M10, M11, the layout night-hash check |
| P-01 | Fixed | 10 reads per 10 s on panels and original look, clock on or off. The icon and fix mark change at once when GPS is turned off on panels (≤1 s on the original look, as before). Clock appears and disappears with fix, search and off as at base. M4 caught |
| P-02 | Fixed | Code only, no test. Frames unchanged |
| L-06, L-10 | Open | Pre-existing upstream. The post says so |

## Decisions built as decided

- **Compact confirmations:** yes, apart from item 2.
- **Language above Theme:** yes. The `set_hidden` twin-row logic was checked on panels, original look, compact and
  full.
- **"3x3 Menu":** reworded.
- **Emergency contrast:** fixed. The GD-88 emergency frame changes as decided.
- **Call-line words:** match `ui_dmr_tx_word`, `ui_dmr_call_why`, `ui_air_call_why` and `ui_air_call_dst`, in the
  original look's words. The content difference is item 1.
- **GPS clock row:** hidden by a theme op.
- **PR 4b:** present.
- **Budgets:** the asserted budgets are the existing uiFlowTest numbers, unchanged. See logged item 3 on where they are
  documented.

## Regressions

- **Frames:** `fork-notes/tools/cc.sh` against `rf-base-step8` compared 2,939 frames; 158 differ (`logs/differs.txt`).
  All of them are decided changes:
  - **Settings > Display order:** `settings_display` in every palette, `settings_editor`, and `ref/*/set_g00_*`. This
    is the only change on the original-look classes 160x128, 220x176, 240x320, 320x240 and the ref profile renders.
  - **Panels call lines:** `tx_dtmf`, `tx_aprs`, `tx_private`.
  - **Contrast:** `emergency`, `freq_trim_typing`.
  - **Compact confirmations:** `zone_offer`, `zone_offer_ch`, `zone_delete`, `factory_reset`, `codeplug_foreign`,
    `channel_discard`.
  - **Compact GPS:** `position`, `gps_signal`, `gps_grid`.
  - **Sheets.**
  - **Profile timing shift:** profile `scan_actions` and `home_dual_on_b`. The profile prefix now takes 15 presses
    instead of 17, so the ages and the scan animation step shift.
- **Original-look states outside the gallery:** 80 renders compared, base against tip, of the not-played calls, TX
  states, P25/NXDN, emergency, trim, GPS pages, SFR lock and Old codeplug. They are identical, except:
  - `battery:0`, which is F-A7's intended 0%;
  - two scripts whose sim tokens are new.

  `ui_dmr_call_why` and `ui_dmr_tx_word` contain the same logic as the code they replaced.
- **Layout and ellipsis audits:** `uiSim --layout` checks 17,056 screens with 0 problems. `uiSim --ellipsis`: 271 cut
  texts at the tip against 283 at base. The removed entries are the compact confirmation bodies. The one change is
  `channel_tone_entry`, where "TX" was erased before and the value is shortened now.
- **print-config:** every board's default `print-config` and `print-unsupported` are identical to base.
- **Icon tables:** the default icon tables are identical (see B-03).
- **P-01:** no missed update (see the table).
- **Stack:**
  - GD-88: ui uses 1,664 B at its deepest, 204 B free (unchanged).
  - MD-380: ui deepest goes from 1,532 B to 1,548 B, 308 B free. Every task fits.

## Cost rule

| Build | ae986483 | 20a8bce1 | Note |
|---|---|---|---|
| DM-1701 | 711,016 | 711,064 | +48 B: shared fixes (see below) |
| MD-UV380 | 712,356 | 712,404 | +48 B: same |
| DM-32 with UI_THEME_PANELS=n | 785,716 | 785,812 | +96 B: same, on C-SKY |
| GD-88 with UI_SETTINGS=n / DMR_ROAMING=n | 784,132 / 785,912 | 785,028 / 787,900 | 0 warnings |
| MD-380 with UI_SETTINGS=n / DMR_ROAMING=n | 606,792 / 606,004 | 607,868 / 607,564 | 0 warnings |
| MD-380 default | 619,380 | 621,044 | |

The +48 B and +96 B, by symbol:

- `focus_drawn` and `ui_draw_list` (F-A2);
- `group_item` (F-A7);
- `reference_cell` (F-A3);
- `ui_app_tick`, +16 B on Arm and +26 B on C-SKY. This is P-01's rewrite of the shared GPS check. It is
  LTO-sensitive: removing the new `= { 0 }` didn't shrink the image.

None of it is panels code, so the rule holds. See logged item 4.

## Logged (not blocking)

1. **Compact private TX** shows only the contact's name, with no "Private" (`renders/c160-priv.png`). The original
   look on 160x128 says "Private 9991234". The test encodes this on purpose. The post's "a private call's type" has
   no compact caveat.
2. **L-02's end cut loses information in translation.** fr: "Réception sur B, en…" (muted). es: "Aún no se…". This
   goes to the short-form and native-speaker list.
3. **The Display flows' budgets** (Language 12/14, Backlight 10/13, Colors 6/7/6/8) are not in
   `docs/ux/task-flows.md`. They exist only in uiFlowTest; they are unchanged, not raised.
   - uiFlowTestPanels runs only the flows that contain "ok 8 1".
   - The other task flows run in the original look only. "No other budget broken by a look" was a one-off experiment.
4. **P-01 in builds without panels:** `ui_svc_gps_power()` is now called every tick, where it was once a second, in
   every build. The original-look path could stay as it was.
5. **Two code comments still say "A 3x3 grid" for the shared Menu:** `core/ui/ui_menus.c:83` and
   `tests/host/uiFlowTest.c:129`.
6. **`upstream-pr-plan.md` doesn't place the fix commits in the PR series.** Unplaced: the fit rule plus the
   `boards.py` check, the icon guards plus panelsIconsTest, uiFlowTestPanels, radioCoreTestThemeSelect, `SF_CONFIRM`
   and `ui_theme_t.shows`. Its 9d row still quotes `CONFIG_UI_THEME_PANELS ?= $(CONFIG_UI_COLOR)`.
7. **The compact confirmation page is not in the user manual** (it is in the spec and `panels-theme.md`). The spec
   says "other keys do nothing yet", but the code shows a "Not used here" toast.
8. **The `run-ui` posreads comment says "panels or not"**, but all three checks use panels classes. The original look
   passes by hand: 10 reads on 320x240.
9. **The reading page's bar shows Back only** while the hint says "Up/Dn more". OK jumps to the end. Nit.
10. **The post's Measured cost table** is flagged in its header as pending a refresh from the next full CI. Confirmed.
    Its DM-1701 and MD-UV380 figures are now 711,064 and 712,404.

## What ran

- **Per-commit check:** `fork-notes/tools/cc.sh rf-base-step8` at the tip.
  - uiSim: 0 warnings.
  - Frames: 158 differ, as above.
  - uiThemeTestPanels: FAILED (item 1).
  - uiPrototypeTest: OK.
  - GD-88: 801,536 B flash, 205,856 B RAM, 0 warnings, stack check OK.
- **Other host tests:**
  - uiFlowTest and uiFlowTestPanels pass.
  - uiFlowTestNoColor, uiFlowTestSatellite, panelsIconsTest, radioCoreTest, radioCoreTestThemeSelect, settingsTest and
    i18nTest pass.
  - uiThemeTestPanelsOriginal FAILED (item 1).
  - The `run-ui` posreads lines, fr `--sheets` and `--ellipsis`, and es `--sheets` pass.
  - The full `tests/host run` was not run.
- **Repros:** about 120 uiSim repros of the findings on all five panels classes, plus original-look controls
  (`qa-fixes/repro.log`, `renders/`).
- **Fit rule:** `print-config` and `print-unsupported` for 10 boards (base and tip), and fit-rule boundary probes on
  DM-32, MD-380, DB25-D and GD-88.
- **Firmware builds:** 16 builds and 2 stack checks (table above).
- **Checkers:** check_generic, check_doc_links, `i18n.py --check`, check_keys and `boards.py check`, all clean.
- **Mutations:** 13, all caught (`logs/mutations.txt`): M1–M13 as cited in the table.
- **Not run:** `ci-par.sh`, which runs separately. No radio was used and nothing was installed. All worktrees and
  build trees were removed.

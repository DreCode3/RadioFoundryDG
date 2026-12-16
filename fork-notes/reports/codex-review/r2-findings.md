<!-- Fork-only record. The screenshots and logs this report cites stay outside the repository, in
     rf-port-out/codex-review/ beside the checkout. -->

**Verdict: not ready.**

**Summary**

Of 39 original findings, 32 are fixed, 2 were fixed differently, 3 are partial and 2 were deferred by owner decision.  
Compact Panels can advance past an unread destructive warning, and clearing a pending zone offer while its text is open terminates the simulator.  
Two stock host targets fail the same played-caller fixture. The 26 targeted firmware builds linked without warnings and all 22 static stack checks passed.  
Fourteen new findings follow. The owner’s full CI and submission should wait for the blockers and the three incomplete original fixes.

## The 39 original findings

Severity is from the original review. Each ID links to its detailed reproduction and controls. The owner's revised decisions govern the verdicts.

| R1 ID | Original severity | R2 verdict | Reproduction at `20a8bce1` |
|---|---|---|---|
| VC-01 (`logs/compact/summary.md`) | blocker | PARTLY | The compact reader opens with Cancel/No as the safe choice, but OK can skip or accept covered warning text. See R2-01, R2-02 and R2-05. |
| VL-01 (`logs/large/summary.md`) | blocker | FIXED | Waiting, admitted, speech (destination and timer), and ending render distinctly in all 25 combinations of language and display class. Repeater wake also renders. |
| VL-02 (`logs/large/summary.md`) | blocker | FIXED | Played P25/NXDN calls show caller or destination. Muted calls explain encryption or a different talkgroup, including on the 158 px display. |
| B-01 (`logs/build/summary.md`) | blocker | DIFFERENTLY | DM-32UV explicitly requires 220 px for full Panels. At 219 px, automatic and explicit Panels-off images match byte-for-byte. The stock 220 px configuration retains both looks. |
| B-02 (`logs/build/summary.md`) | blocker | FIXED | At 157 × 127, MD-380 now disables Panels and font antialiasing. Its image matches the explicit off build. At 158 × 127 the Theme row returns. |
| DOC-02 (`logs/docs/summary.md`) | blocker | FIXED | PR 4b supplies the generic Quick assignment before its consumers. Its production and test hunks apply to upstream 5168a55d and pass 418 key-assignment assertions. |
| DOC-03 (`logs/framework/summary.md`) | blocker | FIXED | With the theme picker compiled, selector 3 survives a simulated restart with Panels either enabled or disabled. Both builds also preserve 0, 1, 2 and 255. |
| B-03 (`logs/build/summary.md`) | blocker | FIXED | Switching off settings removes eight masks and switching off roaming removes three on every tested board. Defaults preserve the pre-fix linked masks, descriptors and animation data. |
| DOC-01 (`logs/docs/summary.md`) | blocker | DIFFERENTLY | Moving the Display rows preserved the original Language, Backlight and Colors caps. All 624 independent replays met them. A separate compact confirmation budget fails in R2-07. |
| DOC-04 (`logs/docs/summary.md`) | blocker | FIXED | On the same drawable screen, keys 1–9 follow the documented order in both looks. Panels renders the grid and Original the list, as the revised proposal says. |
| B-05 (`logs/build/summary.md`) | blocker | FIXED | The Discussion now discloses the fixed-ID catalog exception. In the linked off images the 26 slots account for 58 bytes before alignment, consistent with “about 56 B.” |
| VC-04 (`logs/compact/summary.md`) | major | FIXED | Compact GPS Status and Grid show both coordinates together in Day/Night with hints enabled or disabled. Nine English Original GPS controls match R1. |
| VC-03 (`logs/compact/summary.md`) | major | FIXED | Signal bars survive both hint settings at 158 and 160 px. Removing the fallback makes the new GPS test fail at both widths. |
| VL-04 (`logs/large/summary.md`) | major | FIXED | Emergency instructions measured 12.56:1 contrast in Day and 15.91:1 in Night. |
| VL-03 (`logs/large/summary.md`) | major | FIXED | During FM transmit, entering two different DTMF sequences shows the respective digits in every tested class and language. |
| VL-08 (`logs/large/summary.md`) | major | PARTLY | The contact duplication is fixed. The two smallest English layouts omit “private” for an ordinary contact, and the 220 × 310 Italian label truncates before “privata.” |
| F-A1 (`logs/framework/summary.md`) | major | FIXED | French and Spanish long values preserve the SK1 label at rest, while sliding and after moving focus on 158 × 127. |
| L-02 (`logs/languages/summary.md`) | major | FIXED | The affected translated dual-watch strings now terminate or ellipsize within the pane. The French mute qualifier can fall after the ellipsis. |
| VL-05 (`logs/large/summary.md`) | major | FIXED | Typed trim digits measured 6.97:1 contrast in Day and 9.31:1 in Night across the tested classes and locales. |
| VL-06 (`logs/large/summary.md`) | major | PARTLY | Idle locked trunked and SFR Home show how to unlock. During locked trunked receive, both full layouts hide it and offer a PTT reply even when the radio refuses PTT. |
| F-A2 (`logs/framework/summary.md`) | major | FIXED | Empty lists clear debug-link focus, including a previously populated list filtered to zero. Multi-form row labels publish the displayed words. |
| F-A3 (`logs/framework/summary.md`) | major | FIXED | With a geometry-only override, inherited text begins at x=11 and x=81 inside cells starting at x=10 and x=80. |
| L-03 (`logs/languages/summary.md`) | major | FIXED | All five galleries complete. English and localized row selectors open the translated editor, and a deliberately missing selector makes the audit fail. |
| B-04 (`logs/build/summary.md`) | major | FIXED | The three compact Panels classes omit GPS clock from Display and Find. Both full classes expose it and show UTC with a fix. |
| DOC-06 (`logs/docs/summary.md`) | minor | FIXED | The Chinese manual corrects the board-specific startup default and links to the translated Home section. The replacement per-radio reference still lacks detail (R2-13). |
| DOC-07 (`logs/docs/summary.md`) | minor | FIXED | The manual and the four-call replay agree on two recent calls at 210 × 176 and one on the two smaller compact classes. |
| DOC-08 (`logs/docs/summary.md`) | minor | FIXED | The revised guide distinguishes accepted end ellipses from the checked middle cuts. The compact layout gate passed while the separate inventory listed 126 shortened strings. |
| F-A5 (`logs/framework/summary.md`) | minor | FIXED | A simulated cold start with RAM-only settings gets the new-radio talkgroup-order default, confirmed by settings read-back. |
| F-A6 (`logs/framework/summary.md`) | minor | FIXED | T9 searches for both “zones” and “channels” open the correctly labeled Zones destination, matching Menu 4. |
| F-A7 (`logs/framework/summary.md`) | minor | FIXED | Radio info shows 0% and 1% for a fitted battery and omits Battery when absent. |
| F-T1 (`logs/framework/summary.md`) | minor | FIXED | A real menu round trip restores the Night frame. Removing only Night restoration makes the new pixel assertion fail. |
| L-05 (`logs/languages/summary.md`) | minor | FIXED | Compact GPS prioritizes both coordinates with hints on. With hints off the used/seen count fits, and Signal retains its heading and bars. R2-11 covers Original. |
| L-06 (`logs/languages/summary.md`) | minor | WON'T FIX | Owner deferred the upstream mixed-CJK width defect. The same measured mixed string can still pass the auditor two pixels short. |
| L-07 (`logs/languages/summary.md`) | minor | FIXED | The guide now gives a 16-key stride and a 15-key maximum skip. All 1,227 IDs agreed with an independent lookup in each of five languages. |
| L-10 (`logs/languages/summary.md`) | minor | WON'T FIX | Owner deferred the upstream French age order. The repeated-call replay still shows “4s il y a” and “8s il y a.” |
| P-01 (`logs/compact/summary.md`) | minor | FIXED | Panels dropped from 210 to 10 position snapshots in ten simulated seconds. Minute and date rollover, lost and regained fix, and immediate power transitions passed. |
| P-02 (`logs/compact/summary.md`) | minor | FIXED | The scrolling probe removed 20 status-strip measurements per frame at the same frame/row/item counts. Total text-width calls across all changes rose from 1,930 to 2,230. |
| T-01 (`logs/languages/summary.md`) | minor | FIXED | The actual audit Night screenshot matches the standalone Night control and differs from Day. Removing the Night prefix fails the audit. |
| VL-07 (`logs/large/summary.md`) | minor | FIXED | The guidance now explains Commercial Home. Its default programmed-channel idle frame matches with Large text on and off in all 25 comparisons. |

## What ran and what remains unverified

- **Revision and isolation.** Reviewed `ae986483..20a8bce1` and the owner's Step 9 decisions using seven disposable worktrees pinned to `20a8bce15576a06cfcfb88722ba76a9f504c6b63`. Builds and temporary mutations ran there. All seven worktrees and their build trees were removed. The main checkout ended clean on `feat/gd88-gui` at its original HEAD. Fix commits (`logs/reference/fix-commits.log`) · Final checkout verification (`logs/reference/final-checkout.log`)
- **Firmware and cost.** Built all ten board defaults, the 12 individual off configurations for `UI_SETTINGS`, `DMR_ROAMING` and `UI_THEME_PANELS` across GD-88, DM-32UV, MD-380 and DB25-D, and four boundary-inset images. All 26 linked with zero warnings. All 22 default/switch-off stack checks passed, subject to R2-09. Default compiler configuration flags and linked default icon data matched the earlier evidence. Panels-off binaries had no Panels symbols and unchanged main RAM. Flash grew 96 B on GD-88, DM-32 and DB25-D and 48 B on MD-380, including shared code and version metadata. GD-88 retained 204 B of calculated UI stack headroom and MD-380 retained 308 B. Matrix (`logs/build/matrix.tsv`) · Cost, assets and fit controls (`logs/build/summary.md`)
- **Host and menu behavior.** Fresh normal and keep-going host invocations both exited 2. Subsequent UI recipe commands were exercised individually. The 65-case prototype suite, live UI tests and the 316-case Panels Display suite passed. Independently walked 100 Display row configurations and replayed 624 outcome-based paths across both looks, single-look builds, and GPS/battery variants. The Display caps remained 12/14 for Language, 10/13 for Backlight and 6/7/6/8 for Colors. Moving the rows back made the new test fail on 72 overruns. Removing its Display-only filter for exploration also exposed fixture and geometry assumptions, so only the independently replayed compact Start new case is reported. Host results (`logs/reference/host-keep-going.log`) · Individual commands (`logs/reference/ui-commands.tsv`) · Display evidence (`logs/docs/summary.md`) · Stock confirmation flows (`logs/reference/confirmation-budget.log`)
- **Rendering and languages.** All 2,059 committed English gallery PNGs, including sheets, reproduced pixel-for-pixel. Against the supplied step-8 set, 2,781 of 2,939 files matched and 158 differed. On the six canonical English Original classes only the five Display-related frames on each of four switchable classes changed. All 84 additional English Original controls matched R1. The localized GPS control found an Original exception missed by English (R2-11). Full galleries in English, Spanish, Italian, French and Chinese completed (9,907 PNGs including sheets). All 25 class/language ellipsis runs completed. Across 41,280 layout checks, navigation succeeded throughout. The layout checker emitted 245 diagnostics in 13 translated class/language pairs. Of 3,935 R1/R2 paired named Panels frames, 289 changed. The language evidence identifies the changed families and diagnostic counts per class. Pixel totals (`logs/reference/pixel-totals.log`) · 84 controls (`logs/reference/r1-controls.log`) · Language matrix (`logs/languages/summary.md`)
- **Focused visual, functional and performance checks.** Compared 1,175 Panels frames and 325 Original controls across five languages and five classes. Restoring the exact prior inline DMR mute logic produced identical pixels in 200/200 Original comparisons. Checked both Home profiles, voice/data/private calls, encryption, lock instructions, DTMF, emergency contrast, trim, real Night selection, coordinates, paging, safe focus and GPS cadence. Among 162 stock compact runs, the six offer-withdrawal cases terminated the simulator. Another 120 traces checked wrapping and navigation. Focused mutations caught the missing Night restore, ineffective Night audit, omitted GPS bar fallback, removed reader, older mask header, row-selector failure and misplaced Display rows. Home matrix and controls (`logs/large/summary.md`) · Compact traces (`logs/compact/summary.md`) · Storage, focus and geometry (`logs/framework/summary.md`)
- **Submission and limits.** Replayed the separate PR 4b generic key-assignment dependency on local upstream `5168a55d` (418 assertions). The plan assigns dependent production and test changes to later PRs. The full stacked series was not reconstructed. All 15 prepared Discussion images were checked. Its External review text overstates whole-text confirmation, private-call type and locked-trunked unlock behavior. Revise those lines to match the eventual fixes. The draft already flags its Measured cost table for replacement after the owner’s CI. Hardware, on-air activity, physical key timing, energy use, native-speaker validation and full CI were outside this run. No install, push or post was performed. PR 4b check (`logs/docs/recut.log`) · Submission evidence (`logs/docs/summary.md`)

## New findings caused by remediation

### R2-01 OK skips the line that says Start new erases contacts

- Severity: blocker
- Category: correctness
- Where: `core/ui/ui_app.c:2060`, `core/ui/ui_screens.c:3762`. Compact Panels, 158 × 127, active call.
- Caused by: 816f3a49
- What's wrong: The active-call strip leaves three text lines. OK jumps to the last viewport and omits intermediate lines. In Spanish, French and Italian the skipped line identifies the contacts that will be erased. An English zone offer similarly loses its out-of-band channel warning.
- Evidence / repro: In the stock Spanish simulator, receive a call and open Old codeplug → Start new. The first page shows lines 1–3, OK shows 5–7, and the next OK shows choices. Down from the first page reveals the missing fourth line. Spanish page sequence (`renders/compact/foreign-spanish-pages.png`) · English offer (`renders/compact/offer-english-pages.png`) · Wrapped-line trace (`logs/compact/paging.log`)
- Recommendation: Advance by no more than one visible page and require the final page to have been drawn before enabling choices.

### R2-02 Queued OK can dismiss a destructive warning before its first draw

- Severity: blocker
- Category: correctness
- Where: `core/ui/ui_app.c:2033–2060`, `core/ui/ui.c:217`. Factory reset, 158 × 127.
- Caused by: 816f3a49
- What's wrong: The reader initializes both line indices to zero. Until the first draw computes the last page, SELECT treats their equality as proof the warning has been shown. The production event loop can consume queued keys before painting.
- Evidence / repro: Two ordinary SELECT actions with UI ticks and no intervening paint opened Factory reset and advanced to its choices. The first visible frame was No/Yes. Normally paced input showed the warning. This interleaving was exercised in the host fixture. Timing trace (`logs/compact/timing.log`) · First visible frame (`renders/compact/queued-before-first-paint.png`)
- Recommendation: Track whether the final warning page was actually drawn. Clear that state on entry and on each page move. Preserve Back and the safe default.

### R2-03 Withdrawing a zone offer while its text is open terminates the compact simulator

- Severity: blocker
- Category: correctness
- Where: `core/ui/ui_menus.c:2034`, `core/ui/ui_app.c:2041`, `core/ui/ui_screens.c:3768`. All three compact classes, both palettes.
- Caused by: 816f3a49
- What's wrong: The initial screen checks whether an offer exists, but a later redraw still tries to render a body after the pending offer has cleared.
- Evidence / repro: With a pending offer open on its text page, withdrawing the offer through the stock simulator led to SIGSEGV in six runs. Original at the same size and compact Panels already showing choices recovered to “No share waiting.” Opening an offer suppresses its ordinary firmware timeout. The asynchronous import job can clear the offer, but occurrence on hardware is unverified. Stock runs and controls (`logs/compact/offer-expiry.log`) · Control summary (`logs/compact/summary.md`)
- Recommendation: Check the current offer on redraw. Exit the reader into the existing empty state when the offer disappears or is superseded, and retain a withdrawal regression case.

### R2-04 Two shipped host test targets fail the played-caller check

- Severity: blocker
- Category: tests
- Where: `tests/host/uiThemeTest.c:1622–1625`, `core/ui/themes/panels/panels.c:1461`. English Home, full and compact.
- Caused by: 20a8bce1
- What's wrong: The played-caller fixture leaves the codec unavailable. The corrected renderer displays the no-codec reason, while the test still expects “Joe”. This stops the normal host gate.
- Evidence / repro: A fresh host invocation returned 2. `uiThemeTestPanels` failed twice and `uiThemeTestPanelsOriginal` once. Setting only the codec-available field in the positive fixture made both pass with the same production renderer. Host log (`logs/reference/host.log`) · Second target (`logs/reference/ui-command-04.log`) · Fixture control (`logs/framework/fixture.log`)
- Recommendation: Set codec availability explicitly in the played-caller fixture. Keep a separate no-codec assertion, then rerun both unmodified host targets.

### R2-05 A message banner covers the warning while OK advances to the choices

- Severity: major
- Category: correctness
- Where: `core/ui/ui_screens.c:3804`, `core/ui/ui_app.c:2060`. English Old codeplug, 158 × 127.
- Caused by: 816f3a49
- What's wrong: A message banner occupies the warning's central lines. The reader accepts both the initial and final pages while the erasure consequence is obscured.
- Evidence / repro: Receive a message, open Old codeplug → Start new and advance twice with OK. The banner covers the warning at both stages and is still visible when the choices appear. Three stock frames (`renders/compact/banner-pages.png`) · Input and results (`logs/compact/controls.log`)
- Recommendation: Ensure the warning can be read without the overlay before accepting advancement. Keep Back available throughout.

### R2-06 Switching themes on compact screens returns focus to a different setting

- Severity: major
- Category: correctness
- Where: `core/ui/ui_menus.c:7159,8435`. Settings → Display, all three compact classes.
- Caused by: e80ffcfc
- What's wrong: The picker retains the numeric row index after the visible rows change. Selecting Original returns to Language. Selecting Panels returns to Large text, where another OK changes the persisted setting.
- Evidence / repro: Both directions failed on compact and returned to Theme on both full-layout controls. Reversing only the Language/Theme row move restored the correct focus on 158 × 127. Focus matrix (`logs/framework/switch-focus.log`) · Persisted-setting change (`logs/framework/focus-toggle.log`) · Row-order control (`logs/framework/focus-row-control.log`)
- Recommendation: Restore focus by the Theme row's identity after recomputing visible rows. Exercise both switching directions and the next OK.

### R2-07 The compact Start new flow exceeds its maintained two-press budget

- Severity: major
- Category: tests
- Where: `tests/host/uiFlowTest.c:937,1786`, `fork-notes/discussion-ui-themes.md:50`. English Old codeplug on the two smallest Panels classes.
- Caused by: 816f3a49 (reader), da6b6b3c / e80ffcfc (Panels test scope)
- What's wrong: The host flow budgets two presses after opening the confirmation. The new text page adds input on compact Panels, and the new Panels flow target selects only Display routes. The broader submission claim that task flows and their budgets hold in both looks is too strong.
- Evidence / repro: After the stock flow's setup, Down, OK writes nothing at 158 × 127. Saving requires OK, OK, Down, OK there, and three presses at 160 × 128. The 210 × 176, full and Original controls save in two. This is a limit in the maintained host flow. The eight published Display caps all passed. Stock replay with writes and counts (`logs/reference/confirmation-budget.log`) · Display test mutation (`logs/docs/budget-mutation.log`)
- Recommendation: Preserve complete warning disclosure. Settle the compact confirmation budget explicitly with the owner, exercise the accepted behavior in the Panels target, and align the Discussion claim.

### R2-08 The prepared Discussion screenshot still shows Theme as the first Display row

- Severity: major
- Category: submission
- Where: `fork-notes/discussion-ui-themes.md:6,139`, `rf-port-out/discussion/README.md` attachment 09. English 220 × 310 Panels Day.
- Caused by: e80ffcfc
- What's wrong: Both the prepared image and its caption describe the old row order. Posting the supplied package would contradict the text announcing the change.
- Evidence / repro: Compared all 15 attachments with the pinned sources. Only 09 differed. An independent stock render matched the current committed Display image byte-for-byte. Packaged screenshot (`renders/docs/discussion-09-before.png`) · Current screen (`renders/docs/discussion-09-current.png`) · All 15 results (`logs/docs/attachments.log`)
- Recommendation: Replace attachment 09 and update its caption before posting.

### R2-09 Two new indirect calls are missing from static UI stack accounting

- Severity: minor
- Category: tests
- Where: `core/ui/ui_theme.h:264`, `core/ui/ui_menus.c:7508`, `core/ui/ui_app.c:2041`. Four Panels board defaults.
- Caused by: 78493833 and 816f3a49
- What's wrong: The checker leaves the new theme visibility callback unresolved on all four boards. MD-380 LTO also misses the nested confirmation-body callback. The reported fit therefore omits paths whose future growth matters.
- Evidence / repro: Unresolved calls increased from 59 to 60 on GD-88 and from 59 to 61 on MD-380. Supplying the visibility target on GD-88 and making the body call explicit on MD-380 each resolved its respective edge without changing reported headroom. No overflow was observed. Board comparison (`logs/build/stack-edge-compare.txt`) · GD-88 control (`logs/build/stack-edge-control.txt`) · MD-380 control (`logs/build/confirm-edge-control.txt`)
- Recommendation: Express the calls in a form the checker resolves or teach it their targets. Verify the normal and LTO reports include both paths.

### R2-10 The fit test derives its expected minimum from the code it checks

- Severity: minor
- Category: tests
- Where: `tools/boards.py:632`, `Makefile:60`. DM-32 full-layout boundary.
- Caused by: f702fdae
- What's wrong: The test walks both sides of the boundary reported by make. Changing the boundary itself can make both code and test agree on an unusable configuration.
- Evidence / repro: Restoring the erroneous 158 × 127 minimum returned an empty problem list for DM-32 while a left inset of 11 again enabled an unusable theme. With the pinned expression the same inset disables Panels. Mutation evidence (`logs/build/mutations.txt`)
- Recommendation: Assert independently specified 220 × 200 and 158 × 127 boundaries for the relevant board types and one pixel below each axis.

### R2-11 The compact GPS change also modifies Chinese Original frames

- Severity: minor
- Category: visual
- Where: `core/ui/ui_gps.c:191–195`. Original Chinese GPS Status, switchable 158 × 127 and 160 × 128.
- Caused by: 43515f34
- What's wrong: The text fitter is guarded by Panels being compiled in. Switching to Original still changes the last glyph of the satellite count to an ellipsis, outside the permitted Display-order frame changes.
- Evidence / repro: Compared against the same binary configuration with only the former GPS implementation restored. Only the satellite-count line changed: 62 pixels at 158 × 127 and 74 at 160 × 128. The pre-existing long wording is separate. Native-frame comparison (`renders/languages/original-gps-comparison.png`) · Control inventory (`logs/languages/gps-original-control.json`)
- Recommendation: Gate the fitting behavior on the active layout and add a switched-to-Original frame control, or document an explicit owner exception.

### R2-12 Full Panels Home repeats the no-codec warning in two places

- Severity: minor
- Category: visual
- Where: `core/ui/themes/panels/panels.c:1461`, `core/ui/ui_screens.c:2606`. Both full layouts, Hint row enabled.
- Caused by: 20a8bce1
- What's wrong: The new activity line and the existing Home hint both display “No codec: voice off”. The duplicate consumes space in the call pane.
- Evidence / repro: An incoming group DMR call with the codec unavailable reproduced the duplicate in all five languages. English full frame (`renders/large/320x240iR10-panels/en/panels/dmr_nocodec.png`) · State traces (`logs/large/matrix.jsonl`)
- Recommendation: Suppress the redundant hint when the active call line already explains the muted audio. Use the shared call state so the behavior holds in translation.

### R2-13 The revised Chinese Display instructions promise a clock row on compact radios

- Severity: minor
- Category: docs
- Where: `docs/i18n/zh/user/17-settings.md:36,43,50`, `core/ui/ui_menus.c:7507`. Chinese Settings → Display.
- Caused by: 0708c951 and 78493833
- What's wrong: The rewritten instructions say GPS-equipped radios expose the clock row. Compact Panels intentionally hides it. The same chapter's new per-model theme-default reference leads to a Chinese page with no per-model theme defaults.
- Evidence / repro: With GPS present, Brightness immediately follows Day/Night on all three compact classes. Full Panels inserts GPS clock there. The linked localized Radio Reference supplies no theme defaults. Row walks (`logs/docs/display.log`) · Documentation checks (`logs/docs/summary.md`)
- Recommendation: Translate both the full-layout and GPS conditions. Supply the per-model defaults in the linked Chinese reference or point to the maintained English table.

### R2-14 Original now queries GPS power on every UI tick

- Severity: minor
- Category: performance
- Where: `core/ui/ui_app.c:2880`. GPS-enabled Original, both a reference display and an explicit theme switch.
- Caused by: 3510de27
- What's wrong: Moving the power query ahead of the once-per-second position check adds work on every tick in Original. The high-frequency check supports immediate Panels clock transitions, a feature Original does not draw.
- Evidence / repro: In ten simulated seconds the pin made 200 power queries and 10 position snapshots on each Original control. Restoring the previous power-query cadence for Original only produced 10 and 10, preserving Panels at 200 and 10. No hardware CPU-time or energy measurement was made. Counters (`logs/reference/power-calls.log`) · Isolated control (`logs/reference/power-calls.py`)
- Recommendation: Retain per-tick power detection for the look that needs immediate updates and query at the icon refresh cadence in Original.

## Outside scope

The owner deferred L-06 and L-10. Native-speaker sign-off remains open. Spanish and Italian trunked idle “No calls heard yet” overflow also reproduces with the previous footer code. The 245 translated layout diagnostics include existing cuts and newly reachable screens. The evidence identifies individual regressions where a matched control attributes them to the remediation. Prior-footer control (`logs/large/old-footer.log`) · Localized diagnostics (`logs/languages/summary.md`)

## Questions for the owner

1. The compact warning must be fully readable before Start new is actionable. Does the two-press host subflow need a different interaction that preserves that limit, or should a compact exception be documented and tested? The published Display budgets can stay as they are.
2. Should the Chinese Original GPS frame retain the R1 pixels, as the prompt requires, or is its new ellipsis an intentional exception? R2-11 identifies the exact images for that decision.

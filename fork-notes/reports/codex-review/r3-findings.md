<!-- Fork-only record. The screenshots and logs this report cites stay outside the repository, in
     rf-port-out/codex-review/r3/ beside the checkout. -->

**Verdict: not ready.**

**Summary**

The original crash on withdrawal is fixed, but a replacement zone offer can still be imported without showing its warning. Two queued OK presses can also send a crash report before the choices appear.  
The documented compact press counts held in 162 independent replays. The new exact-count test still passes when all five expected zone-offer counts are set to zero.  
The complete host suite passed. The English pixel comparison produced exactly the expected 162 differences, and GD-88 retained its required 204 B of calculated UI stack headroom.  
Of the ten findings detailed below, one is a blocker, three are major and six are minor. Several concern states absent from the standard gallery.

## Item verdicts

Reviewed `20a8bce1..d4fd26f3`. Each verdict applies to the stated R3 requirement. An adjacent issue has its own entry where the original reproduction now passes.

| Item | R3 verdict | Observed result and evidence |
|---|---|---|
| VC-01 · Original destructive confirmation | FIXED | The compact Old codeplug reader discloses what Start new erases and the backup advice before focusing Cancel. Back and digits made no write. Stock scenarios (`logs/compact/stock-cases.json`) |
| R2-01 · OK skips warning lines | FIXED | Every wrapped line appeared in all ten language/dialog combinations on 158 × 127 under active RX, including the Spanish line naming contacts. Page sequences (`logs/compact/page-coverage.json`) |
| R2-02 · OK before first or final warning paint | FIXED | Queued OKs on entry and between text pages cannot bypass an undrawn warning page. There is a separate gap between the final text and the choice screen (R3-02). Stock and queued controls (`logs/compact/summary.md`) |
| R2-03 · Withdrawn and replaced zone offers | PARTLY | Withdrawal now closes to “No share waiting” on all three compact classes. A changed, visibly different offer restarts an open reader. New offers can inherit the choices, empty state, or page position of the old one (R3-01). Replacement evidence (`renders/compact/replacement-after-empty.png`) |
| R2-05 · Banner covering warning | FIXED | Three OK presses under an active message banner did not advance the reader. Progress resumed from the same position after the text was visible. Stock cases (`logs/compact/stock-cases.json`) |
| QA blocker 2 · Crash-report question | FIXED | Both small displays show the recipient before offering Send report or Not now. Crash log opened normally from the menu. R3-02 concerns acting before the choices are drawn. Paired frames (`renders/compact/queued-crash-decision.png`) |
| R2-07 · Exact compact press budgets | PARTLY | From the open question, Start new required 4 presses on 158 × 127, 3 on 160 × 128, and 2 on 210 × 176, full layouts and Original. The exception is documented. The exact-count guard misses a removed reader and wrong expected counts (R3-04). Independent counts (`logs/docs/counts.log`) · Negative test (`logs/docs/wrong-count.log`) |
| R2-06 · Focus after switching themes | FIXED | Both directions returned to Theme on all ten switchable simulator geometries. Another OK reopened the picker and preserved Large text. Removing focus relocation failed the test. Focus matrix (`logs/framework/focus.log`) |
| R2-04 · Played-caller host fixture | FIXED | Both stock theme binaries pass with an explicit available-codec fixture and separate unavailable-codec case. Reverting the fixture breaks its test. Mutation results (`logs/large/mutation-results.log`) |
| QA blocker 1 · Unplayed calls | PARTLY | DMR shows caller first and reason second. TG 91 fits for the original caller on all classes. On the two smallest displays a seven-digit ID loses even TG 3100. The technical spec permits that fallback, while the brief and manual promise both (R3-07). P25/NXDN keep reason before destination. Call matrix (`logs/large/summary.md`) · Numeric-ID cases (`logs/large/numeric.log`) |
| R2-12 · Duplicate no-codec warning | FIXED | In the tested no-codec DMR call the reason appears once. Restoring the duplicate fails the new test. Host cases and mutation (`logs/large/summary.md`) |
| New decision · Long and short reasons | PARTLY | The small classes select short forms when necessary and full landscape retains the long reason. Full Italian and Spanish portrait use compact wording for some reasons (R3-05). Portrait pairs (`renders/languages/dm32-long-control.png`) |
| VL-06 · Locked trunked receive | FIXED | Both full layouts keep the unlock instruction while receiving and omit the PTT reply when it is refused. Reverting the locked-call branch fails the tests. Full-layout frames (`renders/large/locked-trunk.png`) |
| VL-08 · Private TX type and target | PARTLY | Both small classes now show the type, and Italian portrait displays “Chiamata privata” in full. On the small classes a longer contact can disappear completely (R3-03). Target comparison (`renders/large/private-target.png`) |
| R2-11 · Original GPS | FIXED | All four affected Chinese Original GPS frames again match their pre-fit controls at every pixel, including the switchable 158 × 127 class. Dimensions and digests (`logs/languages/gps-restore.json`) |
| R2-14 · Original GPS power reads | FIXED | Original again reads GPS power ten times in ten seconds; Panels retains next-tick transitions. The extra second read on Panels refresh ticks is a separate cost (R3-10). Counters and transitions (`logs/framework/summary.md`) |
| R2-09 · Stack checker edges and margin | FIXED | The normal and LTO target maps resolve both callbacks, including 14 body targets. GD-88 and MD-380 each report 59 unresolved calls overall, with 204 B and 308 B UI headroom respectively. Target maps and builds (`logs/build/summary.md`) |
| R2-10 · Independent fit boundaries | FIXED | Full 220 × 200 and compact 158 × 127 each passed at the threshold and disabled Panels one pixel below on either axis. The original looser-minimum mutation now fails. Boundary runs (`logs/build/fit.txt`) |
| R2-08 · Discussion attachment 09 | FIXED | All 15 packaged images match. Attachment 09, its committed source and a fresh portrait render are byte-identical, and its caption reflects the new order. Attachment comparison (`logs/docs/attachments.log`) |
| R2-13 · Chinese Settings and radio defaults | FIXED | The manual names both GPS and full layout. The linked per-radio table matches eight board configurations, with the row present only on the two full Panels controls. Board and menu checks (`logs/docs/zh-radio.log`) |
| Docs · Reader manual, budgets, External review and PR placement | PARTLY | The compact reader and per-page exception are documented. The post overstates exact test coverage and caller/TG visibility. Three product commits have no PR placement (R3-04, R3-07, R3-08). Submission audit (`logs/docs/summary.md`) |
| Frame changes and Original exceptions | PARTLY | The expected 162 English differences match exactly. The approved Chinese Original idle hint is confirmed. Narrow Chinese TX refusal also changes, and SFR can show the changed hint during RX (R3-06). Exact gallery set (`logs/reference/exact-set.log`) · Original controls (`logs/large/original-control.log`) |
| Panels-off cost · DM-1701 | FIXED | Matched-stamp builds measured 711,064 B at R2, 711,048 B before short forms, and 711,128 B at R3. R2 to R3 adds 64 B in read-only data with unchanged total text and RAM and no Panels or selection symbols. Per-symbol and catalog analysis (`logs/build/summary.md`) |

## What ran and what did not

- **Stock host and English frames.** The normal host suite exited 0, including both formerly red theme targets, the 469-case Panels flow target, 67 prototype tests and six live simulator tests. The snapshot gallery, 940 profile/reference runs and English layout check succeeded. Against step 8, 2,777 of 2,939 files were identical. The 162 differences are the previous 158 plus exactly the compact `crash_prompt` and `tx_private` frames at 158 × 127 and 160 × 128. All 2,059 committed English PNGs and sheets and 84 additional R1 Original controls reproduced. Host log (`logs/reference/host.log`) · Exact inventory (`logs/reference/exact-set.log`) · Four added changes (`renders/reference/four-new-gallery-changes.png`) · R1 controls (`logs/reference/r1-controls.csv`)
- **Languages and live call screens.** Ran 55 layout and 55 ellipsis audits covering five languages and eleven display classes. The layout checks examined 84,624 screen states and reported 1,796 diagnostics. On the five Panels classes, all 245 diagnostics over 41,280 screens matched R2. Across 4,535 paired localized Panels gallery cells, 15 changed, confined to compact crash/private frames and Italian portrait private TX. Additional receive, refusal, private-call, lock, profile and Original tests found differences the named gallery misses. Language inventory and limits (`logs/languages/summary.md`) · Detailed Home controls (`logs/large/summary.md`)
- **Interaction and test strength.** Ran 154 stock compact-reader cases, ten complete wrapped-text traversals, 162 independent confirmation/outcome checks and the focus/GPS controls. Checked Back, Up/Down, the knob, numbered actions, queued OK, message banners, replacement, withdrawal, fix loss and recovery. Mutations that restored the page jump, removed the warning paint guard, reversed Theme focus repair, broke the played-caller fixture, reintroduced the duplicate hint or reinstated the wrong fit minimum were caught. Two independent zone-budget mutations and removal of replacement detection survived their claimed regression tests. The TX-denied state was injected in a host fixture because stock simulated PTT lacks that refusal. Reader tests (`logs/compact/summary.md`) · Budget controls (`logs/docs/summary.md`) · Refusal comparison method (`logs/reference/summary.md`)
- **Build and cost.** Nine targeted R3 firmware links and stack checks passed. These covered five board defaults plus separate Panels-off and Settings-off configurations on GD-88 and MD-380. Verified the normal and LTO callback targets and compared 5,676 DM-1701 symbol groups per matched build. Linked English/Spanish catalog text grew by 34/35 B. The intermediate 711,048 B figure in the plan is accurate for its stated revision. The Discussion already reserves the cost-table refresh for the owner’s full CI. Build matrix and controls (`logs/build/summary.md`) · DM-1701 symbols (`logs/build/dm1701-symbols.tsv`)
- **Scope and cleanup.** Reviewed the inclusive candidate tip `d4fd26f315bce301a158394f9a83a4ede90ed364`. The only difference from `25e7fa83` is the owner-decision text in `fork-notes/gui-plan.md`. Full CI, hardware, over-the-air operations, energy or latency measurements, and native-speaker sign-off were outside this check. The PR placement review was a file/commit audit, without reconstructing the stacked PR series. All review worktrees and their build directories were removed. The main checkout ended clean on `feat/gd88-gui` at the original HEAD, with the same `stash@{0}` object. Final checkout verification (`logs/reference/final-checkout.log`)

## New findings caused by these fixes

### R3-01 A replacement zone offer can be imported without reading its warning

- Severity: blocker
- Category: correctness
- Where: `core/ui/ui_app.c:2060,2066,2098,3067`, `core/ui/ui_menus.c:1995,2006`. Compact Panels, Messages → Zone offers.
- Caused by: 37f8d381, revised in ecf50d78
- What's wrong: The reader compares a hash of the displayed body only during drawing. Once the choices or the empty state are open, a new pending offer can inherit that state. Offers with identical descriptions can also retain the prior page position despite having a new serial.
- Evidence / repro: In the stock simulator, open one offer, advance to its choices, receive a different offer, dismiss the notification and choose Import. The second offer is imported without its warning. Withdrawing the first offer before the second arrives also reproduces it. A separate interleaving delivered the new service offer immediately before SELECT and observed the import count advance. Stock cases (`logs/compact/stock-cases.json`) · Service and input trace (`logs/compact/probe.log`) Removing changed-body detection entirely also left the supplied reader test green. Mutation (`logs/compact/mutation.log`) · Replacement screenshots (`renders/compact/replacement-after-empty.png`)
- Recommendation: Bind both the reader and its choices to the offer serial. Revalidate it before handling input as well as on redraw. Withdrawal should show the empty state, and every new serial should start at page one.

### R3-02 Queued OK presses can send a crash report before the choices are ever drawn

- Severity: major
- Category: correctness
- Where: `core/ui/ui_app.c:2097–2106,2593`, compact crash-report prompt and zone-offer reader.
- Caused by: 37f8d381
- What's wrong: The final warning page must be painted, but switching to the choices immediately enables their selected action. A second queued OK can activate the affirmative default before the operator sees “Send report / Not now.”
- Evidence / repro: On the stock compact simulator, `crash:ask wait:2500 queued:ok,ok` proceeds from the painted text directly to the simulated send. With one OK the two choices appear. The host input trace records no intervening paint in the two-press case. Stock case matrix (`logs/compact/stock-cases.json`) · Input trace (`logs/compact/probe.log`) Paired stock frames (`renders/compact/queued-crash-decision.png`)
- Recommendation: After leaving reading mode, require a paint of the current choices before accepting activation. Preserve Back/cancel and add a regression that verifies no send or import before that paint.

### R3-03 Private TX can hide the entire target name on both 160 px classes

- Severity: major
- Category: visual
- Where: `core/ui/themes/panels/panels.c:1487–1502,1607`, private DMR TX on 158 × 127 and 160 × 128.
- Caused by: f2999150
- What's wrong: The call type is now present, but the word-boundary fitter can discard the entire contact name. The R2 image still identified that contact. The owner specified a type followed by a recognizable name.
- Evidence / repro: With the simulator's ordinary long-contact fixture, English shows “Private to…” for Christopher Wood. Spanish, Italian and French also lose the name. Short contacts and the Italian full-portrait type now pass. Pixel and text evidence (`logs/large/summary.md`) · Call-state matrix (`logs/large/matrix.jsonl`)
- Recommendation: Reserve room for recognizable target characters. Fit the translated prefix and target separately, then use an end ellipsis within the target. Assert that a long known contact retains identifying text.

### R3-04 The exact-budget test passes even when every zone-offer page count is wrong

- Severity: major
- Category: tests
- Where: `tests/host/uiFlowTest.c:1740,1819,1848,1858,1909`, `docs/ux/task-flows.md:440`, `fork-notes/discussion-ui-themes.md:51,164`.
- Caused by: 9b0b35ba (test), 87d63bac (coverage claim)
- What's wrong: The test supplies the expected number of OKs, then counts those same keys. It drops the zone-offer flow’s only outcome assertion, so successful import and remaining on the unread warning both pass.
- Evidence / repro: Changing all five expected page counts to zero still passed all 469 cases against untouched firmware. The direct simulator stayed on the offer. Separately, removing every actual zone-offer reading page also passed all 469. The stock runtime passed 162 independent page-state and outcome checks. Wrong expectations (`logs/docs/wrong-count.log`) · Missing reader mutation (`logs/docs/budget-negative-control.log`) · Actual outcomes (`logs/docs/counts.log`)
- Recommendation: Assert the reader before each expected OK, the choices after the last page, and the resulting import or send. Cover Factory reset or narrow the claim that every confirmation is guarded.

### R3-05 Full portrait Panels uses compact call-reason wording

- Severity: minor
- Category: visual
- Where: `core/ui/themes/panels/panels.c:1369–1403,1542`, 220 × 310 DM-32UV, both Home profiles.
- Caused by: cc950cc5
- What's wrong: The same one-line fitting policy is applied to the full portrait layout. When its long translation exceeds the available line, the screen takes the compact form and loses the explanation the full layout was meant to retain.
- Evidence / repro: Italian encrypted DMR, P25 and NXDN show “Cifrata”. Italian other-TG/no-codec and Spanish no-codec also use their short forms. The 310 × 240 full controls retained the long forms. Localized controls (`logs/languages/summary.md`) · Home text boxes (`logs/large/matrix.jsonl`) The pre-change Italian P25 frame displayed the complete long reason on two lines. Portrait comparison (`renders/languages/dm32-long-control.png`)
- Recommendation: Preserve the full reason on both full layouts. Use a smaller type size or additional space where necessary, and assert the actual Italian and Spanish wording in portrait.

### R3-06 Reason alternatives change Original beyond idle and truncate full Panels TX refusal

- Severity: minor
- Category: visual
- Where: `core/ui/ui_screens.c:1584,2525` and `core/ui/themes/panels/panels.c:1196,1461`. Original Chinese on narrow radios and full Panels, including 310 × 240 English. See also `core/ui/ui_screens.c:2610–2617` for the shared Home hint.
- Caused by: cc950cc5
- What's wrong: A TX refusal now returns a string containing both reason alternatives. Original selects the short form on narrow Chinese screens. Panels’ end fitter can count the encoded variants and cut text even where the complete long form fits. Both effects occur on the TX-refusal line.
- Evidence / repro: Compared 80 matched cases with only the denial wording expanded to its R2 long form in the control. Twelve frame pairs differed. English full Panels changes from “No codec: voice off” to “No codec: voice…”. Chinese Original also changes on 158 × 127, 160 × 120 inset geometry, and mono. The candidate idle hint was identical in the two builds. The probe supplied the production no-codec denied state, which stock simulated PTT does not generate. Native frame pairs (`renders/reference/tx-refusal-comparison.png`) · Trace and method (`logs/reference/summary.md`) Independent two-revision comparison (`logs/large/summary.md`) The Chinese SFR Home control also changes the same hint while RX and −71 dBm are visible. This is the same hint component in another radio state. SFR and idle frames (`renders/large/original-home-hints.png`)
- Recommendation: Return a concrete long form for TX refusal. Limit receive-reason alternatives and the approved Original idle hint to their intended consumers. Add full Panels and Original TX-denial frame controls. Clarify whether the approved Chinese Home hint also covers SFR with active reception.

### R3-07 The manual and Discussion promise a talkgroup where the spec permits caller alone

- Severity: minor
- Category: docs
- Where: `docs/user/06-home-screen.md:32–36`, `fork-notes/discussion-ui-themes.md:135–136`, `docs/spec/ui.md:1082–1085`, `core/ui/themes/panels/panels.c:1411–1433`.
- Caused by: f1e49908 (fallback), 8b334949 and 87d63bac (claims)
- What's wrong: The code and technical specification deliberately omit the talkgroup if both IDs cannot fit. The R3 brief, manual and post describe caller plus talkgroup without that qualification.
- Evidence / repro: A seven-digit caller, `rx:3101234,3100,e`, loses TG 3100 on both 160 px classes. Changing the destination to 310123 also removes it on full portrait. With two eight-digit IDs, only full landscape shows both. The ordinary Q1ABC/TG 91 case passes on every class. Stock seven-digit cases (`logs/large/numeric.log`) · Matched text boxes (`logs/large/matrix.jsonl`)
- Recommendation: Confirm the intended fallback with the owner. If caller alone is acceptable, state the condition in the manual and Discussion. If the talkgroup must remain visible, allocate room and test two long numeric IDs.

### R3-08 The upstream PR plan leaves three product commits unassigned

- Severity: minor
- Category: submission
- Where: `fork-notes/upstream-pr-plan.md:286–316`, placement table for `ae986483..HEAD`.
- Caused by: 87d63bac, followed by a259dc8d, cc950cc5 and 25e7fa83
- What's wrong: The table omits the final reason renderer, language-catalog and host-test changes, their public documentation, and a catalog reorder. Following the plan as written can leave the submitted code and manual on different revisions.
- Evidence / repro: Compared every non-merge commit in the stated range touching non-fork product files with the complete plan. The only missing commits were `a259dc8d`, `cc950cc5` and `25e7fa83`. Commit and file inventory (`logs/docs/pr-placement.log`)
- Recommendation: Assign the code, tests and docs to named PRs and state where catalog ordering should be applied or regenerated.

### R3-09 Saving an ordinary picker rescans the entire settings group

- Severity: minor
- Category: efficiency
- Where: `core/ui/ui_menus.c:8440–8442,7545`, Settings value pickers in selector-enabled builds.
- Caused by: 24973170
- What's wrong: The focus fix looks up each visible row twice after every successful pick. Each lookup starts at the beginning of the group and the loop continues after finding the row. This adds work to settings whose position never changed.
- Evidence / repro: The new loop made 265 extra visibility checks on Backlight and 153 on SK1. Fixing actual Theme focus required 283 checks. A single-pass Theme-only control used nine, skipped both ordinary scans, and passed the unmodified focus regression. Input latency was not measured. Counts and controls (`logs/framework/picker-cost.log`)
- Recommendation: Run focus relocation when visible rows change, traverse the group once and stop at the selected descriptor.

### R3-10 Panels queries GPS power twice on refresh ticks

- Severity: minor
- Category: performance
- Where: `core/ui/ui_app.c:2930,2936`, Panels GPS icon/clock refresh.
- Caused by: 4523ba9a
- What's wrong: The per-tick transition check and the once-per-second refresh each call the same power accessor on a refresh tick. Original’s corrected cadence is preserved.
- Evidence / repro: Ten simulated seconds at 20 ticks/s produced 210 power reads on Panels and 10 on Original. Reusing the current tick's sample reduced Panels to 200, with position counts and all observed transition, fix and clock outcomes unchanged. Cadence matrix (`logs/framework/gps-counts.log`) · Transitions and reuse control (`logs/framework/summary.md`)
- Recommendation: Reuse the transition check's power sample on refresh ticks. Retain once-per-second sampling in Original and immediate transitions in Panels.

## Outside scope

The localized layout diagnostic totals include previously observed cuts and the known mixed-CJK width limitation. Native-speaker review remains outstanding. The board-fit test also still skips a board if a stricter production minimum turns its factory default off before the test begins. That early return predates this round. Language comparison (`logs/languages/summary.md`) · Fit mutation and scope (`logs/build/summary.md`)

## Questions for the owner

1. Is the technical spec's caller-only fallback acceptable when two IDs do not fit, or must Panels preserve a visible talkgroup on every unplayed group call? The manual and Discussion currently promise both.
2. Does the Chinese Original hint exception also cover the same hint on an SFR screen during reception? The TX-refusal message in R3-06 is a separate line with its own evidence.

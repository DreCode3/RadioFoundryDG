<!-- Fork-only record. Evidence this report cites stays outside the repository, in rf-port-out/fable-verify/. -->

# Adversarial verification, round 1

Commit checked: `0f8df171` (`feat/gd88-gui`), fixes `ae990310..0f8df171`. Read-only: nothing in the repository was
changed. All runs were in a worktree pinned to `0f8df171` (`rf-work.noindex/fable-vfy`) and scratch copies of it.

## Verdict: NOT CORRECT

The fixes themselves do what they say. Every consent attack on the compact reader and the offer screens that goes
through the code this round changed was refused, no crash or sanitizer report came out of 4,704 withdrawal runs, the
original look is byte-identical to `ae990310`, and the cost rule holds. Three things keep the verdict from CORRECT:

1. Two sequences still act without the user having seen what they decide on (N-01, N-02). Both exist at `ae990310`
   too; neither is caused by this round. They are blockers by the severity rule given for this check.
2. A refused PTT is still cut on the full portrait layout in Spanish, Italian and French for the SFR repeater reason,
   which the plan's "a refused PTT on the full layouts" does not except (N-03).
3. R4-02 is only partly closed: the whole shipped suite passes with every confirmation choice but the first one
   invisible (N-04).

## The items

| Item | Verdict | Evidence |
|---|---|---|
| R3-01 Replacement offers | FIXED | Codex's nested repro (`zoneoffer:9991234 ctx rows 2 zoneexpire wait:1500 zoneoffer:9995678 ctx back back 1`) imports nothing on the three compact classes in en, es, it, fr (page 1 again); on the full layouts and zh 210 x 176 the newer text is drawn whole with its choices before `1` acts. Queued variants (`queued:back,back,1`, `queued:back,back,ok,ok`) import nothing on all five panels classes in five languages. Replacement behind Quick, behind Preview, behind Add to zone, under the offer banner, after the empty state, with the same text: all refused (about 600 runs). Mutants "no `confirm_level` in `confirm_new`", "fast path ignores the level", "`offer_select` takes any offer", "Add to zone takes any offer", "same text, new serial is the same offer" all fail `uiPrototypeTest.py` |
| R3-02 Draw choices before acting | FIXED in panels; see N-05 for the original look | `crash:ask queuedopen:ok`, `queuedopen:ok,ok,1`, `queuedopen:1`, `zoneoffer:9991234,c queued:ctx,1`, `queued:ctx,3`: nothing sent, imported or rejected on five panels classes in five languages. Mutants "fresh rows seen at open", "rows take keys unseen", "last page keeps seen" fail the suite |
| R3-05 Short reasons on the 160 px classes only | FIXED | `panels.c:1370-1374`; the mutant restoring `< PANELS_FULL_W` fails 3 tests |
| R3-06 Original preserved, full Panels refusals whole | PARTLY | Original: see "Original look" below. Panels: generic, no-codec, RX-only, time-out and keypad refusals are whole on both full layouts in en, es, it, fr, zh (`expect:cuts=0 expect:layout=0`). The SFR repeater refusal is drawn off the screen on 220 x 310 in es, it, fr (N-03) |
| R3-08 PR placement | FIXED | Every product commit in `ae986483..0f8df171` is named in `upstream-pr-plan.md` (only the three merge commits are not) |
| R4-01 One read per draw | FIXED | `confirm_draw` reads the body once and passes it on (`ui_app.c:2123-2139`). The mutant that reads twice fails 5 tests. 4,704 runs under ASan + UBSan (`zonegone:0..10` x 10 key sequences x zone and channel offers x 8 classes, both looks, en and zh): no report, no crash |
| R4-02 Budget checks | PARTLY | "No choice drawn" now fails 91 flows and "Use anyway answers Cancel" fails 19 + 10. "Only the first choice drawn" passes everything (N-04) |
| R4-03 8x16 before two lines | FIXED for the reasons panels draws itself | Mutant back to the layout's small font fails 3 tests. See N-03 for the reason panels leaves to the shared drawing |
| R4-04 Simulator PTT order | FIXED | `ui_sim.c:1847-1869` follows SFR, RX only, codec (DMR and NXDN). The corrected model is what exposes N-03 |
| R4-05 Repeated record parse | FIXED | `zs_extra=0` holds; removing the fast path fails 5 tests. The live serial look itself is not pinned by a test (N-08) |
| R4-06 PR plan and `fee50840` | FIXED | Placed, with the stack note |
| R4-07 Coverage claim | FIXED, one loose sentence | The post now separates the suite from hand checks and calls the stack figure measured. "Fresh choices wait for their first frame" has no look qualifier (N-05) |
| R4-08 Add to zone cost | FIXED | The plan now gives +16 B text, +8 B RAM as measured |

## Other checks

| Check | Result |
|---|---|
| Original look, frames | `snapshot.py` at `0f8df171` against my own snapshot of `ae990310`: 2,939 compared, 0 differ. Against `rf-base-step8`: 162 differ, and the same list as `ae990310` against step 8. A further 1,170 runtime frames (32 scripts: offers, replacements, banner over an offer, crash prompt, Factory reset, foreign codeplug, zone delete, PTT refusals, not-played calls; 8 native and 5 switched classes; en, es, it) are byte-identical between the two commits' simulators. The only differences are the two scripts whose simulator model changed (`sfrrpt pttdown`, and `pttrefuse`, which `ae990310` doesn't know) |
| Cost rule, DM-1701 | 711,064 B at `ae990310`, 711,144 B at `0f8df171` (+80). By symbol: `offer_import` +16, `offer_select` +16, `ui_task` +16, `offer_body` +8, `ui_menus_resume` +8, `share_send_to` +4, `offer_count` +2, `aprs_select` +2, `ui_aprs_compose` +2, `preview_title` -2 (72 B text), `offer_read` 4 B BSS (total BSS unchanged, 191,080). No panels symbol, no `ui_svc_zone_offer_serial`, no short reason text. All of it is the shared offer check |
| GD-88 stack | UI 1,664 deepest, 204 free, as claimed. Image 803,356 B from the clean commit (the plan says 803,376; see N-10) |
| MD-380 stack | UI 1,548 deepest, 308 free, as claimed |
| Stack check coverage | 60 unresolved pointer calls on both boards, 59 before this round (N-06) |
| Host suite | `gmake -C tests/host CC=host-cc.sh`: exit 0, no warning. `uiPrototypeTest.py` 73 tests OK, `uiFlowTestPanels` 507 flows, `uiSim --layout` 0 problems in 17,056 screens, 271 ellipses |
| Mutations | 20 mutants of the key lines (and a no-op control): 15 killed, 5 survive (N-04, N-07, and three in N-08) |

## New problems

### N-01 A theme switch under an open confirmation leaves the compact reader off: the text is cut and the choices act

- Severity: blocker (a decided rule broken on a destructive action). Present at `ae990310`; not caused by this round.
- Where: `core/ui/ui_app.c:2110-2119` (`confirm_enter` decides page or rows once, at `ui_push`), `:2335-2347` (the
  theme change re-applies colors only), `:3144` (a frame whose `confirm` is `CF_NONE` is drawn as a plain list).
- Repro, 160x128-panels (also 160x128iL2T1-panels; the offer also on 220x176iR10-panels):
  `ok 8 1 row:Theme ok row:Original ok long:back ok 8 9 row:Factory_reset ok quick 0 1 row:Theme ok row:Panels ok back back back expect:screen=confirm expect:confirmpage=0 expect:hides=undone down ok expect:factoryreset=1`
  passes. The panels frame reads "Reset all settings to factory…" above "No, keep settings / Yes, reset"; "This can't
  be undone" is never shown in panels, and the reset runs. The same with
  `zoneoffer:9991234 ctx` in place of the reset: `expect:confirmpage=0 expect:hides=set_up 1 expect:zs_imports=1`.
- Why it matters: Quick opens from any screen (`ui_app.c:2661`), and its `0` opens Settings, so Theme is reachable with
  a confirmation still on the stack. "Compact confirmations show their whole text first" then doesn't hold, on Factory
  reset, Start new and Import. The reverse switch (panels to Original) keeps the reader and is safe, but draws a reader
  page the original look otherwise never has.
- Fix sketch: decide page or rows from the theme in use on each draw (or re-run `confirm_enter`'s measure for every
  confirmation frame on the stack when `UI_SET_GUI_THEME` changes, and treat a frame whose stored state doesn't match
  the theme as new in `confirm_draw`). Add a flow test for each direction.

### N-02 A second OK queued behind Import adds a channel to a zone whose list was never drawn

- Severity: blocker (acts on a choice never drawn). Present at `ae990310`; Codex's r4 `cases.py` has it as an expected
  pass (`add-queued-open`), so this is a judgment the owner may want to make.
- Where: `core/ui/ui_menus.c:2156-2174` (`offer_zone_screen` is a plain pick list: no `SF_CONFIRM`, so the "fresh
  choices wait for their first frame" guard never applies; `offer_zone_select` checks only the serial).
- Repro, every class, both looks: `zoneoffer:9991234,c ctx rows queued:ok,ok expect:zs_imports=1 expect:screen=home`
  passes (also `queued:1,ok`, and `queued:1,down,down,ok` into the third zone). On the full layouts:
  `zoneoffer:9991234,c ctx queued:1,ok` after the first frame.
- Why it matters: Import was read and chosen, but which zone receives the channel is a second choice, and a bounced or
  impatient OK makes it (the first zone) before "Add to zone" has a frame. The codeplug is written.
- Fix sketch: give Add to zone the same first-frame guard as a confirmation's rows (a `seen` flag set by its first
  uncovered draw, or `SF_CONFIRM` semantics without a body). Test: the repro with `expect:zs_imports=0`.

### N-03 The SFR repeater refusal runs off the screen on the full portrait layout in es, it, fr

- Severity: major. The drawing is older code; the claim it contradicts and the simulator rule that reaches it are this
  round's.
- Where: `core/ui/ui_screens.c:2516-2519` (`gfx_text(big, 0, y, "Can't transmit")`, unbounded), which panels uses for
  a channel in its SFR repeater role (`panels.c:1803`). Test gap: `tests/host/uiPrototypeTest.py:534`
  (`test_ptt_refusals_follow_the_radio_core` checks `txdeny=` in English at 310 x 240 only, no layout check).
- Repro: `UI_LANG=es ./uiSim --geom 240x320i10x5 --script "sfrrpt pttdown expect:txdeny=sfrrpt expect:layout=0"` fails:
  `outside the screen: "No se puede transmitir" at 0,123 264x24` (220 px drawable; the frame shows "No se puede
  transm:"). Italian with `uiSimIt` ("Non puoi trasmettere", 240 px) and French with `uiSimFr` (228 px) fail the same
  way. English fits. The original look in Spanish also overflows on 240x320 and 160x128; that one is upstream's (the
  deferred L-02).
- Why it matters: the plan states "a refused PTT on the full layouts in 8x16 before both lines" and R3-06 was decided
  as "the refused PTT whole on the full layouts". For this reason, in three languages, it is not.
- Fix sketch: fit the headline (the 8x16 fallback, or `gfx_text_fit`) where panels draws this Home, and add the SFR
  reason in es, it, fr with `expect:layout=0 expect:cuts=0` to the refusal test.

### N-04 The budget flows pass with every choice but the first invisible

- Severity: major (tests; R4-02 partly open).
- Where: `tests/host/uiFlowTest.c:1863` (`expect:shows=<first choice> expect:focus=<first choice>` only).
- Repro (mutant): in `list_draw_body` (`core/ui/ui_app.c:1978`), after `l.body = body;` add
  `if (f->confirm == 1 && l.count > 1) l.count = 1;`. `uiFlowTestPanels` (507 flows), `uiFlowTest`,
  `uiPrototypeTest.py` and the three theme tests all pass, while "Yes, reset", "Start new", "Use anyway" and "Not now"
  are never drawn and are still picked by `down ok`.
- Why it matters: the R4-02 recommendation was "a visible, actionable row"; the flows that end in Factory reset, Start
  new and Not now act on a row the test never saw.
- Fix sketch: before the key that picks it, assert `shows=` for the row the flow picks (a `picked` label beside
  `choice`), or assert every row's label after the last page.

### N-05 In the original look a fresh crash question still takes a queued OK

- Severity: minor if the owner's rule is panels-only (then a wording nit in the post); major if "fresh choices wait"
  is meant for both looks, as the offer action guard is.
- Where: `core/ui/ui_app.c:2114` (`confirm_enter` returns without `UI_THEME_OPT_BODY_FIRST`);
  `fork-notes/discussion-ui-themes.md:178` ("fresh choices wait for their first frame", no look named).
- Repro: `./uiSim --geom 320x240 --script "crash:ask queuedopen:ok expect:crash_sends=1"` passes (also 160x128, and a
  panels class switched to Original then rebooted). In the original look a zone offer is protected (`queued:ctx,1`
  imports nothing, by `offer_read`), the crash report is not.
- Fix sketch: say "in panels" in the post, or apply the seen-before-key guard to `SF_CONFIRM` rows in every look.

### N-06 The stack check lost sight of one call on the UI task's draw path

- Severity: minor.
- Where: `core/ui/ui_app.c:2006` (the new `list_draw` macro) and `:3151`.
- Repro: `gmake BOARD=gd88 BUILD=build/t-gd88 stack-check`: "unresolved pointer calls reachable from a task (60 ...)",
  the new one `ui_app_draw  core/ui/ui_app.c:3151:3  list_draw(d)`; MD-380 the same (60, in `ui_task`). Codex's r4 logs
  have 59 on both.
- Why it matters: `docs/dev/stack-check.md` says each unresolved call "could hide a deeper chain". Here the same
  `body` targets are still counted one frame deeper through `confirm_draw`, so 204 B and 308 B stand, but the plan's
  "59 unresolved" no longer does.
- Fix sketch: make `list_draw` a small function again (or an entry in `tools/stack_check_edges.txt`).

### N-07 Nothing tests "choices take a key only once drawn with no banner over them"

- Severity: minor (tests; the behavior is correct).
- Where: `core/ui/ui_app.c:2130-2131`; stated in `docs/spec/ui.md:1155`.
- Repro (mutant): set `confirm_seen = true` unconditionally after `list_draw_body`: the whole suite passes. At
  `0f8df171` `zoneoffer:9991234 ctx zoneoffer:9995678 queued:back,1 expect:zs_imports=0` holds on 320x240iR10-panels
  and fails under the mutant, so that script is the missing test.

### N-08 Three more lines of the offer fix that no test pins

- Severity: minor (tests). Each mutant passes `uiPrototypeTest.py`, `uiFlowTestPanels`, `uiFlowTest` and the theme
  tests.
- The live serial look, `core/ui/ui_menus.c:2182`: returning `offer.serial` for both cases passes (the action guard
  in `offer_select` covers the import, so the key-time check is defense in depth). `core/ui/ui_svc_zone.c:91-95`, the
  production `ui_svc_zone_offer_serial`, is not built by any host test: it runs only as its simulator double.
- Which offer Reject rejects, `core/ui/ui_menus.c:2033`: `ui_svc_zone_offer_reject(0)` passes. The tests check the
  toast and the pop, not that the offer read is the one gone (in the simulator that mutant rejects nothing at all).
  Missing: a check that no offer waits after Reject, and that a replaced one still does.
- The original look before its first frame, `core/ui/ui_menus.c:1988-1994`: also setting `offer_read` in
  `offer_enter` passes, and then `zoneoffer:9991234 queued:ctx,1` imports in the original look before anything is
  drawn. `test_fresh_choices_take_no_key_before_their_first_frame` runs the panels classes only. Missing: that script
  on `320x240` and `160x128` with `expect:zs_imports=0` (it holds at `0f8df171`).

### N-09 Small ones

- nit, `core/ui/ui_menus.c:1961`: `offer_read` is "the offer whose text was last drawn", but `offer_body` also runs
  from `confirm_enter` (at `ui_push`) and from `confirm_check` (at a key), before any draw. In panels `confirm_seen`
  covers it; the comment and `docs/spec/zone-share.md:163` ("whose text the screen drew") say more than the variable.
- minor, original look only, upstream behavior: with a banner over the choices, `zoneoffer:9991234 ctx zoneoffer:9995678
  queued:back,1` imports the newer offer on 320x240 and 160x128 (its text was drawn above the banner, its choices were
  under it). Panels refuses this.
- minor, older code: `offer_body`'s buffer is 128 bytes (`ui_menus.c:2044`). A 16-character zone name, a 16-character
  contact name, an 8-digit ID and both counts make 134 bytes in English and 143 in Spanish, so the end of "system not
  set up" is dropped before the reader sees it. Not reproducible with the simulator's fixed offer; from the code.
- nit: panels rows already drawn uncovered still take a digit while a later message banner covers them
  (`zoneoffer:9991234 ctx rows msg:9991234,Hi 1` imports). The text and choices were seen; noted for completeness.

### N-10 A number in the plan

- nit, `fork-notes/gui-plan.md:633`: "GD-88 803,376 B". A clean build of `0f8df171` is 803,356 B; the 20 B look like a
  `-dirty` version stamp. DM-1701's 711,144 B is exact.

## What I ran

- Worktrees at `0f8df171` and `ae990310` (both removed), `uiSim`, `uiSimFr`, `uiSimIt`, `uiSimZh`, `uiFlowTest`,
  `uiFlowTestPanels` built with `host-cc.sh`.
- About 2,000 uiSim attack scripts over the five panels classes and the original-look classes, en, es, it, fr, zh:
  nested offer screens, Back and re-entry, replacement and withdrawal at each step, same-text offers, `queued:` and
  `queuedopen:`, banners, digits, Quick, theme, Large text and Hint row changes under a confirmation, a call starting.
- Codex's r4 nested and fitted-entry repros, again at `0f8df171`.
- `cc.sh` against `rf-base-step8` (snapshot, compare, theme tests, prototype test, GD-88 build and stack check); my own
  snapshot of `ae990310` and a compare of the two; 1,248 runtime frame pairs between the two simulators.
- DM-1701 at both commits with a per-symbol diff; MD-380 build and stack check.
- The full host suite; `uiSim --layout`; `uiSim --ellipsis`.
- 4,704 offer runs with ASan + UBSan.
- 20 mutants and a control against `uiPrototypeTest.py`, `uiFlowTestPanels`, `uiFlowTest` and the three theme tests.

## What I didn't run

- The full CI (`ci-par.sh`), any radio, HIL or on-air check.
- The encoder inside `queued:` (the token takes named keys only): the knob on unseen rows is from the code
  (`confirm_key` uses every key but Back while `confirm_seen` is false).
- The DM-32 and DB25-D builds, the feature-off matrix, the localized gallery sheets and the committed gallery PNGs.
- A long offer text (N-09) and the ten-minute offer expiry: the simulator's offer is fixed and has no timer.
- The UI task's stack on hardware: the figures are the static check's.

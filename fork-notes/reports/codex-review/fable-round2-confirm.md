<!-- Fork-only record. Evidence this report cites stays outside the repository, in rf-port-out/fable-verify/. -->

# Adversarial verification, round 2: confirmation of the remediation

Commit checked: `761de68d` (`feat/gd88-gui`), remediation `5f89c26f..761de68d`. Read-only, in a worktree pinned to
`761de68d` (removed afterwards); mutants in scratch copies.

## Verdict: NOT YET

P-01, P-02, P-03, P-05 and P-06 are fixed as intended and nothing regressed. Four small things remain, none in the
firmware's behavior: one `covered()` site has no failing test and the plan says it is covered by the others (R-1),
the spec still says "no banner" (R-2), one English hint is now cut at its end on 220 x 310 (R-3, the owner's call),
and three figures in the post moved again (R-4).

## The findings

| Finding | Verdict | Evidence |
|---|---|---|
| P-01 burst on a replacement | FIXED | Mutant `confirm_unread` without `confirm_read = 0`: `test_key_bursts_pick_only_what_was_drawn` fails 2 subtests (both 160 px classes) |
| P-02 row drawn only under a banner | FIXED | Mutant `rows_top`/`rows_n` set under a banner: the same test fails 2 subtests (128 x 64, 160x128-panels) |
| P-03 `FONT_AA` reason | FIXED | Both board comments, the plan (both notes) and the post now say the original look would draw the fonts and the maximal builds don't cover the option. No radio name in generic docs |
| P-04 volume bar as a cover | FIXED, one site untested | `covered()` returning the banner only fails 7 subtests. By site: the page's seen flag, the first frame's OK and the first-frame guard each fail alone; the reading OK's test is harmless alone (the page was already seen). The rows frame's seen flag is not harmless: R-1 |
| `6825d991` `confirm_draw` out of line | OK | No behavior change. MD-380 ui 316 free, MD-9600 96 (default; 88 maximal), GD-88 204 |
| P-05 overlapping guards | FIXED | The post's sentence is accurate and short |
| P-06 hint row | FIXED for the middle cut | Reverting it fails 10 subtests; only the end cut undone fails 4; only the widening undone fails 4. "Pick a user channel to talk" is whole on 220 x 310. All 28 reasons x 3 channel states x 5 panels classes x 5 languages: `midcuts=0`, `layout=0`. The `midcuts` key is sound (it skips UTF-8 texts). See R-3 |
| P-07 post nits | FIXED then moved | "(above)" is right. The figures were right at `5f89c26f`; see R-4 |

## The two departures

- **P-01 English-only:** enough to kill the mutant, and the rule works on line numbers, so it doesn't depend on the
  language. If wanted, a language-neutral form is the one the neighbouring subtests use: the frame after the burst
  equals the frame after one OK.
- **P-02 waits 9 s instead of Back:** fine. The banner going by itself and Back removing it reach the same frame, and
  the mutant fails either way.

## Nothing else regressed

| Check | Result |
|---|---|
| Host suite (`host-cc.sh`, `-j16`) | exit 0, no warnings; `uiPrototypeTest.py` 85 tests; layout 0 problems in 17,056 screens |
| `cc.sh` against `rf-base-step8` | 2,939 compared, 162 differ; all 2,939 frames are byte-identical to the R5 fix round's snapshot (`rf-port-out/r5-fix-cc/cur`), so it is the same set. English gallery: 1,999 of 1,999 identical to `5f89c26f` |
| Stack | GD-88 1,664 deepest, 204 free; MD-380 1,540, 316 free; MD-9600 1,632, 96 free; unresolved 59, 59, 80 |
| Firmware | `ci.sh --quick --steps firmware` on six boards passed, no warnings. DM-1701 712,348 B (maximal 5,552 free), MD-UV380 713,632 B (maximal 4,288 free), GD-88 804,428 B (maximal 524 free) |
| Consent fuzzers again | 6,300 burst runs with banners and calls, 5,000 replacement runs: 0 failures |

## Remaining

### R-1 The rows frame's `covered()` test can be undone with every test passing, and it is not covered by the others

- Severity: minor (tests, and one sentence in the plan).
- Where: `core/ui/ui_app.c:2218` (`if (!covered()) confirm_seen = true;` in `confirm_draw`);
  `fork-notes/gui-plan.md`, the remediation line ("the preview's seen flag ... covered by the others").
- Repro (mutant): put `ui_st.banner.kind == UI_BANNER_NONE` back on that line. The three suites pass. Then on
  `320x240`, `240x320`, `220x176` and `320x240iR10-panels`:
  `knob:3 wait:5000 zoneoffer:9991234 ctx rows knob:5 zoneswap:9995678 wait:1500 1 expect:zs_imports=1` passes: a
  replacement offer drawn only under the volume bar is imported. At HEAD it imports nothing.
- Fix sketch: add that script with `expect:zs_imports=0 expect:zs_pending=2 wait:3500 rows 1 expect:zs_imports=1` to
  `test_volume_bar_covers_a_confirmation_like_a_banner`, and correct the plan's sentence.

### R-2 The spec and the manual don't mention the volume bar

- Severity: minor (documentation).
- Where: `docs/spec/ui.md:125`, `:129`, `:1183` still say "no banner over it"; nothing in `docs/user/`.
- Why it matters: it is user-visible. For 3 s after the knob is turned, OK on a confirmation's page does nothing.
- Fix sketch: "no banner or volume bar" in those three places, and one sentence in the manual's confirmation
  paragraph.

### R-3 One English hint is now cut at its end on 220 x 310

- Severity: minor, for the owner to accept or not.
- Where: `core/ui/themes/panels/panels.c:1131-1135`; the text is `HW_FIX_SETTINGS_PATH` (`ui_screens.c:1548`).
- Repro: `240x320i10x5`, `pttrefuse:18 pttdown`: the hint reads "Settings>Programming>Hard…" (232 px, over the
  216 px the row can take). Before it was cut in its middle and kept "Hardware".
- Why it matters: the rule asked for is met (no middle cut), but the path loses its last name. The new test passes
  it because it only counts middle cuts.
- Fix sketch: accept it, or wrap this hint the way a toast is wrapped; a shorter wording would be new English.

### R-4 Three figures in the post are 16 to 96 B out again

- Severity: nit. `7fd6188e` came after the figures were written.
- `fork-notes/discussion-ui-themes.md`: MD-UV380 maximal "4,368 B now" is 4,288; DM-1701 maximal "5,568 B free" is
  5,552; the default-image line is labelled `5f89c26f` and is right for that commit (MD-UV380 is 23,648 B free now).

### Note

- `covered()`'s `stack[sp].scr != SCR_VOLUME` can be removed with no test failing and no effect: the Volume screen
  is not a screen that decides. Harmless.

## What I ran, and didn't

- Ran: the host suite; `cc.sh ... nofw`; the six-board quick firmware step with stack checks; 13 mutants and a no-op
  control against `uiFlowTest`, `uiFlowTestPanels` and `uiPrototypeTest.py`; the refusal sweep; the burst and
  replacement fuzzers; an English gallery comparison with `5f89c26f`.
- Not run: the radio, the full CI matrix, sanitizers (clean at `5f89c26f`; not repeated), i18n, doc links, the
  generic check and reuse lint.

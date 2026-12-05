<!-- Fork-only record. Evidence this report cites stays outside the repository, in rf-port-out/fable-verify/. -->

# Adversarial verification, round 2

Commit checked: `5f89c26f` (`feat/gd88-gui`; `7b23dccb` plus the fork-notes commit), fixes `030d0135..HEAD`.
Read-only: nothing in the repository was changed. All runs were in a worktree pinned to `5f89c26f`
(`rf-work.noindex/fable2`), a second one at `030d0135` for comparison, and scratch copies; both worktrees are removed.

## Verdict: NOT CORRECT

The product behavior is correct everywhere I could attack it. No sequence imported, added to a zone, rejected, reset,
started new, used anyway or sent a crash report without the whole warning and the target choice drawn uncovered first,
in either look, on any of the 17 class and look combinations, in five languages. The original look's first frames
are byte-identical to `030d0135`, the panels regressions are fixed, the sanitizers are clean, and the stack and size
figures are as reported.

Two things keep it from CORRECT, both in the tests and claims, not in the firmware:

1. Two of this round's key lines can be made unsafe with the whole suite still passing (P-01, P-02). The plan and the
   post say every code change has a test that fails without it.
2. The reason given for the approved DM-1701 `FONT_AA` skip is not true for that board (P-03).

## The items

| Item | Verdict | Evidence |
|---|---|---|
| Consent, key bursts | HOLDS | About 36,000 fuzzed runs: for each decision, K+1 bursts of 1 to 12 queued keys (OK, Down, Up, digits, `ctx`, Back), where K is the number of OKs to the choices, never act. Factory reset, zone offer (short, longest, channel with Add to zone), another firmware's codeplug, the crash question, Delete zone; 12 native classes plus 5 panels classes switched to Original; en, es, it, fr, zh. One more burst does act (1,860 hits), so the fuzzer can see a failure |
| Consent, banners and calls | HOLDS | The same with a message banner, a call starting or ending, or a 9 s wait between bursts: 0 failures in 16,800 runs |
| Consent, offer replacement and withdrawal | HOLDS | 15,000 runs: offer A brought to each state (first frame, a page, the choices, Preview, Quick, the zone picker), then swapped, expired and re-offered, or replaced under a message banner; K+1 bursts never import or reject the replacement. One apparent hit was my own page count (Chinese digits change the wrap) |
| Consent, theme switch under a confirmation | HOLDS | 1,000 runs in both directions from each reading state: the re-read after the switch costs the same presses as a fresh open in the new look, and K bursts never act |
| Consent, Large text change mid-read | HOLDS | Large text doesn't change the reader's font or wrap in either look, so line numbers stay valid |
| Consent, other inputs | HOLDS | Knob steps (128 x 64, map V), long OK, long digits, OK repeat, `ctx` on the first frame: none picks early |
| Original look, first frames | UNCHANGED | 5,900 frames compared with a `030d0135` simulator (10 confirmation states x 10 key steps x 12 original configurations x 5 languages): 268 differ, all on a cut confirmation after OK or a digit. English gallery: 1,999 of 1,999 identical |
| Original look, `expect:layout=0` | HOLDS | Every frame from open through each page to the choices, all confirmations, 12 original configurations, five languages: 0 problems |
| Press counts (task-flows.md) | MATCH | Panels: codeplug +0/+1/+2, offer +1/+2/+2, reset +0/+1/+1. Original: codeplug +2/+2/+0, offer +2/+2/+2, reset +2/+0/+0. Crash, discard and Delete zone fit in Original on every class. `uiFlowTestPanels` 717 flows pass |
| 210 x 176 refusals back to one line | FIXED | All 28 reasons x 5 languages x 3 channel states against a build of `fa1812ba^`: identical except two cases that can't occur on a radio (see notes). 23 frames changed back since `030d0135` |
| 220 x 310 refusals whole | FIXED | Every reason, five languages, own lines, repeater and trunked bodies, and the French P25 system: `layout=0`, `cuts=0`. 12 frames changed since `030d0135` |
| No English middle cut | PARTLY | No refusal text is cut in its middle. The repair footer "Pick a user c…nnel to talk" on 220 x 310 still is (P-06), unchanged from `030d0135` |
| ASan / UBSan | CLEAN | `uiFlowTest`, `uiFlowTestPanels`, `uiPrototypeTest.py` (83 tests) and 9,900 withdrawal runs (`zonegone:0..10`), plus the burst, replacement and theme fuzzers again: no report |
| UI stack | AS REPORTED | GD-88 1,664 deepest, 204 free; MD-380 1,548, 308 free; MD-9600 88 free; unresolved 59, 59, 80. DM-1701, MD-9600 and DM-1801 Pro are unchanged from `030d0135` |
| Sizes | AS REPORTED | DM-1701 711,176 -> 712,252 (+1,076); MD-9600 689,364 -> 690,772 (+1,408); DM-1801 Pro 742,828 -> 744,408 (+1,580). GD-88 804,376, MD-380 623,556. No panels symbol in the DM-1701 image; the growth is the reader |
| Maximal builds fit | YES | DM-1701 731,712 B, 5,568 free; MD-UV380 732,912 B, 4,368 free. `ci.sh --quick --steps firmware` passed on all six boards, no warnings |
| Host suite | PASSES | `gmake -C tests/host CC=host-cc.sh`: exit 0, no warnings, 83 prototype tests, layout 0 problems in 17,056 screens |
| Mutation of the key lines | 17 of 27 fail the suite | Ten survive: two unsafe (P-01, P-02), eight harmless (P-05) |
| Discussion "Upstream issues found and fixed" | ACCURATE, three nits | All five commits exist and do what the row says. Upstream `main` (`5168a55d`) has the 128-byte offer buffer, `offer_select` acting on the waiting offer, and no first-frame guard. Nits in P-07 |

## Problems

### P-01 The suite passes with a replacement offer's middle page skipped

- Severity: major (tests). The firmware is correct.
- Where: `core/ui/ui_app.c:2091` (`confirm_unread` clears `confirm_read`); gap in
  `tests/host/uiPrototypeTest.py` `test_key_bursts_pick_only_what_was_drawn`, which only bursts on a fresh open.
- Repro (mutant): change line 2091 to `confirm_first = confirm_max = 0;`. `uiFlowTest`, `uiFlowTestPanels` and
  `uiPrototypeTest.py` all pass. Then on `160x128-panels`:
  `ok 8 1 row:Large_text ok long:back rx:9991234,91,g zoneoffer:9991234,long ctx ok ok zoneswap:9995678 wait:1500 queued:down,down,down,down,down,down,down,down,down,down,down,down expect:hides=Maximilia ok expect:confirmpage=0 1 expect:zs_imports=1`
  passes: the replacement is imported with its sender page never drawn. At HEAD the same script fails at
  `hides=Maximilia`, as it should.
- Why it matters: this is the line that makes "every warning line drawn" hold for the second thing a screen reads.
- Fix sketch: add the script above (with `expect:shows=Maximilia`, and the import refused until the pages are turned)
  to the burst test, and the same after a theme switch.

### P-02 The suite passes with a choice picked that was only drawn under a banner

- Severity: major (tests). The firmware is correct.
- Where: `core/ui/ui_app.c:3241-3245` (`rows_top`, `rows_n` set only when no banner is up); no test covers it.
- Repro (mutant): move the two assignments out of the `if`. The three suites pass. Then on `128x64` and
  `160x128-panels`:
  `foreign quick 2 long:ok rows expect:shownrow2=0 msg:9991234,Hi queued:down,down wait:200 ok expect:screen=quick`
  passes: Use anyway is taken though its row was never drawn uncovered. At HEAD the screen stays on the question.
- Fix sketch: add that script with `expect:screen=codeplug-foreign expect:writes=0`, then Back for the banner and OK.

### P-03 The reason given for the DM-1701 `FONT_AA` skip is wrong for that board

- Severity: minor (documentation and CI coverage). The skip itself is approved and the build fits.
- Where: `boards/dm1701/config.mk:22-24`, `fork-notes/gui-plan.md:753-754`, `fork-notes/discussion-ui-themes.md:291-293`.
- What: all three say only panels draws the anti-aliased fonts. The DM-1701 doesn't define `FONT_AA_THEME_ONLY`
  (`core/ui/font.h:56-61`), so `CONFIG_FONT_AA=y` there makes the original look draw them. The feature matrix lists it
  as optional on that board, and the maximal build was the only CI configuration that built it.
- Why it matters: the owner approved the skip on that premise; no CI build now covers the option on the DM-1701 or
  the MD-UV380.
- Fix sketch: correct the three texts, and either accept the gap in words or add a `[ci]` extra configuration that
  builds `FONT_AA` with something else off.

### P-04 The volume bar can cover the top of a reader page in the original look

- Severity: nit. I could not make it hide text the user hadn't already been shown.
- Where: `core/ui/ui_app.c:3212-3214` (the bar goes to the top when no hint row was drawn); `confirm_draw` counts the
  page as read.
- Repro: `160x128`, `hints:off knob:3 wait:5000 zoneoffer:9991234,long ctx knob:5 ok expect:hides=Mountain ok expect:confirmpage=0 1 expect:zs_imports=1`
  passes. The hidden lines were on the first frame, and a last page overlaps the one before it.
- Fix sketch: treat a visible volume bar like a banner for `confirm_seen`, or keep the bar off the reader's page.

### P-05 Eight mutants survive because two guards now cover each other

- Severity: nit.
- The first-frame guard (`ui_app.c:2753`), the `rows_n = 0` resets in `ui_push` and `ui_pop`, `offer_select`'s serial
  check (`ui_menus.c:2017`), the seen-and-no-banner test on the first frame's OK (`ui_app.c:2233`), the
  `CF_PREVIEW` half of `ui_app.c:2114`, and the 160 px test at `ui_screens.c:2750` can each be removed with every
  test passing. I checked each: another guard stops the same key, or (the last) no catalog text reaches it on
  210 x 176 (800 frames identical). None is unsafe alone.
- Why it matters: "each with a host test that fails without it" can't be shown for `40deafc3` and `f9c7a60d` line by
  line any more. The post's sentence on the equivalent mutant could say so for these too.

### P-06 The 220 x 310 repair footer is still cut in its middle in English

- Severity: nit, older than this round (Codex listed it as outside scope).
- Repro: `240x320i10x5`, `sfrrpt pttrefuse:0 pttdown`: the footer reads "Pick a user c…nnel to talk". Same pixels at
  `030d0135`.

### P-07 Discussion post nits

- `fork-notes/discussion-ui-themes.md:289`: "consent gaps (below)" points at a section that is above it.
- Line 273: "the least is about 25 KB, on the DM-1701 and MD-UV380". The MD-UV380 default now has 23,744 B free.
- Line 285: the MD-UV380 maximal build is quoted at 5,816 B free (at `e5104c5e`); it is 4,368 B now, and the new
  cost paragraph doesn't mention that board.

## Notes, not problems

- 210 x 176 differs from `fa1812ba^` in two synthetic cases only: `pttrefuse:17` on panels' own lines ("Repeater
  channel: PTT…" where the removed short form read "Repeater: PTT off"), which a radio shows only on the repeater
  body where it fits, and `sfrrpt pttrefuse:19`, a simulator model change.
- French Factory reset reads only "Réinit. usine ?" (no "can't be undone"), and three choice labels are cut at their
  end on the 160 px panels classes ("Oui, réinitialis…", "No, mantener…", "Utiliser quand…"). Catalog text, not
  touched this round; for the native-speaker list.
- Chinese on 128 x 64 draws overlapping glyphs, but `LANG_ZH` is unsupported on the mono boards.
- `tools/worktree.sh add` sets `extensions.worktreeConfig` in the shared git config, as it is written to.

## What I ran

- Host suite with `host-cc.sh` (exit 0); the three UI suites and my fuzzers again under `SANITIZE=1`.
- `tools/ci.sh --quick --steps firmware --board dm1701,mduv380,gd88,md380,md9600,dm1801pro` (default and maximal,
  stack checks); default builds of DM-1701, MD-9600 and DM-1801 Pro at `030d0135` with their stack checks; a symbol
  diff of the DM-1701; `ci.sh --steps registry`; `check_doc_links.py`.
- Simulators at `030d0135` and `fa1812ba^` for frame comparison; an instrumented copy that dumps drawn texts and
  counts middle cuts.
- 27 single-line mutants, each rebuilt and run against `uiFlowTest`, `uiFlowTestPanels` and `uiPrototypeTest.py`,
  with a no-op control.

## What I didn't run

- No radio, no on-air or hardware stack measurement.
- The full CI matrix, the Python, license and similarity steps, `cc.sh` against `rf-base-step8` (the 162-frame
  claim), and `snapshot.py`'s 2,939 frames (I compared the 1,999-frame English gallery instead).
- GD-88 and MD-380 at `030d0135`: their +404 B and +304 B rest on Codex's base sizes.
- The older commits in the post's table (`40deafc3`, `f9c7a60d`, `14e691ed`) were checked by reading and by mutants
  of their lines, not by reverting each commit.
- The 128 x 64 key maps got a hand check only; the fuzzers ran the default map.

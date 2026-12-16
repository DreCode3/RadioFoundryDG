<!-- Fork-only record. Evidence this report cites stays outside the repository, in rf-port-out/fable-verify/. -->

# Adversarial verification, round 3: the fixes for Codex's round 6

Commit checked: `5f42c341` (`feat/gd88-gui`), fixes `4b200bca..5f42c341`. Read-only, in a worktree pinned to
`5f42c341` (removed afterwards); mutants, the pre-commit build and the sanitizer build in scratch copies.

## Verdict: AGREE

Both blockers are fixed and I could not break consent again. Every fix has a test that fails without it. Nothing
regressed, the stack and flash figures reproduce, and the PR plan places every product commit. Five notes follow;
one is a small docs gap, none blocks.

## The items

| Item | Verdict | Evidence |
|---|---|---|
| R6-01 a two-line toast covers like a banner (`1bf56108`) | FIXED | Codex's three sequences are in `test_two_line_toast_covers_like_a_banner`. Without the flag in `covered()` 6 subtests fail; with only panels' toast unmarked 4 fail, with only the original look's 2 fail. Sweep 1 (a notice over Reject, Import and Start new) found 0 unseen picks in 2,400 cases, and 160 with the fix removed |
| Add to zone imports only its own offer (`7f1ba105`) | FIXED | Without the depth check 80 subtests fail. A nested-picker fuzz found 0 wrong imports in 720 runs at HEAD and 30 in 240 with the fix removed. The stack's 9-frame limit doesn't defeat it (below) |
| R6-02 the Chinese-capable build's wrap (`32ed616f`) | FIXED | With the old break 4 subtests fail. In `uiSimZh` the layout and ellipsis listings in Chinese, English and Italian, and all 1,955 Chinese gallery frames, are identical with and without the fix |
| R6-03 the 220 x 200 footer (`3f99ef47`, decided) | FIXED | Without the condition 3 subtests fail (200, 201, 202); with per-line left edges 1 fails. 28 reasons x plain, repeater and hardware-option x five languages x six heights, and eight Home states: `layout=0`, `midcuts=0` in 2,760 cases. Plain Home at 220 x 200 keeps its zone line. Gallery unchanged |
| R6-04 rendered focus on text pages (`1b006126`) | FIXED | Without the clear 2 subtests fail. Empty on the five panels classes' pages too, and back on the choices |
| R6-05 script tokens fail loudly (`eed6a909`) | FIXED | A 149-byte `queued:` list fails with "too long for the simulator". With the old 64-byte copy 15 subtests fail |
| R6-06 Add to zone's first frame (`80eef517`) | FIXED | With the first-frame guard off, the new test fails 4 subtests (and 3 in the older test) |
| R6-07 the Chinese whole word (`aba64a7b`) | FIXED | With 设 dropped from the catalog's 设置, 10 subtests fail, 5 of them in the narrow original look's test |
| R6-08 to R6-10, R4-07, P-05: docs | FIXED | The budgets, the guards' wording and the serial mutant match the tests, and today's sizes match my builds. `uiFlowTest` does run five display and key map pairs. I didn't rebuild the historical cost intervals. One gap: note 1 |
| R6-09 the PR plan | FIXED | All 112 non-merge product commits in `ae986483..HEAD` are in `upstream-pr-plan.md` |
| `03954118`, `7b794a1b` change no behavior | ONE DIFFERENCE | 480 random runs (22,459 steps) against a build of `4bed2765`: every reply, state and frame matched but one case, stricter than before. Note 2 |
| Owner's decisions (step 9) | MATCH | The zone line gives way only under a two-line footer at 200 to 202 px; no gallery frame changed. GD-88 maximal: 48 B free |

## Consent

| Attack | Result |
|---|---|
| Random keys, bursts, digits, Back, banners, alerts, the volume bar, two-line notices, replacements, withdrawals, Hint row off, palette changes; five languages, 11 classes, both looks, key maps K, M and V | 3,600 runs, 5 hits, all the oracle's own limits (4: the simulator records only 40 bytes of a drawn text, so Chinese's last word on a wide line can't be seen; 1: the notice expired in the 75 ms before the key, so an uncovered frame did come first) |
| A choice never drawn, reached under each cover, then 3, OK and a burst (sweep 2) | 0 picks in 1,920 cases (five languages, 16 class and look pairs, Hint row on and off, six covers); Reject stayed unseen in 144 of them and Use anyway was off the first frame in 264 |
| A replacement offer under each cover: Import, Reject, bursts, Back and re-entry before its text was shown (sweep 2) | 0 in 2,880 cases: nothing imported or rejected before the new offer's ID or last words were on screen. (10 Chinese 320 x 240 cases tripped the 40-byte limit; step by step they match English, which passes) |
| Nested Add to zone, two or three offers deep, backed out of in every order | 0 wrong imports in 720 runs (one false alarm of my oracle, at the stack's limit) |
| Add to zone at the stack's limit (9 frames: the newest replaces the top) | Safe by construction: `offer_chosen_at` is always the newest list's depth and an older list is always below it. One fuzz run reached it (five offers deep) and imported only from the last offer's own list |
| Other things drawn over a confirmation (a call, a refused PTT, a private call, a low battery, an emergency) | All are banners or their own screen; none draws over the choices unmarked |

## Nothing regressed

| Check | Result |
|---|---|
| Host suite (`host-cc.sh`) | exit 0, no warnings; `uiPrototypeTest.py` 91 tests; `uiSim --layout` 17,056 screens, 0 problems; 271 ellipses |
| Pixels | 2,939 compared: 162 differ from `rf-base-step8`, 0 from the R5 snapshot. `gmake ui-gallery` changes no file |
| Sanitizers (`run-ui` under ASan and UBSan, scratch copy) | exit 0, no report; 91 prototype tests pass |
| Stack | GD-88 204 B free (default and maximal), MD-380 316, MD-9600 96 (88 maximal); unresolved 59, 59, 80 |
| Firmware | `ci.sh --quick --steps firmware` on GD-88, MD-380, MD-9600, DM-1701, MD-UV380: passed. GD-88 804,900 B, maximal 48 B free; DM-1701 maximal 5,472 B; MD-UV380 maximal 4,208 B |
| Mutants | 12 of 12 fail a test (those in the table above, and the cover flag never cleared: 296 failures) |

## Three commits landed after my pin

`68aec729`, `47600c62` and `bdcf8b2f` (`LTO=3p` and no `BACKLIGHT_TEST` in the GD-88's maximal build) arrived while I
worked. They touch no UI code or test. I built them at `bdcf8b2f`; the plan's figures hold:

| Check | Result |
|---|---|
| GD-88 maximal | 894,352 B, 2,672 B free; every task fits, `start` 84 B free, ui 220 B free; 59 unresolved, 23 functions without a call graph (the default build has the same 23) |
| GD-88 default | 804,900 B, ui 204 B free: unchanged |
| DM-1701, MD-UV380 | default and maximal unchanged (5,472 B and 4,208 B free) |

Not checked: FreeRTOS built with LTO on a radio (the plan says so too), and the other boards.

## Notes

1. **The spec and manual don't name the two-line notice as a cover.** Minor, docs.
   `docs/spec/ui.md:125` and `:129` say "no banner or volume bar"; `docs/user/05-keys-and-navigation.md:119` names
   only the volume bar. The code now also waits for a two-line toast (`ui_app.c:193`). Round 2's R-2 was the same gap
   for the volume bar. Fix: add "or a notice on two lines" in those three places.

2. **`03954118` does change one behavior, in the safe direction.** Low.
   `ui_overlay_top` now marks a banner's frame too (`ui_screens.c:712`), so after Back hides a waiting banner, a key in
   the same burst still counts the screen as covered until the next frame.
   Repro on 128 x 64: `ok 8 9 row:Factory_reset ok zoneoffer:9991234 queued:back,ok expect:confirmpage=1` passes at
   `4bed2765` and gives 2 at HEAD; one more OK opens the text. Nothing is decided either way, and it matches the
   rule. The commit message and the PR plan say "no behavior of their own". Fix: say so there, and add this script
   as a test or accept it.

3. **Choices seen once stay live under a later cover.** For the owner; older than this round.
   The reading page waits while covered, but the choices don't once a frame drew them (`ui_app.c:213`, the spec's
   rule). Repro on 160 x 128: `ok 8 9 row:Factory_reset ok alert:9991234 queued:up,ok` resets the radio while the
   banner hides "Yes, reset" and the moved highlight. It is the documented behavior, unchanged since `efbb13b7`. If
   you want it closed: make `row_shown` also require `!covered()`.

4. **No test can check which zone Add to zone imports into.** Low, tests.
   The simulator drops the zone index (`tests/host/sim/ui_sim.c:2108`), so the nested-picker test proves the stale
   list imports nothing, not that the right list imports into the right zone. Fix sketch: record the index and add
   `expect:zs_into=`.

5. **French's Factory reset question lacks its warning.** Upstream, out of scope.
   `core/ui/lang/fr.po:4663` translates "Reset all settings to factory defaults? Channels stay. This can't be undone."
   as "Réinit. usine ?" on every display (upstream's French PR, in `main`). It isn't in the post's "Reported, not
   fixed" list.

## What I ran, and didn't

- Ran: the host suite; the pixel snapshot against two baselines and the gallery; the quick firmware step with stack
  checks on five boards; 12 mutants against `uiFlowTest`, `uiFlowTestPanels` and `uiPrototypeTest.py`; a consent
  fuzzer with a frame-based oracle (3,600 general runs, 720 nested-picker runs), checked against two mutants; two
  directed sweeps; a 480-run differential against `4bed2765`; the 220 x 200 sweep; the Chinese-build comparison;
  the UI tests under ASan and UBSan; the PR plan's commit placement; the GD-88, DM-1701 and MD-UV380 builds again
  at `bdcf8b2f`.
- Not run: the radio, the full CI matrix, the DM-1801 Pro, DB25-D and DM-32UV builds, the historical cost builds,
  i18n, doc links, the generic check and reuse lint, Codex's own evidence scripts.
- Limits: my oracle samples the frame after each key, not the frames inside a press, and it can't see Chinese text
  past 40 bytes of a line, so the Chinese long offer on 220 px and wider is checked only by the suite's own test. The
  simulator ignores the import's zone (note 4). The docs check covered the passages this round changed, not the whole
  post.

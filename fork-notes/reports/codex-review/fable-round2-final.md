<!-- Fork-only record. Evidence this report cites stays outside the repository, in rf-port-out/fable-verify/. -->

# Adversarial verification, round 2: final check

Commit checked: `6fb34f0a` (`feat/gd88-gui`), fixes `761de68d..6fb34f0a`. Read-only, in a worktree pinned to
`6fb34f0a` (removed afterwards); mutants in scratch copies.

## Verdict: AGREE

R-1 to R-4 are fixed, each new test fails with its negative check, and nothing regressed. Two notes for the owner at
the end; neither is a defect.

## The items

| Item | Verdict | Evidence |
|---|---|---|
| R-1 choices drawn only under the volume bar | FIXED | The script is in `test_volume_bar_covers_a_confirmation_like_a_banner` on four classes. With `ui_app.c:2218` back to the banner-only test, 4 subtests fail |
| R-2 spec and manual | FIXED | `docs/spec/ui.md` says "no banner or volume bar" in all three places; the manual says OK on a question's page waits about 3 seconds after the knob is turned. Both match the code (`VOLUME_MS` 3000) |
| R-3 two-line hint footer | FIXED | See below |
| R-4 figures | FIXED | DM-1701 maximal 5,552 B free, MD-UV380 maximal 4,288 B, MD-UV380 default 23,648 B: my builds give the same, and those boards didn't change after `761de68d` |

## R-3 in detail

| Check | Result |
|---|---|
| The texts | "Settings>Programming>" / "Hardware" on 220 x 310, one line on 310 x 240. Italian "Scegli un canale utente per" / "parlare" is whole |
| Off screen, overlap, cuts | All 28 refusal reasons x plain, repeater and trunked channels x five languages on 220 x 310 and 310 x 240 (plus the French P25 system): `layout=0`, `cuts=0`, `midcuts=0` |
| Other Home states, by eye and `layout=0` (Italian, both classes) | Dual watch, VFO, during a call, Large text, under a message banner, Hint row off (no hint drawn): Home's pane ends above both lines, nothing overlaps |
| Other screens | `uiSim --layout` in five languages: no overlap on either full class in it, fr or zh; English 0 problems; Spanish identical to `761de68d` line for line (560) |
| The test fails with the one-line version | No wrap: 6 subtests fail. Home's pane not raised: 1 fails (`onepaper`). No break after `>`: 5 fail |
| GD-88 stack | ui 1,664 deepest, 204 free, in the default and the maximal build |

## Nothing regressed

| Check | Result |
|---|---|
| Host suite (`host-cc.sh`) | exit 0, no warnings; `uiPrototypeTest.py` 86 tests |
| `cc.sh` against `rf-base-step8` | 2,939 compared, 162 differ; all 2,939 frames byte-identical to the R5 fix round's snapshot, so the same set |
| Stack | GD-88 204, MD-380 316, MD-9600 96 B free (88 maximal); unresolved 59, 59, 80 |
| Firmware | `ci.sh --quick --steps firmware` on five boards passed, no warnings |
| Consent fuzz | 5,000 burst runs with banners and calls: 0 failures. 3,800 replacement runs: one hit, a false positive of my page count (Chinese digit widths change the wrap), as in round 2 |

## Notes

- **The GD-88 maximal build has 108 B left.** It was 524 B at `761de68d`; the wrap added about 400 B to that board.
  It fits and CI passes, but the next change to shared UI code on that board will likely overflow it. The plan's
  progress line gives the default image only.
- **The two hint lines can start at different left edges.** Each line picks its own x by its width, so on 220 x 310
  the Italian first line starts at 2 px and "parlare" at the margin (`panels.c`, the loop after `ui_fit_end`).
  Cosmetic.

## What I ran, and didn't

- Ran: the host suite; `cc.sh ... nofw`; the quick firmware step with stack checks on the GD-88, MD-380, MD-9600,
  DM-1701 and MD-UV380; four mutants against `uiFlowTest`, `uiFlowTestPanels` and `uiPrototypeTest.py`; the refusal
  sweep; `uiSim --layout` in five languages; the burst and replacement fuzzers.
- Not run: the radio, the full CI matrix, the DM-1801 Pro this time, sanitizers (clean at `5f89c26f`), i18n, doc
  links, the generic check and reuse lint.
- One comparison is partial: the before-and-after layout listing covers English and Spanish only. For Italian,
  French and Chinese I checked the new listing for overlaps on the two full classes instead (none).

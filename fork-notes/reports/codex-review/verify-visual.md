<!-- Fork-only record. The screenshots and logs these reports cite (renders/, logs/, verify-renders/,
     verify-logs/) stay outside the repository, in rf-port-out/codex-review/ beside the checkout. -->

# Verification of the visual findings (Codex review, 59f54ac8)

I reproduced each finding myself and judged it on its merits. The work was read-only: nothing changed in the repository.

- Build: worktree `rf-work.noindex/vfy-visual` at `59f54ac8`, `RFOUNDRY_THIRD_PARTY=<main>/third_party`,
  `rm -f tests/host/uiSim`, then `gmake -C tests/host CC=$PWD/fork-notes/tools/host-cc.sh -j16 uiSim uiSimFr`. Zero
  warnings. The native `uiSim` has P25, P25 trunking, NXDN and satellites compiled in.
- Upstream control: worktree at `7c79187f` (upstream `main`) with its own `uiSim`, used for L-02 and VC-01. Removed afterwards.
- "Original" control on the same geometry: the prefix `REF` = `ok 8 1 row:Theme ok down ok expect:shows=Original long:back`.
  I also rendered the reference classes (`160x128`, `160x120i5`, `240x320`).
- Command form: `tests/host/uiSim --geom <class> --scale 2 --script "<script>" --out verify-renders/<name>.png`.
  Identical frames were checked by SHA-256.
- The renders are in `codex-review/verify-renders/`.

## Summary

| Finding | Verdict | My severity | Owner decision |
|---|---|---|---|
| VC-01 Start new hides what it erases (compact) | CONFIRMED (wider than reported) | blocker | yes |
| VL-01 DMR TX wait/admit/talk/end identical | CONFIRMED-ADJUSTED | major | yes (light) |
| VL-02 P25/NXDN lose caller and mute reason | CONFIRMED | blocker | yes (light) |
| VC-03 compact GPS Signal has no bars | CONFIRMED | major | no |
| VC-04 compact GPS pages lose longitude | CONFIRMED | major | no (owner may pick which row yields) |
| VL-03 FM TX loses DTMF digits | CONFIRMED | major | yes (light) |
| VL-04 emergency instructions low contrast | CONFIRMED | major | yes |
| VL-05 typed frequency trim nearly invisible | CONFIRMED | major | yes (light) |
| VL-06 locked SFR/trunked Home lose the unlock sentence | CONFIRMED | major | no (implements a decided rule) |
| VL-07 Large text docs overstate Commercial | CONFIRMED-ADJUSTED | minor | no for the docs fix |
| VL-08 private TX shows the contact twice, no call type | CONFIRMED-ADJUSTED | minor | yes (light) |
| F-A1 long value erases its label (fr/es, compact) | CONFIRMED | major | no |
| L-02 dual watch text runs off the edge (translations) | CONFIRMED-ADJUSTED / partly PRE-EXISTING | minor | no |
| B-04 compact shows a GPS clock row with no effect | CONFIRMED-ADJUSTED (follows from a decision) | minor | yes |

"Light" means the fix uses existing, translated words, but it changes a frozen GD-88 frame in a state the baseline
doesn't cover. Per the rule, the owner should see that frame.

---

## VC-01 Start new hides what it erases on the two smallest displays

- **Verdict:** CONFIRMED, and wider than reported. This is a property of every list body on the compact layout, not
  only this screen.
- **My severity:** blocker. It breaks `docs/ux/principles.md`: "The confirmation names the thing and the consequence"
  (the rule for destructive actions). Information is lost exactly where the user consents.
- **Evidence:**
  - `foreign quick 2 long:ok down` at `160x128iL2T1-panels`, which is `vc01-160x128iL2T1-panels-panels.png`. The body
    ends "Another firmware's codeplug? Start…". At `160x128-panels` it ends "…Start new…".
  - The body is the same with Cancel focused (`-first.png`), with Use anyway focused (`-third.png`) and after 5 s
    (`-wait.png`). No state shows the consequence.
  - The Original look on the same geometry (`-original.png`), the `160x128` reference class and upstream `main`
    (`vc01-160x128-upstream-main.png`) show the whole text. Panels at 210 x 176 shows it too
    (`vc01-220x176iR10-panels-panels.png`).
  - The same happens on Factory reset at 158 x 127. "Channels stay. This can't be undone." is lost
    (`vc01-factory-reset-panels.png` against `vc01-factory-reset-original.png`).
- **Cause:** this work. The compact layout makes `small` 8x16 (`panels_layout`). The shared body rule
  (`list_body_end`, `ui_screens.c:3847`) gives a body half of the remaining room, about 2 lines at 8x16 on 127 px. The
  body needs 5 to 6 lines. Not decided anywhere. The "no text smaller than 8x16" decision is the root, but cutting a
  confirmation was never decided.
- **Fix sketch:** the room can't hold the text in 8x16 beside the rows (127 px leaves 4 lines in total). It needs a
  second presentation:
  - (a) Where `ui_list_body_fits` fails on a confirmation, show the body alone first, then the choices. The message
    screen already does this with its "Full message" row (`msg_enter`, `ui_menus.c:1028`).
  - (b) Shorter `{long|short}` forms of these bodies.

  Either way, add a test that the destructive body is shown whole at 158 x 127. Effort: small to medium (a).
- **Needs an owner decision:** yes. Either a new step or row in the flow, or new short wording. The GD-88 frames don't
  change.

## VL-01 DMR voice admission, speech and call termination have identical frames

- **Verdict:** CONFIRMED-ADJUSTED. The frames are identical as reported, but I rate it major, not blocker.
- **My severity:** major. The radio behaves correctly. What is missing is operating feedback: when speech starts to go
  through. The TX mark, target and timer still show. It would be a blocker only if `ui.md` 9.1's "what each screen shows
  is shared" stays as written (see below).
- **Evidence:** I ran `pttdown txstate:wait`, `pttdown txstate:permit`, `pttdown` and `pttdown txstate:ending`.
  - On `320x240iR10-panels` all four Panels frames have the same hash (`91da6893…`): `vl01-320x240iR10-panels-panels-*.png`.
  - On `160x128iL2T1-panels` all four have the same hash too (`85812fee…`).
  - The Original look on the same geometries shows four different frames (WAITING, ADMITTED, TALKING, ENDING):
    `vl01-*-original-*.png`.
- **Cause:** this work. `panels_home_lines` (`panels.c:1357`) draws only the target and the time left during TX. The
  spec's 9.11 describes exactly that ("while transmitting the talk target and the time left"), so the spec is
  incomplete, not decided. The step 7 QA kept WAITING and ADMITTED for the compact trunked call, but conventional DMR
  was never addressed. The reviewer did not flag it as challenging a decision.
- **Fix sketch:** move the word choice in `ui_screens.c:2197` (WAITING / WAKING RPT / ADMITTED / ENDING) into a shared
  `ui_dmr_tx_word()`. Then, in the Panels TX branch, put that word in the first line in TX red while
  `d->state != RDMR_TX`, and the timer in the second. Add a `uiThemeTestPanels` case for the four states. Effort: small
  (about 20 lines plus a test).
- **Needs an owner decision:** yes (light). The words exist and are translated, but the GD-88 TX frames change in those
  states.

## VL-02 P25 and NXDN calls lose the caller and the explanation for muted audio

- **Verdict:** CONFIRMED.
- **My severity:** blocker. P25 and NXDN are on by default, and P25 is checked on air on the DM-32UV (feature-matrix.md),
  whose default theme is Panels. During an encrypted call the user hears nothing and Home gives no reason. The strip's
  privacy slash doesn't appear either: the clear and encrypted frames are byte-identical. The Original look shows
  "Encrypted: not played" or "ID 3101234 → TG 7". It is the same class of defect as VL-01, but here all call
  information is lost, on a default configuration.
- **Evidence:**
  - At `240x320i10x5` and `320x240iR10-panels`, `dlmode:p25 p25rx:3101234,7` and `…,e` give identical Panels frames
    (`vl02-*-panels-p25*.png`). They differ from idle only by the strip's signal bars (`-p25idle.png`).
  - `dlmode:nxdn nxdnrx:1234,7,p` and `…,e` are identical too.
  - The Original look shows the lines: `vl02-*-original-p25*.png`, `-original-nxdn.png`.
  - The compact layout behaves the same: `vl02-160x128iL2T1-panels-panels-p25enc.png`.
- **Cause:** this work. The RX branch of `panels_home_lines` is `#if CONFIG_DMR … v->ch.mode == RADIO_MODE_DMR` only.
  Not decided: shared behavior 1 names DMR, but nothing decided that P25 or NXDN show less.
- **Fix sketch:**
  1. Export `air_call()` and a text form of `air_call_line()` (`ui_screens.c:2336–2380`) as `UI_THEME_SHARED`.
  2. Add a `CONFIG_AIR` branch to `panels_home_lines`: line 1 is the caller, or the warning "Encrypted: not played" /
     "Other TG: not played" in amber; line 2 is the destination.
  3. Have `panels_strip` pass the encrypted state to the privacy-key slash.
  4. Add played and muted assertions for both protocols with Panels selected.

  Effort: small to medium.
- **Needs an owner decision:** yes (light). The words exist, but the frames change in a state that GD-88 (P25 ●) can
  reach.

## VC-03 The two smallest GPS Signal pages drop all satellite bars

- **Verdict:** CONFIRMED.
- **My severity:** major. The whole chart is missing, so the per-satellite signal is lost.
- **Evidence:**
  - `ok 6 1 3` at `160x128iL2T1-panels` and `160x128-panels` shows "9 of 14 in the fix" over an empty area
    (`gps-160x128iL2T1-panels-panels-signal.png`, `gps-160x128-panels-panels-signal.png`).
  - With Hint row off it is still empty (`-signal-hintsoff.png`).
  - The Original look on the same geometry draws 12 bars (`gps-160x128iL2T1-panels-original-signal.png`), and so does
    the DM-1701 class (`gps-160x120i5-refclass-signal.png`). Panels at 210 x 176 draws them as well.
- **Cause:** a latent bug in shared code that this work triggers. `draw_signal` (`ui_gps.c:436`) reserves two rows of
  `tiny` labels and returns when fewer than 4 px are left. The compact layout makes `tiny` 8x16, so 2 × 16 px of labels
  leave 1 to 2 px. Not decided.
- **Fix sketch:** where `hmax < 4` and `rows > 0`, drop one label row (then all labels) and recompute `base` before
  giving up. Every frame that draws today stays the same: Original, the GD-88 and 220 x 310. The compact layout gets
  bars with one row of IDs, or none. Add a host check that a compact GPS Signal frame has bar pixels. Effort: small
  (about 5 lines).
- **Needs an owner decision:** no. The frozen frames are unchanged and there are no new words.

## VC-04 Neither compact GPS coordinate page gives the complete position at 158 or 160 px

- **Verdict:** CONFIRMED.
- **My severity:** major. A user can't read the longitude of the fix anywhere on these screens.
- **Evidence:**
  - GPS Status (`ok 6 1`) stops at "Lat 42.360100 N" (`gps-160x128iL2T1-panels-panels-status.png`).
  - GPS Grid (`ok 6 1 4`) shows the locator and the DMS latitude only (`-panels-grid.png`).
  - The Original look shows the full set on both pages: Lat, Lon, Alt, Speed, HDOP, and both coordinate pairs
    (`-original-status.png`, `-original-grid.png`).
  - With Hint row off, the freed row stays blank (`-status-hintsoff.png`): GPS pages end at `hint_y`, not at the bar.
  - 210 x 176 is fine.
- **Cause:** this work (8x16 everywhere in the compact layout), drawn by the shared `ui_gps.c` rows. Not decided.
- **Fix sketch:** two parts, both compact only.
  - On Status, where the rows don't all fit, keep Lat and Lon as a pair ahead of "Sats". The Signal page already says
    "9 of 14 in the fix". Do this only when they don't fit, so Original and the full layout keep their order.
  - Let the GPS pages use the hint row's room when it is hidden, as compact lists do.

  Add an assertion that a fix shows both coordinates at 158 x 127. Effort: small.
- **Needs an owner decision:** no. It is compact only, with no new words, and the GD-88 frames are unchanged. The owner
  may want to choose which row yields; that is the reviewer's open question 1.

## VL-03 FM transmit stops showing the DTMF digits sent

- **Verdict:** CONFIRMED.
- **My severity:** major. The original shows "DTMF 5551234#", and Panels has a free first line in FM TX where it could
  go. Sidetone softens the loss, but a user typing digits would notice that nothing appears.
- **Evidence:** `down pttdown dtmf:5551234#` and `dtmf:9992222` give identical Panels frames on `320x240iR10-panels`
  (`c94c42c1…`) and on `160x128iL2T1-panels`. The Original look shows each sequence (`vl03-*-original-a.png`).
- **Cause:** this work (`panels_home_lines` TX branch). Not decided.
- **Fix sketch:** in the TX branch, when `v->dtmf_digits[0]`, line 1 is "DTMF " plus the digits (ink fg), and the timer
  moves to line 2. This is the reference's own string (`ui_screens.c:2459`). Effort: small (about 6 lines plus a test).
- **Needs an owner decision:** yes (light). It changes a TX frame in a state the baseline doesn't cover.

## VL-04 Emergency acknowledgement and dismissal instructions are barely legible

- **Verdict:** CONFIRMED.
- **My severity:** major. The bar's OK and Back still show, but what they do (acknowledge, hide) is only in that line.
- **Evidence:**
  - `emergency:9991234` and `daynight:night emergency:9991234` on `320x240iR10-panels`, `240x320i10x5` and
    `160x128iL2T1-panels` (`vl04-*.png`).
  - Measured on my renders with WCAG luminance: Day ink (49,76,98) on (189,40,41) is 1.49:1; Night (180,194,213) on
    (255,117,115) is 1.44:1. Both match the reviewer's figures.
  - The Original look draws the hint in its own bar (`vl04-320x240iR10-panels-original.png`).
- **Cause:** this work. `ui_draw_emergency` clears the whole screen to `tx`. The Panels hint row sits above the bar, on
  the red, in `ui_col.dim` (`panels.c` hint draw). The frame is in the frozen GD-88 gallery (`emergency.png`), so the
  owner approved it as part of the freeze. Its contrast was never decided, and the reviewer didn't flag it as a
  decision.
- **Fix sketch:** in `ui_draw_emergency` on color displays, fill from `L->hint_y` down with `ui_col.bg`. The reference
  bottom repaints its own bar, so the Original look is unchanged; check with `cc.sh`. Panels then shows the instruction
  on the normal ground above the bar. An alternative is to draw the Panels hint in `pill_fg` on this screen. Effort:
  small.
- **Needs an owner decision:** yes. It changes a frozen GD-88 frame.

## VL-05 Typed frequency-trim digits disappear against the pane

- **Verdict:** CONFIRMED.
- **My severity:** major, on a service screen (Programming > Frequency trim). The "At 440 MHz +528 Hz" rows still
  reflect the value, but the number being typed is unreadable.
- **Evidence:**
  - `trim ok 8 9 row:Frequency_trim ok 1 2`, Day and Night, on three Panels classes (`vl05-*.png`).
  - The Original look draws it in accent blue (`vl05-320x240iR10-panels-original.png`).
  - The slider's filled span is just as faint. The full layout's "-10 / 0 / +10" scale doesn't show on Panels.
- **Cause:** shared code with a theme-specific meaning. `trim_draw` (`ui_menus.c:5447`) inks the typed number in
  `ui_col.focus`, which is the accent in the reference theme but the light row-highlight fill in Panels. It is the only
  shared text drawn in `ui_col.focus` (`grep`). Not decided. The decided rule "numbers: a value editor … in the theme's
  accent color" points to the fix.
- **Fix sketch:** add an `edit` (accent) color to `ui_colors_t`. The reference sets it equal to `focus`, so its frames
  are unchanged; Panels sets its `accent` (36,79,136 / 152,191,231). Use it for the typed number and the slider fill.
  Effort: small (a field in two palettes plus one line).
- **Needs an owner decision:** yes (light). The frozen `freq_trim_typing` GD-88 frame changes.

## VL-06 Locked trunked and repeater Home lose the unlock instruction

- **Verdict:** CONFIRMED (full layouts only).
- **My severity:** major. It breaks a decided rule. With Hint row off, the screen says nothing about how to unlock; the
  lock mark remains.
- **Evidence:**
  - `ok 8 1 row:Hint_row ok long:back sfrrpt long:quick wait:5000` on `320x240iR10-panels` and `240x320i10x5` gives an
    empty bar (`vl06-*-sfr-hintoff.png`). It is the same on trunked (`t3 dlpos:3`, `vl06-*-t3-hintoff.png`).
  - With hints on, the sentence is in small type above an empty bar (`-sfr-hinton.png`).
  - Conventional Home shows "Locked: hold * to unlock" in the bar (`-conv-hintoff.png`), and the compact layout is
    correct (`vl06-160x128iL2T1-panels-sfr-hintoff.png`).
- **Cause:** this work. `panels_home` sends the full layout's operational Home to `ui_reference_home` and bypasses
  `panels_home_footer`, whose locked case is the Panels rule. This breaks the decision "Keys locked: Home's soft key bar
  shows the unlock sentence in large text … not two labels".
- **Fix sketch:** draw the full layout's operational Home as `panels_home_operational` does: the reference body in the
  Panels regions, then `panels_home_footer` (or at least its `s->locked` branch). Verify hints on and off. Effort: small.
- **Needs an owner decision:** no. It implements the decided keys-locked rule; only locked SFR and trunked frames change.
- Side note (not in the finding): on the same path, unlocked SFR Home with Hint row off shows only "Back" on the bar,
  with no "Menu" (`vl06-320x240iR10-panels-sfr-unlocked-hintoff.png`). The same footer fix may cover it.

## VL-07 Published Large text guidance overstates its effect on Commercial Home

- **Verdict:** CONFIRMED-ADJUSTED. The claim is also wrong about the zone in both profiles.
- **My severity:** minor (docs).
- **Evidence:**
  - Commercial Home with and without `ok 8 1 row:Large_text ok long:back` is byte-identical in four states: idle,
    `rx:…`, `down fmrx`, `pttdown`. That holds on both full geometries (`vl07-*-normal.png` and `vl07-*-large.png`).
  - I confirmed the toggle is on (`vl07-toggle-check.png`).
  - Amateur changes (`vl07-amateur-*.png`): the main line goes to 1.5x, the target is large and the details go. The
    zone ("Local repeaters") keeps its size there too.
  - The code agrees: `zf = L->medium` and `lf = L->medium` whatever Large text is set to (`panels.c` about 1540).
    Commercial already uses 6 quarters.
- **Cause:** a docs and code mismatch. `docs/ux/panels-theme.md:173` and `docs/user/06-home-screen.md:28` say the zone,
  the channel name and the talk target get larger in both profiles. The decision "Large text works in every layout"
  (shared behavior 3) is met only nominally on Commercial: the target is larger when one shows.
- **Fix sketch:** docs only. Large text enlarges the talk target (and Amateur's channel name to Commercial's size) and
  leaves out the details; the zone and the call lines keep their size. Effort: trivial. Making the call lines larger
  would be a design change.
- **Needs an owner decision:** no for the docs fix; yes if the behavior should change instead.

## VL-08 A private DMR transmission shows the contact twice and omits the call type

- **Verdict:** CONFIRMED-ADJUSTED. It is real, but I rate it minor.
- **My severity:** minor. Commercial shows "Q1ABC Joe" both as the (differing) target and in the TX line, and nothing
  says Private. Amateur's target line reads "Q1ABC Joe · ID 9991234" (the ID implies a person), and compact shows the
  name once. Nothing critical is lost; one line is wasted and the call type is implicit.
- **Evidence:** `9 9 9 1 2 3 4 ok wait:5000 pttdown expect:txpriv=1 expect:shows=Q1ABC_Joe expect:hides=Private`
  passes on `320x240iR10-panels` and `240x320i10x5` (`vl08-*-panels.png`). The Original look passes
  `expect:shows=Private` (`vl08-*-original.png`). See also `vl08-*-panels-amateur.png` and the compact frame.
- **Cause:** this work. The TX foot line repeats the target by design (spec 9.11), and the target line above shows it
  too because it differs. Not decided.
- **Fix sketch:** in the TX branch, when `private_call` and the target line already shows the target, use the existing
  `ACT_ROW_PRIVATE_CALL` ("Private call") as line 1, with the timer in line 2. Effort: small.
- **Needs an owner decision:** yes (light). The words exist, but the GD-88 private-TX frame changes.

## F-A1 A long setting value can erase its label and overrun the focused row

- **Verdict:** CONFIRMED.
- **My severity:** major, limited to French and Spanish on the compact layout. It is a layout defect, not wording, so
  "non-default languages don't block" doesn't apply. The decided compact rule says values are cut at the end; here the
  value isn't cut and the label disappears.
- **Evidence:**
  - `UI_LANG=fr uiSimFr --geom 160x128iL2T1-panels` with `ok 8 8 row:SK1 ok row:Moniteur_verrouillé ok wait:1600`
    (é as Latin-1). `expect:layout=0` fails with: outside the screen: "Moniteur verrouill~" at -2,72 152x16.
    Renders: `fa1-fr-rest.png`, `fa1-fr-slide.png`.
  - Unfocused, the value still overruns its pane and "SK1" is gone (`fa1-fr-unfocused.png`).
  - Spanish "Nombre / número TG" behaves the same (`fa1-es-*.png`).
  - The Original look on the same geometry (`fa1-fr-original.png`) and Panels at 210 x 176 (`fa1-fr-220x176-panels.png`)
    are fine.
  - No crash risk: a negative `room` passed to `gfx_clip` gives an empty clip (`clip_x1 < clip_x0`), so nothing draws.
- **Cause:** this work (compact 8x16 rows). `ui_row_text` gives the value priority and `panels_row_slide` doesn't guard
  `room <= 0`.
- **Fix sketch:** in the compact cell path, cap the value at the row width minus a minimum label room (the label's
  first form or digit plus the gap). Shorten it with its shortest form, then `ui_fit_end`. In `panels_row_slide`, return
  `false` when `room <= 0`. Keep it out of `ui_row_text` itself so the Original look is untouched. Effort: small.
- **Needs an owner decision:** no. It is compact only, with no new words.

## L-02 Dual-watch activity text runs off the right edge in translation

- **Verdict:** CONFIRMED-ADJUSTED, partly PRE-EXISTING.
- **My severity:** minor. It is translation-only, and the words are logged for native review. One real information
  loss: French "Réception sur B, en sourdi…" loses the "muted" word.
- **Evidence:**
  - `UI_LANG=es uiSim --geom 160x128iL2T1-panels --script 'quick 7 ctx 3 5 ok wait:3000'`: "Aún no se recibiero" is cut
    by the screen with no ellipsis (`l02-es-160x128iL2T1-idle.png`). Also at 220 x 310 (`l02-es-240x320-idle.png`).
  - French with two receivers at 220 x 310 overflows (`l02-fr-240x320-tworx.png`).
  - English fits (`l02-en-160x128iL2T1-idle.png`).
  - The same Spanish overflow is in the Original look (`l02-es-160x128-refclass.png`) and on upstream `main`
    (`l02-es-160x128-upstream-main.png`). `git show 7c79187f:core/ui/ui_screens.c` has the same unfitted `gfx_text` for
    `EMPTY_NO_CALLS_HEARD` and "Receiving on …, muted".
  - `expect:layout=0` passed on all of these, so the layout check misses the overflow (a test gap).
- **Cause:** the unbounded draw is upstream's shared code. This work made the list show on more classes (the decided
  Nov 28 dual watch history in Panels) and in 8x16 with an inset, so it shows on more sizes.
- **Fix sketch:** fit both strings to `w - inset` with `ui_fit_end` (end ellipsis). Later, add translated short forms
  through native review. Effort: trivial. This changes some non-English Original frames from a hard cut to an ellipsis;
  the English frames don't change.
- **Needs an owner decision:** no (mechanical, no new words).

## B-04 Compact Panels offers a GPS clock switch with no visible effect

- **Verdict:** CONFIRMED-ADJUSTED. It reproduces, but it follows from a decision, so it is less severe than reported.
- **My severity:** minor. It is a dead setting with nothing lost. It is misleading, and it costs about 73 B of month
  names on compact-only builds.
- **Evidence:**
  - The row is there on `160x128-panels` (`b04-160x128-settings-row.png`) and at 158 x 127.
  - With `gps:fix`, Home with the clock on and off is byte-identical: `73bc972d46f8…`, the reviewer's hash
    (`b04-160x128-home-clockon.png`, `-clockoff.png`).
  - 220 x 310 shows "21 Nov" (`b04-240x320-home-clockon.png`).
- **Cause:** a decided behavior with an undecided consequence. "The GPS clock is off on this class" (gui-plan.md, Nov 27,
  160 x 128) decided the missing clock. Panels declares `UI_THEME_OPT_GPS_CLOCK` per theme, not per layout, so the row
  stays. The reviewer marked "Challenges a decision: no", but the finding rests on that decision. The general rule "No
  feature or menu item is hidden by theme or layout" doesn't strictly cover it, because appearance options are not
  features (ui.md 9.4).
- **Fix sketch:** make the option layout-aware:
  - On builds that compile only the compact layout, leave it out of the descriptor at compile time. This also drops the
    month strings.
  - On builds with both layouts (GD-88 with the 210 x 176 panel), have `ui_theme_has` consult the active layout.

  Keep the stored value. Effort: small to medium.
- **Needs an owner decision:** yes. It hides a Settings row by layout.

---

## Most important real issues

1. **VC-01 (blocker):** on the compact layout, every confirmation's body is cut to about two 8x16 lines. Start new and
   Factory reset hide their consequences, which breaks the destructive-confirmation principle. The fix needs a
   presentation or wording decision from the owner.
2. **VL-02 (blocker) and VL-01, VL-03, VL-08 (same root):** the Panels Home foot lines handle only DMR voice target,
   timer and DMR receive. P25 and NXDN receive (on by default and checked on air on the DM-32UV, whose default theme is
   Panels) shows no caller and no reason for the silence. DMR TX admission states, DTMF and the private-call type are
   lost too. One shared-helper fix in `panels_home_lines` covers all four, with existing translated words.
3. **VC-03 and VC-04 (major, compact GPS):** no satellite bars, and no longitude on either coordinate page at
   158 to 160 px. VC-03 is a 5-line shared fix with no owner decision.

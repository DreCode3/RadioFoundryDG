<!-- Fork-only record. The screenshots and logs these reports cite (renders/, logs/, verify-renders/,
     verify-logs/) stay outside the repository, in rf-port-out/codex-review/ beside the checkout. -->

# RadioFoundry GUI review · 59f54ac8

**Verdict: not ready for upstream submission.**

## Summary

- On conventional DMR, Panels shows the same transmit screen while waiting for permission, admitted, talking and ending. Original distinguishes all four on the same simulated radio.
- At 158 × 127 and 160 × 128, selecting **Start new** hides what the action erases. One more OK accepts it. The same compact layout also loses GPS longitude and the satellite signal graph.
- Panels loses other operating feedback, including the FM DTMF sequence and the caller or mute explanation on feature-enabled P25/NXDN. In both palettes, emergency instructions and the frequency-trim value have particularly low contrast.
- Builds and stored screenshots are reproducible. The tests can still pass when operator-visible information disappears, a translated gallery skips screens, or the saved Night palette fails to return.
- The switch matrix found two fit-rule errors outside the factory defaults. One loses an otherwise usable theme. The other links tens of kilobytes for a theme the user cannot select.
- Re-cut the upstream series with its actual dependencies and revise the Discussion's claims about press budgets, shared information and switch-off cost. The smaller build and i18n changes can be considered separately from Panels once their own checks pass.

Side-by-side controls for the transmit screen, destructive warning and GPS chart (`renders/reference/three-controls.png`)

## What ran and what did not

| Area | Scope and result |
|---|---|
| Pinned source | Reviewed the fork's first-parent changes through `59f54ac8c318979c759166b1e77194382ffd2a02` against the prompt, design decisions, source and PR plan. Used separate disposable worktrees for all builds and simulations. |
| Firmware and stack | Built defaults for all ten board targets and all seven requested individual switch-offs on GD-88, DM-32UV, MD-380 and DB25-D. All 32 builds in that four-board matrix linked with zero compiler warnings. Ran default stack checks across the fleet and Panels-off stack checks on the four named boards. The GD-88 default used 799,332 B flash and 205,848 of 216,576 B RAM. UI stack headroom after the checker’s overhead and reserve was 204 B. These are linker and static-analysis measurements. Three additional inset builds brought the total to 41 linked images, all warning-free. Fourteen static stack checks passed. Switches, stack and CI comparisons (`logs/build-matrix/matrix.tsv`) · Fleet defaults (`logs/build-matrix/fleet-defaults.tsv`) |
| Host and animation | The full GNU make host suite exited 0, including the three theme suites, flow tests, 55 prototype tests and 17,056 stock layout checks. Measured redraws, position-service queries, width calculations and panel rows with counters. A separate ASan+UBSan build completed the 17,056 cases with no diagnostic. Sanitized run (`logs/reference/sanitized-layout.log`) · Host output (`logs/reference/candidate-host.log`) · Counter output (`logs/reference/perf-counts.log`) |
| Five Panels displays | Re-rendered all 189 committed gallery screenshots on each of 310 × 240, 220 × 310, 210 × 176, 160 × 128 and 158 × 127. All **945** matched decoded pixels. The English visual sweeps added 952 full-layout frames and 528 compact frames, plus targeted Original controls. Reviewed normal and Large text, Commercial and Amateur, Day and Night, DMR/FM receive/transmit/denial, keypad lock, both receivers in dual watch, menu and settings groups, value editors, pickers, text entry, Find, contacts, messages, call log, channels, zones, GPS and scan. Full-layout scripts and coverage (`logs/large/coverage.md`) · Compact scripts and coverage (`logs/compact/coverage.md`) |
| Languages | Exercised English, Spanish, Italian, French and Chinese across all five Panels classes. All 20 translated stock layout runs reported failures. Replaying equivalent key sequences bypassed the English-name selectors and produced 4,735 successful frame scripts across all 25 language/size combinations. The French and Chinese simulators omit some optional features. Scope and limits (`logs/languages/coverage.md`). Verified all 1,227 generated IDs against catalog text or English fallback under all five language selections, including stride boundaries. Checked each catalog's 67 keys with alternate forms. No native-speaker wording review. Render counts (`logs/languages/render-summary.log`) · Catalog proof (`logs/languages/stride.log`) |
| Reference comparisons | The candidate matched all **2,939** PNGs in the supplied step-8 baseline. Also built `7c79187f` and compared its gallery: on the four common named Original classes, 431 same-named frames matched and 236 differed, with additional new/removed gallery names. Sampled differences include approved menu and hint changes. The upstream gallery has no equivalent named GD-88 class, and the inset portrait now defaults to Panels. Differences on these cross-revision controls were not all attributed to individual commits. Baseline (`logs/reference/step8-compare.log`) · Per-frame diff inventory (`logs/reference/upstream-original.csv`) · Selected Original pairs (`renders/reference/original-controls.png`) |
| Tests and submission | Mutated three semantic behaviors in a disposable worktree. Removing the focus-change marquee restart failed its test. Emptying the diagnostic focus cache or removing saved-Night reapplication passed the named theme, flow and prototype suites. Probed descriptor geometry, production storage, independent recut dependencies, press budgets, and the Discussion's image attachments. Mutations (`logs/framework/mutations.log`) · Storage (`logs/docs/selector-proof.log`) · Recut probe (`logs/docs/pr-recuts.log`) · Attachment audit (`logs/docs/attachment-audit.log`) |
| Project rules and recuts | The generic-doc checker passed, 20 key definitions agreed and 230 documentation files yielded zero broken links in the project checker. Applied the first two planned patches to the local upstream candidate base at `5168a55d` and passed three i18n binaries, 24 generator tests and quick firmware CI on the two 720 KB targets. Re-cut validation (`logs/docs/pr12-verification.log`) · Firmware CI (`logs/docs/pr12-firmware.log`). PRs 3–9 were not rebuilt as a complete series. Key check (`logs/reference/keys.log`) · Doc links (`logs/reference/doc-links.log`) · Generic-doc check (`logs/docs/generic.log`) |
| Boundaries | No hardware, on-air, USB/DFU, debug-link device, SDR, external firmware source, GitHub post or push. The 802-configuration historical CI run was not repeated. No current-draw, panel-optics or real-time latency measurements. |

**Review notes.** The catalog checker enforces the number of alternate groups. A translation can omit a member inside a group under the current spec. All current catalogs also met the stricter per-form check requested here. French Quick still has middle-cut tile text in the known localization review area. Static inspection found no direct RTOS wait introduced in the reviewed theme ops or an early exit leaving the dual-watch style pointer installed. Translation controls (`logs/framework/alternate-forms.log`) · French Quick (`renders/languages/french-quick.png`)

## Findings

39 distinct findings, ordered by severity: 11 blockers, 13 major and 15 minor. Under the requested rubric, a false upstream claim or a broken project rule can be a blocker even when the firmware builds.

### VC-01 Panels hides the destructive consequence of Start new on the two smallest displays

- Severity: blocker
- Category: correctness
- Where: core/ui/ui_menus.c:8877, core/ui/ui_menus.c:8890, core/ui/ui_screens.c:3659, core/ui/ui_screens.c:3847, core/ui/themes/panels/panels.c:2281. Compare foreign.png (`renders/compact/160x128iL2T1-panels/panels-day/foreign.png`) and foreign.png (`renders/compact/160x128iL2T1-panels/reference/foreign.png`).
- PR: 8
- What's wrong: At 158 × 127 the complete visible warning with Start new selected is “Another firmware’s codeplug? Start…”. At 160 × 128 it ends at “Start new…”. Neither says that contacts, callsign and DMR ID will be erased or to back up first. The choice commits on one OK press. The preexisting message is fully visible in Original at exactly the same geometries and in Panels at 210 × 176.
- Evidence / repro: Run tests/host/uiSim --geom 160x128iL2T1-panels --scale 1 --script "foreign quick 2 long:ok down" --out foreign.png. Append " ok" to see “New codeplug started” in foreign-confirmed.png (`renders/compact/160x128iL2T1-panels/panels-day/foreign-confirmed.png`). The reference script prefixes "ok 8 1 row:Theme ok down ok expect:shows=Original long:back". The simulator represents the confirmation flow. No device was involved.
- Recommendation: Give the destructive warning a full-text confirmation or a separate readable detail step with the destructive button accessible after the consequences. Test that the risk is visible at the point of consent on the smallest screen in every language. The shared list-body fit helper can detect when a shorter presentation is needed.
- Challenges a decision: no

### VL-01 DMR voice admission, speech and call termination have identical frames

- Severity: blocker
- Category: correctness
- Where: `core/ui/themes/panels/panels.c:1357` and `core/ui/ui_screens.c:2197`. English, conventional DMR on the 310 × 240 and 220 × 310 layouts. Compare admission_wait.png (`renders/large/320x240iR10-panels/panels/admission_wait.png`) and admission_wait.png (`renders/large/320x240iR10-panels/original/admission_wait.png`).
- PR: 7
- What's wrong: A user holding PTT sees the same red TX indicator, target and countdown while waiting for access, after permission, while talking, and as the call ends. On the default field-use screen there is no visual cue for when speech can go through.
- Evidence / repro: Run `pttdown txstate:wait`, `pttdown txstate:permit`, `pttdown` and `pttdown txstate:ending` independently. All four Panels pixel hashes are identical within each geometry. The four Original frames say WAITING, ADMITTED, TALKING and ENDING, confirmed with simulator text assertions. details.tsv (`logs/large/details.tsv`). All three compact classes also produced the same four states pixel-for-pixel in each palette. Simulated DMR data TX additionally lost the SENDING label. Compact controls (`logs/compact/compare-frames.json`)
- Recommendation: Share the DMR state-to-word mapping with the call pane and give admission/ending priority over the repeated TX destination or timer. Cover those four states on a selected Panels class.
- Challenges a decision: no

### VL-02 P25 and NXDN calls lose the caller and the explanation for muted audio

- Severity: blocker
- Category: correctness
- Where: `core/ui/themes/panels/panels.c:1379`, `core/ui/ui_screens.c:2336` and `core/ui/ui_screens.c:2372`. English, 310 × 240 and 220 × 310. p25_cipher.png (`renders/large/240x320i10x5/panels/p25_cipher.png`), p25_cipher.png (`renders/large/240x320i10x5/original/p25_cipher.png`), p25_played.png (`renders/large/240x320i10x5/original/p25_played.png`).
- PR: 7
- What's wrong: The conventional channel's activity area only handles DMR receives. Received P25 and NXDN lose the sending ID, destination and encrypted/muted reason. In Amateur the programmed TG 1 remains above an empty activity area during a received call to TG 7.
- Evidence / repro: `dlmode:p25 p25rx:3101234,7` and `dlmode:p25 p25rx:3101234,7,e` produce pixel-identical Panels frames. Original shows ID 3101234 → TG 7 or “Encrypted: not played.” Reproduced independently with `dlmode:nxdn nxdnrx:1234,7,p` and `dlmode:nxdn nxdnrx:1234,7,e`. Run `python3 check_details.py (`logs/large/check_details.py`) <worktree> <review-dir>` for both geometries. These are simulated feature-enabled configurations.
- Recommendation: Reuse the existing mode-neutral air-call state and line formatter in the two-line Panels region. Add played/muted assertions with Panels selected for both protocols.
- Challenges a decision: no

### B-01 A supported one-pixel bezel adjustment removes Panels from the DM-32UV

- Severity: blocker
- Category: correctness
- Where: boards/dm32/board.mk:15, core/ui/themes/panels/panels.c:52 and :106, config/features.mk:598, dm32-inset.txt (`logs/build-matrix/dm32-inset.txt`)
- PR: 8
- What's wrong: The board declares 320 physical rows, which removes all compact code regardless of drawable width. Increasing just the left inset from 10 to 11 changes the drawable area to 219 × 310. This comfortably meets the compact minimum, but the runtime fit check rejects the compiled full-only theme. The radio silently falls back to Original and loses the Theme selector. The generic simulator allows Panels at the same size.
- Evidence / repro: Build with `gmake BOARD=dm32 CONFIG_DISPLAY_INSET_LEFT=11 BUILD=build/dm32-custom-inset`. The 805,316 B image has Panels enabled, min/max rows 320, and omits Panels from the unsupported list. Run `python3 dm32_inset.py (`logs/build-matrix/dm32_inset.py`)` from the test worktree (use the absolute script path). The probe adds the 11 px left inset to a copy of the DM-32 simulator geometry, leaving the renderer intact. With the board's minimum-row define, `ok 8 1` focuses Colors on that geometry and Theme on the original 220 px geometry. With the generic minimum, both focus Theme.
- Recommendation: Derive which layouts to compile from both drawable dimensions after configured insets. Compile compact only for this 219 × 310 configuration and keep full only for 220 × 310. Add a board-flag fit test on both sides of the boundary.
- Challenges a decision: no

### B-02 An out-of-fit board default can ship 35,492 B of unreachable theme and font assets

- Severity: blocker
- Category: efficiency
- Where: boards/md380/config.mk:15, Makefile:55, config/features.mk:598, core/ui/themes/panels/panels.c:106, out-of-fit.txt (`logs/build-matrix/out-of-fit.txt`)
- PR: 8, 9a
- What's wrong: The build marks a geometry below 158 × 127 unsupported, yet the board enables Panels from the color switch alone. The MD-380 with the documented inset override at 157 × 127 gets both font families, the Panels implementation and its increased UI stack, although a user can select only Original.
- Evidence / repro: With `gmake -s BOARD=md380 CONFIG_DISPLAY_INSET_LEFT=3 BUILD=build/md380-below-min`, run `print-unsupported`, `print-config` and `all` separately. The same configuration reports UI_THEME_PANELS unsupported and UI_THEME_PANELS=y. It links 619,384 B of flash and 110,912 B of main RAM. Explicitly setting `CONFIG_UI_THEME_PANELS=n` gives 583,892 B and 110,752 B. Host controls at 157 × 127 and 158 × 127 respectively put Colors and Theme first in Settings > Display.
- Recommendation: Compute fit before deriving board defaults, and derive Panels-only fonts and stack from the resolved, usable setting. Keep custom overrides explicit. Test both `print-config` and the resulting image at the minimum and one pixel below.
- Challenges a decision: no

### DOC-02 The upstream series drops the input dependency for assigning Quick

- Severity: blocker
- Category: submission
- Where: fork-notes/upstream-pr-plan.md:37,121,157,228; core/input/keyassign.h:46,52; core/ui/ui_menus.c:6914; core/ui/ui_svc_storage.c:1709; tests/host/uiPrototypeTest.py:86; right-key-recut.log (`logs/docs/right-key-recut.log`)
- PR: 5, 7, 9d
- What's wrong: The re-cut drops the prototype history. Its generic Quick key-function value and new validation function come from 7fa07ae1, outside the plan's chosen commits and file areas. The menu and storage consume these symbols. The same omitted commit wires the GD-88 Home key through boards/gd88/board.c, whereas 9d lists config.mk and the manual. The PR 7 Python suite explicitly requires Quick to be assignable on Home and to survive reboot.
- Evidence / repro: `git show upstream/main:core/input/keyassign.h` (local upstream 5168a55d); compile `return keyassign_side_allowed(KEYFN_QUICK, false);` with that header and -std=c11 -Werror -fsyntax-only. Both names are undeclared. Identical probe succeeds with 59f54ac8's header. `git show --stat 7fa07ae1` shows the generic implementation, board wiring, keyassignTest, storage, HIL and simulator changes. The historical full-layout build also failed the later compact test script. Pre-compact control (`logs/docs/precompact-test.log`). The plan also places the producer and consumer of compact test geometries in different PRs: uiPrototypeTest.py:616,629,757 already assumes classes introduced only in PR 8. Independently building the historical full-layout simulator at d04d9c40 and running the pinned short-hint script on those future classes fails on both (logs/docs/precompact-test.log). This historical build is a dependency check, not a complete re-cut PR 7.
- Recommendation: Allocate the generic key assignment, validation, host tests and HIL fixture to a shared-input PR before their consumers, and put the GD-88 binding in 9d. Split compact-specific test cases into PR 8. Build and exercise the re-cut series on the local upstream base, including ci.sh on each resulting tree.
- Challenges a decision: no.

### DOC-03 A new theme cannot persist the Theme choice with Panels off

- Severity: blocker
- Category: correctness
- Where: docs/dev/ui-themes.md:95; core/ui/ui_svc_storage.c:329,530; core/ui/ui_svc_stub.c:227; core/ui/ui_svc.h:442,473; selector-proof.log (`logs/docs/selector-proof.log`)
- PR: 4, 7
- What's wrong: A developer following the new-theme guide can compile a third theme beside Original with UI_THEME_SELECT on and Panels off. The generic Theme picker is compiled, but the actual read and write cases for byte 407 are guarded by CONFIG_UI_THEME_PANELS. The storage fallback refuses this ID. Every attempted save of a different theme fails.
- Evidence / repro: Copy selector-probe.c (`logs/docs/selector-probe.c`) to build/docproof/selector.c in the pinned worktree. Run selector-proof.py (`logs/docs/selector-proof.py`) there. This uses the real flash setting functions, the exact production RAM fallback, the project's fake flash, and UI_THEME_SELECT=1. Writing the future ID 3 with Panels on returned true, read 3 and read 3 across reload. With Panels off, writing returned false and both reads returned 0. No third-theme rendering was needed for this storage test.
- Recommendation: Guard only the theme-choice cases with UI_THEME_SELECT. Keep the profile, clock and Night cases under their feature guard. Add a non-Panels selector regression to the real storage-service tests.
- Challenges a decision: no.

### B-03 Disabled settings and roaming retain their bitmap assets in the image

- Severity: blocker
- Category: rules
- Where: tools/profile_icons.py:320, core/ui/themes/panels/panels_icons.h:13 and :495, core/ui/ui_menus.c:7411, core/ui/themes/panels/panels.c:368, guarded-assets.txt (`logs/build-matrix/guarded-assets.txt`)
- PR: 7, 8
- What's wrong: All mask bytes for one layout go into a single referenced C array. Removing the settings pages leaves the display, tones, audio, call, receive, keypad, programming and info tile masks. Removing DMR roaming leaves its exclusive ring, dot and halo. The linker cannot discard slices of a referenced array.
- Evidence / repro: Build the individual off configurations in `run_matrix.py`, then run `inspect_matrix.py`. The probe compares each complete generated mask byte-for-byte against the .bin and logs every offset. With UI_SETTINGS=n the eight unused masks total 1,204 B on GD-88, 720 B on DM-32UV, and 484 B on MD-380 and DB25-D. With DMR_ROAMING=n the three unused masks add 216 B, 132 B, and 84 B respectively. These are payload bytes before any savings in icon descriptors or alignment. `link-symbols.txt` records the ELF array sizes. The new icon generator introduced these costs.
- Recommendation: Generate separate guarded mask groups, or guarded individual masks and sparse descriptors. Preserve IDs for shared icons such as Privacy and Lock. Add size or linked-asset assertions to the switch-off tests.
- Challenges a decision: no

### DOC-01 The published press budgets fail on Panels

- Severity: blocker
- Category: submission
- Where: fork-notes/discussion-ui-themes.md:44; docs/ux/panels-theme.md:204; tests/host/uiFlowTest.c:550,552,1758; flow-replay.log (`logs/docs/flow-replay.log`)
- PR: 5, 7
- What's wrong: The Discussion claims the existing task-flow press budgets hold for every theme. Two Display > Language flows have budgets of 12 and 14 presses. The selectable-theme builds exceed each by one.
- Evidence / repro: On the pinned uiSim run `--geom 240x320i10x5 --script 'ok 8 1 row:Language ok expect:screen=language'`, then `'ok 8 1 row:Language ok down ok expect:set78=25971 expect:screen=group'`. The simulator counts 13 and 15. The 310 × 240 and 158 × 127 Panels classes give the same counts. The same scripts take exactly 12 and 14 on 160x120i5. The steps reach their intended destinations.
- Recommendation: Keep the navigation test but run it against actual theme builds, record the justified extra step, and scope the Discussion's claim to measured budgets. If those budgets are requirements on every radio, revise the Display navigation and remeasure.
- Challenges a decision: no.

### DOC-04 The upstream proposal promises a 3×3 Menu that Original renders as a list

- Severity: blocker
- Category: docs
- Where: fork-notes/discussion-ui-themes.md:20,106; docs/spec/ui.md:142,858; docs/user/05-keys-and-navigation.md:63; core/ui/ui_screens.c:3884; menu-original.png (`renders/docs/menu-original.png`); menu-prototype.png (`renders/docs/menu-prototype.png`)
- PR: 5, 7
- What's wrong: The proposal and universal Menu description promise a grid. The shared menu defines numbered actions. Original fixes its column count at one, while Panels lays those actions out as tiles. A reader deciding whether to accept the shared menu change would expect a visible grid even on Original-only radios.
- Evidence / repro: `tests/host/uiSim --geom 320x240iR10 --script 'gui:original ok expect:screen=hub'` renders seven visible list rows and requires scrolling to see Settings. Changing the script to `'gui:prototype ok expect:screen=hub'` produces the keypad grid with Settings already visible. Same drawable area, language, menu and key map.
- Recommendation: Describe the universal 1–8 keypad assignments separately from the Panels grid, and show both screenshots. Ask whether the owner's all-radio grid language in gui-plan.md:48 also requires a change to Original before changing its visuals.
- Challenges a decision: no.

### B-05 The claimed zero-byte Panels-off cost overlooks language-table slots

- Severity: blocker
- Category: submission
- Where: fork-notes/discussion-ui-themes.md:97, tools/i18n.py:743 and :763, translation-cost.txt (`logs/build-matrix/translation-cost.txt`), link-symbols.txt (`logs/build-matrix/link-symbols.txt`)
- PR: 7
- What's wrong: With Panels disabled the dedicated code and named theme descriptors disappear, but fixed translation IDs still consume one NUL per key per linked language. The Panels-off images retain at least 52 B of slots for 26 newly introduced keys. These slots are independent of the previously documented shared text alternates. The fixed-ID format predates this work. The incorrect part is the unqualified cost claim for this feature.
- Evidence / repro: Run `inspect_matrix.py` against default and Panels-off builds. On all four boards 27 key references drop out when Panels is disabled, excluding the font license also affected on compact hardware. Of these, 26 names are new against both c13059ce and 7c79187f (exclude the pre-existing SET_LABEL_THEME). The generated English and Spanish tables still contain the 26 empty NUL-terminated entries each and both table symbols remain in each firmware ELF. The generator documents the representation at tools/i18n.py:767. This lower bound excludes stride indexes and compiler alignment.
- Recommendation: Describe the cost as zero Panels renderer and ops data plus the fixed-ID catalog overhead. Retain the existing encoding unless whole-firmware measurements justify a catalog format change.
- Challenges a decision: no

### VC-04 Neither compact GPS coordinate page gives the complete position at 158 or 160 pixels

- Severity: major
- Category: correctness
- Where: core/ui/ui_gps.c:163, :207, :480 and :520, core/ui/themes/panels/panels.c:2281; gps-status.png (`renders/compact/160x128iL2T1-panels/panels-day/gps-status.png`), gps-grid.png (`renders/compact/160x128iL2T1-panels/panels-day/gps-grid.png`) and the matching reference frames.
- PR: 8
- What's wrong: GPS Status finishes at latitude. GPS Grid shows the locator and latitude in DMS; longitude and both decimal coordinates do not fit. Up/Down changes pages, with no scrolling within Status or Grid. Original shows the precise pair on both pages at these sizes. A user reading these screens cannot report both coordinates from the displayed fix.
- Evidence / repro: Render "ok 6 1" and "ok 6 1 4" at 160x128iL2T1-panels or 160x128-panels. Compare the reference switch on the same geometry and same data. In Original the latitude is 42.360100 N and the longitude is 71.058900 W. At 210 × 176 both coordinates do fit in Panels.
- Recommendation: Treat latitude and longitude as a pair. Fit the pair before optional rows, or make overflow pages reachable. Add an assertion that a fix exposes both coordinates at the minimum sizes.
- Challenges a decision: no

### VC-03 The two smallest GPS Signal pages drop all satellite bars

- Severity: major
- Category: correctness
- Where: core/ui/ui_gps.c:436, core/ui/themes/panels/panels.c:2281; gps-signal.png (`renders/compact/160x128iL2T1-panels/panels-day/gps-signal.png`) and gps-signal.png (`renders/compact/160x128iL2T1-panels/reference/gps-signal.png`).
- PR: 8
- What's wrong: GPS Signal says “9 of 14 in the fix” above an empty chart area. The chart reserves two rows of 8×16 satellite IDs before it checks bar height; when this leaves fewer than four pixels it skips every bar. Both 158 × 127 and 160 × 128 have this failure in Day and Night. The original theme shows the bars on the same geometry and simulated satellite data. The 210 × 176 Panels layout shows them too.
- Evidence / repro: Run tests/host/uiSim --geom 160x128iL2T1-panels --scale 1 --script "ok 6 1 3" --out signal.png. Repeat with the reference-switch prefix documented under VC-01. GPS-capable variants exist in this size range, including DB25-D and GNSS-equipped MD-380-family boards. The same result reproduced in all five languages. Twelve input satellites had positive signal, and the compact label layout left one or two pixels for bars, below the four-pixel minimum. Same-geometry GPS controls (`renders/languages/gps-pair.png`)
- Recommendation: Reserve minimum chart height first, then fit satellite labels in the remaining space. Keep a positive-data chart visible when IDs must be omitted or paged.
- Challenges a decision: no

### VL-04 Emergency acknowledgement and dismissal instructions are barely legible

- Severity: major
- Category: visual
- Where: `core/ui/ui_screens.c:4114` and `core/ui/themes/panels/panels.c:1121`. English emergency screen, both full layouts. emergency.png (`renders/large/320x240iR10-panels/day/emergency.png`), emergency.png (`renders/large/240x320i10x5/night/emergency.png`).
- PR: 7
- What's wrong: The red emergency body extends under the 8×16 instruction “OK acknowledge  Back hide”. Panels paints that instruction in the regular dim ink. The large generic OK/Back labels do not communicate what either action does.
- Evidence / repro: `emergency:9991234` and `daynight:night emergency:9991234`. In the rendered glyphs, Day ink RGB (49,76,98) over (189,40,41) measures 1.49:1 in relative luminance. Night's brightest ink (180,194,213) over (255,117,115) reaches only 1.44:1. Both geometries reproduce the same colors. details.tsv (`logs/large/details.tsv`). The two palettes on the compact panels returned similarly low contrast, about 1.50:1 and 1.44:1. Compact measurements (`logs/compact/measurements.log`)
- Recommendation: Use the same high-contrast foreground already selected for the emergency caller, or give the instruction its own regular background. Verify both indexed palettes.
- Challenges a decision: no

### VL-03 FM transmit stops showing the DTMF digits sent

- Severity: major
- Category: correctness
- Where: `core/ui/themes/panels/panels.c:1357` and `core/ui/ui_screens.c:2459`. English, FM transmit, 310 × 240 and 220 × 310. fm_digits.png (`renders/large/320x240iR10-panels/panels/fm_digits.png`), fm_digits.png (`renders/large/320x240iR10-panels/original/fm_digits.png`).
- PR: 7
- What's wrong: The reference activity row echoes the DTMF sequence sent during FM transmit. Panels shows only the timer, so the operator loses confirmation of digits sent.
- Evidence / repro: `down pttdown dtmf:5551234#` and `down pttdown dtmf:9992222` give identical Panels frames, while the Original row reads each sequence. details.tsv (`logs/large/details.tsv`) checks both strings on both geometries. The three compact classes reproduced the same omission. Compact control (`renders/compact/160x128iL2T1-panels/panels-day/dtmf.png`)
- Recommendation: Give a nonempty DTMF sequence the existing activity line during FM transmission. Keep the timer on the other line where there is space.
- Challenges a decision: no

### VL-08 A private DMR transmission shows the contact twice and omits the call type

- Severity: major
- Category: correctness
- Where: `core/ui/themes/panels/panels.c:1363`, `core/ui/themes/panels/panels.c:1530`, `tests/host/uiFlowTest.c:2002`, `tests/host/Makefile:797`. English, 310 × 240 and 220 × 310. dmr_private.png (`renders/large/320x240iR10-panels/panels/dmr_private.png`), dmr_private.png (`renders/large/320x240iR10-panels/original/dmr_private.png`).
- PR: 7
- What's wrong: A private transmit to a named contact shows “Q1ABC Joe” in the target and again in the activity area. Neither line identifies the call as private. The existing `call_screen_checks` explicitly requires the call type but its host executable does not link Panels.
- Evidence / repro: `9 9 9 1 2 3 4 ok wait:5000 pttdown expect:txpriv=1 expect:shows=Q1ABC_Joe expect:hides=Private` passes in Panels. Switch to Original on the same geometry; `expect:shows=Private` passes and the title gives the numeric ID. Both geometries reproduced.
- Recommendation: Keep the contact name and use the other line for the existing translated private-call designation. Add a selected-Panels private-versus-group assertion.
- Challenges a decision: no

### F-A1 A long setting value can erase its label and overrun the focused row

- Severity: major
- Category: correctness
- Where: core/ui/ui_screens.c:3800,3830 and core/ui/themes/panels/panels.c:2009,2036–2039. long-value-fr-rest.png (`renders/framework/long-value-fr-rest.png`) and long-value-es-slide.png. MD-380 geometry, French and Spanish, Settings > Buttons.
- PR: 8. The compact path inherits the shared value placement in PR 6.
- What's wrong: A selected key function can be wider than its row. At 158 × 127 the row has 139 px. French “Moniteur verrouillé” needs 152 px. It starts at x = −2, covers the focus stripe and hides “SK1”. The slide receives a −18 px label clip, including the 5 px label/value gap. Spanish “Nombre / número TG” leaves −10 px. Neither state can show the label even after waiting for the animation.
- Evidence / repro: long_values.py (`logs/framework/long_values.py`) invokes uiSimFr with UI_LANG=fr and the simulator's Latin-1 input encoding. The script is `ok 8 8 row:SK1 ok row:Moniteur_verrouillé ok wait:1600` at 160x128iL2T1-panels. The unmodified layout checker reports the French value outside the screen at −2,72 with width 152. See long-values.log (`logs/framework/long-values.log`) and the repeat from a clean rebuild in long-values-stock.log (`logs/framework/long-values-stock.log`). Only the recorded room widths used observation instrumentation. The screenshot and outside-screen measurements use the original drawing behavior.
- Recommendation: Reserve label space before fitting the value, use the value’s shortest form or end ellipsis, and guard the marquee against nonpositive clip widths. Cover long localized setting values both at rest and during the slide.
- Challenges a decision: no. The compact value already has an end-shortening design.

### L-02 Dual-watch activity text runs off the right edge in translation

- Severity: major
- Category: visual
- Where: core/ui/ui_screens.c:3295 and :3306, dual-language.png (`renders/languages/dual-language.png`). Spanish and Italian on 160×128/158×127, Spanish also on 210×176 and 220×310. The French two-receiver state also overflows at 210×176 and 220×310.
- PR: 7 and 8
- What's wrong: The newly made-visible call history has an unbounded empty-state label, and the active second-receiver description draws without fitting the muted suffix. Hardware viewport clipping cuts the visible word without an ellipsis. This also loses the information that distinguishes the second receiver.
- Evidence / repro: `UI_LANG=es tests/host/uiSim --geom 160x128iL2T1-panels --script 'quick 7 ctx 3 5 ok wait:3000'` draws the 232 px Spanish empty state at x=6 of 158. The Italian line is 184 px at x=6. For French, `UI_LANG=fr tests/host/uiSimFr --geom 240x320i10x5 --script 'receivers:2 quick 7 ctx 3 5 ok wait:3000 rxa:9991234,3100,g rxb:9997777,91,g wait:1000'` draws the 224 px muted description at x=12 of 220. See the corresponding language/class _layout.log and figure-commands.log.
- Recommendation: Measure complete activity and empty-state phrases, add translated whole-phrase alternates that retain the pane and mute state, and select against the actual inset width. Test these two labels separately from caller-row age coverage.
- Challenges a decision: no

### VL-05 Typed frequency-trim digits disappear against the pane

- Severity: major
- Category: visual
- Where: `core/ui/ui_menus.c:5447`, `core/ui/themes/panels/panels.c:76` and `core/ui/themes/panels/panels.c:82`. English Programming > Frequency trim. freq_trim_typing.png (`renders/large/320x240iR10-panels/day/freq_trim_typing.png`), freq_trim_typing.png (`renders/large/240x320i10x5/night/freq_trim_typing.png`).
- PR: 7
- What's wrong: As soon as a digit is typed, the calibration value switches from foreground ink to the list-selection fill color. The “ppm” unit stays legible while the editable number and its cursor almost disappear.
- Evidence / repro: `trim ok 8 9 row:Frequency_trim ok 1 2`, then independently with `daynight:night` prefixed. The strongest ink in the digits reaches only 1.18:1 in Day and 1.56:1 in Night; pixel values and measured regions are in details.tsv (`logs/large/details.tsv`). The gallery also contains this state under `freq_trim_typing`. The compact display tests independently reproduced the same issue. Compact measurements (`logs/compact/measurements.log`)
- Recommendation: Draw the numeric value in the normal text foreground and keep the existing cursor, or use a distinct foreground accent that is legible on both palettes. The slider can keep its fill.
- Challenges a decision: no

### VL-06 Locked trunked and repeater Home lose the unlock instruction

- Severity: major
- Category: visual
- Where: `core/ui/themes/panels/panels.c:1672` and `core/ui/ui_screens.c:2689`. English, both full layouts, Hint row off. home_sfr_lock_hint_off.png (`renders/large/320x240iR10-panels/day/home_sfr_lock_hint_off.png`), home_trunked_lock_hint_off.png (`renders/large/240x320i10x5/day/home_trunked_lock_hint_off.png`).
- PR: 7
- What's wrong: Once the lock toast expires, the soft-key bar is an empty rounded pane on single-frequency repeater and trunked Home. The same screen on a conventional channel shows the unlock sentence. With hints on, the operational screen instead puts that instruction in small type above an otherwise empty bar.
- Evidence / repro: `ok 8 1 row:Hint_row ok long:back sfrrpt long:quick wait:5000`; substitute `t3 dlpos:3 wait:3000` for `sfrrpt` to reproduce on a trunked channel. The lock icon remains on-screen. The full layout delegates both the body and footer to the reference Home, bypassing `panels_home_footer`'s locked case at line 1498.
- Recommendation: Keep the shared operational body and route its footer through the same Panels lock and soft-key logic as ordinary Home. Verify with hints on and off.
- Challenges a decision: no

### F-A2 The debug link can publish a previous screen’s label or raw formatting bytes

- Severity: major
- Category: correctness
- Where: core/ui/ui_screens.c:4012,4090; core/ui/ui_app.c:2939,2983; core/debuglink/debuglink_view.c:402; tests/host/sim/ui_sim.c:3164; tests/hil/rfoundry_hil.py:832.
- PR: 5. Commit 5d407e31 added the cache.
- What's wrong: Only drawing a focusable cell updates the cache. Empty lists keep the previous label. Nonempty cells copy the marked-up source label instead of the displayed words. The host simulator checks its independently expanded result, whereas the real debug-link writer serializes the cached result verbatim. That difference matters for HIL code which navigates by exact label.
- Evidence / repro: Run `python3 focus_probe.py (`logs/framework/focus_probe.py`)` from the pinned disposable checkout, using the review directory’s absolute path to the script. The probe prints ui_app_status().focus_label alongside ui_app_focus_label(). `ok 3` reports recent, count 0, UI focus empty, debug focus “Contacts”. `ok 8 1 down` exports 1d Display profile 1f Profile 1e. `ok row:Connections` exports both Connections and Links with the markers. See focus-probe.log (`logs/framework/focus-probe.log`). Mutation of the cache write to always publish an empty string survived all three theme suites, uiFlowTest and all 55 uiPrototypeTest cases.
- Recommendation: Publish a normalized label for the completed frame, clear it whenever there is no focusable cell, and assert the production status field in host tests. Keep the existing bounded copy and cross-task protection.
- Challenges a decision: no.

### F-A3 Inherited list cells ignore the geometry supplied by another op

- Severity: major
- Category: correctness
- Where: core/ui/ui_screens.c:3931,3935; core/ui/ui_theme.h:89–95.
- PR: 4.
- What's wrong: The shipped themes override matching geometry and cell operations. A third theme can inherit the faulty combination. The reference cell anchors text at screen x=1 (or 0 for a mono spacer) even when the geometry assigned it an inset or a later column. Focus backgrounds honor the cell position. Both shipped themes supply matching geometry and cell ops. Under the documented NULL-op fallback, labels for multiple cells can therefore print on top of each other.
- Evidence / repro: custom_geometry.py (`logs/framework/custom_geometry.py`) registers a descriptor which inherits all drawing ops and supplies a two-column list_geom. Its cells span 10,70) and [80,140). The production draw trace puts both “i0” and “i1” at (1,17). The existing multi-column tests supply a custom cell callback, masking the result. See [custom-geometry.log (`logs/framework/custom-geometry.log`).
- Recommendation: Offset the text and monochrome spacer by c->x. Add one descriptor test that overrides only geometry and checks the actual label coordinates.
- Challenges a decision: no.

### L-03 Translated galleries skip up to 22 named screens per display class

- Severity: major
- Category: tests
- Where: tests/host/sim/ui_sim.c:3522, tests/host/uiSim.c:53, :172, :515 and :524, docs/dev/translating.md:271–272. See logs/languages/*_sheets.log and *_ellipsis.log.
- PR: 5
- What's wrong: Gallery scripts name rows in English. The new row selector compares against the translated focused label, so the documented multilingual gallery command omits screens including Large text, the brightness editor, a pick list, diagnostics, and two-receiver large text. The sheet command exits 1; the ellipsis audit logs failed navigation, flushes the wrong screen's trace, and exits 0.
- Evidence / repro: `UI_LANG=fr tests/host/uiSimFr --geom 160x128-panels --script 'ok 8 1 row:Brightness ok down'` fails after 67 presses on the group screen. `UI_LANG=fr tests/host/uiSimFr --sheets <dir> 160x128-panels` reports 21 skipped gallery scripts. Identical checks across all five Panels classes yielded 22 skips per class in Spanish, Italian, and Chinese, 21 per class in French, none in English. This counts 435 omitted frames across 20 sheets, including repeated states across classes. French “Diagnostics” happens to match English. On the same French class, --ellipsis reports 25 failed scripts across gallery plus audit_extra and returns zero. Native uiSim had Italian compiled in and P25/NXDN/satellite enabled; stock Fr and Zh binaries have a smaller feature set. Equivalent locale-independent keystrokes reached every named state included in each respective binary.
- Recommendation: Use stable row keys or English identities matched internally in the simulator for gallery navigation. Preserve the user-facing translated focus accessor. Have the ellipsis tool exit nonzero for navigation failures and skip recording a failed script.
- Challenges a decision: no

### B-04 Compact Panels offers a GPS clock switch with no visible effect

- Severity: major
- Category: correctness
- Where: core/ui/themes/panels/panels.c:389 and :2315, core/ui/ui_menus.c:7490, build-compact-clock-setting.png (`renders/build-compact-clock-setting.png`), compact-clock.txt (`logs/build-matrix/compact-clock.txt`)
- PR: 8
- What's wrong: Compact Panels deliberately omits the clock, but announces the option unconditionally. A GPS-capable compact radio exposes a working-looking switch that the renderer can never honor. The screen still changes the saved setting. The compiler removes the clock drawing code on compact-only boards, while the translation generator preserves all twelve month spellings (73 English/Spanish spelling bytes on the default MD-380 and DB25-D, excluding delimiters).
- Evidence / repro: `tests/host/uiSim --geom 160x128-panels --script 'gps:fix ok 8 1 row:GPS_clock ok expect:focus=GPS_clock expect:shows=On long:back expect:hides=21_Nov'`. With a simulated fix, clock on and clock off produce a byte-identical Home PNG, SHA-256 73bc972d46f8652f7978100f65e8a96ad9ed1c10251f0e1cae9781a2700ca44f. The same setup on the full portrait geometry shows 21 Nov. Linked catalogs and generated text are in `translation-cost.txt`. Independent Settings/Find and full-size controls agreed. Framework probe (`logs/framework/clock.log`)
- Recommendation: Gate the row and Find entry on the active layout's capability, preserve its saved value when hidden and omit the month marks from compact-only builds. Keep the GPS fix indicator available.
- Challenges a decision: no

### DOC-06 The Chinese settings manual gives the wrong startup theme and links to a missing section

- Severity: minor
- Category: docs
- Where: docs/i18n/zh/user/17-settings.md:37,41; docs/i18n/zh/user/06-home-screen.md:10; boards/md380/config.mk; boards/db25d/config.mk; manual-evidence.log (`logs/docs/manual-evidence.log`)
- PR: 7, 9a, 9b
- What's wrong: The Chinese Theme row says firmware that includes Panels and fits the display defaults to Panels. MD-380 and DB25-D explicitly default to Original while offering Panels. The same page points to the English fragment home-in-the-panels-look in its localized Home chapter, which contains no Panels section.
- Evidence / repro: Compare the Chinese table default on line 41 with CONFIG_UI_THEME_DEFAULT ?= 1 in both board configurations and the corrected English default at docs/user/17-settings.md:54. The localized Home chapter's complete list of headings contains no Home-in-Panels heading or anchor (logs/docs/manual-evidence.log).
- Recommendation: Bring the Chinese default and Home instructions in line with the English manual, or link to the actual English section pending native review. Include those manual paths in the corresponding PRs.
- Challenges a decision: no.

### DOC-07 The Panels guide understates the call history on the larger compact panel

- Severity: minor
- Category: docs
- Where: docs/ux/panels-theme.md:102; docs/spec/ui.md:1080; tests/host/uiPrototypeTest.py:616; manual-evidence.log (`logs/docs/manual-evidence.log`)
- PR: 8
- What's wrong: The design guide says compact dual watch shows only the newest call. The 210 × 176 compact layout shows the newest two; one is the minimum and is what fits the two 160-pixel classes.
- Evidence / repro: Replay the four alternating calls in manual-evidence.log (`logs/docs/manual-evidence.log`) on 220x176iR10-panels. Both newest IDs are found simultaneously, and the third is absent. The spec's per-size list and the host test agree with the rendering.
- Recommendation: State the counts by drawable area, or refer to section 9 of the spec to keep one authoritative table.
- Challenges a decision: no.

### DOC-08 The authoring guide overstates the layout auditor's truncation checks

- Severity: minor
- Category: docs
- Where: docs/dev/ui-themes.md:187; tests/host/uiSim.c:350,400; layout-compact.log (`logs/docs/layout-compact.log`); ellipsis-compact.log (`logs/docs/ellipsis-compact.log`)
- PR: 6, 7
- What's wrong: The guide says the layout gate fails on cut text and middle ellipses. It intentionally accepts end ellipses and runs the middle-cut hook only on the base palette's ordinary-content passes. A green run cannot establish that a translated label, a title or a caller alias was shown in full.
- Evidence / repro: `tests/host/uiSim --layout 160x128iL2T1-panels` reports 1,664 screens and zero problems. Running `--ellipsis 160x128iL2T1-panels` on the same build immediately lists cut strings, including the ordinary rx_group alias, plus message previews. These cuts can be intentional.
- Recommendation: Document the precise pass and text rules and direct contributors to the ellipsis inventory and visual review where cuts matter.
- Challenges a decision: no.

### F-A5 A RAM-only cold start skips the Panels talkgroup-order default

- Severity: minor
- Category: correctness
- Where: core/settings/settings.c:155–162; core/settings/settings.h:499; core/ui/ui_svc_storage.c:445–450; core/ui/ui_app.c:2025.
- PR: 7.
- What's wrong: No usable settings flash runs on the factory defaults in RAM. The new-radio predicate accepts DEFAULTS and FOREIGN but omits RAM. The Panels startup default for talkgroup-name-first is skipped, leaving its bit zero.
- Evidence / repro: storage_default.py (`logs/framework/storage_default.py`) linked the actual ui_svc_storage.c predicate with the existing settingsTest no-flash case, using the real settings store. settings_init returned SETTINGS_RAM, ui_svc_settings_new returned false, and the label-first bit was zero. See storage-default.log (`logs/framework/storage-default.log`). A transient unready flash is one route to this state. No hardware failure is asserted.
- Recommendation: Treat SETTINGS_RAM as a default-only boot for RAM initialization. Leave LOADED and UPGRADED alone. Exercise the service predicate in the startup-default tests.
- Challenges a decision: no.

### F-A6 Find’s direct Zones destination is mislabeled Channels

- Severity: minor
- Category: correctness
- Where: core/ui/ui_find.c:40; core/ui/ui_menus.c:116 and 167; docs/ux/information-architecture.md:119.
- PR: 5.
- What's wrong: Menu 4 is Zones. Find still calls the direct destination “Channels”. Choosing the Zones search match opens the Programming group focused on its Zones row and needs another confirmation. Searching for the old label opens the desired screen directly.
- Evidence / repro: `9 6 6 3 7 row:Zones ok expect:screen=group expect:focus=Zones`, versus `2 4 2 6 6 3 5 7 row:Channels ok expect:screen=zones` and `ok 4 expect:screen=zones`. All passed in the host simulator. See menu-cases.log (`logs/framework/menu-cases.log`) and find-zones.png (`renders/framework/find-zones.png`).
- Recommendation: Use TITLE_ZONES for the place name, retain “channels” as an English synonym, and distinguish the Programming entry by its group.
- Challenges a decision: no.

### F-A7 A valid 0% reading disappears from Radio info

- Severity: minor
- Category: correctness
- Where: core/ui/ui_menus.c:8182,8191; hal/hal_power.h:18; boards/dm32/power_dm32.c:45; drivers/power/battery/battery.h:39.
- PR: 5.
- What's wrong: The percentage check treats zero as absent in both long and short forms. The HAL defines 0–100 as valid and the board battery curve returns zero at empty. The Radio info row then shows only voltage or no value at all. Upstream low-battery alert behavior was outside this finding.
- Evidence / repro: `battery:0 ok 8 up ok expect:screen=group expect:shows=Battery expect:hides=0%` and the `battery:1` control with `expect:shows=1%` passed; see menu-cases.log (`logs/framework/menu-cases.log`) and battery-0.png (`renders/framework/battery-0.png`) and battery-1.png. This simulator board has no voltage callback.
- Recommendation: Distinguish an unavailable percentage callback from the valid reading zero. Cover both cases.
- Challenges a decision: no.

### F-T1 The runtime theme-switch tests can miss a visible palette regression

- Severity: minor
- Category: tests
- Where: core/ui/ui_app.c:2155; tests/host/uiPrototypeTest.py:445,779; tests/host/sim/ui_sim.c:3431.
- PR: 7.
- What's wrong: The existing round trip checks the reference theme’s Colors. It does not assert that a saved Panels Night choice is drawn on returning via Settings. The gui: simulator shortcut reapplies appearance settings independently of the production switch.
- Evidence / repro: mutations.py (`logs/framework/mutations.py`) removed the single reapplication of UI_SET_GUI_NIGHT. All three theme suites, 3,748 uiFlowTest flows and 55 prototype tests passed. The real menu sequence `daynight:night ok 8 1 ok row:Original ok ok row:Panels ok long:back` rendered a byte-identical Day PNG on the mutant. The same sequence matched the direct Night PNG on stock. See night-roundtrip.log (`logs/framework/night-roundtrip.log`) and renders/framework/night-{stock,mutant}-menu.png. As a control, removing the focus-change check from the marquee produced failures in uiThemeTestPanels.
- Recommendation: Extend the existing switch test with the real settings route and an assertion on the drawn Night palette. Consider routing gui: through the same appearance-setting entry point where it represents runtime switching.
- Challenges a decision: no.

### L-05 Compact GPS status loses the satellite count wording in every translated catalog

- Severity: minor
- Category: visual
- Where: core/ui/ui_gps.c:168–170 and :423, core/ui/themes/panels/panels.c:2282, gps-text.png (`renders/languages/gps-text.png`) (158×127, GPS Status).
- PR: 8
- What's wrong: The shared GPS row reduces its gap but then draws the entire value regardless of available pixels. In Spanish, Italian, French and Chinese, its used/seen description can run past the viewport. The Spanish Signal heading also runs off-screen.
- Evidence / repro: Render `gps:fix ok 6 1` at --geom 160x128iL2T1-panels with UI_LANG=es, it, fr, zh and the matching simulator. The Spanish count starts at x=37 and measures 152 px (end 189, drawable 158). The Spanish Signal heading for `gps:fix ok 6 1 3` is 176 px across. The layout logs flag both 160-wide classes. The screenshot shows the English control and all four localized outputs. The Chinese used/seen count is actually 128 px, see L-06.
- Recommendation: Format this as a translated compact count with a documented used/seen order, or fit a whole-phrase alternate. Fit the Signal heading after assembling both values. Test a two-digit seen count and all four locales at 158 px.
- Challenges a decision: no

### L-06 Layout auditing undercounts mixed CJK text and can pass clipped glyphs

- Severity: minor
- Category: tests
- Where: tests/host/sim/ui_sim.c:310–324, zh-bounds.log (`logs/languages/zh-bounds.log`), zh-gps-163x128.png (`renders/languages/zh-gps-163x128.png`) and zh-gps-165x128.png. Chinese GPS Status on a synthetic, simulator-supported 163×128 size.
- PR: 8 (existing simulator checker relied on by the new compact layout)
- What's wrong: The trace already receives the true width, but divides it by UTF-8 byte count and multiplies back after trimming spaces. Even text with no leading/trailing spaces loses pixels when width is not divisible by byte length.
- Evidence / repro: `UI_LANG=zh tests/host/uiSimZh --geom 163x128 --script 'ok 8 1 ok down ok long:back gps:fix ok 6 1 expect:layout=0'` passes. Repeat with 165x128; draw capture confirms “9 已用， 14 可见” at x=37, y=54, width 128, byte length 21. Auditor checks 126 px, making its right edge 163 rather than 165. Comparing the reference-width image: within the shared 126 px of this line, the two images are identical, but the full image also has three ink pixels at x=163, y=65–67 that are missing on 163-wide. The narrower named 158 and 160 boards do flag this specific row.
- Recommendation: Keep the supplied pixel width unchanged when both edges are nonspaces. For trimming, subtract each removed ASCII space's true advance using the selected font. Test a mixed CJK/ASCII width at the right boundary.
- Challenges a decision: no

### L-07 The translation guide still budgets an offset per eight keys

- Severity: minor
- Category: docs
- Where: docs/dev/translating.md:280–281 and tools/i18n.py:740; stride.log (`logs/languages/stride.log`).
- PR: 2
- What's wrong: Both the English table and each subsequent language are described as using an offset every eight keys. The generator and runtime now use 16, halving the guide's estimate for offset storage.
- Evidence / repro: Inspect the guide and compile host headers. The generated LANG_STRIDE is 16. An independent all-languages C harness calling tr() for each ID returned the expected catalog or English bytes for 1,227 IDs in each of five languages, including the stride boundaries.
- Recommendation: Change both eight-key statements to 16. Document that lookup may skip 15 strings.
- Challenges a decision: no

### L-10 The age formatter forces French word order backwards in new call history

- Severity: minor
- Category: visual
- Where: core/ui/fmt.c:176–186, core/ui/lang/fr.po:103, core/ui/ui_screens.c:3171–3173, french-age.png (`renders/languages/french-age.png`). French, full Panels, two completed calls.
- PR: 7 (new list uses an existing formatter)
- What's wrong: The radio shows “4s il y a” / “8s il y a”. French “il y a” precedes the duration. The translation can only supply a suffix, so a catalog writer cannot put these words in the correct position.
- Evidence / repro: `UI_LANG=fr tests/host/uiSimFr --geom 320x240iR10-panels --script 'quick 7 ctx 3 5 ok wait:3000 tune:b call:9991234,91,g tune:a call:9997777,3100,g wait:4000' --out <png>`. Both new history rows and the pane badges show the backwards phrase.
- Recommendation: Give the age pattern a duration placeholder that translators can position before or after the wording, retaining the unit-only short form. The same formatter serves several screens, so add English and French tests.
- Challenges a decision: no

### P-01 Panels requests a full position snapshot on every UI tick, including with GPS clock off

- Severity: minor
- Category: performance
- Where: `core/ui/ui_app.c:2609`, `core/ui/ui_app.c:2806`, `core/ui/ui_svc_position.c:13`, `core/position/position.c:472`.
- PR: 7
- What's wrong: Every Panels tick asks for the position, even when the clock is off or the compact layout cannot draw it. The normal GPS-status check also reads it once per second. On a GPS radio the service can acquire the position lock and copy a complete fix for a strip that only needs fix status and minute-level time.
- Evidence / repro: From the pinned worktree run `python3 /Users/dregilley/Documents/RadioFoundry/rf-port-out/codex-review/logs/reference/probe.py`. With the factory simulation clock setting off and a fixed GPS signal, ten simulated seconds of idle Home made **210** position-service calls in Panels and **10** in Original on the same geometry. Both rendered 10 frames and sent zero changed rows during that interval. The 210 × 176 compact class also made 210 calls. The simulator ticks every 50 ms. Actual scheduling and energy use depend on the radio. Counter output (`logs/reference/perf-counts.log`)
- Recommendation: Share one timed GPS snapshot for the icon and clock, with an immediate refresh when a relevant setting changes. At the measured cadence this removes 200 of 210 service calls while preserving one-second fix updates.
- Challenges a decision: no

### P-02 Compact list animation runs a redundant full status-strip width pass

- Severity: minor
- Category: performance
- Where: `core/ui/themes/panels/panels.c:813`, `core/ui/themes/panels/panels.c:597`, `core/ui/ui_screens.c:4079`, `core/ui/gfx.c:1163`.
- PR: 8
- What's wrong: Compact starts with 8×16 strip words. When its preflight reports insufficient space, the result is to select the same 8×16 font. Fitting then measures every mark again and placement remeasures the visible ones. A focused label restarts this work on every animation frame even on a static status strip.
- Evidence / repro: Use the P-01 counter probe. The 160 × 128 Alert tones row “Timeout warning tone” with `slide` produced 60 frames, 2,640 strip-width calls, 1,930 text-width calls, 240 item fetches and 768 panel rows sent in 10 simulated seconds. In the same state with the simulator holding the label still, the respective counts were 10, 440, 340, 40 and 0. The unneeded preflight accounts for 20 calls per frame in the instrumented renderer, or 1,200 of 2,640. The production enumeration omits three simulator marks. CPU time and battery drain were not measured. Counter output (`logs/reference/perf-counts.log`)
- Recommendation: Skip the font-selection preflight on compact. This needs no cache or new RAM. Treat further width caching or partial redraws as separate measurements, especially on the tight UI stacks.
- Challenges a decision: no

### T-01 The built-in Panels layout audit never selects the Night palette

- Severity: minor
- Category: tests
- Where: `tests/host/uiSim.c:392`, `tests/host/uiSim.c:596`, `tests/host/sim/ui_sim.c:4236`.
- PR: 7
- What's wrong: The Night iteration of `--layout` sends `theme:night`, the Original Colors setting. Panels requires `daynight:night`. The gallery writer already appends this token. Consequently the reported layout count includes repeated Day frames and gives no Night-wide visibility coverage. This is independent of the approved duplicate light and high-contrast gallery images.
- Evidence / repro: On `--geom 160x128-panels`, render `theme:dark ok 8`, `theme:night ok 8`, and `daynight:night ok 8`. The first two PNGs have the same SHA-256, and the third differs. An audit-only copy supplying the correct Night command passed all 1,664 cases per Panels class, including the Night iteration. No new English checker failure was inferred. Rendered hashes (`logs/reference/night-palette-hashes.log`) · Audit variant (`logs/reference/night-audit.py`) · Results (`logs/reference/night-audit.log`) Independent portrait Quick renders likewise showed the false Night pass. Portrait hashes (`logs/languages/night-layout.log`)
- Recommendation: Share the palette-prefix selection between gallery and layout code, with an assertion that the two actual Panels palettes produce distinct control frames.
- Challenges a decision: no

### VL-07 Published Large text guidance overstates its effect on Commercial Home

- Severity: minor
- Category: docs
- Where: `docs/ux/panels-theme.md:173`, `docs/user/06-home-screen.md:28`, `core/ui/themes/panels/panels.c:1541`. English, both full layouts, default Commercial profile.
- PR: 7
- What's wrong: The guidance promises larger Home text in both profiles. On a default programmed Commercial channel, enabling Large text makes no visible difference to the channel, zone, incoming caller or transmit state. Its default channel name already uses the same enlargement, and the zone font is independent of the setting.
- Evidence / repro: Compare an empty script to `ok 8 1 row:Large_text ok long:back`. Repeat each prefix with `rx:9991234,91,g,Q1ABC_Joe_-_Boston,_MA`, `down fmrx`, and `pttdown`. The four Commercial comparisons are pixel-identical on both full geometries. Amateur changes in the same switch experiment. details.tsv (`logs/large/details.tsv`); home_dmr.png (`renders/large/320x240iR10-panels/day/home_dmr.png`) and home_dmr.png (`renders/large/320x240iR10-panels/large_day/home_dmr.png`). The same limitation was reproduced on compact Home. Compact comparison (`logs/compact/compare-frames.json`)
- Recommendation: Explain which lines can grow and that Commercial's channel already uses the large size. This preserves the chosen Commercial channel/target rules.
- Challenges a decision: no

All review worktrees and their build directories were removed. The main checkout finished clean on the original branch and full commit. Final Git status and worktree inventory (`logs/reference/final-status.log`)

## Things that are good

- The factory-default builds fit, and the reference-only images discard the named theme descriptors and Panels renderer symbols. Use the per-board linker and stack measurements when deciding which fixes fit.
- The supplied pixel baseline and all 945 committed Panels screenshots are reproducible. They provide a reliable record of intended changes once the missing states are added.
- Stored-theme fallback, the offset-16 catalog lookup and current translation form counts have direct controls. The compact slide test also caught the mutation that removed restart on a focus change.
- The 15 prepared Discussion screenshots matched their named repository sources. The English compact and full-layout guides make it possible to test the same claim on all five sizes. Attachment verification (`logs/docs/attachment-audit.log`)

## Open questions for the owner

1. On compact Home, which existing line should yield first to transmit permission, call type or the reason a received call is muted?
2. On the smallest screens, would you prefer a separate confirmation page for **Start new**, or a scrollable warning that must be read before confirmation?
3. Should Commercial Home show every DMR reply window, including one addressed to the channel’s already-programmed target? A same-target call currently makes “USA” reappear. Simulator control (`logs/framework/menu-cases.log`)
4. Do you want to submit the independent build and i18n changes ahead of the menu and Panels work, once each has been rebuilt and tested on its intended upstream base?

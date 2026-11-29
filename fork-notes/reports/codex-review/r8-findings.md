<!-- Fork-only record. Evidence this report cites stays outside the repository, in rf-port-out/codex-review/r8/. -->

# RadioFoundry GUI · Round 8 QA

**Verdict — ready after fixes.** Reviewed `128909a6..08ca6517`. The R7 release-blocking volume-bar case and the incorrect incremental firmware build both pass their original reproductions.

## Summary

A held volume-bar frame now blocks reset and import through timer expiry. Both MD-380 LTO mode changes rebuild the correct firmware, and the GD-88 stack report has 12 distinct task rows.  
A covered digit can still change which choice a later OK activates. The submission plan also promises PR 7 tests whose simulator commands arrive in PR 8.  
All 2,939 canonical English frames match R7. Two new capture-simulator limitations and two documentation corrections are detailed below.

## Item verdicts

| Item | R8 verdict | Evidence at the candidate |
|---|---|---|
| R7-01 · Held volume bar | **FIXED** | All 32 original reset/import cases passed on four display/look combinations. Eight held before/after frame pairs were byte-identical. Expiry alone took no action and a fresh uncovered key worked. Removing the painted-bar mark failed all six maintained held-frame subtests. Replay and controls (`logs/framework/summary.md`) |
| R7-02 · Incorrect LTO mode after reuse | **FIXED** | MD-380 full → 3p and 3p → full each rebuilt 300 objects. Firmware binaries, ELFs and stack reports matched clean builds of the requested mode. Removing the exclusion list from the flags stamp restored the incorrect result. Build and mutation evidence (`logs/build/summary.md`) |
| R7-03 · Same-offer nested Add to zone | **DOCUMENTED as decided** | OK on the restored picker returns to the same pending offer with zero imports. A fresh Import into Simplex succeeds. All 80 class/look/language combinations recovered. Spec, PR plan and stock-key replay (`logs/compact/summary.md`) |
| R7-04 · Stale GD-88 call graphs | **FIXED** | Native → 3p rebuilt 329 objects and produced the same 12 task rows and margins as clean. Omitting the new graph cleanup left six stale files and produced 14 rows. Reuse and mutation (`logs/build/summary.md`) |
| R7-05 · Covered key is dropped | **PARTLY** | No decision ran automatically after the cover cleared. A fresh key or Back worked. A covered numbered choice still changes focus, contrary to the new “do nothing” wording and the owner's stated rule. Paired stock-key cases (`logs/audit/focus.log`) · Seven decisions and Back (`logs/framework/liveness.log`) |
| R7-06 · Dependency-ordered PR plan | **PARTLY** | All 123 product commits are assigned. The five earlier omissions are placed, and `80eef517` now follows its harness in PR 8. Four `40deafc3` flows promised for PR 7 still use PR 8 commands. Inventory (`logs/docs/inventory.log`) · Recut flow results (`logs/docs/recut-flows.log`) |
| R7-07 · Paging by drawable size | **PARTLY** | All 200 named budgets and the ordinary-offer boundary examples reproduce. Shorter valid English offers also page on both standard full layouts, and the longest stock Chinese offer fits directly. The UI spec and Discussion still overstate the examples. Measurement and renders (`logs/paging/summary.md`) |
| R7-08 · Discussion, RAM, known zone change and board comment | **FIXED for the named corrections** | Both new upstream rows have before/after witnesses. The wrap qualification, linker RAM attribution and headroom rationale check out. The concurrent destination change is reported as decided. The post inherits the covered-digit wording in R8-01, and the PR plan reuses a historical margin in R8-06. Upstream and cost audit (`logs/docs/summary.md`) · Destination ordering (`logs/compact/timing.log`) |
| R7-09 · Destination at the storage job | **FIXED** | The new maintained service test observes 0, 1 and 2 at the channel importer. Forcing any one fixed zone caused two failures. The old 18-check test passed every mutant. The acknowledged simulator sentinel limitation remains. Actual service test and controls (`logs/compact/service.log`) |

## Findings attributable to this round

### R8-01 · A covered digit changes what the next OK does

**Moderate · choice handling and owner contract · `3823ba10`, also reflected in `78bcbdc8`.** The new manual and spec describe a covered choice key as dropped. In `core/ui/ui_app.c:1941`, the numbered-list handler assigns focus before checking whether the row can act. This ordering predates R8. The mismatch arises in the new contract and documentation.

Start with Import selected, receive a message banner, press **3**, let the banner clear, then press **OK**. In both looks, the offer stays pending through the banner, focus becomes Reject, and OK rejects it. With exactly the same sequence minus **3**, focus stays on Import and OK imports. Ordinary and queued digits gave the same result. A volume bar also reproduces it. The post-cover highlight is visible and a fresh key is required. Enforce the decided drop before updating the focus of a covered numbered choice. Keep the existing focus-first behavior for a row that is offscreen on an uncovered frame, and test both controls. Stock keys and outcomes (`logs/audit/focus.log`) · Without the digit (`renders/audit/320x240iR10-panels-next-ok-import.png`) · With the digit (`renders/audit/320x240iR10-panels-next-ok-reject.png`) · Message and volume controls (`logs/docs/covered-digit.log`)

### R8-02 · The proposed PR 7 tests require the PR 8 simulator

**Moderate · submission dependencies · `a987e503` · `fork-notes/upstream-pr-plan.md:339,371`.** The plan moves `80eef517` to the correct PR, then says three `uiFlowTest` flows from `40deafc3` cover PR 7. That commit added four. They call `queued:`, `queuedopen:` or `expect:zs_imports`, all supplied later in the plan. Recutting the four unmodified flow bodies onto the available upstream harness produced 16 failures across four key maps. Each failure identified its missing command or assertion. The candidate harness passes. Move the required simulator pieces into PR 7 with the flows, or assign those flows to PR 8 and use a runnable PR 7 guard test. Dependency trace (`logs/docs/pr-dependencies.log`) · Recut output (`logs/docs/recut-flows.log`) · Candidate flow controls (`logs/docs/row-witnesses.log`)

### R8-03 · Saving an optional simulator screenshot changes consent during a capture

**Minor · simulator fidelity · `f5b7848f` · `tests/host/sim/ui_sim.c:4662`.** The new `capture:<ms>` token holds regular frame rendering, but `shot:<name>` directly calls `ui_app_draw()` when a screenshot directory is configured. After volume expiry during the held frame, saving a screenshot repaints the bar away and lets the following key act before the hold ends. Using identical input with screenshot output disabled kept the offer pending. A reset probe also reproduced this. Production gates the draw in `core/ui/ui.c:217` and passed the original R7 test. Save the existing framebuffer during a hold and test that enabling screenshots preserves the decision and pixels. One test with output enabled and disabled (`logs/audit/capture-api.log`) · Framebuffer with the forced draw (`renders/audit/stock/in-hold-evidence.png`) · Hold-respecting control (`renders/audit/control/in-hold-evidence.png`)

### R8-04 · A previous simulator capture suppresses draws after an independent reset

**Minor · test isolation · `f5b7848f` · `tests/host/sim/ui_sim.c:2888,2929,3040`.** `sim_reset` restarts simulated time but retains the graphics capture deadline. Even after a capture has expired, resetting the same process can put its clock back inside the old hold. The new run showed the prior Menu instead of its initial Home. A normally successful offer/import script registered zero imports. Clearing the hold at reset restored the expected Home PNG and the fresh-run result. Reset capture and pending-render state alongside the clock and include a two-scenario, one-process test. Paired runs and control (`logs/audit/capture-api.log`) · Initial-frame and Menu hashes (`logs/framework/sim-api.log`)

### R8-05 · Valid shorter offers also page on the two standard full displays

**Minor · documentation · `b2704049` · `docs/spec/ui.md:1198`, `fork-notes/discussion-ui-themes.md:161`.** The second Discussion summary and UI spec still say only the longest offer pages at 310 × 240 and 220 × 310. An English 17-channel offer from “Regional club” for “County repeaters” needed a page at both sizes. In a separate control the longest stock Chinese offer fit directly at both sizes. The revised task-flow examples and reported English thresholds reproduce. Describe the general fit rule and label the measured example by fixture and language. Rendered shorter offer (`renders/paging/valid-offer-comparison.png`) · Variable-field controls (`logs/paging/variable-offer.log`) · Stock language cases (`logs/paging/stock-variants.log`)

### R8-06 · The PR plan gives two earlier measurements as current

**Minor · submission figures · `a987e503` · `fork-notes/upstream-pr-plan.md:377–378`.** GD-88 maximal with the backlight bench pages included has **808 B free** at this candidate. The quoted 816 B was measured at R7. Omitting the pages still gains exactly 1,848 B. The maintained cover test now fails **16** subtests when the key-time cover check is removed, including six added for held frames. Removing only the painted-volume marker fails the stated six. Attach the earlier revision to its figures or update the plan to 808 B and 16 subtests. Backlight-enabled link (`logs/build/gd-backlight.txt`) · Isolated mutation counts (`logs/docs/mutation-count.log`)

## What ran

- **Consent, liveness and destinations.** The original 32 held-frame replays and 16 expiry, retry, renewal and release controls passed. All 5,880 seven-action cover and Back cases passed their action-count expectations, including 1,260 on builds with Panels disabled. Separate paired tests checked the focus left behind by a covered digit. The same-offer restart, different-offer protection, ordinary picker, destination service and asynchronous zone-edit reproductions were replayed. Frame tests (`logs/framework/held.log`) · Liveness (`logs/framework/liveness.log`) · Picker and service results (`logs/compact/summary.md`)
- **Host and rendering.** Original and Panels flow suites passed, as did the stock zone-service suite. Both pinned revisions regenerated all 2,939 canonical English frames, including 45 volume-bar samples. Every R8 frame matched R7 pixel for pixel. Step 8 differs on precisely the same 162 names. English layout reported zero problems across 17,056 screens at each revision. The default English ellipsis audit counted 271 shortened texts. Ellipsis transcript (`logs/audit/ellipsis.log`) The 221-case size sweep and all 200 named press budgets passed. Flows (`logs/audit/flows.log`) · Panels (`logs/audit/panels-flows.log`) · Pixel and layout inventory (`logs/reference/summary.md`) · Paging (`logs/paging/summary.md`)
- **Build rules and mutations.** Both MD-380 LTO transitions, both GD-88 native/3p transitions, fixed-zone service mutations and capture/cover mutations ran. Removing only the exclusion-list change restored the wrong MD-380 image. Removing only the graph cleanup restored the duplicate GD-88 rows. Default R7 build directories on both architectures were migrated to R8, compared with clean R8 builds, then built again to check for unnecessary recompilation. Firmware comparisons, mutations and migration (`logs/build/summary.md`) · Service mutations (`logs/compact/service.log`)
- **Documentation.** Checked all 123 product assignments, the moved test and its proposed PR 7 replacement, the changed manual/spec/Discussion passages, and both upstream-fix rows against the local upstream main at `d8fbded6`. Historical RAM was checked against the R7 matched-revision build evidence. The three linker increases are 32, 40 and 32 B, with a net 23 B in named data on each board. The documentation checker found zero broken links in 246 files. Submission audit (`logs/docs/summary.md`) · Historical build figures (`../r7/logs/build/historical-cost.tsv`) · Doc links (`logs/audit/doc-links.log`)

### Targeted firmware results

| Build | Image bytes | Flash free | UI stack free | Unresolved calls |
|---|---:|---:|---:|---:|
| GD-88 default | 804,916 | 92,108 B | 204 B | 59 |
| GD-88 maximal | 894,368 | 2,656 B | 220 B | 59 |
| MD-380 default | 623,828 | 244,524 B | 316 B | 59 |
| MD-9600 default | 690,708 | 46,572 B | 96 B | 80 |

Stack figures are static checker margins. The clean MD-380 3p control was 650,888 B with 224 B of UI headroom. The extra GD-88 backlight-enabled control left 808 B of flash. DM-1701 maximal used 731,824 B with 5,456 B free. MD-UV380 maximal used 733,088 B with 4,192 B free. Board image sizes (`logs/build/size-report.md`) · Stack and comparison results (`logs/build/summary.md`)

## Outside scope and owner decisions

- A zone list changed from the computer between paint and OK can still redirect an import by shifting the selected index. The Discussion lists this as reported, as requested. The same ordering was reproduced with a radio editor job whose completion was scheduled by the host fixture. The replay tests storage/UI ordering, not hardware timing. Known limitation and ordinary picker controls (`logs/compact/summary.md`)
- The `zs_into` observation after `zoneswap:` retains its R7 simulator limitation. The service test now observes the actual job argument independently. Observer controls (`logs/compact/checks.log`)
- The round was limited to the named changes. Full CI, the full host suite, radio testing, installs and external publication were outside this check. Prior broad language and device audits were not repeated. **No owner decision is outstanding.** The instructions already establish that a covered choice key does nothing, the same-offer picker restart is accepted, and the concurrent zone edit is reported.

All review worktrees were removed. The final main-checkout HEAD, branch status and original stash are in the cleanup verification (`logs/audit/final-checkout.log`).

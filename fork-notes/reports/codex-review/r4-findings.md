<!-- Fork-only record. The screenshots and logs this report cites stay outside the repository, in
     rf-port-out/codex-review/r4/ beside the checkout. -->

**Verdict: not ready.**

**Summary**

Four of the ten R3 findings are fixed. Six are partly fixed.  
A nested offer screen can still import a replacement before the user finishes reading it. A queued OK can send a crash report before its first frame when its question and choices fit together.  
All 507 Panels flow checks passed, but two incorrect implementations also passed. One hid the Import choices; the other made Use anyway perform Cancel.  
All 2,520 Original reason-state comparisons matched `a259dc8d`. The stock host suite passed, the English difference set stayed at exactly 162 files, and both required stack margins held.

## The ten R3 findings

| Item | R4 verdict | Result at `ae990310` |
|---|---|---|
| R3-01 · Replacement offers | PARTLY | Ordinary serial replacements restart at page one, withdrawal shows the empty state, and Add to zone rejects a different serial. Returning from a nested offer screen can still import the new offer using the old screen’s choices. Stock comparison (`logs/reference/reader-source-controls.log`) · Service-order control (`logs/compact/service.log`) · Frames (`renders/compact/nested-return.png`) |
| R3-02 · Draw choices before acting | PARTLY | Two queued OKs across the final text page no longer send the crash report or import the zone, and Back cancels. When the initial question fits with the choices, they start enabled before the first paint. The simulated crash report could be sent this way in 9 of 15 compact class/language combinations. Reader evidence (`logs/compact/summary.md`) · Fitted-entry frames (`renders/compact/fitted-entry.png`) |
| R3-03 · Recognizable private TX target | FIXED | Both 160 px classes retained type and target in all five languages. English at 158 × 127 shows “Private to Christ…”. Removing the target-fitting change fails the shipped test. Frame pairs (`renders/large/private-comparison.png`) · Mutation (`logs/large/drop-name-test.log`) |
| R3-04 · Exact-budget test | PARTLY | All 200 independent English press-count/outcome replays passed. The supplied suite now catches wrong counts and missing import, send or reset. Invisible choices and Use anyway performing Cancel still pass all 507 cases. Runtime replays (`logs/docs/counts.log`) · Mutation evidence (`logs/docs/summary.md`) |
| R3-05 · Panels-only short reasons on the two 160 px classes | PARTLY | All five standard classes used the intended reason form. The actual eligibility check admits compact widths below 220 px: a 196 × 176 drawable on the 220 px panel uses Italian “Altro TG”. The accepted Italian/Spanish long-DMR end cut on full portrait is unchanged. Standard classes (`logs/large/summary.md`) · Custom bezel and controls (`logs/reference/compact-width.log`) |
| R3-06 · Preserve Original and show full Panels PTT refusals | PARTLY | All 2,520 Original frames matched the pre-short-form pin byte for byte, including Chinese idle, SFR RX and TX refusal. Full portrait Panels still loses the last word of a real Italian refusal because the fallback uses 9×18 instead of 8×16. Original comparisons (`logs/languages/summary.md`) · Portrait comparison (`renders/large/denial-comparison.png`) |
| R3-07 · Caller-alone condition | FIXED | The manual, technical spec and Discussion now state when the caller appears alone. Fifteen numeric caller/talkgroup replays across the five classes agree with that wording. Documents and frame evidence (`logs/docs/summary.md`) |
| R3-08 · Upstream PR placement | PARTLY | The three previously missing commits are assigned and catalog regeneration reproduces the committed order. Of 57 product commits through the pin, only the new stack fix, `fee50840`, still has no placement. Inventory (`logs/docs/pr-placement.log`) · Catalog-order control (`logs/docs/catalog-order.log`) |
| R3-09 · Theme-focus cost and behavior | FIXED | Ordinary and same-theme saves made zero extra visibility checks. Each actual switch took nine checks and returned focus to Theme in both directions. Reverting the change fails the new cost checks. Focus, counters and controls (`logs/framework/summary.md`) |
| R3-10 · GPS power reads | FIXED | Panels made 200 reads in 200 ticks over ten simulated seconds, Original made ten, and the fix/clock transitions were preserved. Restoring the extra refresh query failed the new check at 210 reads. Counters and mutation (`logs/framework/summary.md`) |

## What ran and what did not

- **Reader and consent.** Replayed R3 with stock key sequences, Day/Night, both full controls, the three compact classes, five languages, Back, Up/Down, numbered choices, queued input and nested navigation. In the most consequential case the user opens offer A’s choices, enters another offer screen, cancels reading B and returns to A’s old frame. Pressing Import then imports B. An independent fixture rejected A before B arrived, so this result does not require the radio to overwrite a live offer. Fourteen of the 15 compact class/language combinations opened a separate reader for B and still allowed this import. On 210 × 176 Chinese the whole question fits with the choices. The old/new stock comparison shows the nested behavior already existed at R3. Keep the confirmed serial, read position and choice-paint state with the stack frame or invalidate them on return, and use the reviewed serial for the action. Stock comparison (`logs/reference/reader-source-controls.log`) · Service results (`logs/compact/service.log`)
- **Initial choice paint.** The original English smallest-screen reproductions pass because they enter the text reader. When the question fits, `confirm_seen = fresh` marks rows ready at initialization. On 210 × 176, queuing Context and the numbered Reject action rejected a fitting channel offer without a choice frame on both R3 and R4. The no-intervening-draw host check sent the simulated crash report in French and Chinese on both small classes, and in all five languages at 210 × 176. Initialize fresh choices as unseen and allow activation after the actual unobscured draw while preserving Back. These are simulator observations; no report was transmitted from a radio. Class/language results (`logs/compact/summary.md`) · Source and stock controls (`logs/reference/reader-source-controls.log`)
- **Simulator fidelity.** The new `zoneswap:` token is a deterministic UI fixture: it can replace a pending offer without a tick, and its `,same` mode changes the sender without changing the serial. The production service rejects an incoming transfer while an offer is pending and gives a newly accepted offer a new serial. That distinction matters when interpreting the tests. The service-order control above exercises an intervening rejection, and the production zone-share service passed 56 checks. A further observer found that an offer displayed automatically as a replacement is not marked taken: serial 2 was visible while serial 1 remained the last held offer. That leaves the replacement subject to the service’s ten-minute expiry; no physical timeout was observed. Simulated no-codec PTT agrees with conventional DMR but disagrees with the production controller for SFR and NXDN (R4-04). Service checks (`logs/compact/zoneShareSvcTest.log`) · Production radio-core comparison (`logs/large/radio-check.log`)
- **Host tests and mutations.** The complete normal host suite exited 0, including both Panels theme tests, 507 Panels flow cases, 68 Python prototype tests and six live simulator tests. Positive mutations covered the private-target fit, queued-choice guard, reason rendering, wrong high/low page counts, missing reader and action outcomes, Theme focus and GPS cadence. The accepted mutants are documented below. Separately replayed 18 switched-look startup crash paths that the maintained budget target skips. Host log (`logs/reference/host.log`) · Budget tests (`logs/docs/summary.md`) · Switched startup paths (`logs/docs/switched-crash.log`)
- **Frames and language audits.** The English snapshot completed all 940 profile/reference runs, gallery and layout checks. Against step 8, 2,777 of 2,939 files matched and the same 162 filenames differed as at R3. All 2,059 committed English images/sheets and 84 additional Original controls matched. All 9,852 localized stock gallery frames and 55 contact sheets reproduced the R3 PNG bytes. The 55 layout runs over 84,624 views retained the same 1,796 diagnostics; all 55 ellipsis runs completed with the same total of 2,269. The 2,520 pre-short-form Original comparisons covered five languages, 21 states, native/default and switched looks. The historical simulator refusal fixture supplied the same production radio view to the older renderer. The Panels tests added 775 stock/instrumented frame pairs and 250 full-layout denied-reason cases. The generic Italian refusal used the actual production reason in a host fixture. English inventory (`logs/reference/exact-set.log`) · Languages and controls (`logs/languages/summary.md`) · Panels matrix (`logs/large/summary.md`)
- **Firmware and cost.** Eight targeted configurations built without warnings and passed static stack checks. GD-88 retained **204 B** and MD-380 **308 B** of UI headroom. The normal and LTO analyzers resolve the confirmation callbacks; both report 59 unresolved calls overall. The DM-1701 symbol comparison reproduced the R3 binary size of 711,128 B and measured **711,064 B** at R4. Total linked text stayed at 582,156 B, read-only data fell 64 B, and main RAM rose 8 B. No Panels renderer or short reason text was linked. The three new keys occupy six empty catalog bytes across English and Spanish under the documented fixed-ID exception. Removing those IDs made no difference to final image size after alignment. Eight builds and cost controls (`logs/build/summary.md`) · Symbol inventory (`logs/build/dm1701-symbols.tsv`)
- **Scope and cleanup.** The check covered `d4fd26f3..ae990310`. Full CI is reserved for the owner. No hardware, installation, on-air transmission, upstream posting, PR-series reconstruction or physical timing/stack measurement was performed. Only the review worktrees were removed. Main ended clean on `feat/gd88-gui` at `ae9903109513198a72640c46844f8fc304b6bfe0`, with the original stash object intact. Final checkout verification (`logs/reference/final-checkout.log`)

## New findings caused by the fixes

The nested unread import and fresh fitted-choice activation above also reproduce at R3. They remain open under their original IDs. The items below concern code, tests or submission claims introduced in this round.

### R4-01 An offer redraw can validate one body and render a later, unchecked result

- Severity: major
- Category: correctness
- Where: `core/ui/ui_app.c:2086–2090,2108–2121`, `core/ui/ui_menus.c:2032–2039`, `core/ui/ui_screens.c:3776`. Compact offer reader.
- Caused by: f2209888, retained by fee50840
- What's wrong: The validation call fetches the current body. The drawing call fetches it again and assumes that the second result exists. An asynchronously cleared offer can therefore pass validation and subsequently supply a null body to the text renderer. R3 drew the same checked pointer.
- Evidence / repro: The R3/R4 code comparison shows the added read. Instrumentation recorded four offer-service retrievals during a single R4 reader draw. The service locks individual retrievals and the storage job can clear a pending offer. Ordinary between-frame withdrawals passed. This finding is based on the code path; the review did not observe a device crash. Source comparison (`logs/reference/offer-snapshot-review.log`) · Read counts (`logs/reference/offer-cost.log`)
- Recommendation: Use one validated snapshot for a redraw, including its body and serial. If it no longer exists, render the empty state. Pass the serial the user reviewed to the service when performing an action.

### R4-02 The new budget checks can pass with invisible choices or the wrong decision

- Severity: major
- Category: tests
- Where: `tests/host/uiFlowTest.c:1810–1860`, `docs/ux/task-flows.md:440–443`; compact zone import and foreign-codeplug Use anyway.
- Caused by: 9398f43b
- What's wrong: The test verifies reader mode before each OK and verifies that the mode ends. That last condition remains true if the list draws nothing. A second gap lets Cancel satisfy the Use anyway flow because neither action immediately writes the edit.
- Evidence / repro: Removing only the visible offer-choice draw still passed all 507 flows and allowed the next key to import. A direct assertion for visible “Import” failed. Mapping Use anyway to Cancel also passed all 507, although the next edit reopened the foreign-codeplug question. Wrong high/low counts, a removed reader and suppressed import/send/reset each correctly failed. Missing choices (`logs/docs/undrawn-offer-choices.log`) · Stock frame (`renders/docs/stock-offer-choices.png`) · Mutation frame (`renders/docs/omitted-offer-choices-control.png`) · Substituted decision (`logs/docs/cancel-instead-of-use.log`)
- Recommendation: Assert a visible, actionable row after the last page, and verify a state or later edit that distinguishes Use anyway from Cancel. Keep the follow-up observation outside the measured press budget.

### R4-03 Full portrait can still cut a PTT refusal that fits using the specified 8×16 font

- Severity: minor
- Category: visual
- Where: `core/ui/themes/panels/panels.c:1378–1397,1451–1457`; 220 × 310, Italian, TX denied.
- Caused by: bda1473d
- What's wrong: The new helper selects the layout’s small font, which is 9×18 on this portrait class. Its two-line result can still drop the end of the reason. The chosen dimensions also make shorter refusals take an unnecessary second line.
- Evidence / repro: For the production TXDENY_REFUSED state, the portrait frame ends at “La radio ha” / “rifiutato di…”, losing “trasmettere”. Changing only the fallback to 8×16 displays the full sentence in two lines. Italian and Spanish no-codec then fit in one line. The long DMR receive line the owner accepted is a different case. Paired native frames (`renders/large/denial-comparison.png`) · Fallback controls (`logs/large/controls.log`)
- Recommendation: Use the explicit 8×16 fallback before wrapping. Assert the complete generic refusal as well as no-codec on the full portrait layout.

### R4-04 The simulator’s codec-refusal rule disagrees with the radio controller

- Severity: minor
- Category: tests
- Where: `tests/host/sim/ui_sim.c:1847`, `core/radio/radio_sm.c:2663,7003–7006`; no-codec voice PTT.
- Caused by: bda1473d
- What's wrong: The new simulator rule correctly denies ordinary DMR voice, but applies the codec reason to a single-frequency repeater where the repeater-policy refusal takes precedence. The simulator still permits NXDN voice without a codec.
- Evidence / repro: The stock simulator showed TX and its timer for no-codec NXDN. The unmodified production controller in the host radio-core fixture returned TXDENY_NO_CODEC without keying. For an active SFR it returned TXDENY_SFR_RPT, while the new simulator branch showed no codec. RX-only and ordinary DMR controls behaved as expected. Mode frames (`renders/large/modes.png`) · Radio-core results (`logs/large/radio-check.log`)
- Recommendation: Align the modeled mode and refusal priority with the production controller. Keep paired positive and negative controls for conventional DMR, NXDN, SFR and RX-only.

### R4-05 Revalidating a stable offer repeatedly parses the same record

- Severity: minor
- Category: performance
- Where: `core/ui/ui_app.c:2059–2066,2086–2090,2110–2117`, `core/ui/ui_menus.c:2166`, `core/ui/ui_svc_zone.c:104–124`.
- Caused by: f2209888, refactored by fee50840
- What's wrong: Fetching the text, row count and serial independently invokes the full service accessor each time. On firmware it parses the record, examines its channels, and looks up the sender. Revalidation is required, but each of those operations need not rebuild the whole offer.
- Evidence / repro: On 158 × 127, one stable reader draw went from two service fetches to four; a single Down key went from zero to three. Drawing choices or moving down one choice went from two to five. These are measured call counts, without a hardware latency estimate. Side-by-side measurements (`logs/reference/offer-cost.log`) · Observer and controls (`logs/reference/offer-cost.py`)
- Recommendation: Derive text and row count from the same snapshot and use a lightweight serial/pending check when possible. Keep the independent operation-time serial check.

### R4-06 The upstream PR plan omits the final stack fix

- Severity: minor
- Category: submission
- Where: `fork-notes/upstream-pr-plan.md:286–330`, review-fix placement table; `core/ui/ui_app.c` in `fee50840`.
- Caused by: 46dfbf67, followed by fee50840
- What's wrong: The plan now assigns the three previously missing commits and identifies where catalogs are regenerated, but its through-HEAD mapping ends before the stack-preserving fix. A PR cut using that list can lose the required GD-88 headroom.
- Evidence / repro: 56 of 57 product commits in `ae986483..ae990310` have a placement. Only `fee50840` is missing. Removing it drops calculated GD-88 free space from 204 B to 120 B. The catalog regeneration check independently passed. Placement inventory (`logs/docs/pr-placement.log`) · Stack control (`logs/build/prestack.txt`)
- Recommendation: Assign `fee50840` to the same PR as the reader or name an explicit follow-up dependency, then check the cut at the intended stack margin.

### R4-07 The published test-coverage claim exceeds what the release checks enforce

- Severity: minor
- Category: submission
- Where: `fork-notes/discussion-ui-themes.md:122` and its External review section; `fork-notes/gui-plan.md:606–607`; `tests/host/uiFlowTest.c:1806,1848`.
- Caused by: 1d39cd28 and ae990310
- What's wrong: The Discussion claims both-look coverage on every color class and a failing test for every fix. The exact-budget suite skips switched-look startup crash cases. The generic stack check also accepts a lower margin than this round requires.
- Evidence / repro: Eighteen independently exercised switched-look crash paths passed but are skipped by the shipped flow suite. Reverting only the stack-preserving change gave GD-88 120 B free and still exited 0. The missing-choice mutation in R4-02 also passed. Switched-look replays (`logs/docs/switched-crash.log`) · Stack-check output (`logs/build/prestack.txt`)
- Recommendation: Distinguish the independent checks and manual measurements from assertions in the shipped suite. If the two historical margins are release gates, assert them directly.

### R4-08 The progress note misstates the linked cost of Add to zone validation

- Severity: minor
- Category: docs
- Where: `fork-notes/gui-plan.md:611–612`; DM-1701 linked image.
- Caused by: ae990310
- What's wrong: The note attributes 32 B of text and 4 B of RAM to the change. Four bytes is the size of the serial variable. The actual linked delta includes alignment and changes elsewhere in the LTO link.
- Evidence / repro: Two matched controls, adding the fix first and removing it last, both measured +16 B in linked text/application and +8 B in BSS/main RAM. The two changed offer functions grew by 4 and 24 B. The final image total in the note is correct. Forward control (`logs/build/firstfix.txt`) · Reverse control (`logs/build/offer.txt`)
- Recommendation: Report the measured linked deltas and label the serial object's standalone size separately.

## Outside scope

The earlier localization diagnostics and pending native-speaker review remain outside this round. The owner's accepted Italian/Spanish long DMR **receive** end cut at 220 × 310 was treated as expected. The distinct **transmit-refusal** loss is documented in R4-03. Matched locale controls (`logs/languages/summary.md`) · Refusal frames (`renders/large/denial-comparison.png`)

## Questions for the owner

None are needed to address the remaining failures. The current decisions already require the current offer to be read, the choices to be drawn before activation, and the full-layout refusal wording to remain visible.

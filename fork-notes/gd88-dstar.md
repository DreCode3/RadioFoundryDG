<!-- SPDX-License-Identifier: MIT -->
<!-- Copyright (c) 2026 The RadioFoundry Authors -->

# D-STAR on the GD-88: the prototype (fork-only)

Branch `feat/gd88-dstar`: `feat/gd88-gui` plus upstream PR 809 (D-STAR DV, head `0c523981`, open, changes requested
Nov 27 and answered the same day) plus the GD-88's own paths. Nothing of it has been on the radio.

## 1. What is on the branch

| Commit | What |
|---|---|
| Merge of PR 809 | D-STAR as upstream wrote it for the DM-32UV: framing, the GMSK modem, voice on `core/mbe` (the 2400 bit/s codec of PR 1195), channels, screens, debug link, bench tool. Conflicts kept the fork's menus, Home theme dispatch and settings rows. The D-STAR call screen is drawn before the theme dispatch, so it shows in both themes (the reference look for now). Debug link command moved 0x29 -> 0x2A (below) |
| D-STAR on the GD-88 tree | `TXDENY_NO_CALL` last in `tx_deny_t` and named on the debug link; a caller's message cut at its end; `DSTAR` in the build's features; `air_lost_note`'s parameters renamed for `-Wshadow` |
| GD-88: flat FM paths | `boards/gd88/flat_gd88.c` (the board's `hal_audio_tap_t`, calibration, bench knobs) and the route switches in `boards/gd88/common/radio_gd88.c`; `CONFIG_DSTAR ?= y` in `boards/gd88/config.mk` |
| Gallery | The D-STAR frames in every class; no other frame changed |

Checks run on the branch (Nov 29, 2026): `make BOARD=gd88` with D-STAR on and off, 0 warnings; `make BOARD=gd88b`;
`stack-check` (every task fits, least free 120 B); the whole host suite with Homebrew LLVM (0 warnings, 0 failures);
`uiSim --layout` (17,999 screens, 0 problems); `boards.py docs --check`, `check_doc_links`, `check_generic`,
`i18n --check`, `check_keys`, `bringup.py check`. Not run: the full `ci-par.sh` matrix (other boards' D-STAR
builds, the maximal configurations), HIL, anything on air.

Budget, default GD-88 image:

| | Flash | RAM |
|---|---:|---:|
| Before (CONFIG_DSTAR=n, same size as `feat/gd88-gui`) | 805,048 B (89.75 %) | 206,024 B (95.13 %) |
| With D-STAR | 836,096 B (93.21 %) | 210,128 B (97.02 %, about 6.4 KB free) |

The codec's 4 KB of working memory is borrowed from the DMR vocoder while DMR is off, as on the DM-32UV.

## 2. How the GD-88 differs from the DM-32UV

On the DM-32UV the HR_C7000 sits in the analog FM path: D-STAR swaps the FM transmitter's source to the TX RAM and
reads the FM receive copy. On the GD-88 the main RF chip modulates the microphone itself and the HR_C7000 is only in
the DMR path, where its modulation output drives the TCXO's control voltage (`write_bias`, also in FM). So:

| Direction | The GD-88's route (each a bench knob) |
|---|---|
| Transmit | The analog FM keying (A's chip, B's PA) with the main chip on its **digital TX words** (its own deviation off, `tx_rf_digital`), and the HR_C7000's FM transmitter fed from its TX RAM: its output moves the TCXO, as DMR's 4FSK does. The microphone goes to the codec ADC for the voice encoder |
| Receive | The main chip in its **digital set** (`rx_af_gain` 4, the DMR glue's level: P25 and NXDN already receive through the modem this way on this radio) with its AF kept on below the squelch, as in DMR; the HR_C7000 in FM receive with its RX RAM copy (the ring APRS receive would use). `rx_af_gain 0` tries the FM set-up with 0x2B = `rf_rx_2b` instead |

The unknowns, in the order the bench meets them:

1. Does the HR_C7000's FM receive copy carry the main chip's audio on this radio (APRS receive was never written
   here)? If `dstar.knob.rx_halves` doesn't move, the copy isn't running.
2. Does the HR_C7000's FM transmitter drive the TCXO from the TX RAM? No deviation on the SDR means it doesn't, and
   a different route is needed (below).
3. The deviation scale (`tx_1khz`): through the TCXO it scales with the frequency; the page's modulation balance
   (`gd88_cal_mod`) evens it out for DMR, and the route writes it too.
4. Polarity each way, and whether it changes with the LO's side (band and LO part).
5. The key-up: the A-to-B PA sequence before the 640-bit preamble; the header must start after the carrier settles.

If (2) fails: the serial chain is an 8 x 8 crosspoint whose input bit 2 is the modem's line out on the speaker
outputs. Setting it on the main chip's transmit input (byte 2) may feed the modem's line out to the main chip's
modulator, with its transmit filters bypassed. Inferred, not checked; it needs the prompt FIFO route, which upstream
rates a fallback (a 290 Hz high-pass on another radio).

## 3. The first bench session

Follow upstream's [dstar-bench.md](../docs/testing/dstar-bench.md), which was written for the DM-32UV. Differences
for the GD-88:

| Step | GD-88 |
|---|---|
| Build | `make BOARD=gd88` (D-STAR is in the default image on this branch); flash both SoCs as usual |
| Before step 2 | `tools/rfoundry_debug.py dstar view`: `dstar.knob.*` shows `rx_af_gain 4`, `tx_rf_digital 1` |
| Step 2, nothing heard | First check `dstar.knob.rx_halves` climbs. Then try `dstar knob rx_af_gain 0` (FM set-up) and `dstar knob rf_rx_2b 0` |
| Step 3 (SDR) | Expect the deviation to depend on the frequency. A tone with no deviation: try `dstar knob tx_half 1`, then report it (unknown 2 above) before anything else. Record `dstar.knob.tx_halves` and `tx_misses` |
| Step 3, a voice heard on the SDR | The main chip's own modulation is still on: `tx_rf_digital` didn't take; report it |
| All steps | Lowest power; `--allow-rf` only when you mean to transmit |

Send the outputs (`watch.jsonl`, `txpath.json`, the `dstar view` before and after) back to the session that writes the
next fix.

## 4. For upstream (found while merging)

| Finding | Where it belongs |
|---|---|
| Debug link 0x29 is `LINK_HOLD` on `feature/gd88_bringup` and `DSTAR` in PR 809 | A comment on PR 809 before either lands |
| `TXDENY_NO_CALL` inserted mid-enum; `deny_key`'s names have no entry for it, so every name after it is one off | PR 809 |
| `DSTAR` missing from `build_info.c`'s features (`bringup.py check` on the bring-up branch fails on it) | PR 809 |
| A caller's message shortened in the middle on narrow screens (`uiSim --layout`, panels) | The panels series, once both are in |
| `flat_gd88.c` repeats `flat_dm32.c`'s knob table: a shared helper in `platform/hrc7000` before it goes upstream | This branch, before a PR |
| The D-STAR call screen and Home's last heard line in the panels look | The GUI work, after PR 809 lands |

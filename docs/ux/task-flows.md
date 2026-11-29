<!-- SPDX-License-Identifier: MIT -->
# Task flows

Step-by-step flows for the 28 most frequent or most important tasks, with press counts per radio class. Keys use the logical names from `information-architecture.md`; the reference mapping is `SELECT` = green/Menu, `BACK` = red/Back, `QUICK` = `*`, `CONTEXT` = `#`, `TALK_TARGET` = SK2, `MONITOR` = SK1.

## Radio classes

| Class | Example radios | Input | Display |
|---|---|---|---|
| **K** | DM-1701, MD-UV380, DM-32UV | keypad, channel knob or encoder, 2 side keys | color |
| **M** | GD-77 | keypad, no knob/encoder, 2 side keys | 128x64 mono |
| **V** | MD-9600 (mobile) | front panel keys (P1-P4) and encoder; mic keypad + mic function keys | 128x64 mono |
| **F** | few-key radios | Up/Down/Select/Back, knob, PTT, no keypad | any |

## Counting rules

- One press = one short or long key press, or one knob/encoder detent. PTT counts as a press.
- "+n" means "plus n navigation presses that depend on list position". Budgets assume the target is in the first 5 items or found by typing.
- Text typing counts each key press (T9 predictive: one press per letter).
- Budget = the target maximum (P1). A flow that needs more is a design bug.

## Caller actions (opened by `CONTEXT` on Home)

Numbered, so a digit picks directly:

1. Use (their TG, or them privately if the call was private)
2. Private call
3. Message
4. Radio check
5. Call alert
6. Position (request or show)
7. Save as contact
8. Speak status
9. Save to channel (shown only when the channel has temporary changes)

---

## 1. Change channel

- K: turn the channel knob (on radios with an encoder, `CAP_ENCODER`, one detent per channel). Or `NAV_UP`/`NAV_DOWN`.
- M, V: `NAV_UP`/`NAV_DOWN` (V: or front encoder).
- By number or name (all keypad classes): type digits or T9 letters on Home, Find shows matches, `SELECT`.
- Feedback: Home redraws the channel name within 50 ms; voice prompt says "Channel 4, County fire".

| | K | M | V | F | Budget |
|---|---|---|---|---|---|
| Next channel | 1 | 1 | 1 | 1 | 1 |
| Channel 12 by number | 3 (`1`,`2`,`SELECT`) | 3 | 3 | 1+n | 3 |

## 2. Change zone

1. `SELECT` (Menu).
2. `4` (Zones). The zone list opens with the current zone focused.
3. `NAV_UP`/`NAV_DOWN` to the zone (or type its first letters).
4. `SELECT`: the radio switches to that zone (on the knob's channel, or channel 1 on encoder radios) and returns to Home. `CONTEXT` on a zone instead opens its channel list to pick a different channel.

Shortcut: type the zone name on Home (Find lists zones too). Assignable side-key function "Zone picker" makes it 1 + n + 1.

| | K | M | V | F | Budget |
|---|---|---|---|---|---|
| Zone 2 positions away | 5 (`SELECT`,`4`,`↓`,`↓`,`SELECT`) | 5 | 5 | 5 | 5 |

## 3. Switch talkgroup: this transmission only, or permanently

One-shot (this transmission and its replies):

1. `TALK_TARGET`: picker opens. Order: Channel default, Reply to last heard, the channel's listen list, recent talkgroups, speed dials, "Type a number".
2. `NAV_DOWN` to TG 91 (or type `9`,`1`).
3. `PTT`: transmits to TG 91. Home shows "PTT → TG 91 (reply 10 s)" and reverts to the channel default after the reply window.

Temporary (until channel change): step 3 is `SELECT` instead of PTT. Home shows "Temporary TG 91 · Back to revert".

Permanent: step 3 is long `SELECT`. Banner "TG 91 is now the default for County DMR". Revert is done the same way.

Without the side key: `QUICK`, `8` opens the same picker.

TG not in the codeplug: on Home type `3`,`1`,`0`,`0`; Find's first result is "Use TG 3100"; `PTT` (one-shot) or `SELECT` (temporary).

| | K | M | V | F | Budget |
|---|---|---|---|---|---|
| One-shot, TG in list (2nd item) | 3 | 3 | 3 | 4 (`SELECT` long → quick, `8`… via list) | 3 |
| One-shot, typed TG 3100 | 5 (`3100`,`PTT`) | 5 | 5 | n/a (picker list only) | 5 |
| Permanent | 3 | 3 | 3 | 4 | 4 |

## 4. Call back the last station heard

During the reply window (default 10 s): just `PTT`. Home already shows "Reply → TG 91" or "Reply → Q1AAA (private)".

After the window:

1. `CONTEXT` (`#`): caller actions for the last heard.
2. `1` (Use): sets their TG (or them privately) as the temporary talk target; or `PTT` directly with item 1 focused.

Older station: `SELECT`, `3` opens the call log, `NAV_DOWN` to the station, `PTT`. (Long `CONTEXT` was Recent until #18 gave it the talk target picker.)

| | K | M | V | F | Budget |
|---|---|---|---|---|---|
| Within reply window | 1 | 1 | 1 | 1 | 1 |
| After window | 2 (`#`,`PTT`) | 2 | 2 | 3 (Menu item 0, `PTT`) | 2 |
| 3rd station in the call log | 5 (`OK`,`3`,`↓`,`↓`,`PTT`) | 5 | 5 | 5 | 5 |

## 5. Private call a contact by name or ID

By name:

1. On Home type T9 letters (`5`,`6`,`3` for "Joe"). Find lists Joe Smith Q1AAA first.
2. `CONTEXT`: contact actions. `2` (Private call) or simply `PTT` with "Private call" focused.

Shortcut: in Find, focus the contact and press `PTT`: talk target choice for a person is private call, for a TG group call.

By ID: type the ID (`3`,`1`,`0`,`1`,`2`,`3`,`4`); Find shows "Private call 9991234" (name from the ID database if present) and "Use TG 9991234"; focus the private call line and `PTT`.

| | K | M | V | F | Budget |
|---|---|---|---|---|---|
| By name (3 letters) | 4 (3 letters, `PTT`) | 4 | 4 | 2+n (Contacts list) | 4 |
| By 7-digit ID | 9 (7 digits, `↓`, `PTT`) | 9 | 9 | n/a | 9 (digits dominate) |

## 6. Send a text message

1. Pick the recipient: `CONTEXT` (last caller) or Find by name, then `CONTEXT`.
2. `3` (Message): the composer opens with Canned messages listed first ("OK", "On my way", "Call me", "QSY TG 91", user-defined), then "Write…".
3. Canned: `NAV_DOWN` to it, `SELECT` = Send. Written: `NAV_DOWN` to "Write…", `SELECT`, type (T9), `SELECT` = Send.
4. Status strip shows "Sending…", then "Delivered" (if confirmed data) or "Sent, no confirmation" with what to do on failure ("No answer from Q1AAA. Retry with Select, or Back to keep in Drafts").

Long `BACK` from the composer keeps the text as a draft (P4).

| | K | M | V | F | Budget |
|---|---|---|---|---|---|
| Canned reply to last caller | 4 (`#`,`3`,`↓`,`SELECT`) | 4 | 4 | 5 | 4 |
| Canned to contact by name | 6 (3 letters, `#`,`3`,`SELECT`) | 6 | 6 (driving: canned only) | 3+n | 6 |
| Written, 10 letters | 15 | 15 | locked while driving | n/a | - |

## 7. Read a new message

Banner is up (8 s): `CONTEXT` opens it. Banner gone: the status strip shows an envelope with the count; `SELECT`, `2` opens Messages with the newest unread focused; `SELECT` opens it. In the message: `CONTEXT` = Reply (canned first), Call, Delete (with Undo), Save sender.

| | K | M | V | F | Budget |
|---|---|---|---|---|---|
| While banner visible | 1 | 1 | 1 | 1 (`SELECT` while banner) | 1 |
| Later | 3 | 3 | 3 | 3+n | 3 |

## 8. Radio check

1. Pick the target (last caller: `CONTEXT`; contact: Find, `CONTEXT`).
2. `4` (Radio check). Status strip "Checking Q1AAA…"; tone and banner "Q1AAA answered (0.8 s)" or "No answer from Q1AAA after 3 tries. They may be off, out of range, or on another channel."

| | K | M | V | F | Budget |
|---|---|---|---|---|---|
| Last caller | 2 | 2 | 2 | 3 | 2 |
| Contact by name | 5 | 5 | 5 | 3+n | 5 |

## 9. Adjust volume, squelch and power

- Volume: the volume knob (analog on the reference radios). If the board reports the volume position, Home shows a volume bar for 1 s. No presses in firmware.
- Squelch (FM): `QUICK`, `2`, `NAV_UP`/`NAV_DOWN` (live: hear it change), `QUICK` or `BACK` to close. Temporary; long `SELECT` saves.
- Power: `QUICK`, `1` cycles levels (Low, Mid, High; each press advances, voice "Power high"). `BACK` closes.

| | K | M | V | F | Budget |
|---|---|---|---|---|---|
| Power one step | 3 (`*`,`1`,`BACK`) | 3 | 3 | 4 | 3 |
| Squelch 2 steps | 5 | 5 | 5 | 6 | 5 |

## 10. Enable privacy

DMR channel: `QUICK`, `6` toggles Privacy. If the channel or contact has no key: the tile says "No key for this channel. Add one in Settings > Privacy or in qdmr" and stays off. Home shows a privacy icon and the talk target chip "Private" (blue + icon, P5). Making it permanent: long `SELECT` on the tile.

Per-contact key: privacy follows the talk target automatically when the contact has a key; Home shows the icon whenever the next transmission will be encrypted.

| | K | M | V | F | Budget |
|---|---|---|---|---|---|
| Toggle privacy | 3 | 3 | 3 | 4 | 3 |

## 11. Scan

Start: Menu > Scan > Scan (`SELECT`, `5`, `1`), or a side key set to Scan. Quick tile 7 and a long `TALK_TARGET` are dual watch instead ([dual-watch.md](dual-watch.md)); if it is running, the scan stops it, staying on the selected channel. Home shows "Scanning: Zone Local" in the status strip and the channel name updating; when a channel stops the scan, Activity shows it.

While scanning (Home keys): `PTT` talks on the channel that last stopped (or the start channel if none, setting); `NAV_UP`/`NAV_DOWN` skip ahead; `CONTEXT` on a stopped channel gives "Skip channel for now" (nuisance delete), "Stay here" (stop scan on this channel), "Always skip" (edit scan list, permanent). `BACK` stops scanning and returns to the start channel.

| | K | M | V | F | Budget |
|---|---|---|---|---|---|
| Start | 3 | 3 | 3 | 3 | 3 |
| Nuisance skip | 2 (`#`,`1`) | 2 | 2 | 3 | 2 |
| Stop | 1 | 1 | 1 | 1 | 1 |

### 11b. Dual watch

Two channels, A and B (any channel of any zone, or the VFO); `PTT` talks on the selected one. The behavior, screens and per-radio keys are in [dual-watch.md](dual-watch.md).

Start: `QUICK`, `7` (tile 7, Dual watch; long `TALK_TARGET` does the same). The first time, B is the next channel of A's zone; `CONTEXT`, `3` opens the B picker, where a channel number and `SELECT` pick another. For a B in another zone or the VFO: `CONTEXT`, `1` selects B, then a Next zone side key or a VFO/MR key moves it (in the picker: `NAV_UP` to the Zone row, `SELECT`, pick the zone or the VFO, `SELECT`, then the channel). Later starts use the last B (kept across power off) and take two presses. `QUICK`, `7` again stops it.

While it runs (Home keys): `PTT` talks on the selected channel and the watch goes on; `CONTEXT`, `1` talks on the other channel (an `A/B` side key or `NAV_LEFT`/`NAV_RIGHT`: one press); `NAV_UP`/`NAV_DOWN` and the knob move the selected channel; `CONTEXT` also changes A or B and shows the last caller. With Settings > Receive & VFO > Dual watch talk back on, a call that ends on the other channel selects it for 10 s so `PTT` answers there; `CONTEXT`, `1` goes back. `BACK` twice stops, staying on the selected channel (the first press says to press it again).

| | K | M | V | F | Budget |
|---|---|---|---|---|---|
| Start with the last B | 2 | 2 | 2 | 2 | 2 |
| Start, B the next channel (the first time) | 2 | 2 | 2 | 2 | 2 |
| Start, then B from this zone by number | 6 (`QUICK`,`7`, `CONTEXT`,`3`, the number, `SELECT`) | 6 | 6 | 6 | 6 |
| Start, B on the VFO | 5 (`QUICK`,`7`, `CONTEXT`,`1`, a VFO/MR key) | 5 | 5 | 5 | 5 |
| Start, B in another zone | 5 (`QUICK`,`7`, `CONTEXT`,`1`, a Next zone side key) | 5 | 5 | 5 | 5 |
| Talk on B | 2 (`CONTEXT`,`1`; 1 with an A/B key) | 2 | 2 | 2 | 2 |
| Stop | 2 (`BACK`,`BACK`) | 2 | 2 | 2 | 2 |
| Talk back on (Settings > Receive & VFO) | 6 (`SELECT`,`8`,`5`, `NAV_DOWN` to the row, `SELECT`) | 6 | 6 | 6+n | 6 |

The budgets are the ones `tests/host/uiFlowTest.c` checks ("11 dual watch ..."). Zone scan starts in 3 (Menu > Scan: `SELECT`, `5`, `1`).

## 12. Enter a VFO frequency

Enter VFO: `SELECT`, `4`, VFO is the first row in Zones: `SELECT`. (Or type "VFO" in Find.) Home shows the frequency large.

On Home in VFO, digits enter a frequency directly: `4`,`4`,`6`,`0`,`0`,`0` is 446.000 MHz (the decimal point is implied after the band's MHz digits; `*` inserts it explicitly). Preview shows "446.000 MHz" as you type, out-of-band digits are refused as you type with a hint ("UHF 400-480"). `SELECT` tunes, and so does `CONTEXT` while digits are typed. `NAV_UP`/`NAV_DOWN` step by the step size (Settings > Receive & VFO > VFO step; Auto follows the width). Mode and tone are quick tiles 4 and 3. "Save as channel" is in `CONTEXT`.

| | K | M | V | F | Budget |
|---|---|---|---|---|---|
| Into VFO | 3 | 3 | 3 | 3 | 3 |
| 446.000 in VFO | 7 (6 digits,`SELECT`) | 7 | 7 | n/a (step with encoder) | 7 |

From a channel, the same digits on Home open Find, whose first row (after a channel at that position) is "Tune VFO to
446.000". `SELECT` opens the VFO on it: 7 presses, the same budget, without entering the VFO first.

## 13. Lock and unlock keys

Lock: long `QUICK` (`*`). Banner "Keys locked. Hold * to unlock." PTT, monitor, volume and emergency stay active (configurable). Any other press shows the hint with the invalid tone. Unlock: long `*` again.

| | K | M | V | F | Budget |
|---|---|---|---|---|---|
| Lock / unlock | 1 | 1 | 1 | 1 (Lock on an assignable key; few-key boards ship with one) | 1 |

## 14. Check GPS

Status strip shows a GPS icon: hollow = searching, solid = fix, crossed = off. Details: `SELECT`, `6`, `1` (Menu > Location > GPS status): fix state, satellites, lat/long, altitude; Up / Down turn to the sky plot, the signal bars and the grid locator (ui.md 2.3). `CONTEXT` there: Send position now, Turn GPS off. Position of another station: caller actions `6`.

| | K | M | V | F | Budget |
|---|---|---|---|---|---|
| See fix | 0 (strip) / 3 | 0 / 3 | 0 / 3 | 0 / 2+n | 3 |

## 15. Enter hotspot or USB network mode

1. Connect USB.
2. `SELECT`, `7` (Connections), `1` (Hotspot) or `2` (USB network).
3. `SELECT` = Start. Screen shows link state (host connected, mode, frequency, TS/CC, traffic and the current talker).

Option (Menu > Connections > PC and network): "Hotspot allowed". When on, a banner says "Hotspot started by host. OK stops it."

While active: `BACK` goes Home; the hotspot keeps running and Home's status strip shows "HOTSPOT" with the traffic. Stop: `SELECT` = Stop on the hotspot screen or `CONTEXT` on Home > "Stop hotspot". PTT on the radio while in hotspot mode explains "Hotspot mode: the radio relays network traffic. Stop hotspot to talk locally."

| | K | M | V | F | Budget |
|---|---|---|---|---|---|
| Start | 4 | 4 | 4 | 3+n | 4 |
| Stop from Home | 2 | 2 | 2 | 3 | 2 |

## 16. See who is talking

No presses: on RX the Activity region shows, in order of what's known: name (contact, else ID database), callsign, talker alias (as it arrives), DMR ID, TG and TS, RSSI, distance and bearing if a position is known. On 128x64, the two most important lines (name or callsign, TG) are shown and `CONTEXT` > Speak status or the RX detail view (`CONTEXT`, then `SELECT` on the header) shows the rest. Outside Home, the status strip shows "RX TG 91 · Q1AAA".

| | K | M | V | F | Budget |
|---|---|---|---|---|---|
| Name and TG | 0 | 0 | 0 | 0 | 0 |
| Full details on small screen | 2 | 2 | 2 | 2 | 2 |

## 17. Emergency (if enabled in the codeplug)

Hold `EMERGENCY` (top/orange key) 1.5 s. A rising tone during the hold, then "EMERGENCY" full screen in red with a word label, the radio sends the alarm and (per codeplug) opens the mic. Cancel: hold the same key 1.5 s. If emergency is not configured, the hold gives a hint "Emergency is not set up on this radio" instead of nothing. On radios without a top key it is an assignable long press only, never on `PTT` or a key used for typing.

| | K | M | V | F | Budget |
|---|---|---|---|---|---|
| Start / cancel | 1 (hold) | 1 | 1 (mic key) | 1 if a key is free | 1 |

## 18. Copy a channel to the VFO, switch the VFO's mode

On a channel: `QUICK`, `4` ("To VFO"). What is in effect on the channel now (frequencies and offset, mode, bandwidth, power, tones, color code, timeslot and talk target, temporary changes included) becomes the VFO's own settings, the VFO opens on Home and the toast says "Copied to VFO". The channel is unchanged; the VFO's values are kept like its other settings (no dot). A channel the VFO can't hold (a mode this build's VFO lacks, a frequency outside the radio's bands) is refused with a toast and nothing changes. The same is on a key: Settings > Buttons > Copy to VFO, or the VFO/MR key's long press where a radio has one. In the VFO "Already in VFO". The full rules are in `dmr-voice.md` 2.2.

In the VFO: `QUICK`, `4` ("Mode") switches the VFO FM / DMR on its frequency, kept (no dot): FM → DMR uses the VFO's color code (1 at first), slot and talk target (talkgroup 9 at first); change them with quick tiles 2, 3 and 8. Home's mode chip changes color and word. A channel has no temporary mode change.

| | K | M | V | F | Budget |
|---|---|---|---|---|---|
| Copy to VFO | 2 | 2 | 2 | 3 | 2 |

## 19. Monitor and hear all

- `MONITOR`. FM: hold it, the squelch opens. DMR: press it, digital monitor (hear all: all TGs on this frequency and timeslot) goes on; press again for off (#19).
- Latched from quick settings: `QUICK`, `5`. Home shows "DMon" (DMR) or "Mon" (FM) until turned off or the channel changes.
- While hear all is on, every call shows its TG; the reply window lets you answer on it with `PTT`.

| | K | M | V | F | Budget |
|---|---|---|---|---|---|
| Momentary | 1 | 1 | 1 | 2 (quick tile) | 1 |
| Latched | 2 | 2 | 2 | 3 | 2 |

## 20. Change a channel's timeslot or color code on the fly

- Timeslot: `QUICK`, `2` (toggles 1/2), `BACK`.
- Color code: `QUICK`, `3`, type the code (`7`) or `NAV_UP`/`NAV_DOWN`, `SELECT`.
- Both temporary with a dot on Home; long `SELECT` in quick settings or `CONTEXT` > 9 on Home saves to the channel.
- Hearing traffic on the other timeslot or CC with hear all on shows a hint "Heard on TS2 CC3. Press # to switch" (`CONTEXT` > "Use TS2 CC3").

| | K | M | V | F | Budget |
|---|---|---|---|---|---|
| Timeslot | 3 | 3 | 3 | 4 | 3 |
| Color code 7 | 4 | 4 | 4 | 5+n | 4 |
| Save both to channel | +1 (long `SELECT`) | +1 | +1 | +2 | +1 |

---

## 21. Edit a channel

1. `SELECT`, `8`, `9`, `SELECT` (Settings > Programming > Channels, its first row): Channels opens on the channel in
   use. `NAV_UP`/`NAV_DOWN` or typing finds another one.
2. `SELECT`: the channel's settings.
3. `NAV_DOWN` to the row. Two-value rows (timeslot, mode, bandwidth) flip on `SELECT`; rows with more values (power,
   PL / DCS tone, color code, time-out) open a spinner: turn the knob (or `NAV_UP`/`NAV_DOWN`) to the value, `SELECT`
   keeps it; frequencies and the ID take digits; the name opens text entry; the TX contact opens a
   picker.
4. Long `SELECT` saves. Changed rows show a dot until then; `BACK` with changes asks "Discard the changes to this channel?".

| | K | M | V | F | Budget |
|---|---|---|---|---|---|
| Timeslot of the channel in use, saved | 7+n | 7+n | 7+n | 7+n | 8+n |
| TX contact by name ("WCRA": 9 2 7 2) | 11+n | 11+n | 11+n | 9+n+m | 12+n |

Changing the channel in use for now is shorter from quick settings (flow 20). This flow is for saved changes, other
channels and rows quick settings don't have. Channels is in Settings > Programming
([information-architecture.md](information-architecture.md) 6): editing a channel is programming, not operating, so
it is no longer two presses from Home.

---

## 22. New channel from current settings

1. `SELECT`, `8`, `9`, `SELECT`, `NAV_UP` to the first row, "New from current", `SELECT`: an unsaved copy of the channel in
   use (with its temporary changes) or of the VFO, at the lowest free number.
2. Change what differs (flow 21, step 3), for example the name and the TX contact.
3. Long `SELECT` saves it. It is in no zone yet: add it from a zone's list (flow 25), or make the copy with Copy here
   instead (flow 24), which puts it in the zone right after its source.

| | K | M | V | F | Budget |
|---|---|---|---|---|---|
| Copy, saved unchanged | 7+n | 7+n | 7+n | 7+n | 8+n |

---

## 23. Move a channel in a zone

1. `SELECT`, `4`: Zones, on the zone in use. `CONTEXT` opens its list on the channel in use (for another zone,
   `NAV_DOWN` to it first).
2. `CONTEXT` on the channel: Channel actions. Without `CONTEXT` (class F), long `SELECT` opens both.
3. `2` Move down (or `1` Move up). The menu stays open, so each further `2` moves it one more place; the toast says
   where it is ("Position 4 of 16"). `BACK` returns to the list, on the channel.

| | K | M | V | F | Budget |
|---|---|---|---|---|---|
| Channel in use, one place down | 5 | 5 | 5 | 5+n | 6 |
| Each further place | +1 | +1 | +1 | +1 | +1 |

## 24. Copy a channel into its zone and change it (Copy here)

1. Flow 23, steps 1 and 2.
2. `3` Copy here: the channel editor opens on an unsaved copy at the lowest free number, named after the source with
   " 2" appended. A copy of the channel in use keeps its temporary changes. A toast refuses it when no channel number
   is free or the zone is full.
3. Change what differs (flow 21, step 3).
4. Long `SELECT` saves: one storage job writes the channel and puts it in the zone right after its source.

| | K | M | V | F | Budget |
|---|---|---|---|---|---|
| Channel in use, saved unchanged | 6 | 6 | 6 | 7+n | 6+n |

## 25. Add a channel to a zone

1. `SELECT`, `4`, `CONTEXT`: the zone's list (flow 23, step 1).
2. The first row is "Add channel": `NAV_UP` to it, or type `2` (its first letter). `SELECT` opens the picker: every
   stored channel the zone doesn't hold yet, by number and name, filtered by typing.
3. Type the number or the name, `SELECT`: the channel goes in after the channel in use (when this is the zone in use)
   or at the end. "Zone full" when it holds 80 (16 on a codeplug with the old layout).

| | K | M | V | F | Budget |
|---|---|---|---|---|---|
| Channel 12 into the zone in use | 8 (`SELECT`,`4`,`#`,`2`,`SELECT`,`1`,`2`,`SELECT`) | 8 | 8 | 5+n+m | 8 |

## 26. Copy, rename or delete a zone

1. `SELECT`, `4`, `CONTEXT`: the zone's list.
2. The last row is "Zone options": `NAV_UP` from "Add channel" (the list wraps), `SELECT`. Numbered: 1 Rename,
   2 Copy as new zone, 3 Delete zone (with zone sharing: 3 Share zone to..., 4 Delete zone).
3. Rename opens text entry on the name; `SELECT` keeps it. Copy as new zone writes a zone with the same channels,
   named with " 2" appended. Delete zone asks first, with "No, keep it" focused (P7); its channels stay in Channels.
   Copy and Delete return to Zones.

| | K | M | V | F | Budget |
|---|---|---|---|---|---|
| Copy the zone in use | 5+n | 5+n | 5+n | 5+n | 6+n |
| Delete a zone | 7+n | 7+n | 7+n | 7+n | 8+n |

Zone writes run as storage jobs, so the screen never waits for a flash erase; the lists show the change within a
fraction of a second. When a new zone takes a free slot ahead of the zone in use, or a zone ahead of it is deleted,
the radio follows its zone to the new position and stays on its channel.

## 27. Create a contact from a typed number

1. On Home type the ID or talkgroup: Find's last row is "Create contact 9999876" when no contact has that number.
2. Focus it, `SELECT`: New contact opens with the ID, the type (a person for 7 digits and more) and the number as its
   name. From a caller's or talkgroup's actions it is Save as contact (`7` for a person), filled from the call.
3. Change the name or type if needed, long `SELECT` saves.

A contact from nothing: `SELECT`, `1` (Contacts), and its first row, New contact, `SELECT`. The editor starts empty,
on a talkgroup: the name (`SELECT`, text entry, `SELECT`), `NAV_DOWN`, the ID (`SELECT`, digits, `SELECT`), long
`SELECT` saves and goes back to Contacts.

| | K | M | V | F | Budget |
|---|---|---|---|---|---|
| Typed ID, saved as it is | 11 (7 digits, `NAV_DOWN` x2, `SELECT`, long `SELECT`) | 11 | 11 | n/a (no keypad) | 11 |
| Last caller, saved | 3 (`CONTEXT`, `7`, long `SELECT`) | 3 | 3 | 3+n | 3 |
| New contact in Contacts | 5+n (n: the name and the ID, each with its two `SELECT`s) | 5+n | 5+n | n/a (no keypad) | 5+n |

## 28. Change a display setting

`SELECT`, `8`, `1` opens Settings > Display; `NAV_DOWN` to the row, `SELECT` opens it (a toggle changes at once), then
`NAV_DOWN` to a value and `SELECT` takes it. The rows' order (information-architecture.md) is chosen so every flow
through the page meets these budgets in both looks, on every display class, with or without the Theme row and the
look's appearance rows. `uiFlowTest` checks them in the original look, `uiFlowTestPanels` on every color class in
both looks. Panels has no Colors, Highlight color or Filled status bar row, so in panels only the Language and
Backlight flows run, and no flow reaches panels' own rows (Display profile, Day/Night, GPS clock).

| | K | Budget |
|---|---|---|
| Open the Language list | up to 12 | 12 |
| Pick the next language | up to 14 | 14 |
| Backlight time, the first after the default | up to 10 | 10 |
| Backlight dims only, the last | up to 13 | 13 |
| Colors light, the first after the default | up to 6 | 6 |
| Highlight color red, the first after Default | up to 7 | 7 |
| Filled status bar off | up to 6 | 6 |
| Colors night, the last | up to 8 | 8 |

## Confirmations whose text doesn't fit above their choices

A confirmation (factory reset, another firmware's codeplug, deleting a zone, unsaved changes, a zone offer, the crash
report's question) is counted in its task's flow and budget like any other screen. In panels, where a confirmation's
text doesn't fit above its choices (most often on the compact layout, under 220 pixels wide or 200 high), the text
first shows on pages of its own, and each page takes one `SELECT` before the choices, so a consequence is read
before the choice. The original look keeps its first frame there, the choices under the cut text, and its `SELECT`
shows the same pages first: one press more, then one per page. That is an exception to the budgets above: such a flow
takes its budget plus those presses. Where the text fits above the choices it shows there and the budget holds as it
is: the flows below in panels on the full-layout classes 310 x 240 and 220 x 310, and in the original look on the
classes the second table gives +0. The full layout pages a text that doesn't fit, as the compact one does. On 310 x
240 and 220 x 310, the longest zone offer a radio can send (two 16-character names, an 8-digit ID and both counts)
takes a page, one press, in English, Spanish, French and Italian, and fits in Chinese. A shorter English offer can
take a page on both as well, such as 17 channels for "County repeaters" from "Regional club" (measured by hand, not
in the suite). Near the full layout's smallest size an ordinary English zone offer takes a page too: measured by hand
in the simulator, not in the suite, it pages at 220 x 200 to 220 x 240 and at 200 high up to 300 wide, and fits at
220 x 250 and taller and at 320 x 200. Other confirmations were
measured only on the classes in the tables.

`uiFlowTestPanels` checks each flow below on each compact class, and in the original look on every color class where
its text is cut; `uiFlowTest` checks the original look on 128 x 64 with its key maps. Each run checks the first frame
and the pages before each of these presses, the choices after the last one (every choice shown and focused in its
turn as Down reaches it, the focus as drawn, in a run of its own), the press count is exact, and the outcome (a
write, a send, an import, a reset) happens. The pages in English, panels:

| Flow | Budget | 220 x 176 | 160 x 128 | 158 x 127 |
|---|---|---|---|---|
| Another firmware's codeplug: Start new, Use anyway or Cancel | 2, 3, 1 | +0 | +1 | +2 |
| The crash report's question: Send report or Not now | 1, 2 | +0 | +1 | +1 |
| A zone offer: Import | 1 | +1 | +2 | +2 |
| Factory reset: No, keep settings or Yes, reset | 1, 2 | +0 | +1 | +1 |
| Discard a channel's changes | 2 | +0 | +0 | +1 |
| Delete a zone (Local repeaters): No, keep it | 1 | +0 | +1 | +1 |

The original look, where its text is cut (other confirmations and classes fit, +0):

| Flow | Budget | 128 x 64 | 160 x 120 | 160 x 128, 158 x 127 |
|---|---|---|---|---|
| Another firmware's codeplug: Start new, Use anyway or Cancel | 2, 3, 1 | +2 | +2 | +0 |
| A zone offer: Import | 1 | +2 | +2 | +2 |
| Factory reset: No, keep settings or Yes, reset | 1, 2 | +2 | +0 | +0 |

A translation, or the status strip during a call, can add a page.

## 29. D-STAR: an echo test, a reflector, CQ

On a D-STAR channel ([ui.md](../spec/ui.md) 2.6). UR is the talk target; the gateway commands go out once.

1. Echo test: `CONTEXT` (the D-STAR page), `4`. Home says "Echo test next over"; PTT, talk, release, listen.
2. Link a reflector: `CONTEXT`, `5`, type the reflector and its module (`REF030C`), `SELECT`; PTT once. Unlink:
   `CONTEXT`, `6`, PTT once.
3. Call the last caller by callsign: `CONTEXT`, `3`; back to CQ: `BACK` on Home (or `CONTEXT`, `1`).

| | K | M | V | F | Budget |
|---|---|---|---|---|---|
| Echo test armed | 2 | 2 | 2 | 2+ (Last caller row in the menu) | 2 |
| Link REF030C armed | 3+n (n: the letters typed) | 3+n | 3+n | n/a (no keypad) | 3+n |
| Unlink armed | 2 | 2 | 2 | 2+ | 2 |
| Call the last caller | 2 | 2 | 2 | 2+ | 2 |
| Back to the channel's UR | 1 (`BACK` on Home) | 1 | 1 | 1 | 1 |

---

## Summary

| Task | K | Budget met? |
|---|---|---|
| Change channel | 1 | yes |
| Change zone | 5 | yes |
| TG one-shot / permanent | 3 / 3 | yes |
| Reply to last heard | 1-2 | yes |
| Private call by name | 4 | yes |
| Canned text reply | 4 | yes |
| Read new message | 1-3 | yes |
| Radio check last caller | 2 | yes |
| Power / squelch | 3 / 5 | yes |
| Privacy | 3 | yes |
| Scan start / stop | 3 / 1 | yes |
| Dual watch start (last B / pick B) / stop | 2 / 4 / 1 | yes |
| Dual watch, talk on B | 2 | yes |
| VFO 446.000 | 7 | yes |
| Lock | 1 | yes |
| GPS | 0-3 | yes |
| Hotspot start / stop | 4 / 2 | yes |
| Who is talking | 0 | yes |
| Emergency | 1 hold | yes |
| Copy to VFO / VFO mode | 2 | yes |
| Monitor / hear all | 1 / 2 | yes |
| Edit a channel (timeslot, saved) | 7+n | yes |
| New channel from current | 7+n | yes |
| Move a channel in a zone | 5 | yes |
| Copy here, saved unchanged | 6 | yes |
| D-STAR echo test / unlink armed | 2 | yes |
| Add a channel to a zone (typed number) | 8 | yes |
| Copy / delete a zone | 5+n / 7+n | yes |
| TS / CC | 3 / 4 | yes |
| Create a contact (typed ID / last caller / Contacts) | 11 / 3 / 5+n | yes |
| Display settings (Language / Backlight / Colors) | 12-14 / 10-13 / 6-8 | yes |

Every task except typed entries (IDs, frequencies, free text), deleting a zone (its confirmation, P7) and changing a display setting (28) completes in six presses or fewer, inside the NHTSA six-input guideline.

<!-- SPDX-License-Identifier: MIT -->

# The user interface

How `core/ui` implements the first-principles UX in `docs/ux` (`principles.md`, `information-architecture.md`,
`task-flows.md`, `wireframes/`, `usability-tests.md`). The UX documents say what the radio does; this page says how
the code is laid out, who owns the data behind each screen, and how the UI is tested without a radio.

| Contents | |
|---|---|
| 1, 2 | File layout, screens and the stack |
| 3 | Key meanings and key assignment |
| 4, 5, 6 | Data other packages own, build switches, debug link |
| 7, 8 | Host simulator and tests, decisions and open points |
| 9 | Themes: the framework and the panels theme |

## 1. Layout

| File | What |
|---|---|
| `gfx.c`, `fonts.c`, `fmt.c` | drawing in a viewport inside the display's safe-area insets, fonts, number / text formatting |
| `ui_screens.c` | drawing only: status strip, title, hint row, lists, Home, call screens, Quick tiles, banners, emergency |
| `ui_theme.h` | a look as a `const` descriptor (`ui_theme_t`): its palettes, its number, the appearance options it honors, whether it fits the display, and the drawing ops the shared entry points in `ui_screens.c` call; an op a theme leaves NULL is the reference theme's (`ui_theme_reference`, in `ui_screens.c`). Section 9 |
| `themes/panels/` | the panels theme (`CONFIG_UI_THEME_PANELS`, 9.6 to 9.13): its descriptor, palettes and ops table (`panels.c`), metrics and shared declarations (`panels_int.h`), strip (`panels_strip.c`), soft key bar (`panels_bar.c`), Home (`panels_home.c`), lists, grids and Quick (`panels_list.c`), its fit rule (`theme.mk`) and icon masks (`panels_icons.h`, from `tools/profile_icons.py`) |
| `ui_app.c` | behavior without the RTOS: the navigation stack (9 deep), global keys, Home and Quick keys, filters, the call log, events, banners |
| `ui_menus.c` | every list screen and the screen table `ui_scr[]`: Menu (`hub`), Actions, Compose, Contacts, Messages, the call log, Zones, Zone, the zone editor's (2.2), Channels, Channel, Scan & Roam, Location, Connections, Settings, Programming, a setting's pick list, Picker, Info, Confirm, Scan, Roaming |
| `ui_find.c` | type-to-find (T9 word starts, numbers, channel positions) |
| `ui_svc.h`, `ui_svc_stub.c` | the thin interface to data other packages own, with weak "not in this build" stubs (section 4) |
| `ui_svc_radio.c`, `ui_svc_data.c`, `ui_svc_storage.c` | the strong implementations on the radio core, the DMR data service and the settings store / codeplug editing |
| `ui.c` | the UI task: splash (the mark, beside the name on a panel too short to stack them (128x64), the name, the two CPS boot text lines from the codeplug, board and version; `ui_draw_splash` in ui_screens.c; held while `board_t.boot_busy` says a chip is still starting), 50 ms frame pacing, backlight, status copy for the debug link |

`ui_app.c` and `ui_menus.c` never call the RTOS. The firmware drives them from `ui.c`; the host simulator
(section 7) drives the same files.

Spacing on the displays under 200 px high (`UI_TALL_PX`): the status strip and, from 100 px high, each list row take
one pixel more than the text cell, so lines never touch (easy to read comes before one more row; principles.md 5).
The board's safe-area insets (`hal_display_t.inset_*`) are outside the drawing area (`gfx_width` / `gfx_height`),
for panel edges hidden by the case (for example 5 px left and right under a lens). They show the last `gfx_clear`
color. A 16-color board may keep only the safe area in RAM (`hal_display_t.fb_safe_area`): the drawing is the same
to the pixel, the board paints the insets when that color changes, and captures (`gfx_read_rgb565`,
`gfx_read_packed`, the debug link's screenshot) give the whole panel. At 160x120i5 a list shows 7 rows, at 160x128 7, at
240x320i10x5 11, at 128x64 5; the 160 px class shows 5 of them while a wide language is in use, whose lines are 16 px
high (2.5). The 240 px class keeps 6 px between rows and a separate title row;
`uiSim --layout` fails a class whose row pitch drops below these. A narrow portrait panel (120x160) keeps the 128 px
class's small font (24 characters a line) and takes the 160 px class's channel and talk target fonts. The 240 px class
also needs 200 rows (`UI_TALL_PX`): a wide but short panel (220x176) has large pixels and takes the 160 px class's
fonts and row pitch. A board whose panel is found at start-up sets `hal_display_t.width` / `height` in its display's
`init`, which runs before the UI lays out, so one image serves both sizes. Home's Activity region shows the last caller on two lines
(name, then "TG 91 11s ago") where it has the rows for them, else one line where the name gives way first; a single
line ("No calls heard yet") is centered in the region. While a hardware option is pending (`board_hwopt_pending`: one
the board asks for, or one waiting for a restart) the idle region says so first, in the warning color ("Set: Board
revision", or "Restart to apply"), with "Transmit waits for it" under it where there is a second line, and the hint
row (in panels' full layout, a note at the foot of Home's pane, 9.11) gives the place to set it
("Menu>Programming>Hardware") or "Turn the radio off and on". PTT then shows the same
reason (`TXDENY_HWOPT`). Text that doesn't fit is shortened (an alternate, the name
dropped, then an ellipsis), never drawn in a smaller font.

A page's title is the text of the row that opens it ("Call settings", "Crash log", "SFR status"), in sentence case like
every row, value, hint, toast and banner; acronyms and units as written ("Unsaved changes", "Send to"). A page no row
opens names itself the same way ("Menu", "Dual watch"). Names and counts in a title ("1 of 3", a zone's name) are shown
as stored. Words are whole, except the common abbreviations (VFO, SFR, DMR, GPS, APRS, TG, CTCSS, DCS; the radio's
TX, RX, PTT, ID). A title with text alternates gives way to the name after it: the talk target picker's
"Talkgroup / Contact" is "TG / Contact" where the channel's name wouldn't fit whole beside it.
A page title is centered on the screen at every display class, moved only as far as it must to clear what shares its
row (the state pill, the lock, the unread count).

The hint row is groups separated by two spaces (`"OK open  # more  Back"`). The group for the Back key (it starts with
"Back") is drawn against the right edge, under the key; the other groups run from the left, and those that don't fit
are left out whole from the right. A toast is one centered line instead. A banner or a two-line toast starts in a gap
between lines of the screen under it (a row all one color), never through a line of text.

Hints and toasts call the QUICK and CONTEXT keys `*` and `#`. A radio without those keys gives its own names
(`board.quick_label`, `board.context_label`: for example a front panel's own key names), and each `*` or `#` that stands alone is
drawn as that name ("OK Menu  P1 Quick"). When the key lock is another key's hold, `board.lock_label` names it in
"hold *" ("hold EXIT to unlock"). With `board.lock_on_back` (a radio whose menu key's hold is held OK) long Back
locks the keys from Home and unlocks them anywhere; elsewhere long Back still goes Home. With `board.no_key_lock` (a
mobile) nothing locks: no hold, no auto lock, and Settings > Security & keypad lock keeps its number but is dimmed, OK on it saying
"Not on this radio". A held QUICK is then a QUICK press
and a held CONTEXT off a DMR channel a CONTEXT press, so a hand mic with Down and Up on `*` and `#` reaches Quick and
Context from their holds; on a DMR channel the hold stays the talk target picker. A side key set to key lock still
locks, and a held QUICK unlocks it, as the lock toast says. The rule's reasoning: on a mobile the key lock is not likely to be used, so its hold may serve the Quick menu
where that keypad has no other way to it, and a mic whose `*` and `#` are also its Up and Down has stepping as their
primary function, so Quick and Context can only be their holds ([information-architecture.md](../ux/information-architecture.md),
Mobiles). On a radio with no digit keys
a hint group that starts with a digit ("0-9 find") is left out. Toasts keep their numbers.

Text is shortened with a middle ellipsis only as a last resort (P5 allows it for names on Home). Before that:

- A list row keeps its label whole and gives the value the room left: values carry text alternates (`font.h`) down to
  a short form or nothing (Hub's zone name, Find's kind, Zones' "Here, 16 channels" / "Here, 16 ch" / "Here", ages: "11s ago" / "11s").
  A row marked `UI_ITEM_PREVIEW` (a message) is cut at its end, at a word.
- Hints and toasts take the longest alternate that fits; a toast that still doesn't fit takes a second line above the
  hint row. Banners give the title and the text two lines each ("Call alert from" / "Jodi Ruiz"), and a message
  banner shows two lines of the message from the inbox.
- Home's talk target line (DMR target or FM frequency) drops to the small font as a whole, then takes the target's
  short form; a frequency is never shortened. An FM channel's line is its RX frequency and a repeater's offset
  ("147.060 MHz +600k", no arrow), which drops " MHz", then the offset. While PTT is held (transmitting or refused),
  and in the VFO, the line is the arrow and the TX frequency. A trunked P25 channel's line is the follower's state
  ([p25-trunking.md](p25-trunking.md) 7); idle on the control channel of a system that can't transmit (listen only,
  or blocked) it is `WORD_RX_ONLY` in the warning color, as an RX-only channel's is. Large-text Home picks the
  largest font each line fits in, and takes the short form before it would go below the medium font. The short form
  of a talkgroup is its number ("TG 91 World" becomes "TG 91"); of a private contact, its name ("Joe Smith 9991234"
  becomes "Joe Smith"). A contact's ID alone says nothing at a glance, so it is what goes. An ID without a contact is
  shown as the ID.
- While a VFO frequency is being typed in dual watch, its selected pane shows the digits and blanks for the remaining
  places in place of the old frequency, including on Large text Home. The other pane keeps its frequency. Back removes
  a digit; OK or # tunes the selected pane.
- Dual watch derives P25 and NXDN pane modes from their channel kinds. DMR AES and Tier III retain the record's DMR
  mode. An AES pane keeps its talk target, timeslot and color code; a call without caller details says "DMR call".
- The RX and TX screens put the number in the title ("TG 91") and the talkgroup's or contact's name on a line of its
  own; a talker alias takes two lines when it needs them. A private call's title says "Private" where a group call's
  says "TG": "Private 9991234" while transmitting (just "Private" where that doesn't fit), "Private to you" or
  "Private to Joe Smith" while receiving. The TX screen's target line follows the short form rule above, and its
  detail line ends in "Private" or "Group". The word is the cue, not a color: the privacy (encryption) marker is
  "Priv" in blue, and a private call is not encrypted.
- NXDN Home shows an ENC marker with the caller and destination when a scrambled call plays. It shows "Encrypted: not played" when
  the radio receives an encrypted call and holds its audio.
- YSF Home names the call and its caller: "DN: N1ABC", "VW: N1ABC", "DATA: N0RPT" (room data), at the right the distance and
  direction when its position and ours are known ("12.3 km NE", "12km" where short); no DG-ID. Idle, the last
  caller the same way, its age below (a one-line display has no distance). A call of
  another DG-ID shows "Other DG-ID: not played", one whose voice the radio doesn't play (VW without the full-rate vocoder) "Not DN voice: not played". The talk line
  shows the DG-ID PTT sends and what goes out ("TX DG 00 DN", "DN+GPS" with our position, "VW"), or "No callsign" in the warning color while PTT is refused for want of one;
  the chips show the power and the DG-ID heard ("RX DG 00"). The radio ID is not on Home ([ysf.md](ysf.md) 6.5).

`uiSim --ellipsis` (section 7) lists what is still shortened; `uiSim --layout` fails the build on a middle ellipsis
with ordinary content.

When entering a list screen, if the screen has not set a nonzero focus, select the first row that is neither
informational nor disabled. If every row is one or the other, select the first disabled row (a text row is never
focused). Returning with Back preserves the parent focus; manual navigation can still reach disabled rows to explain
why they are unavailable.

Core code never includes a board header and never tests a radio define. What differs by radio comes from the board
descriptor: the display geometry and insets (`hal_display_t`), and the key map (`board.keymap`), which turns keys
into logical actions (`hal_input.h`).

## 2. Screens and the stack

The stack holds up to 9 frames (`UI_STACK_MAX`); Home is frame 0. Each screen is a `ui_scr_def_t` (`ui_nav.h`): a name (the debug
link's `ui.screen`), flags, and callbacks for list rows, SELECT, CONTEXT, the talk target of the focused row, a title,
a body, raw keys, drawing and entry. List screens need only `count` and `item`; the generic list code does focus,
scrolling, numbered shortcuts (`SF_NUMBERED`: 1-9, then 0 for the 10th row; later rows have none), T9 filtering (`SF_FILTER`), and the long-press target.

A screen that decides takes a key only once it was drawn with nothing over it since it came on top (by a push, or by
the screen above it leaving): no banner, no volume bar and no notice on two lines, whose first line covers the
screen's last. That is a confirmation (`SF_CONFIRM`, and `SF_CONFIRM_ASK` where it asks), in every theme, and a pick
list whose OK writes at once (`SF_DRAWN_FIRST`: Add to zone). A key queued while the screen opened picks nothing the
user hasn't seen; the screen is drawn and the next key acts. BACK still leaves. Such a screen's OK and digits also
pick only a row its last frame with nothing over it drew (`ui_list_shown` from the frame's top), and only while
nothing covers the screen as the key acts: a Down queued past the rows on screen, or a digit for a row below them (3
for Reject under Import and Preview) while nothing covers the screen, focuses that row and shows it, and the next key
picks it. An OK or a digit that comes while a cover is on the screen is dropped, not kept for later: it picks
nothing, a digit leaves the focus where it was, and the user presses again once a frame without the cover has been
drawn. Up, Down and the knob still move the focus under a cover. A cover is
on the screen until that frame, also a volume bar whose time ran out while the frames were held (a screen capture).
Ordinary lists act on the row reached at once.

A confirmation's text is read whole before its choices take a key, in every theme. Where it fits above them
(`ui_list_body_fits`) it is drawn with them. Where it doesn't, a theme with `UI_THEME_OPT_BODY_FIRST` shows it on pages
of its own first (9.12); the original look keeps its first frame, the choices under the cut text, and OK or a digit
there shows the text on the same pages (`ui_draw_confirm_page`), then the choices: Factory reset on 128 x 64, whose
"This can't be undone" is cut there, and a zone offer on the narrow displays. Up and Down scroll a page no further
than the first line not yet drawn uncovered, so keys queued faster than the frames never skip a line; OK turns a page
only once it was drawn uncovered. The reading and the choices belong to what the confirmation decides on (its text and,
for a zone offer, its serial): a newer offer, also one that arrives under its own banner, is read again and its choices
drawn uncovered before Import or Reject acts on it.

A filtered list's rows are raw rows (`raw_count`, `raw_label`) that have a label and, with keys typed, match them.
With keys typed the list is the first `UI_FILTER_MAX` (128) matches. With none it is every row: the first 126 are kept
in an index, and in a longer list its last two slots are a cursor (its row and raw row) stepped over the raw rows, so a list of 1024 contacts
scrolls to its end (and Up from the top wraps to it) without RAM for a full index. A jump to the end steps over every
raw row once.

A record a row costs a flash read a row, about 0.2-0.3 ms each on a radio with polled SPI flash, so the long lists
(every contact, every channel) give two more callbacks. `raw_each` gives every row's label in one pass, a block of
records a read (`codeplug_contacts_each`, `codeplug_channel_names_each`); with no key typed only which rows exist
counts, and a list of channels then reads nothing (the in-use map is in RAM). `raw_used` says whether a row exists
without its label, for the cursor's steps. With 1024 channels a key took 0.34 s before, 0.11 s after; opening the list
0.29 s before, under 10 ms after. A list without them reads its rows one by one.

| Screen | Name | Reached by |
|---|---|---|
| Home | `home` | start, long BACK from anywhere |
| Quick settings | `quick` | QUICK (`*`), or long SELECT on a radio without a QUICK key |
| Menu | `hub` | SELECT on Home, titled Menu: entries numbered in the keypad's order, the same in every theme and with the same digit on every radio and build (a numbered list in the reference theme, a grid in panels, 3x3 where it fits, 9.12), 1 Contacts, 2 Messages, 3 Call log, 4 Zones, 5 Scan & Roam, 6 Location, 7 Connections, 8 Settings, 9 Programming. Hint "1-9 open  Back". Values beside the names, each with a shorter form or none where it doesn't fit: Messages the unread count ("2 new" / "2"), Zones the zone or VFO. Scan & Roam shows no value: the status strip shows a scan |
| Scan & Roam | `scan-menu` | Menu 5, titled Scan & Roam: 1 Scan (On / Off / Dual watch; OK starts or stops it and goes Home, saying what scans), 2 Roaming |
| Location | `location` | Menu 6: 1 GPS status (`gps`, or Info's page without `CONFIG_GPS_SKY`), 2 APRS, 3 Satellite (`CONFIG_SATELLITE_TLE`), 4 Location settings (the settings group). An entry a build lacks is left out; the others keep their digits |
| Connections | `connections` | Menu 7: 1 Hotspot, 2 USB network, 3 SFR (the group SFR status, SFR receive, SFR CW ID; without `CONFIG_SFR` the status page), 4 Data services (`CONFIG_DMR_ARS` or `CONFIG_DMR_IP_GATEWAY`), 5 PC and network (the settings group) |
| Find | `find` | a digit on Home |
| Actions | `actions` | CONTEXT (`#`) on a person, a talkgroup, the last caller, a message; long OK on a Call log row on a radio without CONTEXT |
| Call log | `recent` | Menu 3: the calls heard, the last call first. OK (or PTT) talks to the focused call, CONTEXT opens its actions. On a radio without CONTEXT long OK opens them, as in Zones (information-architecture.md 7.5); with CONTEXT long OK still talks |
| Zones | `zones` | Menu 4, and Menu > Programming > Zones: the VFO, then every zone with its channel count, then "Create new zone" with `CONFIG_ZONE_EDIT` (2.2). OK goes to the zone, CONTEXT opens its channels (`zone`; long OK on a radio without CONTEXT) |
| Zone | `zone` | CONTEXT in Zones: the zone's channels in order, OK goes to one. With `CONFIG_ZONE_EDIT` also the zone's editor (2.2): "Add channel" first, "Zone options" last, CONTEXT on a channel opens Channel actions |
| Channel actions | `zchannel` | CONTEXT (long OK without CONTEXT) on a channel in a zone's list (2.2) |
| Add channel | `zpick` | "Add channel" in a zone's list: the stored channels the zone doesn't hold, T9 filtered (2.2) |
| In zones | `chzones` | the channel editor's Zones row (2.1, `CONFIG_ZONE_EDIT`): every zone, "In" where it holds the channel. OK puts the channel in (at the end) or takes it out, at once, as the zone editor's changes (2.2) |
| Zone options | `zoneedit` | "Zone options" in a zone's list: Rename, Copy as new zone, Share zone to... (with `CONFIG_ZONE_SHARE`), Delete zone (2.2) |
| Delete zone | `zonedel` | Delete zone in Zone options: the confirmation, "No, keep it" first (P7) |
| Channels | `channels` | Menu > Programming, the first row (not field use): every codeplug channel as number and name, in number order, filtered by T9. The value (also in a zone's list): RX frequency and talkgroup, "438.250 TG3100", or FM; beside a long name "438.250 3100", then "TG3100" (the name is never cut for it). The first row is "New from current", New channel from current settings (2.1). OK opens the channel (`channel`), CONTEXT goes to it |
| Channel | `channel` | OK in Channels: the channel's settings, editable (2.1). The last rows go to it (in the zone in use if it holds the channel, else the first zone that does; in none, "Not in any zone"), share it (with `CONFIG_ZONE_SHARE`), save, and save as a new channel |
| Text entry | `text` | OK on a text row (a channel's name): keypad letters, 2.1 |
| Unsaved changes | `discard` | BACK in the channel editor with unsaved changes (2.1), or in the contact editor (2.4); titled "Save as FM?" or "Save as DMR?" before a save that would remove a channel's own mode (2.1) |
| New contact | `contactedit` | New contact in Contacts, Find's "Create contact 3100", or Save as contact in a station's or talkgroup's actions (`CONFIG_CONTACT_EDIT`): the contact editor (2.4) |
| List picker | `chpick` | OK on a channel's TX contact or RX group list row, titled as that row: "None", then every stored contact or list, T9 filtered |
| Talk target picker | `picker` | Titled Talkgroup / Contact. Long CONTEXT on a DMR channel (else "Talk target: DMR channels only"), TALK_TARGET (a side key set to it), Quick 8. Its last rows: "Type a number..." (Find) and "Select contact..." (Contacts, whose keys are the picker's) |
| Diagnostics | `diag` | Menu > Programming |
| Share | `zone_share` | without `CONFIG_ZONE_EDIT`: CONTEXT in a zone's channels (`zone`): Share zone to..., Share channel to... ([zone-share.md](zone-share.md) 7). With the zone editor these are rows of Zone options and Channel actions (2.2) |
| Share to | `zone_share_to` | a pick in Share, Channel actions, Zone options or the channel editor: the contacts, T9 filtered. Digits that make an ID add "Private ID 9991234" and "TG 9991234" after the contacts ("Not saved"), so a station that isn't a contact can be sent to. OK sends and returns to the zone's list (to the channel editor from there) |
| Zone offers | `zone_offer` | CONTEXT on the offer's banner, or Messages > Zone offers (the last row, with the offered zone's or channel's name where it fits) while one waits; titled as that row, for a zone or a channel: the offer's text, then Import, Preview, Reject ([zone-share.md](zone-share.md) 5.2) |
| Offer preview | `zone_offer_preview` | Preview in Zone offers: the offered channels, "Not in band" dimmed |
| Add to zone | `zone_offer_zone` | Import of a one-channel offer: the zone it goes in |
| Roaming | `roaming` | Menu > Scan & Roam 2: roaming on for this zone, roam now, lock to this site ([dmr-roaming.md](dmr-roaming.md) 6.2) |
| Frequency trim | `freq-trim` | Menu > Programming > Frequency trim (radio-features.md 6.1): the trim in ppm (-10.0..+10.0) in large type, a slider under it from -10 to +10 (filled from 0 to the value; the -10 / 0 / +10 scale where there's room), then what it moves a carrier by at 440 MHz and at 144 MHz, in Hz ("At 440 MHz" where it fits beside -4400 Hz, else "@ 440 MHz"), and "+ to increase frequency" ("+ to increase freq" where the full line doesn't fit) above the hint where there's room. Up / Right / Down / Left (or the knob, one step a detent) step 0.1 ppm, 0.5 ppm a repeat while held, and are saved at once. A board that applies the trim when it tunes retunes once the value has held still for 400 ms
(radio-features.md 6.1), so a counter or a hotspot shows each step without a reception dropped at every press. # flips the sign; on 0 it starts a negative entry (a radio without CONTEXT gets a minus by stepping below 0, and typed digits keep it). Digits type the size in tenths as a calculator does (4 5 = 4.5 ppm), keeping the sign; a digit past 10.0 is refused ("Up to 10.0 ppm"); BACK takes the last digit back and with none left drops the entry; OK sets it. OK with nothing typed leaves the page |
| DMR ID and name | `dmr-id` | Menu > Programming > DMR ID and name: the radio model above the rows DMR ID (`CONFIG_DMR`), Radio name, Boot 1 and Boot 2, from the codeplug. On DMR ID, digits type an ID as the channel editor's Own ID (2.1): the first digit replaces the shown one, a digit that would take it past `CODEPLUG_DMR_ID_MAX` (16776415) is refused, BACK takes the last digit back and with none typed leaves the ID as it was, OK writes it into the codeplug (with nothing typed, leaves it; 0 is refused: "IDs start at 1"). OK on a name row opens Text entry (2.1, `CONFIG_CHANNEL_EDIT`; without it "Typing: not in this build"); OK there writes the radio name (`codeplug_set_radio_name`) or the boot line (`codeplug_set_boot_text`) as a storage job (`ui_svc_name_set`), "Saved" |
| Signaling tone steps | `sig-chain` | Settings > Tones & alerts > Signaling tones > Start / End / Idle steps (titled as its row): the event's ten steps, a row each ("Step 1", value "1570 Hz  40 ms", or "-" when its length is 0), above them "Length: n / 900 ms" or "Standard sound" with no step. OK on a step opens its frequency (digits type it, Up / Down / the knob step it by 10, 0 to 3400), OK takes it and opens the length (0 to 900 ms in steps of 10), OK saves both; a value off the steps or out of the range is refused with what fits, BACK leaves the step as it was. A step that was off starts at 40 ms. A length of 0 ends the chain ([radio-features.md](radio-features.md) 4.3) |
| Data services | `data-services` | Menu > Connections 4 (`CONFIG_DMR_ARS` or `CONFIG_DMR_IP_GATEWAY`): the rows ARS server and IP gateway, each a DMR ID or Off, and above them "Saved in the codeplug" and the ARS state (Off, Registering, Registered, Refused, No answer). Digits type an ID as DMR ID and name's DMR ID; 0 is Off. OK sets it as a storage job, "Saved": the key goes into the codeplug's settings area when the area can be written, and the setting is saved as the radio's own ([codeplug-settings.md](codeplug-settings.md) 5.2). It isn't a codeplug write that asks about another firmware's codeplug. Only a key that is present and can't be updated refuses it: "Couldn't write the codeplug: not saved" |
| Settings | `settings` | Menu 8: 1 Display, 2 Tones & alerts, 3 Audio, 4 Call settings, 5 Receive & VFO, 6 Privacy, 7 Security & keypad lock, 8 Buttons, 9 Power, then Radio info (no digit; two Ups from the first row) and Find (0: opens Find, as the 0 key does). A list in the reference theme ("9 Power", "Radio info", "0 Find" at its end), a 3x2 grid of two pages in panels (9.12). Hint "1-9 open  0 find  Back" ("1-9 open  Back" where that doesn't fit). Settings > Display: the theme in use's appearance rows (9.5), Brightness, Backlight, Language and Theme, Large text, Hint row, Talkgroup name first. Settings > Power: Battery saver, Auto power off, Low battery warning (5-30 %, steps of 5), with the setting ids they had under Display, so stored values are unchanged; on a radio without a battery (`CAP_NO_BATTERY`) only Auto power off. Its tone stays in Tones & alerts > Alert tones (Battery tone) |
| Programming | `group` | Menu 9, a settings group of its own (`UI_GROUP_PROGRAMMING`): Channels, Zones (`CONFIG_ZONE_EDIT`), VFO, DMR ID and name, Diagnostics, Backlight tests (`CONFIG_BACKLIGHT_TEST`), Crash log (`CONFIG_CRASH_SCREEN`), Frequency trim (`CONFIG_REF_TRIM`), RX past bands (`CONFIG_RX_EXT`), Hardware (a radio with hardware options), Factory reset last. Back goes to Menu with Programming focused. Find knows Programming by name and opens its rows under Menu 9. Without `CONFIG_UI_SETTINGS` it is `programming`, the pages that aren't settings (section 5) |
| Settings group | `group` | Settings 1-9 and Radio info, the pages Alert tones and Signaling tones (Tones & alerts), and Location settings, SFR and PC and network (their Menu entries). An on/off row flips on OK and shows the new state. A list row whose values offered here are exactly two (counted at run time from the build and the board) switches to the other one on OK, in place, the same way: Display profile, Day/Night, Theme, FM broadcast step, USB address, SFR receive where it offers two. Language always opens its list. A row with more values opens its pick list; a number opens its value editor in the row: the value between a left and a right marker in the theme's accent color (the row framed in it in the reference theme; on a monochrome display the inverted bar and `<value>`), Up / Down / the knob or the digits change it, OK keeps it, BACK leaves it. Radio info is read only: Battery, DMR ID, Radio name, About (the version), GPS, Codeplug, each OK opening the page behind it where there is one. The hint says what OK does on the focused row: "OK change" (on/off, two values, a number), "OK choose" (a pick list), "OK save  Back cancel" (in the value editor), "OK open" (a row that opens a page), "OK save" (Save GPS position), and only "Back" on a Radio info value without a page |
| Pick list | `pick` | OK on a settings row with more than two values offered: every value the row offers (a programmable key's: those its slot offers), titled as the row, the value in use focused and checked (`GLYPH_CHECK`). OK stores the focused one and goes back to the row, BACK leaves it as it was |
| Language | `language` | Settings > Display > Language (its value is the language in use): every language the firmware has a catalog for, each in its own name ("English", "Español"), the one in use checked as in a pick list. OK switches at once and goes back; a language this image was built without is dimmed and OK says "Not in this build" (2.5) |
| About | `about` | Settings > Radio info > About: a text page (`ui_draw_text_page`) in the smallest font, word-wrapped and never shortened, Up / Down / the knob scroll a line. `SF_NO_STRIP`: no status strip while the radio is idle (the owner's request); RX or TX draws it again, so the TX / RX pill still shows (P2) |
| Message text | `message-read` | The Full message row, first in a message (`message`) whose text the screen shortens: the sender, the age and the whole text on a text page as About's (no dim labels: the sender wrote the colons). Whether the row is there is decided when the message opens, so the rows never shift under the cursor. PTT calls the sender |
| Hardware | `hwopt` | Menu > Programming > Hardware, only on a radio with hardware options (`hal/hal_hwopt.h`, such as a board revision) the board didn't detect (`HWOPT_ST_HIDDEN` rows are left out, and with none left the row is too): each option with the stored choice, "Not set" in the warning color while the board asks for it (`HWOPT_ST_ASK`). OK shows the next choice (marked `*` until stored), long OK stores it; the toast says "Stored: restart to apply" when a restart is still due (a board without a state hook: whenever the option applies from the next start-up). The simulator has no options, so the gallery has no picture of it |

The gallery (section 7) shows every screen at every display class.

### 2.1 Channel editor

The Channel screen edits a working copy of the channel. Nothing is written until the user saves.

Rows by kind. A row with two values flips on OK; a row with more opens the spinner, so the knob picks the value
instead of OK pressed once per step. The rows shown follow the copy's mode, so a mode change adds or removes rows at once.

| Kind | OK does | Rows |
|---|---|---|
| Toggle | the other value, at once | Mode (steps through the modes, below; in a listen band it shows what the radio receives, AM or FM, and OK keeps it there with the band's receive-only toast), RX only, Bandwidth (FM), Timeslot (DMR), VOX (FM), Direct mode (DMR), Talk permit beeps (DMR), Talker alias TS1 / TS2 (DMR), Scan, Battery saver |
| Spin | opens the spinner: the knob or Up / Down step through the values, shown as they change; digits type where the value is a number; OK keeps, BACK cancels (the quick-tile and Settings-number editor) | Power (the board's levels, then "Radio's"), Color code (0-15), TX time-out (0 = "Radio's", 15-495 s in steps of 15), RX CTCSS/DCS and TX CTCSS/DCS (None, the CTCSS (PL) tones, the DCS codes normal then inverted. Digits type a tone: CTCSS in Hz with the last digit the tenths, "885" 88.5, and a value under 60 Hz read as whole Hz, "67" 67.0; a leading 0 types a DCS code, "023" D023N, digits 8 and 9 refused. OK refuses a CTCSS tone outside 60.0-260.0 Hz and a DCS code not on the standard list; a step of the knob goes on from the typed tone. In a build without `CONFIG_SUBTONE`, such as a small-flash board's, the tone rows only show the stored tone and OK toasts "Tones: not in this build") |
| Direct entry | opens an editor that takes digits | RX and TX frequency (as VFO entry: MHz digits, then decimals, refused out of band as typed), Own ID (0 = "Radio's", up to 16776415, `CODEPLUG_DMR_ID_MAX`) |
| Text | opens Text entry | Name |
| Pick | opens the List picker | TX contact, RX group list |
| Read only | nothing | Number; Zones without `CONFIG_ZONE_EDIT` |
| Zones | opens In Zones (`chzones`) with `CONFIG_ZONE_EDIT` | Zones (a stored channel only) |
| Action | runs it | Tune to this ch, Share channel to... (with `CONFIG_ZONE_SHARE`: Share To for the stored channel; with unsaved changes "Save first: hold OK"), Save, Save as new channel |

- A changed row shows the temporary mark (`UI_ITEM_TEMP`, the dot Home uses).
- Long SELECT anywhere saves, as long SELECT makes a quick setting permanent. The Save row does the same.
- BACK with unsaved changes opens Unsaved Changes (`discard`): "No, keep editing" first (the default, P7), then "Yes,
  discard". Long BACK still goes Home (P3) and drops the copy without asking.
- Save checks the copy first and names the first problem in a toast: an empty name, RX out of every band, TX out of
  the transmit bands on a channel that isn't RX only, a DMR channel whose RX takes no DMR ("Receive only band: set
  FM"), a DMR channel without a TX contact unless it is RX only (the contact is whom PTT calls).
- DMR goes wherever FM goes: any band of the table, receive-only ones included, but never a listen band (the air band
  on a radio with AM receive, the broadcast receiver's range). `radio_listen_band()` (`core/radio/radio_bands.h`) is
  the rule, the same one the VFO's mode change follows. A typed RX in a receive-only band makes the copy RX only, and FM
  only in a listen band. A DMR channel in a receive-only band, or on a radio with no transmit band, saves RX only.
- Save writes with `codeplug_set_channel` as a storage job (`ui_svc_write_channel`), like Save to channel, so the UI
  never waits for a flash erase. A failed write raises `UI_EV_SAVE_FAILED`. The radio core re-reads the channel in
  use when `codeplug_serial()` changes, so any save drops its temporary changes, whichever channel was written.
  Whether the written channel is the one in use is decided when the job is posted, on the UI task.
- Save as new channel writes the copy to the lowest free number (`codeplug_free_channel`) and opens that channel.
  "No free channel" when all 1024 are used. The new channel is in no zone until its Zones row or a zone's Add channel puts it in one (2.2);
  Copy here makes a copy that goes in a zone as it is saved.
- New from current (the first row in Channels: New channel from current settings) fills a copy from what the radio uses now: the channel in use
  with its temporary changes, or the VFO. It opens as an unsaved channel at the lowest free number, named after the
  source with a number appended (or the frequency, from the VFO).
- OK on Mode steps FM, DMR, P25, NXDN, YSF, then the channel's own kind, and round to FM. A step is offered where it can
  run: DMR with `CONFIG_DMR`; P25, NXDN and YSF where the radio runs them (`UI_FEAT_P25`, `UI_FEAT_NXDN`, `UI_FEAT_YSF`, as the VFO's
  mode tile), and not in a copy made by Copy here, which takes its source's tag and has no block of its own; a kind
  of its own (a trunked channel, [channel-modes.md](channel-modes.md)) only on the channel opened as one, since its
  system can't be picked here. In a listen band only FM. The step back to the mode the channel was opened with
  restores it as it was, with its system and its NAC or RAN: a slip on the row is taken back by pressing on. A
  channel made P25 starts with NAC 293 both ways and squelch normal, one made NXDN with RAN 1 both ways at 9600 bit/s,
  one made YSF with DG-ID 0 both ways; each keeps its talk target and own ID, and Save writes it as a stored channel of the kind with that block. The
  row's changed mark counts the kind. Saving a stored channel of a kind as a plain one or one of another kind
  replaces its tag, so Save asks first on the `discard` screen, titled "Save as FM?" (or "Save as DMR?"; "Unsaved
  Changes" when it becomes another kind): the kind's name and "settings will be removed", "No, keep editing" first (the default; BACK is the same), then "Yes,
  save". Save as new channel takes nothing from the stored channel and isn't asked. Save as new channel and Copy here pass the source's number
  (`ui_svc_write_channel`'s `from`, `zone_op_t.from`), so the copy takes the source's tag (channel-modes.md 2.4).
- A P25 channel (a stored one, or New from current on a channel or VFO in P25) shows Mode as "P25" and only the rows
  P25 uses: Name, Number, Mode, NAC, RX, TX, Power, RX only, TX contact (the talk target), Own ID (the unit ID),
  Talkaround (On or Auto, the record's direct-mode bit), the TX time-out, Scan, Battery saver. Saving a plain channel in
  P25 writes a stored P25 channel from the radio's P25 settings ([p25-codeplug.md](p25-codeplug.md) 2.3).
- An NXDN channel the same way: Mode "NXDN", then RAN and Rate in place of NAC, no Talkaround. Own ID over 65519 is
  refused ("NXDN IDs go up to 65519").
- A YSF channel: Mode "YSF", then TX DG-ID, RX DG-ID (00 hears every one) and Voice (what PTT sends: DN or VW, OK changes it) in place of NAC; no TX contact,
  Own ID or Talkaround (YSF names the radio by callsign and radio ID). OK opens a row, digits type 0-99, Up and Down
  step through 0-99, and OK sets it.
- On YSF the quick settings are: 2 RX DG-ID (the squelch doesn't gate YSF), 3 Rooms (no tones), 5 Send GPS on a
  channel (Monitor opens FM's audio only; On / Off, the radio-wide setting of Menu > Location > Location settings, [ysf.md](ysf.md) 5.6; the VFO's 5 stays TX freq), 6 Voice
  (OK changes what PTT sends, DN or VW), 8 TX DG-ID (no width). A
  DG-ID tile: Up/Down step 0-99, digits type two, OK sets it, the other one stays (`ui_svc_ysf_set`). In the VFO they stay; on a
  stored channel they last until another channel is taken (`radio_ysf_settings_t.temp_chan`). # on Home opens Rooms (a YSF call has no
  caller's actions). Recent lists a YSF call the same way ("VW: N1ABC") with, when known, the last distance (`ui_recent_t.ysf`); a dual watch pane names the caller the same way, the distance on its third row where the second has no room; Hub > last caller, call back
  and # skip it, its actions toast "No actions here".
- Menu > Programming > DMR ID and name adds, with `CONFIG_YSF`, two rows. YSF callsign: OK opens text entry (up to 10 characters); OK
  there writes the YSF record ([ysf-codeplug.md](ysf-codeplug.md) 1), refusing anything but letters, digits, `-` and
  `/` with a toast; saved empty, the radio name's callsign is used again. YSF RID: read only, OK says it is made from
  the MCU's unique ID and can't be edited ([ysf.md](ysf.md) 6); a radio ID from the fallback ends in "?". About shows
  it too ("YSF RID: ").
- NAC shows the received NAC in hex, then the sent one where they differ ("F7E/293"); RAN the same in decimal. OK opens
  it. NAC: digits type hex digits (up to 3; a fourth starts over), Up and Down step the last one through 0-F (so A-F
  are reached), with none typed they step the whole NAC; BACK takes a digit back. RAN: a spinner 0-63 that also takes
  digits, as Color code. OK sets both ways, except F7E (every NAC) and RAN 0 (every RAN), which set the received one
  only; F7F (a repeater's) is refused ("F7F is for repeaters"). Rate: OK toggles 9600 and 4800 bit/s. A changed NAC, RAN
  or rate is saved with the channel (`ui_svc_write_channel_air`): the record, then the block over its tag's, the rest
  of the tag kept (`p25_conv_save`, `nxdn_conv_save`), or for a plain channel in that mode the block given with the
  talk target and talkaround from the radio's settings. Copy here shows no NAC, RAN or Rate row: the copy takes its
  source's tag, and they are changed on the copy afterwards.

Text entry supports both keypad conventions radios use: more presses of the same key (2: A B C 2 a b c) and `#` for
the input mode, with BACK to delete (and to leave once the field is empty). In ABC and abc, keys 2-9 cycle their
letters, the digit, then the letters in the other case; 1 cycles `. - / , ' & ( ) @ _ ! ? 1`, 0 a space, 0, `+ # *`.
The same key again within 1 s takes the next character; another key or the pause moves on. The title shows the mode
("Name ABC"). The text wraps over the lines above the hint, with the count of characters typed and the field's
limit ("12/16") at the bottom right on a line of its own. Once the text fills those lines, it scrolls so the cursor
stays on the last one. In 123 a digit types itself, and a held digit types itself in any mode (principles 3).
CONTEXT (`#`) cycles ABC → 123 → abc (ABC first). BACK deletes the last character and, on an empty field, leaves
without changing the name (the phone convention, the one exception to P4); QUICK (`*`) and Left delete too, and in
text entry QUICK doesn't open quick settings. A board whose keypad prints the space on `*` and `+` on 0 (the AnyTone
keypads, `board.text_star_space`) makes QUICK type a space (held, it still deletes) and 0 start at `+`: `+`, 0,
`# *`. OK keeps the name. Without a keypad (class F): Up / Down step the last character (down past the space deletes it), OK adds the next
one, long OK keeps. Names stop at `CODEPLUG_NAME_LEN` (16).

Typed rows (frequencies, the ID): BACK takes back the last digit, and with none typed closes the editor; OK keeps what
is typed, and with nothing typed leaves the row as it was. A new RX frequency moves TX with it, keeping a repeater's
offset. Where that offset would put TX outside every band, TX becomes the new RX (simplex). Own ID refuses a digit
that would take it past 16776415 (the IDs above it are the network's: gateways, all call), and takes at most 8
digits.

### 2.2 Zone editor

With `CONFIG_ZONE_EDIT` a zone's list (`zone`) edits the zone. Every change is written at once, as a storage job
(`ui_svc_zone_edit`), so there is nothing to save or discard and the UI never waits for a flash erase. Changes made
faster than the flash takes them (a digit pressed again in Channel actions) wait in a queue of 4 and are written in
order by one job; a fifth is refused. The job runs `zone_edit_apply` (`core/codeplug/zone_edit.h`), the same layer an
import uses. A failed change raises `UI_EV_SAVE_FAILED` with the reason ("Zone full", "No room for another zone",
"Already at the end", "That zone is gone", "That channel is gone", "Couldn't write the codeplug") and drops the changes
queued after it, since they were made on a list that didn't happen. A change is checked whole before anything is
written: a new zone with a missing or repeated channel is refused, and a Copy here whose zone can't be written deletes
the channel it wrote. The lists read the codeplug again when `codeplug_serial()` changes and the queue is empty, so
they show the change within a fraction of a second.

| Where | Row or key | Does |
|---|---|---|
| A zone's list | "Add channel" (first row) | opens Add channel (`zpick`): every stored channel the zone doesn't hold, number and name, T9 filtered. OK inserts it after the channel in use when this is the zone in use, else at the end |
| | a channel, OK | goes to it (as before) |
| | a channel, CONTEXT (long OK without CONTEXT) | opens Channel actions (`zchannel`) on it |
| | "Zone options" (last row) | opens Zone options (`zoneedit`) |
| Zones | "Create New Zone" (last row) | Text entry on the name; OK writes an empty zone with it (`ZONE_OP_NEW`, the lowest free slot, as Copy as new zone), "Added <name>", and Zones focuses it once written. An empty name makes none. Its list then starts with Add channel |
| Channel actions | 1 Move up, 2 Move down | swaps it with its neighbor. The menu stays open, so the digit again moves it on; the toast gives the position ("Position 4 of 16"), and "Already first" / "Already last" at the ends |
| | 3 Copy here | the channel editor (2.1) on an unsaved copy at the lowest free number, named with " 2" appended (a copy of the channel in use keeps its temporary changes). Save writes it and inserts it after its source in one job (`ZONE_OP_ADD_NEW`); BACK asks as for any unsaved channel. Refused first with "No free channel" or "Zone full" |
| | 4 Edit channel | the channel editor on the channel |
| | 5 Share channel to... | with `CONFIG_ZONE_SHARE`: Share To (`zone_share_to`) for this channel ([zone-share.md](zone-share.md) 7). Waits while a zone change is still being saved ("Saving the zone: try again"): the send reads the stored zone |
| | 6 Remove from zone (5 without zone sharing) | takes it out of this zone at once, "Removed from <zone>". The channel stays in Channels and any other zone |
| Zone options | 1 Rename | text entry on the zone's name (2.1); OK writes it, an empty name is refused |
| | 2 Copy as new zone | a new zone with the same channels, named with " 2" appended, then back to Zones |
| | 3 Share zone to... | with `CONFIG_ZONE_SHARE`: Share to (`zone_share_to`) for the whole zone (zone-share.md 7) |
| | 4 Delete zone (3 without zone sharing) | asks first (`zonedel`): "Delete <name>? Channels stay." with "No, keep it" focused (P7). Yes deletes it and returns to Zones |

- Channel actions and Edit channel replace their menu on the stack. The deepest path (Home, Menu,
  Programming, Zones, the zone, Channel actions, the channel editor, text entry) fits the nine frames.
- A zone holds at most `codeplug_zone_capacity()` channels (80, or 16 with the old layout) and a channel once; there
  are at most `CODEPLUG_ZONES_MAX` zones.
- With no zones stored the radio shows one zone, "All channels", that holds every channel. The first change stores it
  as a real zone 0, so the user keeps what they saw; it can't be deleted until then ("It holds every channel").
- A new zone takes the lowest free slot, so it can come ahead of zones already there, and deleting a zone moves the
  ones after it up. `zone_edit.c` logs each such shift (`zone_edit_shifts`, the last `ZONE_SHIFT_LOG` = 8 kept), and
  every holder of a zone index maps it with `zone_edit_map` once no zone write is under way (`zone_edit_busy`). Zone
  sharing's import adds its zones through the same layer and is followed the same way, editor or not
  (`CONFIG_ZONE_WRITE`). A reader more than 8 shifts behind keeps
  its indexes.
- The settings hold zone indexes too (the zone in use, the roaming zones). An add or delete that moves indexes is
  noted in the settings before the codeplug write, and the saved indexes are moved in the settings record that clears
  the note (`core/codeplug/zone_settle.c`). After a power cut anywhere in between, the next power on finishes the
  note from the zone list (`zone_edit_settle`), so the radio comes back on the same zone. The radio core's own saves
  leave the zone fields alone until it has followed.
- What follows a moved zone, and what happens when the zone itself was deleted:

  | Holder | Moved | Deleted |
  |---|---|---|
  | The zone in use (radio core, saved as the settings' zone) | follows; the radio stays on its channel | the zone that took its index (the last zone when it was the last), on the same channel if that zone holds it, else its first usable channel |
  | Dual watch's channels (radio core and `ui_dual.c`) | follow | the pane's channel is found by number in another zone; when no zone holds it the watch ends ("Dual watch off") |
  | The last B and A kept while the watch is off | found again by channel number | found again by channel number |
  | Roaming zone flags (settings `roam_zones`) | follow, saved again | the flag is cleared |
  | Open screens: Zones' focus, a zone's list, Zone options, Channel actions | follow | the zone's screens close, "That zone was deleted" |

- Saved references by channel number (dual watch's B setting, scan lists) need no change.
- A zone scan ends when the zone in use's channel list changes under it (its skipped channels are kept by position); a
  rename doesn't end it.
- Removing the channel in use from the zone in use moves the radio to the next usable channel in the zone. A move in
  the zone in use keeps the radio on its channel at its new position.
- The debug link's `zone.edits` counts the zone edits written since start-up and `zone.edit_last` is the last result
  (`zone_edit_result_t`, 0 = OK).

### 2.3 GPS screen

With `CONFIG_GPS_SKY`, Menu > Location > GPS status (`gps`, `ui_gps.c`) has four pages, three on a panel at least `UI_TALL_PX` tall
(Status takes in Grid there). Up and Down (the knob) turn them and wrap; the digits go to one. It opens on Status. Every draw reads `ui_svc_position` and the satellites one at a time
(`ui_svc_gps_sat`), so the screen keeps one byte, its page.

| Page | Shows |
|---|---|
| Status | the fix in large type (3D Fix, 2D Fix, or Fix when no GSA gave the mode, in the RX color; Searching, No signal in the warning color), then as many rows as fit: satellites used and seen, latitude and longitude (6 decimals, `sb_coord`), altitude, speed with a compass point, HDOP with good / fair / poor, UTC (with a fix only: it is the fix's time). On a tall panel, with a fix, also the locator right of the fix and each coordinate in degrees, minutes, seconds under it, dim |
| Sky | a polar plot, north up: the horizon and 45 degree rings, each satellite with a known position as a dot, filled when the fix uses it, hollow when not, gray when it has no signal. Labeled (G12, C23) where the plot is 80 px or wider: right of the dot, else left, and left out where it would touch another dot or label. A legend names each system heard with used / seen: full names where they fit, else GPS, GLO, GAL, BDS, QZS. Beside the plot, or under it in two columns on a tall panel |
| Signal | satellites in the fix of those seen, then one bar per satellite with a signal (SNR above 0), its height the SNR (50 dB-Hz full), filled when used. The satellite numbers under the bars: one row where two digits fit a bar, else two rows taking turns |
| Grid | the Maidenhead locator (6 characters) large, then the position in degrees, minutes, seconds and in decimal degrees (6 decimals). "No fix yet" without a fix. Not on a tall panel |

Colors name the system (GPS blue, GLONASS red, Galileo yellow, BeiDou green, QZSS purple; darker on the light theme;
all the text color in the night theme),
and the legend says them in words (P5). A monochrome panel draws everything in ink. Without a GPS, or with it off, the
screen says so and points to Location settings. Without `CONFIG_GPS_SKY` the same Location row opens a page of text
(fix, satellites, position, altitude).

### 2.4 Contact editor

With `CONFIG_CONTACT_EDIT` (DMR and the channel editor), New Contact (`contactedit`) makes a contact on the radio. It
opens from:

- Contacts: New contact, the first row (before the contacts, so 1024 of them never push it out of reach, and a typed
  filter, which keeps the first 128 matches, keeps it when it matches). The editor starts empty, on a talkgroup. With the editor Contacts is never empty; a filter that matches nothing says "No contact
  matches".
- Find: "Create contact 3100", the last row for a typed number no contact has as its ID. Up to 6 digits start it as a
  talkgroup, 7 and more (a DMR ID) as a person.
- Actions: Save as contact (item 7 for a person, item 4 for a talkgroup), for a target that isn't a contact. Its ID,
  type and name come with it.

The name starts as the target's name, else "TG 3100" for a talkgroup or the ID for a person.

| Row | OK does |
|---|---|
| Name | opens Text entry (2.1) |
| ID | opens an editor that takes digits, as the channel editor's Own ID: the first digit starts a new ID, a digit past 16777214 is refused, BACK takes back a digit and with none typed closes it, OK keeps (nothing typed: unchanged) |
| Type | Talkgroup / Private, flips |
| Timeslot | Channel's / TS 1 / TS 2: the contact's timeslot override |
| Save | saves |

- Long SELECT anywhere saves. BACK opens Unsaved Changes ("Discard this new contact?"), "No, keep editing" first.
- Save checks first and names the first problem in a toast: an empty name, a private ID past 16776415
  (`CODEPLUG_DMR_ID_MAX`), a contact with the same ID and type ("Already a contact: Q1AAA Joe"), no free contact
  ("No room for more contacts", 1024).
- Save writes the lowest free contact with `codeplug_set_contact` as a storage job (`ui_svc_write_contact`). A failed
  write raises `UI_EV_SAVE_FAILED`. The radio core's name cache follows `codeplug_serial()`.
- After a save the editor closes. From actions they show again, "In contacts" and under the new name; from Contacts
  the list shows again and lists the contact once the job has written it; from Find the radio goes Home, since Find's
  rows are the number's.
- Editing or deleting a stored contact is not built yet (#74). A CPS write afterwards replaces contacts made on the
  radio.

### 2.5 Languages

The UI's text is English in the source, marked for translation with a key (`core/ui/i18n.h`): `TR(KEY, "...")`
returns the text in the language in use, `TRN(KEY, "...")` is a `tr_id_t` for a static table's entry that is
translated where it is shown (screen titles, hints and empty texts are translated in `list_draw`), and `TRX(KEY, "...")`
one for table text no catalog translates. With a language built a `tr_id_t` is the key's number and a lookup reads
the language's table at it; a key without a translation shows its English, from the English table. Without any
language built it is the English itself. Anything that isn't marked (names, numbers, the standard abbreviations) is
shown as it is. The tables are built by `tools/i18n.py` from the marks and `core/ui/lang/<code>.po`, an entry per key
([translating.md](../dev/translating.md)).

| Rule | |
|---|---|
| Which languages | Every catalog is listed in Settings > Display > Language. Each has a build switch, `CONFIG_LANG_<CODE>` (section 5); one built without is dimmed |
| Switching | At once, no restart; nothing caches translated text. Stored in `settings_t.lang` ([settings-store.md](settings-store.md) 3); a stored language the image lacks reads as English |
| Default | Until the user picks one (the setting empty, also after a factory reset), the build's default: the language whose `CONFIG_LANG_DEFAULT_<CODE>` is on, else English. Picking English stores `en`, so it stays English in any build. The web flasher sets the switch from its Radio language choice |
| Characters | One byte a character: ASCII, the glyph bytes of `font.h`, and Latin-1 0xA0..0xFF. The fonts carry the Latin-1 glyphs only in a build with a language (`CONFIG_LANG_ANY`); the 5x8 font has none. Without them a Latin-1 byte is drawn as its letter without the accent ("Espanol"), so names stay readable |
| CJK languages | A language whose script the fonts have no glyph for (Chinese, `CONFIG_LANG_ZH`) writes its catalog in UTF-8 instead, marked by an `X-Glyphs: utf8` header. The text layer decodes a character at a time (`gfx_utf8_next`), draws it from the CJK face (`core/ui/cjk_font_data.c`, one 16x16 glyph per character the catalogs use, built by `tools/cjkfont.py`), and advances 16 px; Latin and digits in the same line keep their font's cell. The 16 px cell is the height of the 8x16 font: in a larger font it sits at the bottom of the cell, on the Latin baseline. A line must therefore be 16 px high, and while a wide language is in use the text layer's layouts move up to a font that tall: the 240 px class moves its text pages from 6x12 to 8x16, and the 160 px class (160x120, 160x128) moves lists, labels, the status strip, the hints and the text pages too, which costs Home its zone line and a 160x120 panel 2 of its 7 list rows (`ui_layout_init`). English and Spanish keep the tighter layout in the same image. A line still drawn in a font shorter than 16 px clips the glyph's top rows (`gfx_text`), so a 128x64 layout, which cannot afford 16 px lines at all, leaves `CONFIG_LANG_ZH` off (`BOARD_UNSUPPORTED`). A character with no glyph is a box. Text is cut at the end, whole characters only (`gfx_text_fit`), and a line may wrap after any CJK character (`wrap_line`): neither ever splits a character |
| Lengths | A translation may be longer than its English. Text goes into fixed buffers through `str_copy` or `sb_str`, which cut it; a row too long for the screen is shortened as any row is (`gfx_text_fit`, text alternates) |
| Not translated | Search words of the settings (Find matches the English words and the shown name), debug link names and values, protocol text sent off the radio (APRS, the debug link). The canned text messages are the exception: sent in the language in use |

A panel whose words stay shorter than 16 px needs its own CJK face and a layout to go with it. The face is a
hand-tuned bitmap at that line height: an outline font scaled to 12x12 loses the strokes of all but the simplest
characters (`tools/cjkfont.py`). It needs an advance width and row pitch of its own in `ui_layout_init`, and every
screen that draws words needs checking at the new pitch. The generated 16x16 face is cropped there and cannot be
reused, so a board with such a panel keeps `CONFIG_LANG_ZH` unsupported until a face with a suitable license exists.

## 3. Key meanings

The same on every screen (information-architecture.md, key maps 7.1 to 7.5):

| Action | Press | Long press |
|---|---|---|
| BACK | up one level, or clear one thing on Home (entry, banner, scan, reply, digital monitor, temporary change) | Home |
| SELECT | open / choose | the alternative (save, permanent, Quick on radios without a QUICK key) |
| QUICK | Quick settings (closes them again) | lock / unlock the keys |
| CONTEXT | the focused item's actions; a banner's target while one is up | the talk target picker on a DMR channel |
| TALK_TARGET | the talk target picker | |
| digits | Find on Home, numbered rows in lists, T9 letters in filters; nothing while PTT keys the radio; on FM the input task gives them, \* and # to the radio core as DTMF and the UI never sees them (`radio-features.md` 3.7) | speed dial (a toast for now); nothing while PTT keys the radio |
| PTT | talk to the focused person or talkgroup once (one-shot), else the channel's target | |

Radios without some keys fall back as the key maps say (few-key map F in the tests). Up / Down on Home change the
channel (Settings > Buttons > Up/Down on Home: or the zone, or on a DMR channel the talk target, stepping through the
channel's contact and its listen list; the arrow keys only: the channel knob, ENC_STEP, always steps the channel or the
VFO frequency, #25), USER_1 / USER_4 the zone, USER_3 the power, long USER_3 speaks the status (a
toast until voice prompts exist).

A channel switch read as a position (`hal_input_t.position`, `drivers/input/chswitch`) isn't a step: the input task
selects that position in the zone (`radio_req_zone_pos`), at power-on too, so the channel is always the one the knob
points at, and again after a zone change (a new zone starts on its first channel). It asks again until the radio is
on it, so a turn during a transmission, in hotspot mode or before the codeplug is loaded takes effect afterward; a
position past the end of the zone changes nothing. Once on it, the knob is left alone until it moves or the zone
changes, so a scan stands. A host's zone and channel request ([tcp-services.md](tcp-services.md) 8) holds too: the
radio stays on the host's choice, in that zone, until the knob moves. Its position is `input.switch_pos` in the debug
link view
(-1: no switch, or not settled). A radio's hardware page says which kind of knob it has.

VFO_TOGGLE goes between the channel and the VFO, "VFO" and "Back to channels" (in dual watch, on the selected side).
It is the VFO / MR key's short press, and any side key can send it with the VFO/Channel function (3.1). The VFO / MR
key's long press, COPY_VFO, copies the channel to the VFO (`dmr-voice.md` 2.2). A board with a dedicated VFO/MR key
gives its long press to COPY_VFO, and `keyassignTest` checks every board's key map for it. That key is a key map entry
with fixed meanings (not one of the `board.side_keys`), so Settings > Buttons doesn't change it.

EMERGENCY is hold-to-activate (principles P2): a key whose long action is EMERGENCY needs `INPUT_HOLD_MS` (1.5 s)
whatever the long press time (`input_long_threshold`, core/input). Which key carries it is the board's key map
(`board.keymap`): for example a side key's long action in builds with `CONFIG_DMR_EMERGENCY` (else long USER_3 as above), or a dedicated SOS key; the short press stays USER_3. A hold toggles:
"EMERGENCY sent: hold again to cancel", "Emergency canceled" (`ui_svc_emergency_active` reads the radio core's state,
so a cancel from elsewhere counts). A board whose key map has no EMERGENCY entry has no emergency key (for example a board whose third side key isn't located yet).

PTT while the keys are locked works unless Settings > Security & keypad lock > PTT when locked is off: the UI then tells the input
layer (`ui_svc_ptt_block`, `input_set_ptt_block`), which keeps PTT DOWN from the radio core (UP always passes), and the
UI gives an error beep and "PTT is off while locked: hold * to unlock".
The same setting blocks Tone burst DOWN; UP always passes so locking cannot prevent an existing burst from ending.

The state pill follows `radio_view_t.state`. RX also shows while the monitor holds an FM squelch open (MON stays beside
the mode). DMR's monitor key is digital monitor and leaves it IDLE.

On DMR the pill shows TX whenever the stack is on the air, with or without PTT. Data burst lists (ARS, SMS, a
position, a call alert or its ACK, the IP gateway, a roaming probe) set `RS_TX` with `RDMR_TX_DATA` (`dmr_follow`).
Home keeps its own screen for them, and the activity line says SENDING instead of TALKING (in dual watch, "SENDING on
A"). The pill shows RX while data or CSBK bursts arrive on our slot and color code, until the call fade time
(`DMR_CALL_FADE_MS`) after the last one, even with no call running (`dmr_call.c` `data_receiving`). The green LED
stays for a call being played.

The status strip's GPS icon, left of the signal bars: a satellite dish, rim up and to the right, as tall as the bars.
Hollow while Location settings > GPS is off; solid while it is on without a fix (silent included); with a fix (one
under a minute old, position.md) its feed arm and two waves join it. The shape, not a color, tells them apart. None
on a radio without a GPS (`board_has_gps`: a module detected after start-up gets it then). The dish is drawn by hand
at 6, 8, 11 and 13 pixels, the tallest no taller than the bars, so it keeps the strip's top margin, and always takes
the waves' width, so the strip doesn't move when a fix comes. On is what the position service was last told
(`position_gps_enabled`), so a change from the debug link counts as one from the menu. The UI checks once a second
(`ui_state_t.gps`, debug link view key `ui.gps`). On a radio without a GPS, Location settings > GPS reads Off whatever is stored: the
stored value stays, as the module is detected after start-up and its driver follows the setting once heard.

Small displays (under 200 px tall) merge a screen's title into the status strip: the state pill shows only when not
idle, the bars, the GPS icon and the battery (icon and percent) give way, so the title is centered across the whole row; the lock
and the unread count stay. Home shows the battery, and the low battery banner warns on any screen. On a radio without
a battery, `CAP_NO_BATTERY`, the battery is drawn nowhere, and Settings > Power > Battery saver and Low battery
warning are left out of their lists. The Battery tool is not present; tools retain their assigned numbers. Only the name part of the title is
shortened with a middle ellipsis (the prefix stays whole: "Quick COUNTY DMR", not "Quick ..tions").

### 3.1 Key assignment

Switch: `CONFIG_KEY_ASSIGN`. The board lists the keys a user may reassign (`board.side_keys`, `side_key_count` of them,
up to 9) and their names (`board.side_key_names`, as printed on the radio; without it the rows say "Key 1", "Key 2",
...). The list holds every key with a function of its own: side keys first, numbered SK1, SK2, ... from the top, then
any others. Keys the menus need (OK, Back, the arrows, digits, QUICK, CONTEXT, PTT, volume) are not on it. A key's
position in the list is its role. Each role has a press and a long press, and each takes one function:

| Function (`keyfn_t`) | Action sent | Press | Long press |
|---|---|:-:|:-:|
| Default (0) | what the board's key map gives | yes | yes |
| Nothing (1) | none | yes | yes |
| Monitor (2) | MONITOR as raw edges; the radio core picks by mode (#19): FM, the squelch open while held; DMR, a short press toggles digital monitor (the hear all latch) on its release | yes | no (but the key's hold slot works with it: on DMR channels a hold runs the hold function and doesn't toggle; on FM holding is the squelch break and the UI drops it) |
| Talk target (3) | TALK_TARGET | yes | yes |
| Power level (4) | POWER: the next level | yes | yes |
| Next zone (5), Prev zone (6) | ZONE_UP, ZONE_DOWN | yes | yes |
| Scan (7) | SCAN: on / off | yes | yes |
| Emergency (8) | EMERGENCY, hold to activate (1.5 s) | no: P2 | yes |
| (9) | retired (was Hear all / Digital monitor): reads as Default. The Monitor function toggles digital monitor on DMR (#19) | no | no |
| (10) | retired (was Monitor on/off): reads as Default. The Monitor function does both jobs (#19) | no | no |
| Key lock (11) | LOCK: lock, and unlock while locked (as long QUICK) | yes | yes |
| Call back (12) | CALL_BACK: talk for now to the last call heard, its talkgroup or, for a private call, its caller (`dmr-voice.md` 2) | yes | yes |
| Home zone (13) | HOME_ZONE: the codeplug's first zone (the CPS's zone order picks it; no setting, the settings record has no byte to spare). Leaves the VFO; "Home zone: <name>" | yes | yes |
| Copy to VFO (14) | COPY_VFO: copy the channel in effect to the VFO and open it (`dmr-voice.md` 2.2). In the VFO: "Already in VFO". A channel the VFO can't hold gets a "VFO: ..." toast and nothing changes. Offered in builds with a VFO (`CONFIG_VFO`) | yes | yes |
| VFO/Channel (17) | VFO_TOGGLE: between the channel and the VFO, as a VFO / MR key does ("VFO", "Back to channels"; in dual watch, the selected side). Offered in builds with a VFO | yes | yes |
| Tone burst (18) | TONE_BURST raw edges: FM repeater access, at least 1 s; offered with `CONFIG_FM_TX_TONES` | yes | no |
| TG name / number (19) | TALK_LABEL: Home's talk line puts the talkgroup's name first, or back to its number first; the same as Settings > Display > Talkgroup name first, and saved; in every theme (a radio that starts in the panels theme starts with the name first, 9.5; one that starts in the reference theme starts with the number first). Toast "Talkgroup name first" / "Talkgroup number first". Offered in builds with DMR | yes | yes |
| Scan skip (20) | SCAN_SKIP: what the scan action's "Skip channel for now" does, without the menu: the nuisance delete of the channel that stopped the scan, until the scan stops. Toast "Skipped until the scan stops", "Nothing to skip yet" when the radio has no channel to skip, "Not scanning" (and nothing else) when no scan is running. Allowed on a home key like Scan: it is a plain press or long press function | yes | yes |
| Monitor toggle (21) | MONITOR_TOGGLE: what quick tile 5 does, on one key: on an FM channel it latches the squelch open (status line MON) or closes it again; on a DMR channel it turns digital monitor on or off (toast "Digital monitor on" / "Digital monitor off"). It is not the Monitor key: that one still opens the squelch only while held, and the retired values 9 and 10 stay retired. Allowed on a home key like Scan: it is a plain press or long press function, and works in the VFO too | yes | yes |
| Talkaround/Rev (22) | SPLIT: on a duplex channel, repeat, talkaround, reverse (FM only) and round again, for now ([radio-features.md](radio-features.md) 6.3). Toast DIR, RVS, RPT, the status strip's word (DIR or RVS). "Not used here" on a simplex channel and in the VFO; nothing while transmitting. Never saved: when it is the only temporary change Home's hint is the normal one and Hold OK says "Nothing to save". Allowed on a home key | yes | yes |
| Rooms (23) | YSF_ROOMS: opens the Rooms page ([ysf.md](ysf.md)) on a YSF channel; on any other, a notice says where the page works | yes | yes |
| Quick (24) | QUICK: opens Quick settings from Home. Offered on Home keys | yes | no |

POWER, ZONE_UP, ZONE_DOWN, SCAN, SCAN_SKIP, MONITOR_TOGGLE, SPLIT, CALL_BACK, HOME_ZONE, COPY_VFO, VFO_TOGGLE and TALK_LABEL do the same on a press and a long
press and work on any screen. LOCK also gets through while the keys are locked, to unlock them. TALK_TARGET opens the picker on
a long press too. A monitor key given a press of its own loses its hold: its long press is nothing until set. A Monitor press with a hold
function: the input engine sends DOWN, the LONG (value 1) at the threshold and UP (value 1 when the LONG ran); the
radio core then doesn't toggle digital monitor (RREQ_MONITOR 2), and the UI drops the LONG on FM.

Tone burst uses both edges of the press key and suppresses its long-press function. A tap sends 1 s; a longer hold
sends until release. Timing, PTT interaction and refusals are in [radio-features.md](radio-features.md#33-roger-beep-and-1750-hz-burst-config_fm_tx_tones).

Storage: the open-firmware codeplug's ten quick-key slots (EEPROM 0x7524, 2 bytes LE each,
`open-firmware-cps.md` 7.2). Slot 0 is the marker 0x4B02 ("K", layout 2); slot 1 + k is role k, its press in the low
byte and its long press in the high byte, for 9 roles. Layout 1 (marker 0x4B01: slot 1 + 2k role k's press, slot 2 + 2k
its long press, 3 roles) is still read; the first change rewrites it as layout 2 with its roles kept. Without either
marker the slots are another firmware's and every key is the board's; the first change clears them and writes the
marker. A value that isn't a `keyfn_t`, or isn't allowed in its
slot (monitor on a long press, emergency on a press), reads as Default. The values are append-only (gotchas 9.11).

**Home keys.** A board may also list navigation keys that can have their own assignment on Home, such as
a soft key: `board.home_keys`, `home_key_names`, `home_key_count`, up to `KEYASSIGN_HOME_KEYS` (4). Their roles follow the
side keys (`side_key_count + i`), in the same slots and Settings > Buttons rows. A home key with a function in either slot
sends `ACT_HOME_KEY_1 + i` on a press and a long press (`keyassign_build_home`, repeat kept). The UI turns that back
first thing (`ui_svc_home_key`, `keyassign_home_event`): on Home (the bottom of the stack, no frequency being typed)
the slot's function, or the key map's own action for Default, nothing for Nothing, and a long press's repeats send
nothing once it has a function. In menus and during frequency entry, it uses the key map's own action.
Monitor and Tone burst need raw edges, and Emergency the 1.5 s hold the input engine gives only a key whose long action
is Emergency (a home key's long action is its home key action, so its hold would fire at the ordinary long press). None
of the three can go on a home key (`keyassign_home_allowed`): Settings skips them and a slot holding one reads as
Default. Quick is offered only in the press slot of a Home key.
Settings shows Default as the board action on Home, such as Prev zone, Next zone, or Back.
With dual watch on, Home's arrows stay the zone keys and move the selected channel to another zone when the key map
has an A/B key (`ACT_AB`), which switches A and B; without one they pick A or B. A home key left at Default does the
same as its arrow.

Both places edit the same slots, so there is one copy:

- Settings > Buttons (rows SK1, SK1 hold, SK2, ...: a pair per role, named by `side_key_names`): the change applies at once
  (`keyassign_build`, then `input_set_keymap`, which the input task takes when no key is held) and a storage job
  writes the slots. A failed write shows "Couldn't save the keys: for now only". Rows past `side_key_count + home_key_count` are left
  out of the list.
- The codeplug (a CPS or TFTP write): `ui_svc_keys_poll` reads the slots again when `codeplug_serial()` changes and
  rebuilds the key map. qdmr has no editor for them; a CPS that writes back an old image brings back its keys.

## 4. Data other packages own

The UI asks through `ui_svc.h`. Each call has a weak definition in `ui_svc_stub.c` that behaves as "not in this
build" (screens dim what isn't there and say why on SELECT); the owning package's strong definition replaces it at
link time. `ui_svc_features()` ORs the bits each package reports.

| Calls | Owner | State in this branch |
|---|---|---|
| `ui_svc_talk_to` temporary / default | dmr-voice (radio core) | `ui_svc_radio.c`: `radio_req_dmr_target`, `radio_req_dmr_target_clear` |
| `ui_svc_talk_to` permanent (`ui_svc_save_talk_target`), `ui_svc_save_channel`, `ui_svc_setting_get/set`, `ui_svc_feat_storage` | storage-cps | `ui_svc_storage.c`: the channel is rewritten with `codeplug_set_channel` (power, bandwidth, tones; a temporary squelch goes to the default squelch preference); settings are read from where they are kept: the radio core's settings (`radio_get_settings`, saved by the radio core), `settings_t` (brightness, default squelch, hotspot allowed), the data service's answers (`dmr_data_get_settings`); the reply window, mic gain, the reference trim (`ref_trim_ppb`), mic AGC and mic noise reduction (`accent` bits 6-7), auto lock, long press and repeat times, the GPS options, theme, Up/Down on Home, talkgroup name first (`updown_home` bit 7), low battery level, auto power off and the `ui_flags` bits (large text, hint row, message tone, talker alias, PTT when locked, hear all by default, vibrate as an off bit) have `settings_t` fields (appended, settings-store.md); the talk permit and scan stop tones are the radio core's (`radio_settings_t.talk_permit`, `scan_beep`), the emergency tone the emergency service's (`rx_tone`); the call end, TOT warning, battery and TX denied tones are the radio core's (`radio_settings_t.tones_off`), each with a key of the codeplug's settings area that holds over it (`radio_tone_rows`, [codeplug-settings.md](codeplug-settings.md) 3); a set follows the keyed-setting rule (5.2) as a storage job, like the data service's IDs; the privacy key type and key (Settings > Privacy) are key slot 1 of the key store (`privacy_type[0]`, `privacy_key[0]`, `privacy_active`), and a change while privacy is on goes to the radio core at once (`radio_req_dmr_privacy`); only the ones without a field stay in RAM (voice prompts). Both saves run as a storage job on the housekeeping task (`storage_job_post`), not on the UI task: the change takes effect for now at once, the temporary mark goes when the write lands, and a failed write raises `UI_EV_SAVE_FAILED` ("Couldn't save: still for now only"). Save to channel also writes the temporary mode, color code and timeslot |
| `ui_svc_factory_reset` | storage-cps | `ui_svc_storage.c`, as a storage job: `settings_t` back to its defaults and saved, then `storage_native_erase` (the native area, only when it carries the native magic or is already blank; never the open-firmware codeplug, calibration or a foreign region), then a restart (`board.system->reboot`), or a radio core reload where the board can't restart |
| `ui_svc_focus_target` (one-shot PTT to the focused row), `ui_svc_dmr_timeslot`, `ui_svc_dmr_color_code`, `ui_svc_mode`, `ui_svc_hear_all` | dmr-voice / radio core | `ui_svc_radio.c` on the new requests `radio_req_dmr_focus`, `radio_req_dmr_timeslot`, `radio_req_dmr_color_code`, `radio_req_mode`, `radio_req_dmr_hear_all` (radio-features.md, dmr-voice.md). Timeslot, color code and mode are temporary changes (temp bits 0x20, 0x40, 0x80) that BACK on Home undoes and Save to channel keeps; the hear-all latch ends with the channel, a mode change or BACK on Home (not with the call) |
| `ui_svc_privacy`, `ui_svc_monitor`, `ui_svc_vox` | radio core | `ui_svc_radio.c`: `radio_req_dmr_privacy` on the active privacy slot (else the first set one), `radio_req_monitor` as a latch, the `vox` setting (all / off) with `radio_view_t.vox_on` for the tile |
| `ui_svc_emergency`, `ui_svc_feat_ext` | dmr-ext | weak seams: the EMERGENCY key action calls `ui_svc_emergency`, and dmr-ext reports `UI_FEAT_EMERGENCY` through its own strong `ui_svc_feat_ext`; without it the key says "Emergency isn't in this build" |
| `ui_svc_scan`, `ui_svc_scan_skip`, `ui_svc_feat_radio`; scanning state from `radio_view_t.scan` | radio-features | `ui_svc_radio.c`: `radio_req_scan` (toggle, stop, nuisance) |
| `ui_svc_roam` (`UI_FEAT_ROAMING`); roaming state from `radio_view_t.roam` (the Home chip, `ROAM` in the strip, Menu > Scan & Roam > Roaming, the "Moved to" toast) | radio core (CONFIG_DMR_ROAMING) | `ui_svc_radio.c`: `radio_req_roam` |
| `hostlink_network_mode`, `board.netif->up`: the strip's USB word (`ui_state_t.usb_net`, polled in `ui_app_tick` so a change without a key press redraws): `IP` while USB is a network adapter, and right after it an up and a down arrow standing close (as U+21C5, a phone's data link mark) once the computer has brought the adapter up (the debug link's `usb.net_up`, [usb-network.md](usb-network.md) 1); after SCAN / ROAM / MON, which win while they last; not on screens that merge their title into the strip | host link and the board's netif (CONFIG_USB_NETWORK, CONFIG_HOSTLINK) | direct calls; Connections > USB network uses the first too |
| `ui_svc_beep` | radio-features | `ui_svc_radio.c`: `radio_req_beep(BEEP_KEY)` on every press and long press |
| `ui_svc_apply` (key tones, tone volume, TX timeout, backlight time, battery saver, talk permit tone, mic gain, reference trim, mic AGC, mic noise reduction) | radio-features | `ui_svc_radio.c`: `radio_set_settings`, at start-up and on each change; the reference trim goes to `radio_set_ref_trim` (radio-features.md 6.1); mic gain goes to `radio_set_mic_gain` (2 dB a step, 5 = the board's levels: the board's FM and DMR mic gain where it has `hal_radio_t.mic_gain`, else DMR scales the samples before the vocoder, with a peak limiter; radio-features.md 3.6); mic AGC and mic noise reduction to `ambeVoiceSetEncodeOptions` (tone frames always, plus each option that is on; `dmr-voice.md` 6), and with AGC on the mic gain is step 5 |
| `ui_svc_beep` kinds (key, error, message, battery low) | radio-features | `ui_svc_radio.c`: a table from `UI_BEEP_*` to `BEEP_*` (`BEEP_MESSAGE` is the new-message tone) |
| `UI_FEAT_VOLUME`, `UI_SET_VOLUME` | radio-features | `ui_svc_radio.c`: the feature bit when `radio_volume_soft()` (no knob, a board volume hook); `ui_svc_storage.c`: the step in `settings_t.volume`, and `radio_req_volume` so it is in force at once. The UI side is the volume screen (`SCR_VOLUME`, opened by `ACT_VOLUME`) and Settings > Tones & alerts > Volume, both only with the feature (`radio-features.md` 4.2) |
| `UI_SET_DMR_ID` | storage-cps | `ui_svc_storage.c`: the codeplug's own DMR ID (`codeplug_dmr_id`); a set (1..`CODEPLUG_DMR_ID_MAX`) posts a storage job that calls `codeplug_set_dmr_id`, and the radio core takes the new ID when `codeplug_serial()` changes. A CPS read shows it |
| `ui_svc_vibrate` patterns (message, call, emergency), `UI_FEAT_VIBRATE` | radio-features | `ui_svc_radio.c` (CONFIG_VIBRATE): a table from `UI_VIBE_*` to `VIBE_*` for `radio_req_vibrate`; the feature bit when the board has `hal_power_t.vibrate` (`radio-features.md` 4.1). Weak no-op otherwise |
| `ui_svc_ptt_block`, `ui_svc_emergency_active` | input / dmr-ext | `ui_svc_radio.c`: `input_set_ptt_block`; `ui_svc_emergency.c`: `dmr_emergency_state` |
| backlight dim / off | radio-features | `ui.c`: `radio_backlight_pct` (dims on a low battery too); full again on a key, a banner or the emergency screen (`ui_app_take_wake`) and while `radio_view_wakes` (radio-features.md 5.3). A board with a keypad light (`hal_display_t.set_key_light`) has it on only while the backlight is at the set brightness (`batt_key_light`) |
| `ui_svc_msg_*`, `ui_svc_radio_check`, `ui_svc_call_alert`, `ui_svc_poll`, `ui_svc_feat_data` | dmr-data | `ui_svc_data.c` on `dmr_data_api.h`; `ui_svc_msg_delete` is `sms_inbox_delete` |
| `ui_svc_position` | the position service (`ui_svc_position.c`, `position_gps`): the board GPS's last fix and satellite count, false while it is off or silent for a minute | stub (no `CONFIG_GPS`): "No GPS, or it is off"; the GPS settings are dimmed with "No GPS on this radio" on boards without `CAP_GPS` or whose module wasn't heard at start-up |
| USB mode (Menu > Connections > USB network) | hostlink | `hostlink_network_mode`, `hostlink_request_usb_network` (with `CONFIG_USB_NETWORK` and `CONFIG_HOSTLINK`) |
| talker alias, private call start | dmr-voice | read from `radio_view_t.dmr`; `UI_EV_PRIVATE_CALL` is not raised by anyone yet |

A request to save channel changes reports the reason when it cannot start: the VFO keeps its settings
automatically, hotspot mode must end first, a stored channel must be selected, or another storage job must finish.
The Home and Quick save keys and Actions > Save to channel use the same messages.

Auto power off is the UI's: `ui_app_power_off_due()` turns true after Settings > Power > Auto power off without use
(keys, RX, TX, scan and hotspot count as use), with a banner and beep one minute before; the housekeeping loop
(core/app) then powers off as for the knob, except that if the power is still on 2 s after releasing the latch it
latches again, cancels the radio core's power off (`radio_req_power_off_cancel`) and raises `UI_EV_POWER_OFF_FAILED`
("Couldn't switch off / Turn the knob off"). The low battery warning is the UI's too: a banner (and the low beep
while the radio core's level is still OK) at Settings > Power > Low battery warning, repeated every 5 minutes, reset
3 % above it.

Inbound events go through `ui_notify()` (a ring of 4, safe from any task) or, for packages the UI polls, through
`ui_svc_poll()` once per UI pass. They become banners for 8 s: message received, delivered / not delivered, call
alert, alert answered, radio check answered (with the round trip) or not, private call, emergency, hotspot started.
A zone share offer's banner has no timer (`ui_banner_t.hold`): it stays over every screen until CONTEXT opens it, BACK
(on any screen, before anything else) hides it, the offer screen opens from Messages, or the offer ends ([zone-share.md](zone-share.md) 5.2).

## 5. Build switches

| Switch | Default | Off |
|---|---|---|
| `CONFIG_UI_SETTINGS` | y | the Settings menu is left out (about 15 KB, `docs/feature-matrix.md`); settings keep their stored values and are set with qdmr; Menu 9 (Programming) lists the pages that aren't settings (Channels, Zones, VFO, Diagnostics), so they stay reachable, Menu's Settings entry only says "Set them with qdmr", and Find finds no settings |
| `CONFIG_DIAG` | y | no diagnostics page (Programming's Diagnostics row says so) |
| `CONFIG_FONT_XL` | n | the 16x32 font for 240 px and wider displays |
| `CONFIG_FONT_AA` | n | the bitmap fonts (Spleen) on color panels; on, the sizes from 6x12 up are anti-aliased (JetBrains Mono Bold, coverage 0..3 a pixel, blended with what is under them; `gfx.c`). Mono radios leave it off. On a 4 bpp panel (every color board) the edge grays share the 16 palette entries with the screen's own colors; a screen that already uses many colors loses some of them, and some font sizes or colors can then be slightly harder to read |
| `CONFIG_FONT_BIG` | n | on (needs `FONT_AA`), the 240 px class draws lists, labels, the status strip and hints in a 9x18 font instead of 8x16, and its small print in 8x16 instead of 6x12 |
| `CONFIG_ZONE_EDIT` | = `CHANNEL_EDIT` | a zone's list only goes to its channels: no Add channel, Channel actions or Zone options (2.2). Needs `CONFIG_CHANNEL_EDIT` |
| `CONFIG_CONTACT_EDIT` | = `CHANNEL_EDIT` and `DMR` | no contact editor (2.4): Contacts has no New contact row, Find has no Create contact row and Save as contact stays dimmed. Needs `CONFIG_CHANNEL_EDIT` and `CONFIG_DMR` |
| `CONFIG_GPS_SKY` | = GPS and APRS | Menu > Location > GPS status is a page of text instead of the GPS screen (2.3) and the satellite sentences aren't read (about 5.2 KB, 176 B of RAM) |
| `CONFIG_LANG_ES` | y | Spanish is listed dimmed in Settings > Display > Language (2.5); without any language the lookup and the fonts' Latin-1 glyphs are left out |
| `CONFIG_UI_COLOR` | y (n on a board with a monochrome panel) | Settings > Display has no Colors, Highlight color or Filled status bar row and the screen keeps the dark theme's colors (about 1 KB). For radios whose only screen is monochrome. On a board whose panels theme (and anti-aliased fonts) follow it, off removes those too ([feature-matrix.md](../feature-matrix.md)) |
| `CONFIG_UI_THEME_PANELS` | n (a board whose panel fits it sets its own, 9.6) | the reference theme only, and none of the panels theme's code or the shared code only it reads. On, the panels theme (section 9); Settings > Display > Theme offers it where it fits the display, and a new radio starts in the build's default theme (`CONFIG_UI_THEME_DEFAULT`). Needs `CONFIG_UI_COLOR` |

Screens for features that are off (`CONFIG_DMR`, `CONFIG_HOTSPOT`, `CONFIG_VFO`, `CONFIG_SCAN`, data features) are
left out or dimmed with the feature. Some radios' default images have only a few KB free (`docs/feature-matrix.md`); the UI was about 50 KB when last measured (`gfx` + fonts about 11 KB, screens and behavior the rest). The frame buffer (40 KB by default) bounds the display: 240x320 at
16 bpp renders only in the simulator, which overrides `GFX_FB_BYTES` and `GFX_MAX_ROWS`. Every color board builds the 16-color frame buffer instead
(`GFX_INDEXED`, bpp 4): 37.5 KB at 240x320, 9.6 KB at 160x120 and 10 KB at 160x128, against 150, 37.5 and 40 KB at
16 bpp. A mono board sizes the buffer to its panel (128x64 at 1 bpp is 1 KB). Drawing still takes RGB565 colors, and
`gfx.c` keeps a 16-entry palette of the ones on the screen. An entry gets a new color
only once nothing drawn since the last clear uses it; anti-aliased edges never take the last 4 free entries and
otherwise get the nearest color already there. The debug link's screen captures read it as RGB565; `/api/screen.bmp` sends the indexes with the palette.

With `CONFIG_NET_WEBCTL` the web control page keeps a copy of the screen (`docs/spec/tcp-services.md` 5.1).
`gfx_flush` marks each row it sends the panel, and `webctl.c` sends the marked rows and unmarks them. The UI task
calls `gfx_frame_begin` before it draws and `gfx_flush` ends the frame, so the host link task, which runs above the UI,
reads rows only between frames (`gfx_frame_idle`).

Without `CONFIG_FONT_AA` a screen uses at most 9 colors (the gallery, all 93 screens), so 4 bpp renders it exactly as
16 bpp does. With `CONFIG_FONT_AA` the edge grays add up to 20 colors on the busiest screen (Messages); on 14 of the
93 screens some edge grays and colors are replaced by the nearest palette entry, and some font sizes or colors can be
slightly harder to read. For that reason the 160 px boards' original look keeps the bitmap fonts; where such a board
builds the panels theme, `FONT_AA` comes with it for that theme's text only (`FONT_AA_THEME_ONLY`, 9.14).

## 6. Debug link

The link section (`docs/spec/debuglink.md`) carries the UI's state for HIL tests: `ui.screen`, `ui.depth`,
`ui.focus`, `ui.count`, `ui.locked`, `ui.banner`, `ui.toast`, `ui.query`, `ui.draws`. Tests check these rather than
pixels, so they hold on any display.

## 7. Host simulator and tests

`tests/host/sim/` runs the real `core/ui` files against a simulated board (any display geometry, any of the key
maps K full keypad, M navigation keys, V a mobile's front panel with a hand-mic keypad, F few keys, P that front
panel alone), radio core, the usability-test codeplug (3 zones,
40 channels, 30 contacts) and the services of section 4.

```
make -C tests/host run-ui                                      # gfxTest, uiThemeTest, uiFlowTest, the layout check
make -C tests/host ui-gallery                                  # docs/ux/screens/<class>/<screen>.png, sheets/<class>.png
make -C tests/host ui-sheets GEOM=128x64                       # contact sheet only, tests/host/out/sheets/
tests/host/uiSim --geom 160x120i5 --script "ok 4 down ok expect:zone=1" --out zone.png --scale 3
```

The gallery draws a color page (Home with its filled status bar, the Channels list) once more in each highlight color
`UI_GALLERY_COLORS` names, as `<screen>__<color>.png` right after the page, on color displays only; screens that only
differ in color (`home_plain`) are left out at 128x64. The list is set in
`.github/workflows/ui-gallery.yml` (`docs/dev/ci.md`), and `make ui-gallery` reads it from there. Home (filled and plain
status bar), RX, TX, the Channels list and Settings > Display are also drawn in the light, high-contrast and night
themes, as `<screen>__light.png`, `<screen>__high_contrast.png` and `<screen>__night.png` (color displays).


Geometries: `160x120i5` (160x120 visible, 5 px inset left and right), `160x128` (both 160 px classes render through the 4 bpp frame buffer, as the boards do),
`240x320i10x5` (16 colors, insets 10 px left and right, 5 px top and bottom), `128x64` (mono), `240x320`, `320x240` (landscape, 16 colors),
`220x176` (16 colors, the 160 px class's fonts), the panels classes `160x128-panels`, `160x128iL2T1-panels` (158 x 127
to draw on), `220x176iR10-panels` (210 x 176) and `320x240iR10-panels` (310 x 240), drawn in the panels theme as
`240x320i10x5` is (section 9), and `320x240iR10` (310 x 240 in the panels theme, outside the gallery:
`uiPrototypeTest.py`; `320x240iR10-panels` is the same panel in the gallery), or any
`WxH`, `WxHiN` (inset N all round), `WxHiNxM` (N left and right, M top and bottom), `WxHm` (mono). The 240 px classes
draw the anti-aliased fonts (`CONFIG_FONT_AA`), and `240x320i10x5` and `320x240` the larger text too
(`CONFIG_FONT_BIG`); the others the bitmap ones. Script tokens:

| Token | Meaning |
|---|---|
| `up down left right ok back quick ctx 0..9 tt mon user1..user4 emerg enc+ enc-` | a short press (counted) |
| `long:<key>` | a long press (counted) |
| `row:<label>` | Down (each counted) until the focused row's label is `<label>` (`_` = space); fails when the list has none |
| `ptt`, `ptt:<ms>`, `pttdown`, `pttup` | PTT (counted) |
| `mondown`, `monup` | the monitor key held, then released (FM: the squelch held open) |
| `color:<name>`, `strip:on\|off` | Settings > Display > Highlight color (`red orange yellow teal light_blue purple pink default`) and Filled status bar, set directly |
| `daynight:day\|night` | Settings > Display > Day/Night, set directly: the palette of a theme with Day and Night palettes (the panels theme); other themes ignore it |
| `wait:<ms>` | time passes |
| `rx:<src>,<dst>,g\|p[,name]`, `rxend`, `call:<src>,<dst>,g\|p` | a DMR call heard |
| `msg:<src>,<text>`, `alert:<src>`, `emergency:<src>`, `privcall:<src>`, `hotspot:on\|off`, `battery:<pct>` | events |
| `shot:<name>` | save the screen |
| `offfailed` | the auto power off didn't cut the power (`UI_EV_POWER_OFF_FAILED`) |
| `worst` | worst-case codeplug content from here on (`sim_worst`: 16-character names, 8-digit talkgroups, 7-digit IDs, channels 985-1024, 80-channel zones) |
| `power:<n>` | the radio's power level index |
| `expect:<key>=<value>` | check: `screen focus depth count zone pos vfo freq mode tx txid txpriv talk locked query banner toast power sq ts cc temporary writes checks sent text scanning privacy hearall monitor hotspot beeps radio_tot radio_backlight beep pttblock poweroff wake usbnet set<id> bar ink` (`wake` 1 when a banner or the emergency screen asked for the backlight since the last check, `beep` the last beep kind, `set<id>` a setting's stored value; `bar=Left\|Right\|middle` the panels full layout's soft key bar as drawn, each part empty where it has none, its groups two spaces apart written `__`; `ink=<text>@<rrggbb>` the color a text is drawn in, compared as RGB565 on a 16-bit display and through the palette on a 16-color one; `_` = space, `*` = anything) |

`uiThemeTest`, `uiThemeTestPanels` and `uiThemeTestPanelsOriginal` test the theme framework and the panels theme (9.15).
The layout check (`uiSim --layout`) draws each class in the theme the class is set to (`sim_geom_t.panels`):
`240x320i10x5` and the `-panels` classes in the panels theme, the others in the reference theme. The panels theme at
310 x 240 is also checked with `expect:layout=0` in `uiPrototypeTest.py`.

`uiFlowTest` runs every task flow of `task-flows.md` with the press budgets of `usability-tests.md` on four display
and key map pairs (K at 160x120i5, M at 128x64, V at 128x64, K at 240x320) plus the few-key fallbacks and the
front panel alone (P at 128x64: no digits, the panel's key names in the hints).
A crawler then visits every reachable screen and checks the rules that hold everywhere: BACK leaves every screen, long
BACK reaches Home, long QUICK locks on Home and nowhere else, long CONTEXT opens the talk target picker on a DMR channel, the status strip is drawn (except About while idle),
PTT shows TX, and every field-use screen is at most 3 presses deep. The crawler runs with K, M, F and P. The About check scrolls the page to its end at
every display class and fails if any text was shortened.

`uiSim --ellipsis [GEOM]` lists every text shortened with a middle ellipsis on the gallery screens and the settings
pages (lists scrolled through): `gfx_text_fit` reports each one through `gfx_fit_trace` in host builds
(`GFX_FIT_TRACE`). Use it after changing wording or layout.

`uiSim --layout [GEOM]` (run by `run-ui`, so CI) is the layout check: the gallery screens, the settings pages and the
worst-case screens at every geometry, with ordinary and worst-case content. `gfx_draw_trace` (host builds) reports
every text, fill and clear with its rectangle; the check fails on a text outside the safe area or cut by its clip box,
overlapping texts, words with no space between them, a box over part of a text, an overlay cutting a line in half, an
invisible text (its cells one color after it is drawn), and a middle ellipsis with ordinary content
(`docs/ux/wireframes/README.md`). On color displays it runs in every theme, as the gallery's pages do (its night pass
also sets Day/Night, so panels draws its Night palette), and fails a class whose night pass draws the default
palette's frame. `RFOUNDRY_LAYOUT_SHOTS=DIR` saves every screen checked.

HIL: `tests/hil/test_ui.py` (`tests/hil/README.md`) replays the main sequences on the radio over the debug link.

## 8. Decisions and open points

- Task flow 12 budgets 3 presses into the VFO, but flow 2 opens Zones on the current zone (so a zone two away is
  2 presses); the VFO row is first, so entering it takes 4 (OK 4 Up OK). The test uses 4; the owner decides.
- Power on radios with many levels: the Quick tile cycles three presets (low, the board's default, highest); the full
  list is in Settings.
- Long BACK on Home no longer opens diagnostics (P3: one meaning per key); they are in Menu > Programming. The firmware boots
  into Home.
- The long-press and key-repeat times are stored in `settings_t` and handed to the input layer (`input_set_timing`,
  clamped to 200..3000 ms and 40..1000 ms); auto lock locks the keys after its time without a key press (counted on
  Home and in menus alike; injected keys count). A key map with neither QUICK nor BACK (side keys only) is never
  locked by auto lock, since no key there unlocks it; a side key set to key lock still locks and unlocks.
- Mic AGC and mic noise reduction are the vocoder's (DMR only). Each is dimmed ("Not on this radio") when the board's
  vocoder lacks the option (`hal_vocoder_t.options`), and in a build without DMR. While Mic AGC is on, Mic gain shows
  "AGC", is dimmed, OK says "Mic AGC sets the level"
  and the gain is step 5, the board's levels (FM too on a radio whose board sets the gain).
- Mic gain acts on FM and DMR where the board sets it in its audio path (`hal_radio_t.mic_gain`), else on DMR only,
  in software before the vocoder with a peak limiter (radio-features.md 3.6). The
  GPS options are stored but act on nothing (no GPS owner); they are dimmed on boards without `CAP_GPS`.
- Freq trim (Advanced, the last row: Up from the top) is shown only on a radio whose board has `hal_radio_t.ref_trim`
  (`UI_FEAT_REF_TRIM`). The row shows the trim in ppm and opens the Freq Trim page (`freq-trim`, section 2).
- Voice prompts are dimmed ("Voice prompts aren't built yet: no recorded speech").
- Colors (the reference theme's palette row, `UI_SET_THEME`) switches the color palette (dark, light, high contrast,
  night). Night is four shades of pure red on black
  (red 255, 176, 112, 56; green and blue 0), for eyes adapted to the dark: the meanings other themes give hues take
  brightness and their word instead (P5). Text, TX, warnings, the focus and the filled strip are the brightest red,
  with black text on them; RX, privacy and secondary text the next; separators and dimmed rows the third; the darkest
  is only a background (the IDLE pill, whose word is the brightest red, and the hint row). Night ignores Highlight
  color, whose row is dimmed ("Night theme: red only"), and draws the GPS systems in the text color, as a monochrome
  panel does. The boot splash is drawn before the settings are read and keeps its colors in every theme. Highlight
  color (Default, Red, Orange, Yellow, Teal, Light blue, Purple, Pink) and Filled status bar
  (Settings > Display, `settings_t.accent`) are for color displays
  too. On a 1 bpp display the three rows are dimmed ("Colors are for color screens"); a build without
  `CONFIG_UI_COLOR` (section 5) has no such rows. A color other than
  Default is the list and tile focus (with black text) and Home's channel number (on the light theme the number stays
  the text color: the light shades don't read on white). The filled bar (on by default) is reverse video: the status
  strip's background in the color (light gray with Default, white in the high-contrast theme, red in night), its text and icons
  black, the IDLE pill inverse on it; RX, TX and NO TX keep their own pill colors and words (P5). On it the pill is the strip's full height (a one-cell
  pill left a line of the strip's color under it) against the bezel, its corners rounded by two pixels. Left of the
  pill's middle the strip is the screen's background, so no strip color shows beside its left end. On the right a
  one-pixel black edge follows the curve: the pill colors are close in lightness to the strip colors, so hue alone
  would not separate them. Warnings on the strip (SCAN, MON, ROAM, unread messages, the lock, a low battery) keep
  a color: a dark shade picked per strip color, dark amber where it reads and dark blue on red, orange and pink, at
  least 5:1 on its strip after RGB565 rounding. The shades are light so black
  text reads on them (at least 7.5:1 after RGB565 rounding); the red is lighter and pinker than TX's red, and there is
  no green, which would hide the RX pill. Gallery: `home_dmr*`, `home_plain`, `channels*` (section 7).
- The panels theme (`CONFIG_UI_THEME_PANELS`) and the theme choice in Settings > Display are in section 9.
- The VFO has a mode of its own (`dmr-voice.md` 2.1). The Mode tile (tile 4 in the VFO only) switches it FM / DMR ("VFO: DMR", no "for now": it is kept), and in a build with only one VFO kind the tile is dimmed ("VFO: one mode in this build"). On a channel tile 4 is "To VFO" (`dmr-voice.md` 2.2): it copies what is in effect on the channel to the VFO and opens it on Home ("Copied to VFO"); a channel the VFO can't hold is refused with a toast. A channel has no temporary mode change any more. In DMR the quick menu is the DMR one: Timeslot, Color code and TG / Contact change the VFO's own settings, with no dot on Home. The talk target picker lists the VFO's current target first ("Current"); both OK and hold OK keep the target for the VFO.
- The privacy key types are named by key size with the key's range, "8-bit (1-255)" and "16-bit (0-65535)"; where the
  range doesn't fit beside the row's label it drops out ("16-bit"), so the label stays whole. The key is typed in
  decimal. Number rows take typed digits; a value outside the range or between steps is refused with the
  range. Only key slot 1 is reachable from the menu.
- Switching USB to network has no confirmation (P7: reversible); the info page says what stops and how to get back.
- A failed message isn't kept for a retry: the banner says "Not delivered: send it again".
- Compose offers canned texts only ("OK", "On my way", "Call me", "Can't talk now"), sent in the language in use (2.5); free text is dimmed.
- Deleting a message has no undo. An open DMR message keeps its local inbox ID through new arrivals; display, Reply,
  Call and Delete resolve that ID. An entry evicted from the RAM inbox has no action target; Delete treats it as
  already gone and returns to Messages.
- Save to channel and the permanent talk target write the codeplug as a storage job on the housekeeping task, so the
  UI no longer stalls for the flash write. A permanent target must be a stored contact: a typed ID is set for now at
  once and the job then says "Not a stored contact: for now only". The channel reload retires only the provisional
  target for that save. A later choice on either channel stays in effect.
- One-shot PTT: the row with the focus in the picker or a list is handed to the radio core (`radio_req_dmr_focus`);
  PTT then talks to it once, and the radio follows it for a reply window (the reply time setting, else the
  codeplug's hang time) before going back to the channel's talk target. A channel change, the call ending outside
  the window, Reply cancel or a new manual target end it. When Recent changes while open, it hands the radio the
  target now at the focused row, even if the row number stayed the same.

## 9. Themes

A theme is how the screens look. The shared code owns what a screen holds and how it behaves; the theme in use draws
it. A build has the reference theme ("Original" in Settings, `ui_theme_reference` in `ui_screens.c`) and any theme its
switches add; today that is the panels theme (`CONFIG_UI_THEME_PANELS`, `core/ui/themes/panels/`). How to write a
theme: [Adding a UI theme](../dev/ui-themes.md). Why the panels look is drawn the way it is: [The panels
look](../ux/panels-theme.md).

### 9.1 What is shared and what a theme draws

| Shared by every theme (one stack) | A theme provides |
|---|---|
| The menu tree, settings, key meanings, navigation and the back stack, Find, Quick's tiles and their values, the text and its translations, the hints' words, the debug link's view keys, what each screen shows | Palettes, fonts, metrics, icons, and how the status strip, titles, the bottom row (hints, soft keys, toasts), banners, list rows and grid tiles, Quick, Home and dual watch's Home are drawn |

The rules that keep the boundary:

- A theme never adds, removes or reorders a menu entry, never changes what a key does and never hides a feature. The
  task flows and press budgets (`uiFlowTest`) hold for every theme; `uiFlowTestPanels` runs the flows through
  Settings > Display in both looks on every color display class (9.15). The one row a layout leaves out is panels' compact GPS clock (9.4).
- Shared code never tests which theme is in use. It tests an option the theme declares (`ui_theme_has`, 9.4).
- A theme calls back into shared helpers for what both themes draw alike: the text of Home's hint (`ui_home_hint`), the
  frequency being typed, the dual watch panes (`ui_home_dual_body`, styled by a `ui_dual_style_t`), the banner's box
  (`ui_banner_box`), a row's label and value (`ui_row_text`, `ui_row_edit`), wrapping and shortening (`ui_wrap_line`,
  `ui_fit_end`), the call lines' words (`ui_dmr_tx_word`; `ui_air_call`, `ui_air_call_why`, `ui_air_call_dst` for P25
  and NXDN). These are `UI_THEME_SHARED` in `ui_theme.h`: exported in a build with `UI_THEME_EXPORTS` (or
  `UI_THEME_FIT`, whose GPS pages call `ui_fit_end`), `static` (and inlined) without them, even with `UI_THEME_SELECT` on
  for other themes (`uiThemeTest`'s).

What both themes show the same way, whatever they draw: during a DMR call Home shows the caller (name or ID) and the
destination talkgroup (or why the call isn't played), during a P25 or NXDN call the caller and destination or
why it isn't played, while transmitting SENDING for data, the DMR states before and after the speech goes through, the
FM DTMF digits sent and a private call's type, the signal
is shown while receiving, the status strip carries the same set of states (TX/RX,
signal, battery, lock, scan, monitor, unread messages, GPS, USB network, privacy; icon or word is the theme's choice),
Large text works in every layout, Talkgroup name first (the setting and the TG name / number key) orders the talk
target in every theme, and dual watch's Home lists the calls heard under its panes and names a caller coming in.

### 9.2 The descriptor

A theme is a `const ui_theme_t` (`ui_theme.h`). It owns no RAM: the colors and fonts in use stay in `ui_col` and
`ui_layout`.

| Field | What |
|---|---|
| `palettes`, `palette_count` | Its palettes, an array of `ui_colors_t` (the shared color tokens). At least one: `ui_theme_use` refuses a theme without any. A palette number out of range is the first |
| `id` | Its number, `UI_THEME_ID_*`: 0 the build's default, 1 the reference theme, 2 panels (`UI_THEME_ID_PANELS`, in its switch entry in `core/config.h`). Stored in the settings (9.5), so a number never changes and a new theme takes the next one |
| `name` | `UI_THEME_SELECT` builds: its choice in Settings > Display > Theme (`TRN`); the choices are the registered themes' (`UI_THEMES`) |
| `options` | The appearance options it honors, `UI_THEME_OPT_*` (9.4) |
| `ops` | Its drawing ops, `ui_theme_ops_t` (9.3) |
| `fits` | Whether it can draw on this display, after `gfx_init`. NULL: every display |
| `shows` | `UI_THEME_SELECT` builds: whether its layout for this display shows what an appearance option sets (`ui_theme_shows`); Settings > Display leaves out the row of one it never draws, and the setting keeps its value. NULL: each of its options. Panels: no for the GPS clock on its compact layout |

With one theme built (`UI_THEME_SELECT` 0) `ui_theme_cur()` is the constant `&ui_theme_reference`: the compiler
resolves every op call, and neither the descriptor nor a pointer to it is in the image. With more than one
(`UI_THEME_SELECT` 1, set by the theme switches in `core/config.h`) `ui_theme_selected` points at the theme in use.

### 9.3 The ops

An op left NULL is the reference theme's, so a theme gives only what it draws differently. Only the shared entry
points in `ui_screens.c` (`ui_draw_top`, `ui_draw_hint`, `ui_draw_home`, `ui_draw_list`, ...) and `ui_app_tick`
(`animate`) call an op. Each call is written through a local pointer to the ops table with the reference function as
the fallback (`theme_layout` in `ui_screens.c` shows the form), so `tools/stack_check.py` can follow it to every
function a theme stores in that field ([stack-check.md](../dev/stack-check.md)).

| Op | Draws | Reference theme | Panels |
|---|---|---|---|
| `layout` | Fonts for the display and the regions, into `ui_layout` | `reference_layout` | the reference fonts (anti-aliased), 8x16 at least; its strip and bottom row heights (9.7) |
| `colors` | The theme's appearance options over the palette just copied (NULL: the palette as it is) | `reference_colors`: the highlight color | its colors outside the shared tokens, per palette |
| `top` | The status strip and a title; returns where content starts. `draw` false only measures and must return the same y | `reference_top` | `panels_top` |
| `bottom` | The bottom row: key hints or a toast, with the flags of 9.10 (what OK and Back do in their upper 16 bits, `UI_BAR_KEYS`) and Home's soft key label | `reference_bottom` | the soft key bar: in the full layout labels that name OK's and Back's actions, in the compact one the hint row over OK and Back |
| `banner` | A banner over the lower part of the screen | `reference_banner` | on the strip's color |
| `home` | Home, the whole frame | `ui_reference_home` | 9.11 |
| `home_dual` | Home while dual watch runs (`CONFIG_DUAL_WATCH`) | `reference_home_dual` | the shared panes and the calls heard in Home's frame |
| `quick` | Quick settings, the whole frame | `reference_quick` | 9.13 |
| `list_head` | A list's strip and title; returns the y below. Called first after the screen is cleared, so a theme reserves its palette entries here on a 16-color display (`gfx_reserve_colors`) | `reference_list_head` | with the scroll position's room |
| `list_geom` | Where the cells go: font, corner, pitch, up to 3 columns, rows, paged, across (`ui_list_geom_t`). `ui_draw_list` brings a value out of range back into range | `reference_list_geom` (one column) | rows, the 3x3 Menu, Settings' 2 columns (9.12) |
| `cell` | One cell: background, focus, digit, label, value, an open value editor | `reference_cell` (inside the cell it is given, so it serves a theme's own geometry too) | rounded panels and tiles |
| `scroll` | That the list has more, or the focus's position; called before the cells and after them | `reference_scroll` | "n/N" in the title row, before the cells |
| `animate` | Whether marks that move need a new frame now (NULL: nothing moves) | none | the scan mark, roaming, the sliding focused row (9.12) |

`ui_draw_list` owns a list screen's frame for every theme: the body text, which cells are on screen and the scrolling
(only it moves `*l->top`), the banner and the bottom row. There are no separate ops for grids, pick lists or value
editors. A grid is a list whose geometry has more than one column; with `UI_THEME_MENU_GRID` a list says what it
is (`ui_list_t.kind`: `UI_LIST_PLAIN`, `UI_LIST_MENU` for Settings' first level, `UI_LIST_HUB` for Menu), so a theme
lays those out its own way, and the reference theme draws them all as rows. A pick list is a plain list with
`GLYPH_CHECK` on the value in use. The value editor is the focused row with `UI_ITEM_EDIT`, which the cell op draws
with the shared `ui_row_edit` in the theme's accent color.

### 9.4 Data: palettes, fonts, metrics, icons, options

| Data | Where it lives |
|---|---|
| Palettes | `ui_theme_t.palettes`: `ui_colors_t` tokens (background, ink, dim, line, TX, RX, warning, focus, strip, hint, privacy, ...; with `UI_THEME_EDIT_COLOR` also `edit`, a number being typed: the reference theme's focus color, panels' accent). A color the tokens lack is the theme's own, set by its `colors` op for the palette in use |
| Rows' room | `ui_layout_t.free_y` (`UI_THEME_FIT`): where a screen's rows may end with Hint row off, a theme whose bar stays and whose hint row's room is then free (panels' compact layout); 0 is `hint_y`. The GPS pages use it |
| Fonts | The `layout` op sets `ui_layout`'s fonts (tiny, small, medium, large). `ui_layout_fonts(L, true)` gives the reference theme's fonts for the display class, anti-aliased where the build has them |
| Metrics | The theme's own constants, read by its ops. The shared regions (`ui_layout_t`: strip height, Home's regions, the hint row's top) are set by `ui_layout_regions(L, strip_h, hint_y)` from the `layout` op |
| Icons | The shared code names what an entry shows: `ui_item_t.icon`, a `UI_MENU_ICON_*` on each Menu entry, Settings group and Settings' Find row (`UI_THEME_MENU_GRID`). The pictures are the theme's. Panels' are 2-bit coverage masks generated by `tools/profile_icons.py` into `panels_icons.h` and drawn by one blitter |

There is no shared metrics or icon-set type in the descriptor: a theme that wants its own metrics or icons draws with
its own ops.

The appearance options a theme declares (`ui_theme_t.options`, 16 bits). Settings > Display shows the rows of the
theme in use's options only, those its layout shows (`ui_theme_shows`, `set_hidden` in `ui_menus.c`), and only those settings reach the theme (`ui_apply_setting`). A
setting the theme doesn't honor keeps its stored value and has no effect. Options are not features: every screen and
function is there in every theme.

| Option | Row or effect | Reference | Panels |
|---|---|---|---|
| `UI_THEME_OPT_PALETTE` | Colors (`UI_SET_THEME`): Dark, Light, High contrast, Night (red) | yes | |
| `UI_THEME_OPT_ACCENT` | Highlight color (`UI_SET_ACCENT`) | yes | |
| `UI_THEME_OPT_STRIP` | Filled status bar (`UI_SET_STRIP`) | yes | |
| `UI_THEME_OPT_DAY_NIGHT` | Day/Night (`UI_SET_GUI_NIGHT`): palette `UI_PALETTE_DAY` or `UI_PALETTE_NIGHT` | | yes |
| `UI_THEME_OPT_LAYOUT` | Display profile (`UI_SET_GUI_PROFILE`): Commercial or Amateur Home | | yes |
| `UI_THEME_OPT_GPS_CLOCK` | GPS clock (`UI_SET_GPS_CLOCK`; the row only with a board GPS, `UI_FEAT_GPS`). The UI then keeps the fix, UTC date and time in `ui_state_t` | | yes |
| `UI_THEME_OPT_NAME_FIRST` | Not a row: a radio that starts in this theme starts with Talkgroup name first on (9.5) | | yes |
| `UI_THEME_OPT_SOFT_KEYS` | Not a row: the bottom row names the soft keys, so it stays with Hint row off; the shared code calls the `bottom` op then too, with `UI_BAR_NO_HINTS` | | yes |
| `UI_THEME_OPT_BODY_FIRST` | Not a row: a confirmation (`SF_CONFIRM`) whose text doesn't fit whole above its choices shows it on a page first (9.12); without it, the choices under the cut text come first and OK shows the page (2) | | yes |

The names in the code are older than the Settings names: the palette row Colors is `UI_SET_THEME` with the palettes
`UI_THEME_DARK` .. `UI_THEME_NIGHT` (the reference theme's only), and the theme choice is `UI_SET_GUI_THEME`.

### 9.5 Picking and storing the theme

The theme is stored in `settings_t.gui_theme`, page 1 offset 407 ([settings-store.md](settings-store.md)), as its
`UI_THEME_ID_*`. 0, also what an older record reads, is the build's default theme: `CONFIG_UI_THEME_DEFAULT` where
the board sets it (1 the reference theme, 2 panels), else the first registered theme (`UI_THEMES`, `core/config.h`) that
fits the display (panels where it is built), else the reference theme.

- **Start.** The splash is always the reference theme's. Then `ui_app_init` reads `gui_theme` and `ui_theme_pick`
  returns the theme with that number where the build has it and it fits the display, else the build's default where
  that fits, else the reference theme, which fits every display. `ui_theme_use` puts it in use with its layout and
  palette.
- **Settings > Display > Theme** (`UI_SET_GUI_THEME`, under Language) is shown only when at least two of the build's
  themes fit the display (`ui_theme_fits`). Settings > Display lists the theme in use's appearance rows first (Colors,
  Highlight color, Filled status bar in the reference theme; Display profile, Day/Night, GPS clock in panels), then
  Brightness and Backlight, then Language and Theme, then the rest: the order that keeps every task flow through the
  page within its press budget in both looks (Colors first, Backlight fifth, Language within the ninth row). Without a
  Theme row Language stays after Talkgroup name first (the table holds it in both places and `set_hidden` shows the one
  above the Theme row only where that row shows). It offers only the themes that fit: with two, OK switches to the
  other in place and the focus stays on the Theme row; with more, its pick list has the one in use checked. A change
  stores the number and puts the theme in use at once, then applies Colors, Highlight color, Filled status bar and
  Day/Night again, since the new theme honors other options.
- **Talkgroup name first.** A radio that starts in a theme with `UI_THEME_OPT_NAME_FIRST` starts with the setting on:
  a new radio, one installed over another firmware's settings area or one with no usable settings flash
  (`ui_svc_settings_new`), gets it as a default
  kept in RAM until something else saves (`ui_svc_setting_default`), so a failed read of the newest record writes
  nothing over it. A factory reset sets it as it saves (`ui_svc_factory_reset(ui_theme_starts_name_first())`). A
  stored record keeps its bit. It follows the theme the radio starts in, not whether the build has panels.

### 9.6 The fit rule and the two layouts

The panels theme fits a color display (`CONFIG_UI_COLOR`, more than 1 bpp) whose drawable area, inside the safe-area
insets, is at least 158 x 127: three list rows, the title and the soft key bar in its compact layout. Monochrome has
no colors for the panes.

| Drawable area | Layout | Built when |
|---|---|---|
| At least 220 x 200 (`PANELS_FULL_W`, `UI_TALL_PX`) | Full | the panel can be that tall: `GFX_MAX_ROWS` 200 or more |
| From 158 x 127, under 200 high or under 220 wide | Compact | the panel can be that short: `GFX_MIN_ROWS` under 200 |

`panels_small` picks the layout from the measured size, so a board that finds its panel at start-up
(`hal_display_t.width` and `height` set in its `init`) gets the right one. A board whose frame buffer has fewer than
200 rows builds only the compact layout and its icons; a board that sets `GFX_MIN_ROWS` to 200 or more builds only the
full one, and the theme then doesn't fit a display narrower than 220 or shorter than 200. The theme's `theme.mk` applies
the same rule (`PANELS_FIT`) to the board's `hardware.gallery` class and the insets the build uses: on a panel the theme
can't fit, `UI_THEME_PANELS` is `BOARD_UNSUPPORTED`, so ci's maximal build leaves it off and the feature matrix says
why, and a board that turns it on from `PANELS_FIT` builds without it, its fonts and stack included.

### 9.7 Panels metrics

`panels_full` and `panels_compact` in `panels_int.h`, in pixels:

| Metric | Full | Compact |
|---|---|---|
| Status strip (the same on every screen); its pane's top | 29; 2 | 18; 1 |
| The strip's marks from the screen's edges | 10 | 6 |
| Drawn marks (signal bars, battery), in eighths of their drawing | 12 (battery 10) | 8 (battery 7) |
| Icons | 24 px canvas, 20 px of ink | 20 px canvas, 16 px of ink (0.8x) |
| Panes from the screen's edges | 4 | 2 |
| Soft key bar; gap above it; labels from its ends | 32; 2; 11 | 18; 1; 6 |
| Text from the screen's edges (titles, Home's lines and notes; the compact hint row) | 15 | 6 |
| Title padding above, below | 3, 3 | 1, 0 |
| List row pitch; gap between row panels | 28 (24 on a narrow screen, 35 with Large text); 2 (1 at 24) | 18; 1 |
| Rows from the screen's edges; text from a row's left edge | 7 (2 on a narrow screen); 10 | 3; 8 |
| Home's channel pane above the bar | 3 | 2 |
| Home's mode bar | 24 | none |
| Focus accent bar | 4 wide | 4 wide |

The full layout has no hint row: a list's rows end above the soft key bar (`ui_layout.hint_y` is the bar's top, so
the screens the shared code draws gain the row too). Its row pitch is not the metrics table's: 28 px where a row holds
22 characters of 12x24 (`PANELS_ROW_CHARS_FULL`), else 24 px (a narrow screen, where most rows take 9x18), and
35 px with Large text, for 16x32 labels (`panels_row_pitch`). On a 310 x 240 drawable area that is 5 rows (4 with
Large text); on 220 x 310, 8. The compact layout shows 3 on 158 x 127 and on 160 x 128, and 4 on 160 x 128 when the
hint row has nothing to show (9.10).

### 9.8 Text

- **No text smaller than 8x16** in the panels theme. Its `layout` op raises the tiny font to the small one, so the
  screens the shared code draws follow. The compact layout's fonts are all 8x16 but Home's channel name (12x24). A
  label too long for its room takes a shorter alternate or is shortened, never drawn in a smaller font.
- **The font rule** (the owner's): never smaller than the original look's font for the same element on that display,
  and slightly larger where it fits. On the 240 px class the original look draws lists, labels, the hint row and
  Quick's names in 9x18 (8x16 without `CONFIG_FONT_BIG`) and Quick's values and titles in 12x24.
- **List font, full layout.** The rows on screen take one font: 12x24 where every visible row's label and value fit it
  (their short forms first), else all of them in the small font (9x18 where the build has `CONFIG_FONT_BIG`). A screen
  never mixes the two. It is decided for the rows drawn together (`panels_rows_font`), so a list goes back to 12x24
  once the long row has scrolled off. Large text: 16x32 labels where every visible row's fits, else 12x24, again one
  font for the screen, with 12x24 values. Grid labels (Menu, Settings) are in the small font; Quick has 9x18 names and
  12x24 values (9.13). The "n/N" badge stays 8x16. The bar's fonts are in 9.10.
- **List font, compact layout.** Every text is 8x16 (above), grid tiles and the hint row included.
- **The 9x18 gap.** A 9x18 row keeps the usual gap between label and value (half a character and a pixel) where a
  short form gives it room, else 3 px, so a 220 px row holds one more character (`panels_row_gap`, `panels_row_pair`).
- **Numbers stay whole.** A full layout row too narrow for its label and value keeps a number whole whatever its unit
  (a frequency, an ID, TG 3100, 60 s) or a value of up to four characters (On, Auto), and shortens the label at its
  end. A longer value that is not a number (a name typed into the codeplug) is shortened at its end, keeping four
  characters (`panels_row_cut`).
- **Trailing-word drops are shared.** Where one visible row must drop a value's trailing word to keep the rest whole
  beside its label (`{146.940 FM|146.940}`, `{14m ago|14m}`), every visible row whose value has such a form drops it
  (`panels_tail_forms`). Only drops of a trailing word are shared; other short forms (a shorter unit, no value) stay
  each row's own.
- **Text alternates.** A string may offer the same text at falling lengths, `TEXT_ALT_OPEN` "long" `TEXT_ALT_NEXT`
  "short" ... `TEXT_ALT_CLOSE` (`font.h`), written `{long|short}` in the catalogs. Drawing and measuring use the
  first; `gfx_text_fit` uses the longest that fits. A theme that needs another choice walks the forms with
  `gfx_text_alt(text, level, ...)` (panels: `panels_alt`, the longest that fits whole, else the first, shortened). An
  empty last form leaves a value out where it doesn't fit (Menu's zone name). Examples the panels theme relies on:
  `{Connections|Links}` (a narrow Menu tile; titles keep Connections), `{Display profile|Profile}` (a narrow row),
  Quick's `{0 All settings  Hold OK save|0 Settings  Hold OK save}`, and the keys-locked hint in three forms,
  `{Keys locked: hold * to unlock|Locked: hold * to unlock|Hold * to unlock}`. A toast or sentence of three forms or
  more keeps its shortest for where two lines of the first don't fit (the compact bar). `tools/i18n.py` checks that a
  translation has as many `{...}` groups as the English; the number of forms in a group is not checked.
- **Short forms** in the shared strings, taken where the long form doesn't fit (in both looks; Find still matches every
  word of either form): Timeout warning tone / Timeout warning, DMR monitor at start / Monitor at start, Answer radio
  checks / Answer checks, Talkgroup name first / TG name first, Dual watch talk back / Dual watch reply, Answer GPS
  requests / Answer GPS, USB network at start / Network at start, Roaming's Roam in this zone / Roam in zone and Lock
  to this site / Lock to site, Message format's Automatic / Auto, "Share channel to..." / "Share channel". Panels' own:
  the soft key words (9.10).
- **Shortening.** The full layout shortens titles with `gfx_text_fit` (a middle ellipsis for names, as elsewhere) and
  a list row at its end (above). The compact layout shortens a title, a list label and a hint group at its end
  (`ui_fit_end`). The bar's middle drops whole groups (9.10).

### 9.9 Panels status strip

A rounded pane at the top of every screen, the same items at the same size on each. On the full layout Home's strip
has no mode word, because Home's mode bar shows the mode; this is the one difference between screens.

- **Left, from the edge:** signal bars (only while receiving; from the audible pane in dual watch), the mode, roaming
  (a ring with a dot that steps round while it searches or surveys), TX, TX APRS or NO TX, the monitor (a speaker with
  one wave), dual watch (A and B in boxes, the selected one filled) and VOX.
- **Right, from the edge:** battery (an upright outline with three segments, red at the low battery level), power
  (L, M, H), lock, GPS (a pin, dimmed while it searches), IP while USB is a network adapter (dimmed until the
  computer connects), unread mail (an envelope), the privacy key, RX for a receive-only channel, and the scan zigzag.
- **The privacy key** is in the ink while DMR privacy is configured, with "AES" in 8x16 under it on an AES channel;
  dimmed under a red slash on encrypted receive activity without a usable key (a P25 or NXDN call too: in the ink
  while an encrypted one plays, slashed while it is muted); absent on a clear channel. The compact
  strip has room for one of them: the algorithm's name where there is one, else the key.
- **The GPS clock** ("27 Nov 14:05Z", `panels_clock`) is centered in the room between, while the GPS clock setting is
  on and a fix supplies a valid UTC date and time. Never in the compact layout, which has no GPS clock row either
  (`ui_theme_t.shows`).
- **Ranking.** Items get room in a fixed order, each while what is taken leaves room for it, never over another:
  battery, TX / NO TX, signal, mode, lock, privacy key, scan, monitor, unread, the GPS clock, GPS, IP, power, RX, VOX,
  dual watch, roaming. A crowded strip gives up the last first. The words (the mode, TX, IP, RX, VOX) are in 12x24
  where every item fits, the clock counted, else in 8x16 before anything goes; the compact strip's words are always
  8x16. Where Home's strip has no room for the clock, the clock goes to the right end of Home's mode bar; another
  screen drops it in the worst crowd.
- **Color** means something only: marks are in the palette's ink, Day and Night; TX red, NO TX amber, the slash red, a
  low battery red, a dimmed mark for a state not yet reached (searching GPS, IP without a computer).

### 9.10 Panels bottom row: the soft key bar and the hint row

The soft key bar is a rounded pane at the foot of every screen, with a label over each soft key. The full layout's
labels name what OK and Back do, and it has no hint row. The compact layout keeps its 8x16 hint row above an "OK |
Back" bar.

- **What OK and Back do, as ids.** A screen declares them (`ui_key_t` in `ui_screens.h`; OK's in the low byte,
  Back's in the high one, `UI_KEYS`): `SCR_KEYS(ok, back)` in its definition (`ui_scr_def_t.keys`), a `hint_fn` for
  the focused row (`UI_HINT_KEYS`: Change on a settings row, Save and Cancel in its value editor), the keys argument
  of `ui_draw_bottom` or `ui_draw_hint_keys` on a screen that draws itself, and `ui_home_hint` on Home. They reach the
  `bottom` op in the upper 16 bits of its flags (`UI_BAR_KEYS`, read back with `UI_BAR_KEYS_OF`, `UI_KEYS_OK` and
  `UI_KEYS_BACK`). The keys exist only with `UI_THEME_KEYS`; `ui_scr_def_t.keys` takes a padding slot where
  `tr_id_t` is 2 bytes, so it costs no flash there. Nothing compares text.
- **A hint declares its keys by structure.** A hint is groups two spaces apart (`ui_hint_split`); a group that starts
  with "OK" (which no catalog translates) is the OK key's, one that starts with `HINT_BACK` the Back key's. The full
  bar's middle and the compact hint row both take their groups apart this way, so they are the same in every
  language. `uiPrototypeTest` checks that every catalog keeps the groups and keys of each hint whose key names it a
  hint (`*HINT*`), and `tools/i18n.py --check` rejects a translated hint that merges or drops the English's OK group
  or Back group.

**Full layout** (`panels_bar_full`):

- **The labels.** The left label is what OK does: Select, Change, Open, Talk, Save, Go, Send, Add, Use, Edit, Next,
  Done, Set, Tune, Watch, Track, Stop, Acknowledge or Keep, and Menu on Home where OK opens the menu
  (`ui_home_ok_menu`). Select is for choosing in lists, menus and confirmations; Change is on every settings row that
  sets a value. The right label is what Back does: Back, Cancel, Delete, Keep editing, Hide, Undo, End reply, Stop
  scan, Monitor off or Default. On Home it is the right soft key's assigned function where the board's Back key is a
  Home soft key with one (`board_t.home_keys`, Settings > Buttons; blank for Nothing), else what Back does there
  (`ui_home_soft_key_back`: the key left at Default does Back's own job). `UI_KEY_NONE` draws no label. The words
  are the theme's own `KEY_*` translation keys (`panels_key_words`), picked by id.
- **Label fonts.** Both labels in 16x32, else in 12x24 where 16x32 doesn't fit or 12x24 keeps more of the middle;
  then, at 12x24 only, a label's shorter form (Keep editing / Resume, Acknowledge / Confirm, Monitor off / Stop);
  then the right label is cut at its end. Chinese labels are both in 8x16, the CJK glyphs' height.
- **The middle** shows the hint's other groups ("0-9 find", "# more", "Hold OK save", "PTT talk"), never its OK or
  Back group, and not the first group of Home's idle hint (the Menu label says it). It takes the longest form of the
  hint whose groups fit whole, in 12x24, else in the small font (9x18 where the build has it; never 8x16 for Latin
  text; Chinese at its own 16 px), and drops the last groups whole where they still don't fit. It is centered on the
  bar where that is clear of the labels, else between them.
- **Grids** (Menu, Settings, Quick) show their title in the middle instead, Settings with its page ("Settings 1/2"),
  Hint row on or off: the title alone where the page doesn't fit beside it, nothing where the title doesn't fit whole.
- **Hint row off** (`UI_BAR_NO_HINTS`) hides the middle. The labels stay, and lists don't gain a row. A screen that
  draws its hint itself (text entry, emergency, the hotspot screen) passes no such flag and keeps its middle.
- `ui_layout.hint_y` is the bar's top, so the screens the shared code draws (confirmations, readers, Volume,
  Satellite, GPS, Emergency, text entry, Frequency trim) gain the hint row's room and show their hints in the middle.
  The full layout's two-line hint footer and its wrap are gone. Home's notes go in its pane (9.11).

**Compact layout** (`panels_bar_rows`):

- **The labels** are "OK" and "Back" in 8x16 (both in 8x16 for Chinese too). Left: OK where the hint declares OK, in
  a numbered list, and on Quick; Menu on Home wherever OK opens the menu. Right: Back where the hint declares it,
  under any list and on Quick; on Home the right soft key's assigned function where the board's Back key is a Home
  soft key (blank for Nothing), else Back where Home's hint declares it.
- **The hint row** (8x16, above the bar, with Settings > Display > Hint row on) shows only what the bar can't: the
  other keys' groups (#, \*, the digits, PTT, Up and Down, a key held), sentences, and OK and Back groups where they
  aren't the usual jobs. In a list OK opens or picks the focused row and Back leaves, so a plain "OK open", "OK
  choose", "OK details" or "Back cancel" is left out. The rule goes a key at a time, by flags, never by text:
  - `SF_OK_ACTS` on a screen (carried as `ui_list_t.ok_acts`, the bar's `UI_BAR_OK_ACTS`): OK does more ("OK send",
    "OK go", "OK add", "OK in/out", "OK use", "OK talk", "OK change", "OK next"). A hint built for the focused row
    (`SF_HINT_FN`) sets it for that row (Settings' change and save).
  - `SF_BACK_ACTS` (`ui_list_t.back_acts`, `UI_BAR_BACK_ACTS`): Back does more ("Back keep editing").
  - An open value editor sets both: "OK save  Back cancel".
  - Outside a list both keys' groups stay ("Back undo", "Back stop scan").
  - `UI_BAR_NO_HINTS`: Hint row off. The bar stays with its two labels and only the hint row goes.
- The row takes the longest form that fits, from the title's left edge or across the panes' width where it needs
  that, and its last groups go whole while it doesn't fit. A row with one group left that is still too wide is drawn
  across the screen where that holds it, else cut at its end, never in its middle. A screen that draws its hint itself
  keeps it with Hint row off. A list takes the hint row's height for one more row when the row has nothing to show
  (Hint row off, or a hint the bar says whole). The flags of the list being drawn or measured are in `ui_list_bar`,
  set by `ui_draw_list` and `ui_list_body_fits` before the head and the cells.
- **`UI_BAR_ALERT`**: the hint is an instruction on a screen in an alarm color (the emergency screen). The compact
  layout draws its hint row on a pane of the background color in the body text's ink, as readable as body text (about
  12.5:1 Day, 15.9:1 Night); the full layout has no hint row, and the reference theme draws its own bottom row and
  ignores the flag.

**Both layouts:**

- **Keys locked.** Home's bar shows the unlock sentence instead of two labels, centered, in the largest font one of
  its forms fits, Hint row on or off. Every form but the shortest is tried first; the compact bar ends at "Hold \* to
  unlock".
- **Toasts** are centered on the bar's pane, on two lines where one doesn't hold them. In the full layout a two-line
  toast lies over the last row and hides it whole: it is a cover (section 2).

The `UI_BAR_*` list flags, `ui_list_t.numbered`, `ok_acts` and `back_acts` exist only with `UI_THEME_KEYS`, and
`ui_list_t.kind` and `ui_item_t.icon` only with `UI_THEME_MENU_GRID`: each is on where a built theme reads it (today
panels); a build without them neither sets nor tests them.

### 9.11 Panels Home

On the full layout Home is on a darker gutter: the strip, the mode bar (a pane with the mode in the largest font,
and the GPS clock where the strip had no room), the channel pane and the soft key bar. In the channel pane:

| Line | Commercial (Display profile 0, the default) | Amateur |
|---|---|---|
| Zone (VFO in the VFO) | yes | yes |
| Main line: the channel's codeplug name (its frequency without one; the frequency in the VFO, red while it transmits; the digits while one is typed) | the large font at 1.5 times its size | the large font |
| Talk target | only where it isn't the channel's own: a target for now, the reply window's, a one-shot call's, and the VFO's (whose main line names no target). Its name alone with Talkgroup name first, else "TG 91 · World" | always: "World · TG 91" with Talkgroup name first (the name alone with Large text), else "TG 91 · World"; "No talk target" where a DMR channel has none |
| Details: RX frequency, timeslot, color code, a VFO's TX frequency, a dot for a temporary change | no | yes, in the small font (8x16 where only that holds it whole) |

Two lines under a rule at the foot of the pane keep their place, so nothing above moves when a call comes in: during a
DMR call the caller (the talker alias with Show talker alias, else the contact's name or the ID, in the privacy blue)
and the talkgroup or "Private call"; for a call it doesn't play, as the original look's call screen orders it, the
caller with the talkgroup after it on the first line (in the small font, or the talkgroup without its name, where
that fits; where the caller and the talkgroup don't fit one line together even so, the caller alone), then the reason
in amber on the second ("Encrypted: not played" without the key or
with a privacy header, "Other TG: not played", "No codec: voice off", `ui_dmr_call_why`), and the Home hint doesn't
repeat "No codec: voice off" then; during a P25 or NXDN call the caller's ID and the destination ("TG 7", "Private
to 5678"), or the reason it isn't played in amber ("Encrypted: not played", "Other TG: not played"), then the
destination. A P25 or NXDN reason too wide for the line's font takes the small font, then both lines. On the 160 pixel
compact classes only, a reason whose long form is too wide takes its short form ("Encrypted", "Other TG", "No codec":
panels' own keys, `CALL_WHY_ENCRYPTED_SHORT`, `CALL_WHY_OTHER_TG_SHORT`, `WHY_NO_CODEC_SHORT`) where that fits; the full
layouts keep the long reason (a DMR one after the caller cut at its end where it is too wide). The original look's
texts have no short forms. While transmitting, the first line is SENDING (TX red) for data sent without PTT (a
DMR data burst list, an APRS beacon), else the DMR state while it isn't on air (WAITING or WAKING RPT, ADMITTED,
ENDING, in TX red), else the DTMF digits sent ("DTMF 5551234#"), else the talk target ("Private call" for a private
call where the target line already names the contact, else "Private to" and the name, in the small font where that is
too wide, then with the name cut at its end), and the second
the time left; otherwise what needs attention (a refused PTT's reason, a pending hardware option, No TX frequency, DMR
modem off, Commercial's No talk target; a refused PTT's reason too wide for the line takes the small font, then both
lines, on the full layouts and the compact layout's 160 px classes: there, in 8x16 already, it wraps onto the
second line, whose own content gives way while the refusal shows ("Try again on a" / "DMR channel"), and only what two
lines don't hold is cut, at its end; 210 x 176 keeps one line, cut at its end). Large text draws the target larger and leaves out the details, and Amateur's
main line takes the size Commercial's already uses; the zone and the foot's lines keep their size, so a Commercial
channel with no target line looks the same with it on. Where the pane is short (a note at its foot, below) the main
line loses quarters of enlargement first, then the target, the zone and the foot's first line take the small font,
then the details and the zone go, before anything overlaps. The full layout has no hint row, so the pane runs down to
the bar.

**Notes.** Where Home's hint is a note (`UI_KEYS_NOTE`: a refused PTT's fix, a pending hardware option's path
"Menu>Programming>Hardware", No codec) rather than keys' groups, the full layout draws it in a line at the foot of
Home's pane in the original look's hint font (the small font: 9x18, 8x16 without `CONFIG_FONT_BIG`), centered, in the
warning color (`panels_home_note`). Where one line doesn't hold it, it takes two, broken at a space or after a `>` of
a menu path, the second cut at its end. What is above stays clear of it, and the bar then has its labels and no
middle.

The compact layout has no mode bar (the strip has the mode word) and no hint line on Home; its pane ends above the
hint row while the knob's volume bar shows there. Its foot lines take room
only while they have something to say, and then over the target and details, which go, so both profiles fit whole.

Dual watch uses the shared two-pane view (`ui_home_dual_body`) in Home's frame: the panes inset, a refused PTT's
reason centered; Commercial names the talk target where the channel number would be, and a caller coming in as Amateur
does (the talker alias where Show talker alias has one); a pane line its font cuts takes 8x16 where that holds it
whole. Under the panes, the state line and the calls heard (`ui_dual_t.hist`, newest first), each a row of the pane's
letter in an outline tag, the caller and how long ago; the caller's shortest form keeps its room before the age's
long form, and a form still too long is cut at its end. The style asks for room for lines under the panes
(`ui_dual_style_t.list_rows`: 2 in the full layout, 1 in the compact one): measured in 8x16 rows, the panes' padding,
then the gap between them, then the 2 px above the lines give way until that many fit. The lines are in the small font
where it fits as many, else 8x16. So 310 x 240 lists 2 calls (padding 0, gap 2), 220 x 310 3 in Commercial and 2 in
Amateur (its padding 0), 210 x 176 2, and the 160 px classes 1 (padding 0, nothing above the line). While a call comes
in or PTT is held, the state line takes the first of them; with two receivers and one line, "Receiving on A and B" in
its longest form that fits ("A and B receiving" on 160 px), else the heard pane's line. Trunked, single-frequency
repeater and unbuilt-kind channels keep the reference theme's Home body and call screen (`ui_reference_home_body`,
`ui_reference_call_body`), drawn in this theme's regions under its strip and Home's bar (`panels_home_footer`: Menu,
and the unlock sentence while the keys are locked), with a long zone name cut at its end; the compact layout gives them
the hint row's room. A refused PTT there ("Can't transmit" and the reason: a repeater channel's "Repeater channel: PTT
off") stays inside the screen on the full layouts: each line in 8x16 where the layout's font is too wide for it
(the repeater channel's reason fits that in every catalog); a reason too wide even then wraps onto the line under it
where the activity region has room ("Système en RX seule : pas" / "de TX" on 220 x 310), else over the head's line,
and what two lines don't hold is cut at its end. On the compact layout, whose activity
region is one line, a reason too wide for it wraps onto two on the 160 px classes: its first line takes the details
row, which gives way while the refusal shows ("Repeater channel:" / "PTT off"), and what two lines don't hold is cut
at its end, never in its middle as the original look's line is; 210 x 176 keeps the one line, cut at its end. The full layout's DMR call screen there keeps
the reference hints ("Release PTT to stop", `ui_reference_home`).

### 9.12 Panels lists and grids

- **Rows** are rounded tinted panes of one height, inset from the edges; the focus is a filled highlight with a 4 px
  accent bar at its rounded left end. The title is left-aligned under the strip in the medium font (8x16 where it
  doesn't fit). Where a list has more entries than its screen (or a header or body takes rows), the title's row
  shows the focused entry's position, "n/N", drawn before the cells so its colors get their palette entries first on
  a 16-color display.
- **Menu** (`UI_LIST_HUB`) is a grid in the keypad's order (1 2 3 across, `ui_list_geom_t.across`), 9 Programming in
  its last slot; **Settings' first level** (`UI_LIST_MENU`) two columns filled down (1 2 3, then 4 5 6), a page at a
  time. Settings has two pages: 1-6, then 7, 8, 9 down the left column and Radio info and 0 Find on the right. Up and
  Down follow the numbers, then turn the page.
- **Full layout grids** take the title row's and the hint row's room (their title is in the bar's middle, 9.10), with
  labels in the small font (9x18 where the build has it). The Menu is three columns where the screen holds three of
  nine characters each, each column as wide as its widest word needs ("Programming" whole on one line) and a share of
  the rest; else two columns (220 px wide: the 220 x 310 class shows it in 2 columns of 5 rows, and the digits still
  open their entries). A Menu tile has its icon with its digit and value over its label, wrapped at spaces. Settings
  is 3x2 with two lines right of each tile's icon (the digit and the label, which wraps at a space) where a tile is
  wide enough for that (310 x 240), else as many rows as hold the icon and digit over two lines of label. Zones' tile
  shows no value, since Home shows the zone.
- **Compact grids:** a 3x3 Menu, Settings in two columns of three. A Menu or Settings tile has its icon and digit, a
  Quick tile its value; the title row names the focused tile, with a Menu tile's value or a Quick value its tile cut.
  A tile that keeps room for 11 characters of 8x16 keeps the full margins (5 px from the edges, 3 px apart); a
  narrower screen takes 2 px margins.
- **Red and green rows** (panels only, full and compact layouts, kept on the focused row). A choice that removes,
  discards or resets something (`UI_ITEM_NEG`: Yes, discard; Yes, delete; Yes, reset; Remove from zone; Delete zone;
  Start new over another firmware's codeplug; Reject a zone offer) is drawn in bright red, #CC0000 Day and #FF6060
  Night. A value an editor changed and hasn't stored (`UI_ITEM_CHANGED`: the channel editor, the contact editor,
  Menu > Programming > Hardware) is drawn in bright green, #007018 Day (5.1:1 on the ground, 4.5 on a row, 3.8 on the
  focus) and #60E070 Night (10.8, 8.7, 5.4). The colors are the theme's own, per palette (`panels_extra_colors`); a
  dimmed row keeps its dim. The amber `UI_ITEM_WARN` and `UI_ITEM_TEMP` still mark unread messages, calls to us and the
  channel in use. The reference theme ignores both new flags, so its rows keep their warning colors and draw as
  before.
- **A two-line toast** in the full layout lies over the last row and hides it whole (9.10).
- **A long value** on a compact row whose shortest form leaves the label no room for a letter and an ellipsis is cut
  at its end, leaving the label the first word of its shortest form (at most half the row), so the label is never
  covered (`panels_value_fit`).
- **Confirmations** (`SF_CONFIRM` in `ui_nav.h`: factory reset, another firmware's codeplug, zone delete, unsaved
  changes, a zone offer; `SF_CONFIRM_ASK`: the crash report's question after a restart, not Crash log's list). With
  `UI_THEME_OPT_BODY_FIRST`, a confirmation whose text doesn't fit whole above its choices (`ui_list_body_fits`,
  measured at every draw, the first included, from the theme and layout then in use: a theme picked on a screen opened
  over the confirmation is followed, so a cut text never sits over choices that take a key) shows it first on a text
  page (`ui_draw_confirm_page`, as the message screen's Full message page).
  Up and Down scroll; OK turns to the next page, a page's worth of lines at a time, and from the last page shows the
  choices; Back leaves as on the choices; another key shows "Not used here". OK turns a page only once the page it
  leaves was drawn with nothing over it, so every line is shown before the choices. An OK queued before the page was
  painted, or pressed under a message banner, the knob's volume bar or a notice on two lines, is dropped, and the user
  presses OK again. The choices take a key only
  once they were drawn with nothing over them and while nothing covers them, also where the text fits above them from
  the start, so a key queued while the screen opened picks nothing; Back leaves at once. Each draw reads what the
  confirmation decides on once and draws the page or the choices from that read: one gone (a zone offer withdrawn)
  leaves the page for the screen's empty state ("No share waiting"), one whose text or serial changed (a newer offer)
  is read again from its start. A key looks only at the offer's serial. The page and its choices are their screen's:
  back on a confirmation after another one was opened above it, its text is read again from its start. The page's
  bottom row is the confirmation's own hint once its last line shows. A confirmation pages wherever its text doesn't
  fit above its choices on that drawable, in either layout, so whether one pages depends on its text, its language and
  the drawable. The compact layout pages most of them. Measured on the full layout: on 310 x 240 and 220 x 310 the
  simulator's longest zone offer (`zoneoffer:<src>,long`) pages in English, Spanish, French and Italian and fits in
  Chinese, and a shorter English offer pages too (17 channels for "County repeaters" from "Regional club"); near the
  layout's smallest size (220 x 200) the simulator's ordinary English offer ("Club net") pages as well. These two
  examples were measured by hand, not in the suite. Each page adds
  one press before the choices
  ([task-flows.md](../ux/task-flows.md#confirmations-whose-text-doesnt-fit-above-their-choices)).
- **The focused row slides** in the compact layout: where its label, in its shortest form, doesn't fit beside the
  value (in its shortest form), it rests shortened for 1 s, slides left 2 px every 100 ms until its end shows, rests
  1 s and starts again. The other rows stay shortened. The `animate` op asks for each step's frame; only the changed
  lines go to the panel. The simulator holds the label at its start unless a script says `slide`. Home never scrolls
  text ([principles.md](../ux/principles.md) 5).

### 9.13 Panels Quick settings

Three rows of three rounded tiles in the list style. Full layout: the tiles take the title row's room and the bar's
middle has the title ("Quick"); three columns where a tile holds 9 characters of its name's font, else two (a narrow
screen). Each tile has its name in the small font (9x18 where the build has it) in whole words (Brightness, Color
code, Bandwidth, TX frequency where the shared tile names are short; else the theme's shorter form, "TG/Contact" and
"DMR monitor"; else the tile's own shorter word), then its digit and its value in 12x24 (the small font where 12x24
doesn't hold it, else shortened at its end), between arrows while it edits. The bar says Change and Back, Done and
Back while a tile edits, Set and Delete while a TX frequency is typed. A typed TX frequency shows in its tile
("146.5____", or only the typed digits where the places don't fit). Compact layout: the value alone, the focused
tile's name in the title row, and the typed TX frequency in the hint row too.

### 9.14 Build switches and costs

| Switch | Effect |
|---|---|
| `CONFIG_UI_THEME_PANELS` | The panels theme (`core/ui/themes/panels/`, added to `CORE_DIRS` by its `theme.mk`), and the capabilities for the shared code it reads (`UI_THEME_KEYS` ... `GFX_COVERAGE`). Needs `CONFIG_UI_COLOR`. Unsupported where the board's panel can't fit it (9.6) |
| `UI_THEME_SELECT` | Derived in `core/config.h` from the theme switches: the build has more than one theme |
| `CONFIG_UI_THEME_DEFAULT` | A value: the theme a new radio starts in (0 the build's own, 1 the reference theme, 2 panels) |
| `FONT_AA_THEME_ONLY` | A board define (`MCU_DEFS`): its original look keeps the bitmap fonts while a theme of its own draws the anti-aliased ones, so the build links both sets (`font.h`) |

With `CONFIG_UI_THEME_PANELS` off none of the panels theme's code is built: every definition only it uses is guarded by
the same condition as its callers. The shared code it reads is guarded by what it is for, a capability on where a
built theme needs it (`UI_THEME_KEYS`, `UI_THEME_MENU_GRID`, ... `GFX_COVERAGE`, in `core/config.h`;
[ui-themes.md](../dev/ui-themes.md#capabilities)), so another theme can turn one on without panels.
Shared behavior written alongside it (the menu tree, the settings rows, the text alternates, the fit helpers) is in every build and is not part of its cost. With the reference theme alone the ops table
is folded away (direct calls in its place gave an image of byte-identical size); what the framework's split still costs
is its structure, about 200 B against the code it replaced (measured on a maximal build). The panels theme costs about
21.0 to 22.9 KB of flash with one layout and its icon set, and about 27.7 KB on a board that builds both layouts; on a
board whose original look keeps the bitmap fonts, the anti-aliased fonts panels draws add about 17.4 KB. Figures from
`tools/ci.sh` image sizes (Nov 2026), measured before the full layout's action-naming bar and before glyphs shared
their rows (`font_row`, which made the font data smaller); they are stale until the next full CI measures them again.
The cost on each radio is in [feature-matrix.md](../feature-matrix.md).

### 9.15 Tests

| Test | Checks |
|---|---|
| `uiThemeTest` (`UI_THEME_SELECT` with themes of the test's own) | A theme with no op draws eight sample frames pixel for pixel as the reference theme does; a palette without a colors op stays as it is; a theme's own ops are the ones called; a strip of its own is measured where it is drawn; `ui_draw_list` scrolls and places a two-column geometry, also one out of bounds (under AddressSanitizer); a theme without a palette is refused; the theme picked for each display and its fallbacks |
| `uiThemeTestPanels` (with `CONFIG_UI_THEME_PANELS`, `GFX_FIT_TRACE`) | The same, plus the panels theme's frames by structure (every text drawn and shortened is seen): the scroll position before the cells, the soft key bar's two labels whole inside the pane, no text under 8x16, a crowded strip without overlaps, Quick's typed TX frequency, the rows and grids at 310 x 240 and 220 px wide, the compact layout against the full one (rows with and without the hint row, Home, a call, the reference Home body, grids, the sliding row), dual watch's calls heard on each display (2, 3 or 2, 2, 1 and 1 rows, the panes' offsets at 310 x 240) and Commercial naming a caller, the bottom row's flags of a measured list, the full layout's bar (its labels' fonts and short forms, the middle's groups and fonts), grids and rows, one long row taking the screen's rows to 9x18 and back to 12x24 once it has scrolled off, and Talkgroup name first by the theme a radio starts in |
| `uiThemeTestPanelsOriginal` (`CONFIG_UI_THEME_DEFAULT=1`, `GFX_MIN_ROWS=320`, `FONT_AA_THEME_ONLY`) | The original theme as the build's default, name first off, no compact layout, each theme's own font set |
| `uiFlowTestPanels` (with `CONFIG_UI_THEME_PANELS`) | The task flows through Settings > Display and their press budgets, with the K map, on ten display classes (the five panels classes, and `320x240`, `240x320`, `220x176`, `160x128` and `160x120i5`) in the look each class starts in and, where the Theme row offers the other look, in that one too, picked through the Theme row before the flow (`160x120i5` runs in the original look only). A flow that reaches a row of the other look's (Colors in panels) runs in that look only. It checks where each flow ends and what it sets (the original look's text is `uiFlowTest`'s). It also runs each confirmation of task-flows.md's table: its pages one by one, the choices drawn and focused in turn, the exact count and the outcome, and a choice reached by queued keys. On `320x240iR10-panels` and `240x320i10x5` it checks the full layout's bar on every screen of its table (`expect:bar`, with Hint row off and Large text too), that every list screen declares OK's or Back's action (`SCR_KEYS`), and a two-line toast over the last row |
| `uiPrototypeTest.py` | The panels theme at 310 x 240 (`320x240iR10`) through `uiSim`: Home's call lines (P25, NXDN, a DMR call not played, data sent, the DMR transmit states, DTMF, a private call), readable contrast (`expect:contrast`) of the typed frequency trim and the emergency instructions, the SFR and trunked Home's bar, compact confirmations, compact GPS pages, the GPS clock row by layout, long values and dual watch lines in translation, both profiles and palettes, the strip's marks, icons inside their tiles in the ink, the hint row's rule, every catalog keeping the groups and keys of each hint whose key names it a hint (`*HINT*`), Chinese bar labels at their height (`uiSimZh`), Hint row off, the clock's ranking and its move to the mode bar, the settings rows across a restart, red and green rows (`expect:ink`: 310 x 240, 160 x 128 and 220 x 176, Day and Night, focused or not, the original look unchanged), two-value rows (Display profile, Day/Night, Theme) switching in place, the Settings grid's two pages, dual watch's calls heard in every panels class, and `expect:layout=0` on many of its frames. `run-ui` also runs `uiSimFr` scripts for French words the panels theme picks by key |
| `fontRowsTest` | Every font's glyphs read through `font_row`, borrowed rows included, hash to the `NAME_ROWS_FNV` the converter computed from the rows before it stored them |
| `uiSim --layout` (the layout check, section 7) | Every gallery class in the theme the class is set to (`sim_geom_t.panels`): `240x320i10x5` and the `-panels` classes in panels, the others in the reference theme |
| The gallery | `docs/ux/screens/<class>/`: `240x320i10x5` (the full layout, 220 x 310), `160x128-panels`, `160x128iL2T1-panels` (158 x 127), `220x176iR10-panels` (210 x 176, compact) and `320x240iR10-panels` (the full layout, 310 x 240; `docs/ux/profile-samples/` holds four renders of it, of which only `menu.png` is a gallery frame). The gallery's palette pages (`__light`, `__high_contrast`) are the reference theme's palettes, so in a panels class they show the Day palette; `__night` also sets Day/Night, so there it shows the Night palette |

<!-- SPDX-License-Identifier: MIT -->
<!-- Copyright (c) 2026 The RadioFoundry Authors -->
# The panels look

Design rationale for the panels theme, the second look beside the reference ("Original") theme. It changes how the
screens look, not what they hold: the menu tree, the keys, the settings and every task flow are the shared ones
([information-architecture.md](information-architecture.md), [task-flows.md](task-flows.md)). Each choice below is
argued from the principles in [principles.md](principles.md) (P1 to P10). How it is built: [ui.md](../spec/ui.md)
section 9.

The figures are the simulator's output at 1x. The 310 x 240 frames are in [profile-samples/](profile-samples/), the
others in the gallery ([screens/](screens/)): `240x320i10x5` is the full layout on a narrow portrait screen (220 x 310),
`160x128iL2T1-panels` the compact layout at its smallest (158 x 127).

<img src="profile-samples/home-commercial.png" width="310" alt="Commercial Home receiving a DMR call">
<img src="profile-samples/home-amateur.png" width="310" alt="Amateur Home receiving the same call">

## 1. What it is for

The reference look puts as much as it can on every screen in small, plain type. That serves a user who wants every
detail at once. The panels look serves the user who operates in the field: a glance at arm's length, gloves, sunlight
or a dark cab, a radio that is mostly used to talk on a few channels. It trades density for legibility and for a
fixed place for each kind of information (P5), and it keeps every function: nothing is hidden by the look or by the
Home layout (P1, P10).

## 2. Rounded panes

Every screen is built from rounded, tinted panes: the status strip, each list row and grid tile, the soft key bar,
and on Home the mode bar and the channel pane, all on a background that shows between them.

- **Regions you can find without reading.** A pane is a region with one job (P5). The strip is always the top pane and
  the soft key bar always the bottom one, on every screen, so the eye goes to the same place for the same answer.
- **Rows that separate themselves.** A gap between two row panes separates the rows better than a line or more
  spacing would, so rows can be large (28 px on 310 x 240, five rows) and still read as a list.
- **Focus you can't miss.** The focused row is filled and has a solid accent bar at its rounded left end: a shape, not
  only a color, so it reads in sunlight, at night and to a color-blind user (P5). The bar is drawn, not a "|"
  character, so it never shifts the text.
- **One row height everywhere.** A list never changes its rhythm from screen to screen, and the position badge "n/N"
  in the title row says how long the list is without a scroll bar.
- **One font a screen.** On the full layout (220 x 200 and up) the rows on screen are in 12x24 where every one's label
  and value fit it, short forms first; otherwise they are all in 9x18. A screen never mixes the two, and a list
  returns to 12x24 once the long row has scrolled off. A narrow screen (220 px wide) has rows of 24 px, most in 9x18.
- **Numbers stay whole.** A row too narrow for its label and value keeps a number whole, whatever its unit (a
  frequency, an ID, TG 3100, 60 s), and shortens the label at its end; a name from the codeplug is still shortened at
  its end. Where one row has to drop its value's trailing word ("146.940 FM" to "146.940", "14m ago" to "14m"), every
  row on the screen drops it, so the values line up.

## 3. The status strip

The strip is the answer to "is the radio talking or listening, and is it OK" on every screen, menus included (P2).

<img src="screens/240x320i10x5/rx_group.png" width="220" alt="Receiving a group call: signal bars in the strip, the caller at the foot of the pane">
<img src="screens/240x320i10x5/hub.png" width="220" alt="Menu: the same strip, the mode word in it">

- **The same strip on every screen.** The same marks at the same size in the same places, so a user learns it once.
  On the full layout Home's strip leaves the mode out, because Home's mode bar shows it in large type; that is the
  only difference.
- **Marks, not abbreviations.** Battery, signal, lock, GPS, unread mail, monitor, scan, roaming and privacy are drawn
  marks from one family (section 7). Words stay where a word is clearer than a picture: the mode (DMR, FM), TX and NO
  TX, IP, RX for a receive-only channel, VOX, the power letter.
- **Left is the air, right is the radio.** The left side says what is on the air: signal bars (only while something
  is received, so bars always mean "hearing something now"), the mode, roaming, TX or NO TX, the monitor, dual watch,
  VOX. The right side says the radio's own state from the edge in: battery, power, lock, GPS, the USB network, then
  the operating marks (unread mail, the privacy key, receive-only, scan).
- **A ranking, never an overlap.** A busy strip can't hold every mark. Instead of shrinking or overlapping, each
  item gets room in a fixed order of importance and the least important give way first: battery, TX / NO TX, signal,
  mode, lock, privacy key, scan, monitor, unread mail, then the GPS clock, GPS, IP, power, receive-only, VOX, dual
  watch, roaming. What PTT will do and whether the radio is OK (P2) never gives way to a convenience. Before anything
  goes, the words drop from 12x24 to 8x16.
- **The GPS clock** (Settings > Display > GPS clock, off by default) shows the UTC date and time while a fix supplies
  them. It is a convenience, so it ranks after the operating states, and on Home, where the strip is full, it moves to
  the mode bar rather than disappearing.
- **The privacy key** shows that privacy is configured, in the ink like every mark. A dimmed key under a red slash
  says the one thing worth a color: encrypted traffic the radio can't decrypt.

## 4. Home

Home answers where am I, what will PTT do, what is happening and is the radio OK (P2, P5). The panels Home answers the
first two with two large lines and keeps the rest in fixed places.

- **The channel name is the main line.** The channel's name from the codeplug is the largest text on Home, with the
  zone above it. Users program their channels with names that mean something to them ("County fire", "Local
  repeater"); the name is what they look for. In the VFO the main line is the frequency.
- **The mode bar** under the strip shows the mode in the largest font: DMR or FM decides what PTT does and how the
  radio sounds, so it gets its own bar instead of a word among the marks.
- **Two layouts, one radio.** Settings > Display > Display profile chooses how much Home shows. Both have the same
  keys, menus and functions; only Home's channel pane differs.

| | Commercial (the default) | Amateur |
|---|---|---|
| For | A radio programmed for the user, channels that each mean one talkgroup | A user who changes talkgroups, frequencies and repeaters |
| Main line | The channel name, larger | The channel name |
| Talk target | Only when it isn't the channel's own | Always, with its number |
| Details row | No | Frequency, timeslot, color code, a dot for a temporary change |

- **The talk-target rule.** On a radio programmed like a commercial fleet, a channel stands for its talkgroup: showing
  "TG 3100" under "County fire" every time adds nothing, and a line that is always there stops being read. So
  Commercial shows the talk target only when PTT would go somewhere other than the channel's own target: a target
  chosen for now, the reply window's, a one-shot call's, or the VFO's (whose main line is a frequency and names no
  target). The line appearing is itself the alert that PTT goes elsewhere (P2). Amateur always shows it, because there
  the target changes often and is part of where you are.
- **Talkgroup name first.** A name is what fits a small screen and what a user recognizes, so a radio that starts in
  the panels look starts with Talkgroup name first on ("USA · TG 3100"). The setting and the TG name / number key work
  the same in both looks.
- **Call lines that keep their place.** Two lines under a rule at the foot of the channel pane show the caller (the
  talker alias, the contact's name or the ID) and the talkgroup during a call; for a DMR call the radio doesn't play,
  the caller and the talkgroup first, then why ("Encrypted: not played", "Other TG: not played", "No codec: voice
  off"; on the 160 pixel compact classes "Encrypted", "Other TG" and "No codec", panels' own short texts, where the
  long form doesn't fit; the caller alone where the caller and the talkgroup don't fit one line), as the original
  look's call screen orders them; a P25 or NXDN caller and talkgroup, or why the call isn't
  played, a YSF caller with the distance and bearing where the call sends a position, or why the call isn't played, what is happening while transmitting (SENDING for data, WAITING, ADMITTED and ENDING on DMR, the DTMF digits
  sent on FM, else where PTT talks to, "Private call" where the target line already names the contact) with the time
  left, or what needs attention when idle (a refused PTT's reason, over both lines where one doesn't hold it, No TX
  frequency). They say what the original look's
  call screen and activity row say, in the same words. They keep their place, so nothing above them moves when a call
  comes in: the main line stays where the eye left it.
- **Two volume bars side by side.** On a radio with two volume knobs, both bars share the soft key bar's one row,
  marked A and B; the original look stacks them on two.
- **Notes at the foot of the pane.** The full layout has no hint row, so Home's notes (a refused PTT's fix, the
  hardware option's path, No codec) take a line at the foot of Home's pane in the original look's hint font, two lines
  where one doesn't hold them.
- **Dual watch** keeps its two-pane view inside Home's frame, with the calls heard under the panes as the original look
  lists them: the newest two where the full layout has room (three in Commercial on the 220 x 310 screen) and on the
  210 x 176 compact screen, the newest one on 160 x 128 and 158 x 127. The panes' padding and the gap between them give
  way for those lines. A caller coming in is named in their pane in both profiles. With two receivers the compact line says "A and B receiving". Trunked and single-frequency repeater channels keep
  their own operating views under the same strip and Home's bar (Menu, and the unlock sentence while the keys are
  locked), since they show states (the control channel, the grant) a
  channel Home has no place for.

## 5. The 3x3 grids

<img src="profile-samples/menu.png" width="310" alt="Menu: a 3x3 grid in the keypad's order">
<img src="screens/240x320i10x5/quick_dmr.png" width="220" alt="Quick settings: a 3x3 grid of tiles">

Menu and Quick settings are 3 x 3 grids of tiles laid out like the number keys: 1 2 3 on the top row, 7 8 9 on the
bottom. The position of a tile on the screen is the position of its key on the keypad, so the screen teaches the key
and the key confirms the screen (P1, P6). Each tile keeps its digit in every build and on every radio, so muscle memory
carries over. Up and Down follow the numbers.

On the full layout a grid's title moves into the soft key bar (section 6), so its tiles take the title row's room and
the hint row's. A grid is 3 x 3 where the screen holds three columns of nine 9x18 characters, each column as wide as
its widest word ("Programming" on one line). A narrower screen (220 px wide) shows two columns, and the digits still
open their entries. Tile labels are in 9x18.

- **Menu tiles** have an icon, the digit and the label, and a value where one helps (Messages "1 new"). Zones shows
  no value: Home already shows the zone, and the tile has more use for room than for a repeat. Scan & Roam shows none
  either, because the strip shows a running scan.
- **Quick tiles** have their name in whole words (Brightness, Color code, TX frequency) in 9x18 and their value in
  12x24 under the digit, between arrows while it edits. A typed TX frequency shows in its tile as it is typed.
- **Settings' first level** is two columns of three tiles on two pages, because its nine groups, Radio info and Find
  don't fit a 3 x 3 page and a two-line label ("Security & keypad lock") needs the width. The first page holds 1 to 6;
  the second 7, 8 and 9 (Power) down the left column and Radio info and 0 Find on the right. The bar says which page
  is shown ("Settings 1/2").

## 6. The hint row and the soft key bar

<img src="profile-samples/settings-night.png" width="310" alt="Settings at night: Open and Back on the soft key bar, the page in its middle">

- **Labels that name the action.** On the full layout the bar's left label is what OK does on this screen (Select in
  lists, menus and confirmations, Change on a settings row, Open, Talk, Save, Send, Tune; Menu on Home) and the right
  label what Back does (Back, Cancel, Undo, Stop scan, Keep editing; on Home, the right soft key's function where it
  has a label). Each sits under the key it names. A word is read at a glance and says what will happen before the
  press (P8). Labels are in 16x32, or 12x24 where 16x32 doesn't fit or 12x24 leaves the middle more room; then a
  shorter word (Keep editing to Resume, Acknowledge to Confirm, Monitor off to Stop), and only then is the right label
  cut. Chinese labels are at the CJK glyphs' height, 16 px.
- **The middle says only what the labels can't.** Between the labels the bar shows the hint's other groups: "0-9
  find", "# more", "Hold OK save", "PTT talk". They are in 12x24, else 9x18 (never 8x16 for Latin text), and the last
  groups go whole where they don't fit. The labels already name what OK and Back do, so nothing is said twice (P9).
  The full layout has no hint row, so no list gives up a row to it.
- **Grids show their title there.** Menu, Settings (with its page, "Settings 1/2") and Quick put their title in the
  bar's middle, with Hint row on or off.
- **Hint row off hides the middle.** The labels stay, because they are how the two soft keys are labeled, and lists
  don't gain a row.
- **The compact layout keeps its hint row.** Under 220 x 200 the bar says "OK" and "Back" and the 8x16 hint row above
  it lists the other keys and what OK or Back do when it isn't their usual job: "OK save  Back cancel" in a value
  editor, "Back stop scan", "OK send". A plain "OK open" in a list repeats the bar, so it isn't shown. A long hint
  drops its last groups whole, then uses the screen's whole width, then is cut at its end, never in its middle. Hint
  row off hides the row, and a list gains a row there.
- **Keys locked.** Home's bar says how to unlock the keys in large text, in place of the labels, because nothing else
  works until then (P8: a press that does nothing explains itself).
- **Instructions over an alarm color.** The emergency screen is red to the edges. On the full layout its bar says
  Acknowledge and Hide; on the compact layout its "OK acknowledge  Back hide" sits on the pane's own ground in the body
  text's ink, as readable as any body text in Day and Night.
- **A toast over the last row.** A two-line toast lies over the last row and hides it whole, rather than covering half
  of it.
- **The same in every language.** The labels' words are the look's own, picked by the action the screen declares, and
  which key a hint group names is read from its structure (a group that starts with OK or Back), never from
  translated words, so the bar is right in every language.

## 7. The icon family and what color means

- **One family.** Every icon on a tile and the strip's pictured marks (lock, GPS, unread mail, monitor, scan,
  roaming, the privacy key) are drawn on one grid (a 24 px canvas, 20 px of ink, 2 px strokes) in one ink. The signal
  bars and the battery are drawn in code at the strip's scale, in the same ink. Icons that share a stroke and a size
  read as a set and don't compete with the text.
- **Pictures for meaning, drawn for this radio.** A person for Contacts, an envelope for Messages and unread mail, a
  clock for the call log, a folder for Zones, the zigzag for Scan (the same mark as in the strip), a pin for Location
  and GPS, two opposite arrows for Connections, a gear for Settings, sliders for Programming; in Settings a monitor, a
  bell, headphones (not a speaker, which is the monitor's mark), a handset, a tuning dial, a key, a padlock, a keypad,
  the strip's full battery for Power, an "i" and a magnifier for Find.
  Each is drawn from first principles for this firmware.
- **Color only where it means something** (P5). Marks and icons are in the palette's ink, the focused tile's icon in
  the accent. Red is TX (and the time left while transmitting), the slash over the privacy key and a low battery;
  amber is something to act on (NO TX, a line that needs attention, an unread count, a typed or temporary value); the
  accent marks a number being edited (the value editor's markers, the frequency trim being typed); the privacy blue
  names a caller. There are no decorative tints, so a color always carries news,
  and every color cue also has a word or a shape.
- **Bright red for a choice that removes something.** Yes, discard; Yes, delete; Yes, reset; Remove from zone; Delete
  zone; Start new (over another firmware's codeplug); a zone offer's Reject. The red stays on the focused row, in both
  layouts (Day #CC0000, Night #FF6060), so the choice that can't be taken back looks different from the safe one (P7).
- **Bright green for a changed value.** A value an editor changed and hasn't stored yet (the channel editor, the
  contact editor, Programming > Hardware) is green, kept on the focused row (Day #007018, Night #60E070). Red read as
  a wrong value; green says "changed, not saved". The reference look keeps its own colors for both.

## 8. Day and Night

Settings > Display > Day/Night chooses between two palettes made for the look:

- **Day** is dark ink on a light blue-gray, for sunlight, where a dark screen mirrors the sky.
- **Night** is light ink on a dark blue-gray, for a dark cab or a night shift, where a bright screen dazzles.

Both keep the same meanings: the same ink for marks, red for TX, amber for warnings, the accent for focus. They are
one choice of two, not a palette list, because the look is tuned for these two conditions. The reference look keeps
its own Colors, Highlight color and Filled status bar settings, which the panels look doesn't need.

## 9. Large text

Large text works in both layouts (P10). It draws the talk target larger and leaves out the details row, and Amateur's
channel name takes the size Commercial already uses. The zone and the call lines keep their size, so a Commercial
channel that shows no talk target looks the same with it on. On the full layout's lists it draws labels in 16x32
(else 12x24, again one font for the screen) with 12x24 values: four rows of 35 px on 310 x 240.

The font rule: a text is never smaller than the original look's font for the same element on that display, and
slightly larger where it fits. On the 240 px class the original look draws lists, labels, the hint row and Quick's
names in 9x18 and Quick's values and titles in 12x24, so the full layout never goes below those. Throughout the look
no text is smaller than 8x16; a label that doesn't fit takes a shorter word or is shortened at its end (P5).

## 10. Small screens: the compact layout

<img src="screens/160x128iL2T1-panels/home_dmr.png" width="160" alt="Compact Home: the mode in the strip, no mode bar">
<img src="screens/160x128iL2T1-panels/rx_group.png" width="160" alt="Compact Home during a call: the call lines replace the target">
<img src="screens/160x128iL2T1-panels/hub.png" width="160" alt="Compact Menu: icon and digit tiles, the focused tile named in the title row">
<img src="screens/160x128iL2T1-panels/quick_dmr.png" width="160" alt="Compact Quick: values in the tiles, the focused tile's name in the title row">

On a display under 220 pixels wide or under 200 high (down to 158 x 127) the panels look keeps its rules and gives up room, not legibility:

- **Text stays 8x16.** Every list, title, bar and hint is in 8x16, Home's channel name in 12x24. The strip is 18 px,
  rows and the bar 18 px, the icons a 0.8x set drawn from the same pictures.
- **Home** has no mode bar (the mode goes back into the strip) and no hint line. The call lines take room only during
  a call, over the target and details lines, so both Commercial and Amateur fit whole and the channel name never moves.
- **The grids keep the keypad.** Menu and Settings tiles show only their icon and digit, Quick tiles only their value;
  the title row names the focused tile and its value. The grid still maps to the keys, which is what the grid is for.
- **A list gets the hint row's room** when the row has nothing to say, for one more row. So do the GPS pages with
  Hint row off.
- **A confirmation shows its whole text first.** Where a confirmation's text doesn't fit above its choices, it comes
  on a page of its own, as a long message's Full message page does; OK turns to the next page, then from the last one
  shows the choices. A consequence such as "This can't be undone" is read before the choice, never cut or skipped (P7).
  Each page adds one press before the choices, an exception to the confirmations' press budgets
  ([task-flows.md](task-flows.md#confirmations-whose-text-doesnt-fit-above-their-choices)). The full layout does the
  same where a text doesn't fit, most often for a long zone offer.
- **The position stays a pair.** The GPS Status and Grid pages show latitude and longitude together, ahead of the
  satellite count where all three don't fit; the Signal page keeps its bars, its satellite numbers giving way first.
- **A long value leaves its label room.** A value too long for its row is shortened at its end before it covers the
  row's label.
- **The focused row slides.** A label too long for its row rests shortened, then slides sideways to show its end, then
  rests again. Only the focused row moves, only in a list, and only where the text doesn't fit; Home never scrolls
  text (P5).
- **No GPS clock.** The strip has no room for it beside the operating states, and Home has no mode bar to move it to.
  Settings > Display leaves out its row, which would do nothing here: the one row a layout hides.
- **Shorter words before cut words.** Labels have short forms written for narrow screens ("Links" for Connections on a
  tile, "Profile" for Display profile in a row, "Hold \* to unlock" on the locked bar), each a whole word in every
  language.

## 11. What the look does not change

The task flows, press budgets and the crawler's rules (`uiFlowTest`, [usability-tests.md](usability-tests.md)) are
the same in both looks, because the look changes no key and no menu. Settings > Display puts the look's own rows
first, then Brightness and Backlight, then Language and the Theme row where a radio offers both looks, so every flow
through it stays within its budget in either look; `uiFlowTestPanels` runs the Display flows in both looks on every
color display class. Find, the back stack, banners, the talk target's
lifetimes, temporary changes and their dot, and every setting behave as in the reference look. A radio offers the
panels look where its display can draw it, as the default or as a choice in Settings > Display > Theme
([feature-matrix.md](../feature-matrix.md)).

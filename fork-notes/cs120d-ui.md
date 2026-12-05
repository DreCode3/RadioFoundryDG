<!-- SPDX-License-Identifier: MIT -->

# CS120D: the 128 x 32 UI (decided)

The user's decisions for the CS120D's 128 x 32 one-bit display (ST7567), Dec 3-4, 2026. The menu names and settings
groups are the Panels theme's ([gui-plan.md](gui-plan.md)), merged into `radio/cs120d` on Dec 4, 2026. Mockups,
glyph sources and the font tuning tools are outside git, in `../CS120D UI mockups/` beside the checkouts.

## Layout

Two rows: the status row (rows 0-13, text baseline 11) and one large line (rows 16-31, baseline 28).

| Screen | Status row | Large line |
|---|---|---|
| Standby | The mode only, plus the standing marks and battery | The channel name |
| Receive, DMR | Signal bars and the channel name. No RX tag: the audio says it. Standing marks hide during the call, except privacy and battery | The caller |
| Receive, FM | Signal bars and "FM" (the channel name is not repeated) | The channel name |
| Transmit | A reverse "TX" tag, the channel name and the timer | The talk target, then a timeout line |

- No timeslot on Home or during receive.
- **Caller**: one name only, in this order: a local contact, the downloaded ID database (only when there is no local
  contact), the talker alias, the ID.
- **Info key** steps through channel, frequency, talk group, zone, timeslot and color code.
- **Scan and roam** have their own icons: a zigzag for scan, the GUI branch's ring with a dot for roaming. Each shows
  in the status row while active. While scan is camped on a channel the signal bars come back, with a small scan mark
  kept at the right. The menu's Scan & Roam entry keeps the zigzag.
- **Battery**: option A, three dots one row high with a 1 px gap from the outline.
- **Long labels**: labels over 16 characters get a short alternate (Keypad lock).
- Every "more ideas" item from the mockups is kept.

## Menu

Folder style: the icons in one row on the status row, the focused item's title on the large line. Left and right
move the focus box; in a folder of more than 9 icons the row shifts by one icon at the edge. The parent's icon stays
at the left inside a folder (default; the user hasn't been asked). The icons are the GUI branch's family redrawn at
13 x 13, changed where a shape doesn't survive the size.

## Font

From the X.org Adobe Helvetica bitmaps, 100 dpi (permissive license; keep its notices), renamed: the firmware must not
use the Helvetica name.

- Status row: regular (helvR08), nearly as drawn; only `a` is retouched.
- Large line: bold (helvB10), hand-tuned for roundness and clarity (round letters, diagonals, digits).
- Both are proportional: the firmware's `font_t` (fixed width today) needs per-glyph widths.

## Open

- The bring-up image's bench results (keys, switch codes, battery, POW_DET, orientation, flash ID).
- Implementation: the 128 x 32 Panels layout and the proportional font.

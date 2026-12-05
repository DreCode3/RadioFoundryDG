# SPDX-License-Identifier: MIT
# Copyright (c) 2026 The RadioFoundry Authors
"""Exercise the display profiles through the native simulator's public entry points."""

import os
from pathlib import Path
import subprocess
import tempfile
import unittest
import zlib


SIM = Path(__file__).resolve().with_name("uiSim")
# The simulator with Chinese built in (make uiSimZh; run-ui builds it before this test)
SIM_ZH = Path(__file__).resolve().with_name("uiSimZh")
GEOMETRY = "320x240iR10"
# Settings > Display's panels rows: Display profile and Day/Night, each a pick list, after Theme
AMATEUR = "ok 8 1 row:Display_profile ok long:back "
NIGHT = "ok 8 1 row:Day/Night ok long:back "
GPS_CLOCK = "ok 8 1 row:GPS_clock ok "
# The panels theme's layout on the 310 x 240 drawable area: the status strip, a list's title row, one row height (five
# rows above the bar, 12x24 where a row's text fits it), a grid's tile (its icon over two lines of 9x18; three rows of
# them from the strip down, in the room of the title row and the hint row the full layout has no more), where a
# screen's content ends above the bar (HINT_Y: the full layout has no hint row) and the soft key bar's top
STRIP_H = 29
ROWS_Y = 59
ROW_H = 28
TILE_H = 57
HINT_Y = 202
BAR_Y = 204
# The panels theme's Day ink, its palette's fg RGB(23, 40, 53), as the display shows it (RGB565)
DAY_INK = bytes((16, 40, 49))


def ink_map(frame):
    """Each pixel as dark, light or between: the solid strokes, which a 16-color palette keeps whatever else the
    screen shows (only anti-aliased edges take the nearest of the colors in use)."""
    return [b"".join(b"d" if max(row[x:x + 3]) < 60 else b"l" if min(row[x:x + 3]) > 200 else b"."
                     for x in range(0, len(row), 3)) for row in frame]


def row_starts(frame, x):
    """The rows where a row panel starts in column x, between the title and the bottom row."""
    paper = frame[ROWS_Y][:3]
    column = [row[x * 3:x * 3 + 3] for row in frame]
    return [y for y in range(ROWS_Y + 1, HINT_Y) if column[y - 1] == paper and column[y] != paper]


def rgb565(c):
    """A color as the display shows it (the simulator writes RGB565 expanded to 8 bits a channel)."""
    return (c[0] >> 3) * 255 // 31, (c[1] >> 2) * 255 // 63, (c[2] >> 3) * 255 // 31


# The panels theme's ink and focus accent (core/ui/themes/panels/panels.c), Day and Night
PANELS_INK = {"": (rgb565((23, 40, 53)), rgb565((36, 79, 136)), rgb565((53, 78, 101)), rgb565((189, 41, 41))),
              "night": (rgb565((237, 242, 247)), rgb565((152, 191, 231)), rgb565((180, 194, 209)),
                        rgb565((255, 119, 119)))}


def near_segment(p, a, b, tol=50):
    """p within tol of the colors between a and b: one of them, or an anti-aliased blend of the two (on a 16-color
    display an edge takes the nearest color in use, so the blends are loose)."""
    d = [b[i] - a[i] for i in range(3)]
    n = sum(v * v for v in d) or 1
    t = max(0.0, min(1.0, sum((p[i] - a[i]) * d[i] for i in range(3)) / n))
    return sum((p[i] - a[i] - t * d[i]) ** 2 for i in range(3)) <= tol * tol


def pixel(frame, x, y):
    return tuple(frame[y][x * 3:x * 3 + 3])


def panel_runs(frame, x, start=ROWS_Y):
    """The rows of each panel crossing column x, from start (a list's: below the title; a grid's: STRIP_H) to where the
    content ends above the bar: (top, bottom) inclusive."""
    paper, runs, top = pixel(frame, 0, start), [], None
    for y in range(start, HINT_Y):
        inside = pixel(frame, x, y) != paper
        if inside and top is None:
            top = y
        if not inside and top is not None:
            runs.append((top, y - 1))
            top = None
    return runs


class PrototypeTest(unittest.TestCase):
    def test_right_soft_key_opens_quick_only_on_home(self):
        self.run_script("back expect:screen=home ok 8 8 up up "
                        "expect:focus=Right_soft_key ok down down ok expect:shows=Quick "
                        "back expect:screen=settings back expect:screen=hub "
                        "back expect:screen=home back expect:screen=quick back expect:screen=home "
                        "reboot back expect:screen=quick back expect:screen=home "
                        "quick expect:screen=quick")

    def test_home_footer_follows_the_right_soft_key_assignment(self):
        settings = "ok 8 8 up up "
        home = "back back back "
        self.run_script("expect:shows=Back expect:hides=*_Quick " +
                        settings + "ok down down ok " + home + "expect:shows=Quick expect:hides=*_Quick "
                        "expect:shows=Menu expect:hides=OK_Menu expect:layout=0 "
                        "ok expect:bar=Open|Back|Menu")
        self.run_script(settings + "ok down down down down ok " + home +
                        "expect:shows=Power_level expect:layout=0 long:dualkey wait:2000 "
                        "expect:dual=1 expect:shows=Power_level expect:layout=0 "
                        "gui:original expect:shows=Power_level")
        for profile in ("", AMATEUR):
            frame = self.render_frame(profile + settings + "ok down ok " + home +
                                      "expect:shows=Menu expect:hides=OK_Menu "
                                      "expect:hides=Nothing expect:hides=Quick expect:layout=0")
            self.assertTrue(all(row[570:870] == row[570:573] * 100 for row in frame[208:230]))

    def render_frame(self, script, sim=SIM, lang=None):
        with tempfile.TemporaryDirectory() as temp:
            image = Path(temp) / "frame.png"
            env = dict(os.environ, UI_LANG=lang) if lang else None
            subprocess.run([sim, "--geom", GEOMETRY, "--scale", "1", "--out", image,
                            "--script", script], check=True, capture_output=True, timeout=15, env=env)
            png = image.read_bytes()
        offset, compressed = 8, bytearray()
        while offset < len(png):
            size = int.from_bytes(png[offset:offset + 4], "big")
            if png[offset + 4:offset + 8] == b"IDAT":
                compressed.extend(png[offset + 8:offset + 8 + size])
            offset += size + 12
        # The native simulator exports unfiltered RGB frames.
        pixels = zlib.decompress(compressed)
        stride = 310 * 3 + 1
        return [pixels[start + 1:start + stride] for start in range(0, len(pixels), stride)]

    def test_home_signal_bars_follow_reception_in_both_profiles(self):
        # The bars sit at the strip's left end and push the mode word right: the strip's start differs from idle's.
        for select in ("", AMATEUR):
            with self.subTest(profile=select or "commercial"):
                idle = self.render_frame(select)

                def meter(script):
                    frame = self.render_frame(select + script)
                    return any(frame[y][5 * 3:34 * 3] != idle[y][5 * 3:34 * 3] for y in range(STRIP_H - 1))

                self.assertTrue(meter("fmrx"), "an active FM signal must draw bars")
                self.assertFalse(meter("fmrx fmrxend"), "the last RSSI sample must not leave bars behind")
                self.assertTrue(meter("rx:9991234,3100,g,Morgan_Reed"), "a DMR call must draw bars")
                self.assertFalse(meter("rx:9991234,3100,g,Morgan_Reed rxend"))
    def test_gps_pin_has_an_antialiased_tip_in_both_profiles(self):
        for select in ("", AMATEUR):
            before = self.render_frame(select)
            fixed = self.render_frame(select + "gps:fix")
            rows = [[fixed[y][x * 3:x * 3 + 3] for x in range(240, 272)
                     if fixed[y][x * 3:x * 3 + 3] != before[y][x * 3:x * 3 + 3]]
                    for y in range(STRIP_H - 1)]
            tip = next(row for row in reversed(rows) if row)
            self.assertLessEqual(len(tip), 3)
            self.assertTrue(all(0 < max(pixel) < 230 for pixel in tip))
    def test_profile_day_uses_vertical_battery_and_black_receive_only_mark(self):
        frame = self.render_frame("rxonly:on")
        idle = self.render_frame("")

        def black(x, y):
            return frame[y][x * 3:x * 3 + 3] == DAY_INK

        battery = [(x, y) for y in range(STRIP_H) for x in range(285, 308) if black(x, y)]
        xs, ys = zip(*battery)
        self.assertLess(max(xs) - min(xs), max(ys) - min(ys))
        # The receive-only mark is in the strip, with the operating marks: the word RX, in the ink
        receive_only = {(x, y) for y in range(STRIP_H) for x in range(120, 285)
                        if black(x, y) and idle[y][x * 3:x * 3 + 3] != DAY_INK}
        self.assertTrue(receive_only)
        self.run_script("rxonly:on expect:shows=RX expect:layout=0")
    def test_monitor_uses_separate_speaker_and_sound_wave(self):
        idle = self.render_frame("")
        monitor = self.render_frame("mon wait:3000")
        # In the strip, at its left end on Home (Home's strip has no mode word: the mode bar has it)
        pixels = {(x, y) for y in range(STRIP_H) for x in range(5, 200)
                  if monitor[y][x * 3:x * 3 + 3] == DAY_INK and idle[y][x * 3:x * 3 + 3] != DAY_INK}
        left = min(x for x, _ in pixels)
        # A solid cone with a stem on the left and a separate wave on the right.
        self.assertGreaterEqual(sum(x == left + 8 for x, _ in pixels), 10)
        self.assertFalse(any(x == left + 10 for x, _ in pixels))
        self.assertTrue(any(x >= left + 12 for x, _ in pixels))

        # Look for an intermediate edge color around the speaker's native pixels.
        edges = [monitor[y][x * 3:x * 3 + 3] for y in range(STRIP_H)
                 for x in range(left, left + 19)
                 if monitor[y][x * 3:x * 3 + 3] != idle[y][x * 3:x * 3 + 3]]
        self.assertTrue(any(0 < max(edge) < 220 for edge in edges))
    def test_talkgroup_is_larger_and_home_text_holds_position_during_rx(self):
        # The main line is the channel's name; a call adds its lines below a rule and moves nothing above them.
        call = "rx:9991234,3100,g,Morgan_Reed expect:centered=Morgan_Reed expect:layout=0"
        commercial = self.render_frame("expect:centered=COUNTY_DMR")
        amateur = self.render_frame(AMATEUR + "expect:centered=COUNTY_DMR")

        def main_rows(frame):
            # The main line's ink: the second run of inked rows in the channel pane, below the zone line's
            ink = [sum(frame[y][x * 3] < 120 for x in range(40, 270)) >= 6 for y in range(58, 150)]
            runs, y = [], 0
            while y < len(ink):
                if ink[y]:
                    start = y
                    while y < len(ink) and ink[y]:
                        y += 1
                    runs.append(y - start)
                y += 1
            return runs[1]

        self.assertGreaterEqual(main_rows(commercial), 30)
        self.assertGreater(main_rows(commercial), main_rows(amateur))
        for idle, receiving in ((commercial, self.render_frame(call)),
                                (amateur, self.render_frame(AMATEUR + call))):
            # The indexed palette can shift antialiased edge colors by one 4-bit step.
            self.assertLessEqual(max(abs(a - b) for idle_row, rx_row in zip(idle[STRIP_H:148], receiving[STRIP_H:148])
                                     for a, b in zip(idle_row, rx_row)), 17)
    def test_home_strip_is_the_strip_of_every_screen(self):
        # One status strip, a rounded pane: Home's is the menus' and the lists', pixel for pixel inside the pane, in
        # both layouts and palettes (around it is each screen's own color: Home's gutter, a list's background)
        # Home's strip has no mode word (its mode bar has the mode): compared right of the mode word
        def pane(frame):
            return [row[60 * 3:300 * 3] for row in frame[3:STRIP_H - 2]]
        for profile in ("", AMATEUR):
            for theme in ("", NIGHT):
                with self.subTest(profile=profile or "Commercial", theme=theme or "Day"):
                    home = self.render_frame(profile + theme + "gps:fix expect:layout=0")
                    for screen in ("ok", "ok 8", "ok 8 1", "ok 1", "quick"):
                        frame = self.render_frame(profile + theme + "gps:fix " + screen + " expect:layout=0")
                        self.assertEqual(ink_map(pane(frame)), ink_map(pane(home)), screen)
                        # The pane's rounded corner: the screen's color at the very corner, the pane's inside it
                        self.assertNotEqual(frame[2][4 * 3:5 * 3], frame[10][10 * 3:11 * 3], screen)
                    # The list's strip starts with the mode word, Home's doesn't
                    def left(frame):
                        return any(max(row[x * 3:x * 3 + 3]) < 100 for row in frame[3:STRIP_H - 2]
                                   for x in range(10, 50))
                    if not theme:	# dark ink on the Day strip
                        self.assertFalse(left(home))
                        self.assertTrue(left(self.render_frame(profile + "gps:fix ok 1")))
        self.run_script("expect:shows=DMR down expect:shows=FM ok 8 expect:shows=FM")
    def test_dstar_preview_uses_full_mode_label(self):
        self.run_script("prototype:dstar_on expect:shows=D-STAR expect:layout=0 "
                        "aprstx expect:hides=D-STAR aprsend expect:shows=D-STAR "
                        "prototype:dstar_off expect:hides=D-STAR")
        for profile in ("", AMATEUR):
            with self.subTest(profile=profile or "Commercial"):
                # A list's strip: its first 80 pixels hold only the mode, in its largest font
                frame = self.render_frame(profile + "prototype:dstar_on ok 1 expect:layout=0")
                mode_rows = [y for y in range(STRIP_H - 1)
                             if any(max(frame[y][x * 3:x * 3 + 3]) < 100 for x in range(5, 80))]
                self.assertGreaterEqual(max(mode_rows) - min(mode_rows) + 1, 12)
                self.assertGreaterEqual(min(mode_rows), 1)
                # Home: the strip has no mode word, the mode bar has it in the largest font
                home = self.render_frame(profile + "prototype:dstar_on expect:layout=0")
                self.assertFalse([y for y in range(STRIP_H - 1)
                                  if any(max(home[y][x * 3:x * 3 + 3]) < 100 for x in range(5, 80))])
                bar_rows = [y for y in range(STRIP_H, 56)
                            if any(max(home[y][x * 3:x * 3 + 3]) < 100 for x in range(10, 120))]
                self.assertGreaterEqual(max(bar_rows) - min(bar_rows) + 1, 18)
    def test_home_call_lines_say_what_the_original_look_says(self):
        # Panels Home's call lines (gui-plan.md, decided Nov 28): a P25 or NXDN caller and where it goes, or why it isn't
        # played; the DMR transmit states before and after the speech goes through; the FM DTMF digits sent; a private
        # call's type, with the contact's name shown once (the target line has it, so the call line says "Private call");
        # a DMR call it doesn't play (encrypted without the key or with a privacy header, another talkgroup, no codec):
        # the caller and the talkgroup first, then why, as the original look's call screen; and data sent without PTT
        # (DMR data, an APRS beacon), in the original look's words
        cases = (
            ("rx:9991234,91,e", ["Q1ABC_Joe", "TG_91", "Encrypted"], ["Encrypted:_not_played"]),
            ("rx:9991234,91,i", ["Q1ABC_Joe", "TG_91", "Encrypted"], ["Encrypted:_not_played"]),
            ("rx:9991234,91,o", ["Q1ABC_Joe", "TG_91", "Other_TG"], ["Other_TG:_not_played"]),
            ("nocodec rx:9991234,91,g", ["Q1ABC_Joe", "TG_91", "No_codec"], ["No_codec:_voice_off"]),
            ("rx:9991234,91,g", ["Q1ABC_Joe"], ["Encrypted", "Other_TG", "No_codec"]),
            ("datatx", ["SENDING"], ["TALKING", "Private"]),
            ("aprstx", ["SENDING"], []),
            ("dlmode:p25 p25rx:3101234,7", ["ID_3101234", "TG_7"], ["not_played"]),
            ("dlmode:p25 p25rx:3101234,7,e", ["Encrypted", "TG_7"], ["3101234", "Encrypted:_not_played"]),
            ("dlmode:nxdn nxdnrx:1234,7,p", ["ID_1234", "TG_7"], ["not_played"]),
            ("dlmode:nxdn nxdnrx:1234,7,e", ["Encrypted", "TG_7"], ["ID_1234", "Encrypted:_not_played"]),
            ("pttdown txstate:wait", ["WAITING"], []),
            ("pttdown txstate:permit", ["ADMITTED"], []),
            ("pttdown txstate:ending", ["ENDING"], []),
            ("pttdown", [], ["WAITING", "ADMITTED", "ENDING", "TALKING"]),
            ("down pttdown dtmf:5551234#", ["DTMF_5551234#"], []),
        )
        compact = ("160x128iL2T1-panels", "160x128-panels")
        for geometry in (GEOMETRY, "240x320i10x5") + compact:
            for profile in ("", AMATEUR):
                for script, shown, hidden in cases:
                    whole = ""
                    if geometry not in compact:
                        # A reason not played is whole on the full layouts; the compact line takes its short form
                        # ("Encrypted"), whole: no long form's start, nothing on the screen cut
                        reason = [t for t in hidden if ":_" in t]
                        shown, hidden = shown + reason, [t for t in hidden if t not in reason]
                    elif any(":_" in t for t in hidden):
                        hidden = hidden + [t.split(":_")[0] + ":" for t in hidden if ":_" in t]
                        whole = " expect:cuts=0"
                    with self.subTest(geometry=geometry, profile=profile or "commercial", script=script):
                        self.run_script(profile + script + "".join(" expect:shows=" + t for t in shown) +
                                        "".join(" expect:hides=" + t for t in hidden) + whole + " expect:layout=0",
                                        geometry)
            private = "9 9 9 1 2 3 4 ok wait:5000 pttdown expect:txpriv=1 expect:shows=Q1ABC expect:layout=0 "
            with self.subTest(geometry=geometry, private=True):
                if geometry.endswith("-panels") and geometry != "320x240iR10-panels":
                    # the compact layout has no target line during a call: the call type and the name in the call
                    # line, the name cut at its end where both don't fit
                    self.run_script(private + "expect:shows=Private_to_Q1ABC", geometry)
                else:
                    self.run_script(private + "expect:shows=Private_call", geometry)
                    self.run_script(AMATEUR + private + "expect:shows=Private_call", geometry)
        # A long contact on the 160 px classes keeps the call type whole and the start of its name, cut at its end
        # ("Private to Christ..."), in every language
        for lang, binary, type_and_name in (("en", SIM, "Private_to_Christ"), ("es", SIM, "Privada_a_Christ"),
                                            ("it", SIM.with_name("uiSimIt"), "Privata_a_Christ"),
                                            ("fr", SIM.with_name("uiSimFr"), "pour_Christ"),
                                            ("zh", SIM_ZH, "Christ")):
            for geometry in ("160x128-panels", "160x128iL2T1-panels"):
                with self.subTest(lang=lang, geometry=geometry):
                    if not binary.exists():
                        self.skipTest(binary.name + " not built")
                    run = subprocess.run([binary, "--geom", geometry, "--script",
                                          "worst 9 9 9 9 9 9 9 ok wait:5000 pttdown expect:txpriv=1 expect:shows=" +
                                          type_and_name + " expect:layout=0"],
                                         capture_output=True, text=True, errors="replace", timeout=15,
                                         env=dict(os.environ, UI_LANG=lang))
                    self.assertEqual(run.returncode, 0, run.stdout + run.stderr)
        # On 220 x 310 a call type too wide for the line takes the smaller font before it is cut (Italian "Chiamata
        # privata")
        sim_it = SIM.with_name("uiSimIt")
        if sim_it.exists():
            run = subprocess.run([sim_it, "--geom", "240x320i10x5", "--script",
                                  "ok 8 1 row:Language ok row:Italiano ok long:back 9 9 9 1 2 3 4 ok wait:5000 pttdown "
                                  "expect:shows=Chiamata_privata expect:layout=0"],
                                 capture_output=True, text=True, errors="replace", timeout=15,
                                 env=dict(os.environ, UI_LANG="it"))
            self.assertEqual(run.returncode, 0, run.stdout + run.stderr)
        # An encrypted P25 call the radio can't play crosses out the strip's privacy key, as an encrypted DMR one does
        def slash(script):
            frame = self.render_frame(script + " expect:layout=0")
            return any(r > 140 and g < 100 and b < 100 for y in range(STRIP_H - 1)
                       for r, g, b in [frame[y][x * 3:x * 3 + 3] for x in range(150, 245)])
        self.assertFalse(slash("dlmode:p25 p25rx:3101234,7"))
        self.assertTrue(slash("dlmode:p25 p25rx:3101234,7,e"))

    def test_typed_frequency_trim_is_readable(self):
        # The number being typed in Programming > Frequency trim is in the theme's accent, readable on the pane in Day
        # and Night (it was the row highlight's fill, about 1.2:1)
        for geometry in (GEOMETRY, "240x320i10x5", "160x128iL2T1-panels"):
            for palette in ("", NIGHT):
                with self.subTest(geometry=geometry, night=bool(palette)):
                    self.run_script(palette + "trim ok 9 row:Frequency_trim ok 1 2 expect:shows=+1.2 "
                                    "expect:contrast=+1.2>=4.5", geometry)

    def test_emergency_instructions_have_body_text_contrast(self):
        # The emergency screen's "OK acknowledge  Back hide" is at least as readable as panels' body text (fg on bg:
        # 12.3:1 Day, 15.6:1 Night) where the compact layout's hint row has it over the red (it was the hint row's dim
        # ink, about 1.5:1); the full layout's bar names the two keys' actions, a shorter word where 220 px needs one
        for geometry, bar in ((GEOMETRY, "Acknowledge|Hide|"), ("240x320i10x5", "Confirm|Hide|"),
                              ("160x128iL2T1-panels", None)):
            for palette, ratio in (("", "12.3"), (NIGHT, "15.6")):
                with self.subTest(geometry=geometry, night=bool(palette)):
                    self.run_script(palette + "emergency:9991234 " + (f"expect:bar={bar} " if bar else
                                    "expect:shows=OK_acknowledge expect:contrast=OK_acknowledge>=" + ratio + " ") +
                                    "expect:layout=0", geometry)

    def test_operational_home_has_home_bar(self):
        # A single-frequency repeater or trunked channel's Home (the original look's body) has panels Home's bar: Menu
        # with Hint row on or off, and while the keys are locked the unlock sentence on the bar in place of the labels
        # (decided Nov 26), not in the hint row above an empty bar
        hint_off = "ok 8 1 row:Hint_row ok long:back "
        for geometry in (GEOMETRY, "240x320i10x5", "160x128iL2T1-panels"):
            for channel in ("sfrrpt", "t3 dlpos:3 wait:3000"):
                for hints in ("", hint_off):
                    with self.subTest(geometry=geometry, channel=channel, hints=not hints):
                        self.run_script(hints + channel + " expect:shows=Menu expect:layout=0", geometry)
                        self.run_script(hints + channel + " long:quick wait:5000 expect:locked=1 "
                                        "expect:shows=to_unlock expect:hides=Keys_locked expect:hides=Menu "
                                        "expect:layout=0", geometry)
                # A trunked call heard while locked keeps the unlock sentence, and offers no PTT reply where PTT is off
                # while locked (the radio refuses it); unlocked, the call's own hint is back
                for ptt in ("", "pttlocked:off ") if channel != "sfrrpt" else ():
                    with self.subTest(geometry=geometry, channel=channel, call=True, ptt=ptt):
                        self.run_script(ptt + channel + " long:quick wait:5000 rx:9991234,91,g expect:shows=Q1ABC "
                                        "expect:shows=to_unlock expect:hides=PTT_replies expect:layout=0", geometry)
                if channel != "sfrrpt" and geometry != "160x128iL2T1-panels":
                    self.run_script(channel + " rx:9991234,91,g expect:shows=PTT_replies", geometry)

    def test_long_value_keeps_its_label_on_compact_rows(self):
        # A translated key function wider than the compact row (French "Moniteur verrouillé", Spanish "Nombre / número
        # TG" beside "SK1") is shortened at its end so the label stays, at rest, while it slides and unfocused; nothing
        # leaves the screen (it used to start left of it and cover "SK1")
        sim_fr = SIM.with_name("uiSimFr")
        cases = ((sim_fr, "fr", "ok 8 8 row:SK1 ok row:Moniteur_verrouill\xe9 ok"),
                 (SIM, "es", "ok 8 8 row:SK1 ok row:Nombre_/_n\xfamero_TG ok"))
        for sim, lang, pick in cases:
            if not sim.exists():
                continue
            for after in ("", " wait:1600", " down"):
                with self.subTest(lang=lang, after=after):
                    script = pick + after + " expect:shows=SK1 expect:layout=0"
                    run = subprocess.run([sim, "--geom", "160x128iL2T1-panels", "--script", script.encode("latin-1")],
                                         capture_output=True, text=True, errors="replace", timeout=15,
                                         env=dict(os.environ, UI_LANG=lang))
                    self.assertEqual(run.returncode, 0, run.stdout + run.stderr)

    def test_dual_watch_lines_stay_on_screen_in_translation(self):
        # Panels' lines under the dual watch panes cut a translation too wide for them at its end (they ran off the
        # screen's edge): Spanish "No calls heard yet" on the compact layout and 220 x 310, French "Receiving on B,
        # muted" with two receivers on 220 x 310 (the simulators build these two languages in)
        sim_fr = SIM.with_name("uiSimFr")
        idle = "quick 7 ctx 3 5 ok wait:3000 "
        cases = ((SIM, "es", "160x128iL2T1-panels", idle + "expect:shows=A\xfan_no_se expect:hides=llamadas"),
                 (SIM, "es", "240x320i10x5", idle + "expect:shows=A\xfan_no_se expect:hides=llamadas"),
                 (sim_fr, "fr", "240x320i10x5", "receivers:2 " + idle + "rxa:9991234,3100,g rxb:9997777,91,g "
                  "wait:1000 expect:shows=R\xe9ception_sur_B expect:hides=sourdine"))
        for sim, lang, geometry, script in cases:
            if not sim.exists():
                continue
            with self.subTest(lang=lang, geometry=geometry):
                run = subprocess.run([sim, "--geom", geometry, "--script",
                                      (script + " expect:layout=0").encode("latin-1")],
                                     capture_output=True, text=True, errors="replace", timeout=15,
                                     env=dict(os.environ, UI_LANG=lang))
                self.assertEqual(run.returncode, 0, run.stdout + run.stderr)

    def png_frame(self, geometry, script):
        # The simulator's PNG at scale 1 as rows of RGB bytes, and its width (it writes unfiltered RGB)
        with tempfile.TemporaryDirectory() as temp:
            image = Path(temp) / "frame.png"
            subprocess.run([SIM, "--geom", geometry, "--scale", "1", "--out", image, "--script", script],
                           check=True, capture_output=True, timeout=15)
            png = image.read_bytes()
        width = int.from_bytes(png[16:20], "big")
        offset, compressed = 8, bytearray()
        while offset < len(png):
            size = int.from_bytes(png[offset:offset + 4], "big")
            if png[offset + 4:offset + 8] == b"IDAT":
                compressed.extend(png[offset + 8:offset + 8 + size])
            offset += size + 12
        pixels, stride = zlib.decompress(compressed), width * 3 + 1
        return [pixels[start + 1:start + stride] for start in range(0, len(pixels), stride)], width

    def test_compact_gps_pages_keep_the_position_and_the_bars(self):
        # The compact layout's GPS pages (8x16 rows on 158 x 127 and 160 x 128): Status and Grid show Lat and Lon
        # together (the pair ahead of Sats where all three don't fit), Hint row on or off, Hint row off using the hint
        # row's room; Signal draws its bars, a row of satellite numbers giving way first
        hint_off = "ok 8 1 row:Hint_row ok long:back "
        for geometry in ("160x128iL2T1-panels", "160x128-panels"):
            for hints in ("", hint_off):
                with self.subTest(geometry=geometry, hints=not hints):
                    self.run_script(hints + "gps:fix ok 6 1 expect:shows=42.360100_N expect:shows=71.058900_W "
                                    "expect:layout=0", geometry)
                    self.run_script(hints + "gps:fix ok 6 1 4 expect:shows=FN42li expect:shows=42_21 "
                                    "expect:shows=71_03 expect:layout=0", geometry)
                    if hints:
                        # the hint row's room holds Sats too, in its place
                        self.run_script(hints + "gps:fix ok 6 1 expect:shows=9_used expect:layout=0", geometry)
                    frame, width = self.png_frame(geometry, hints + "gps:fix ok 6 1 3 expect:layout=0")
                    # GPS satellites' blue (the light palette's), filled bars and their numbers
                    blue = sum(1 for row in frame for x in range(width)
                               if row[x * 3] < 40 and 60 < row[x * 3 + 1] < 120 and row[x * 3 + 2] > 150)
                    self.assertGreater(blue, 150)
        # Translations stay on the screen: the satellite count and the Signal page's heading (Spanish, French)
        sim_fr = SIM.with_name("uiSimFr")
        for sim, lang, hint_row in ((SIM, "es", "Ayuda_de_comandos"), (sim_fr, "fr", "Ligne_d'aide")):
            if not sim.exists():
                continue
            for script in ("gps:fix ok 6 1", "gps:fix ok 6 1 3", "ok 8 1 row:" + hint_row + " ok long:back gps:fix ok 6 1"):
                with self.subTest(lang=lang, script=script):
                    run = subprocess.run([sim, "--geom", "160x128iL2T1-panels", "--script", script + " expect:layout=0"],
                                         capture_output=True, text=True, errors="replace", timeout=15,
                                         env=dict(os.environ, UI_LANG=lang))
                    self.assertEqual(run.returncode, 0, run.stdout + run.stderr)

    def test_gps_clock_row_only_where_the_layout_draws_the_clock(self):
        # The compact layout never draws the GPS clock (no room in its strip), so Settings > Display and Find leave out
        # its row there (decided Nov 28, an exception to "no menu item is hidden by theme"); the full layouts keep it
        for geometry, shown in (("160x128-panels", False), ("160x128iL2T1-panels", False),
                                ("220x176iR10-panels", False), (GEOMETRY, True), ("240x320i10x5", True)):
            want = " expect:shows=GPS_clock" if shown else " expect:hides=GPS_clock"
            with self.subTest(geometry=geometry):
                self.run_script("gps:fix ok 8 1" + want + " expect:shows=Day/Night", geometry)
                self.run_script("gps:fix 4 7 7 expect:screen=find" + want, geometry)

    def test_reason_short_forms_are_panels_only(self):
        # The short forms of why a call isn't played are panels' own texts, taken only on the 160 px classes (decided
        # Nov 28): the full layouts keep the long reason in every language (over both lines where a P25 or NXDN one
        # doesn't fit one, the long DMR one after the caller cut at its end as before), and PTT refused for the codec says
        # so whole there. The original look keeps its words: its no-codec hint, idle, refused or on an SFR channel
        # receiving, shows the long form (cut at its end where narrow), switched to as native
        def run(binary, lang, geometry, script):
            if not binary.exists():
                self.skipTest(binary.name + " not built")
            r = subprocess.run([binary, "--geom", geometry, "--script", script], capture_output=True, text=True,
                               errors="replace", timeout=15, env=dict(os.environ, UI_LANG=lang))
            self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        sim_it = SIM.with_name("uiSimIt")
        portrait = "240x320i10x5"
        for lang, binary, script, shown in (
                ("it", sim_it, "rx:9991234,91,e", ["Q1ABC_Joe", "Cifrata:_non"]),
                ("it", sim_it, "rx:9991234,91,o", ["Altro_TG:_non"]),
                ("it", sim_it, "nocodec rx:9991234,91,g", ["Niente_codec:_voce"]),
                ("es", SIM, "rx:9991234,91,e", ["Encriptada:_no"]),
                ("es", SIM, "nocodec rx:9991234,91,g", ["dec:_voz"]),
                ("es", SIM, "dlmode:p25 p25rx:3101234,7,e", ["Encriptada:_no_se_oye", "TG_7"]),
                ("es", SIM, "dlmode:nxdn nxdnrx:1234,7,e", ["Encriptada:_no_se_oye", "TG_7"])):
            with self.subTest(lang=lang, script=script):
                run(binary, lang, portrait, script + "".join(" expect:shows=" + t for t in shown))
        for geometry in (GEOMETRY, portrait):
            with self.subTest(geometry=geometry, refused=True):
                run(SIM, "en", geometry, "nocodec pttdown expect:shows=No_codec:_voice_off expect:cuts=0 expect:layout=0")
        # A refused PTT on the full portrait layout in 8x16 before it takes both lines (its small font is 9x18): the
        # radio's own refusal whole over the two, the no-codec one and English's on one line each
        for lang, binary, script in (
                ("it", sim_it, "pttrefuse pttdown expect:shows=La_radio_ha_rifiutato expect:shows=di_trasmettere"),
                ("it", sim_it, "nocodec pttdown expect:shows=Niente_codec:_voce_off"),
                ("es", SIM, "nocodec pttdown expect:shows=dec:_voz_apagada"),
                ("en", SIM, "pttrefuse pttdown expect:shows=Radio_refused_to_send"),
                ("en", SIM, "nocodec pttdown expect:shows=No_codec:_voice_off")):
            with self.subTest(lang=lang, refused=script):
                run(binary, lang, portrait, script + " expect:cuts=0 expect:layout=0")
        original = "ok 8 1 row:Theme ok long:back "
        for lang, binary, long_start in (("en", SIM, "No_codec:"), ("zh", SIM_ZH, "无编解码器：")):
            for geometry, pick in (("160x128iL2T1-panels", original), ("160x128-panels", original), ("160x128", ""),
                                   ("160x120i5", ""), ("128x64", ""), ("320x240", "")):
                for state in ("nocodec", "nocodec pttdown", "sfrrpt nocodec rx:9991234,91,g"):
                    with self.subTest(lang=lang, geometry=geometry, state=state):
                        run(binary, lang, geometry, pick + state + " expect:shows=" + long_start)

    def test_reason_short_forms_only_on_the_160_px_classes(self):
        # Short reasons are for the two 160 px compact classes only (decided Nov 28): a compact layout on the 220 px
        # panel keeps the long forms whatever its bezel leaves of the width (196 and 190 px drawable here), cut at their
        # end where they don't fit, as the full layouts' DMR reason after the caller
        sim_it = SIM.with_name("uiSimIt")
        panels = "ok 8 1 row:Tema ok long:back "
        for geometry, pick in (("220x176i12x0", panels), ("220x176i15x0", panels), ("220x176iR10-panels", "")):
            for call, long_form in (("o", "Altro_TG:_non"), ("e", "Cifrata:_non")):
                with self.subTest(geometry=geometry, call=call):
                    self.run_sim(sim_it, "it", geometry, pick + "rx:9991234,91," + call + " expect:shows=" + long_form)
        for geometry in ("160x128-panels", "160x128iL2T1-panels"):
            with self.subTest(geometry=geometry):
                self.run_sim(sim_it, "it", geometry, "rx:9991234,91,o expect:shows=Altro_TG expect:hides=Altro_TG:_non")

    def test_ptt_refusals_follow_the_radio_core(self):
        # The simulator refuses PTT in the radio core's order and modes (radio_sm.c): an SFR repeater channel for its
        # role first, then an RX-only channel, then DMR or NXDN voice without the codec; FM needs no codec. Each with
        # its control: the same channel transmits where the reason is absent
        for script, why in (("pttdown", "none"), ("nocodec pttdown", "nocodec"),
                            ("dlmode:nxdn pttdown", "none"), ("dlmode:nxdn nocodec pttdown", "nocodec"),
                            ("sfrrpt pttdown", "sfrrpt"), ("sfrrpt nocodec pttdown", "sfrrpt"),
                            ("rxonly:on pttdown", "rxonly"), ("rxonly:on nocodec pttdown", "rxonly"),
                            ("rxonly:off nocodec pttdown", "nocodec"),
                            ("dlmode:fm pttdown", "none"), ("dlmode:fm nocodec pttdown", "none")):
            # (the rxonly token is the profile geometry's)
            others = () if "rxonly" in script else ("240x320i10x5", "160x128-panels", "220x176iR10-panels", "320x240",
                                                    "160x128")
            for geometry in (GEOMETRY, "320x240iR10-panels") + others:
                with self.subTest(script=script, geometry=geometry):
                    self.run_script(script + " expect:txdeny=" + why, geometry)

    def test_sfr_repeater_refusal_is_whole_in_panels(self):
        # A channel in its SFR repeater role keeps the reference Home in panels' frame: "Can't transmit" and the reason
        # show whole there too, in 8x16 where the layout's font runs past the edge (Spanish, Italian and French on
        # 220 x 310), never off the screen. Every panels class, every language; the compact layout's one line keeps
        # its shortened reason ("Repeater ...: PTT off"), inside the screen
        sims = (("en", SIM), ("es", SIM), ("it", SIM.with_name("uiSimIt")), ("fr", SIM.with_name("uiSimFr")),
                ("zh", SIM_ZH))
        heads = {"en": "Can't_transmit", "es": "No_se_puede_transmitir", "it": "Non_puoi_trasmettere"}
        # Italian's repair hint "Scegli un canale utente per parlare" (280 px) takes two lines on 220 x 310's hint row
        cut = {}
        for lang, binary in sims:
            for geometry in ("240x320i10x5", "320x240iR10-panels", "220x176iR10-panels", "160x128-panels",
                             "160x128iL2T1-panels"):
                with self.subTest(lang=lang, geometry=geometry):
                    script = "sfrrpt pttdown expect:txdeny=sfrrpt expect:layout=0"
                    if geometry in ("240x320i10x5", "320x240iR10-panels"):
                        script += " expect:cuts=%d expect:midcuts=0" % cut.get((lang, geometry), 0)
                        if lang in heads:
                            script += " expect:shows=" + heads[lang]
                    self.run_sim(binary, lang, geometry, script)

    def test_full_portrait_refusal_keeps_its_last_words(self):
        # On the full portrait layout (220 x 310) a reason too wide for one line even in 8x16 wraps onto the line under
        # it, so its last words show: a P25 system's French refusal ("Système en RX seule : pas de TX") and the longest
        # reasons on a repeater channel, which keeps the reference Home in panels' frame. Nothing is cut; 210 x 176
        # keeps its one line (decided Nov 28)
        cases = (("fr", SIM.with_name("uiSimFr"), "p25t:2,7,8,1,11", "de_TX"),
                 ("en", SIM, "sfrrpt pttrefuse:27 pttdown", "send_text"),
                 ("es", SIM, "sfrrpt pttrefuse:19 pttdown", "transmitir"),
                 ("it", SIM.with_name("uiSimIt"), "sfrrpt pttrefuse:19 pttdown", "trasmettere"),
                 ("it", SIM.with_name("uiSimIt"), "sfrrpt pttrefuse:9 pttdown", None))
        for lang, binary, script, end in cases:
            with self.subTest(lang=lang, script=script):
                check = " expect:layout=0 expect:cuts=0" + (" expect:shows=" + end if end else "")
                self.run_sim(binary, lang, "240x320i10x5", script + check)
        self.run_sim(SIM.with_name("uiSimFr"), "fr", "220x176iR10-panels", "p25t:2,7,8,1,11 expect:layout=0 "
                     "expect:cuts=1 expect:hides=de_TX")

    def test_panels_cuts_no_english_text_in_its_middle(self):
        # Panels' hint row keeps a row with no group left to drop whole across the screen where it fits there, else
        # cuts it at its end: on 220 x 310 a refused PTT's repair hint "Pick a user channel to talk" (216 px in 8x16)
        # was "Pick a user c...nnel to talk". Every refusal on own, repeater and trunked channels, the five panels
        # classes, English
        for geometry in ("160x128-panels", "160x128iL2T1-panels", "220x176iR10-panels", GEOMETRY, "240x320i10x5"):
            for state in ("", "sfrrpt ", "t3 "):
                for n in range(28):
                    with self.subTest(geometry=geometry, state=state, reason=n):
                        self.run_script(state + "pttrefuse:%d pttdown expect:midcuts=0" % n, geometry)
        self.run_script("sfrrpt pttdown expect:shows=Pick_a_user_channel expect:shows=to_talk expect:layout=0",
                        "240x320i10x5")

    def test_home_note_at_the_pane_foot(self):
        # On panels' full layouts Home's notes (why PTT is refused and the fix, a hardware option's menu path, no codec)
        # are a line at the foot of Home's pane, in the original look's hint font, never smaller; one line doesn't hold it
        # takes two, broken at a space or after a '>' (Italian "Menu>Programmazione>Hardware" on 220 x 310); the bar keeps
        # its two labels. Five languages
        sims = (("en", SIM, "Hardware"), ("es", SIM, "Hardware"), ("it", SIM.with_name("uiSimIt"), "Hardware"),
                ("fr", SIM.with_name("uiSimFr"), "riel"), ("zh", SIM_ZH, "Hardware"))
        for lang, binary, end in sims:
            for geometry in ("240x320i10x5", GEOMETRY):
                with self.subTest(lang=lang, geometry=geometry):
                    self.run_sim(binary, lang, geometry, "pttrefuse:18 pttdown expect:layout=0 expect:midcuts=0 "
                                 "expect:cuts=0 expect:shows=" + end)
        # Both lines on the pane's ground, above the bar
        self.run_sim(SIM.with_name("uiSimIt"), "it", "240x320i10x5", "pttrefuse:18 pttdown "
                     "expect:shows=Menu>Programmazione> expect:shows=Hardware "
                     "expect:hides=Menu>Programmazione>Hardware expect:onepaper=Menu>Programmazione> "
                     "expect:onepaper=Hardware expect:bar=Menu|Indietro|")
        self.run_sim(SIM.with_name("uiSimIt"), "it", GEOMETRY, "pttrefuse:18 pttdown "
                     "expect:shows=Menu>Programmazione>Hardware")
        self.run_script("pttrefuse:18 pttdown expect:shows=Menu>Programming>Hardware expect:bar=Menu|Back|")
        self.run_script("pttrefuse:18 pttdown expect:shows=Menu>Programming> expect:shows=Hardware "
                        "expect:bar=Menu|Back|", "240x320i10x5")
        for geometry in ("240x320i10x5", GEOMETRY):
            self.run_script("nocodec expect:shows=No_codec:_voice_off expect:bar=Menu|Back| expect:layout=0", geometry)
        # At the full layout's least height (220 x 200..202) the body makes room for the note
        panels = "ok 8 1 row:Theme ok long:back "
        for height in (200, 201, 202):
            geometry = "220x%d" % height
            with self.subTest(geometry=geometry, least=True):
                self.run_sim(SIM.with_name("uiSimIt"), "it", geometry, panels + "sfrrpt pttdown expect:layout=0 "
                             "expect:shows=parlare")
                self.run_script(panels + "sfrrpt hwopt pttrefuse:18 pttdown expect:layout=0 expect:shows=Hardware",
                                geometry)

    @unittest.skipUnless(SIM_ZH.exists(), "uiSimZh not built (make -C tests/host uiSimZh)")
    def test_original_gps_text_is_not_cut(self):
        # The compact panels layout cuts a GPS row's translation too wide for its 8x16 rows at its end; the original look
        # draws it as it always did, also where the panels theme is built and switched away from (Chinese Status: the
        # satellite count)
        for geometry, pick in (("160x128iL2T1-panels", "ok 8 1 row:Theme ok long:back "),
                               ("160x128-panels", "ok 8 1 row:Theme ok long:back "),
                               ("160x128", ""), ("160x120i5", ""), ("128x64", "")):
            with self.subTest(geometry=geometry):
                run = subprocess.run([SIM_ZH, "--geom", geometry, "--script", pick + "gps:fix ok 6 1 expect:screen=gps "
                                      "expect:cuts=0"], capture_output=True, text=True, errors="replace",
                                     timeout=15, env=dict(os.environ, UI_LANG="zh"))
                self.assertEqual(run.returncode, 0, run.stdout + run.stderr)

    def test_theme_switch_returns_to_the_theme_row(self):
        # OK on Theme switches to the other look in place, which changes the appearance rows above it in Settings >
        # Display: the focus stays on the Theme row itself, both ways, so the next OK switches Theme again and changes
        # no other setting (Large text follows Theme on the compact layout)
        for geometry in ("160x128-panels", "160x128iL2T1-panels", "220x176iR10-panels", GEOMETRY, "240x320i10x5",
                         "160x128"):
            with self.subTest(geometry=geometry):
                change = "expect:bar=Change|Back|" if geometry in (GEOMETRY, "240x320i10x5") else "expect:shows=OK_change"
                self.run_script("ok 8 1 row:Theme " + change + " ok expect:screen=group expect:focus=Theme "
                                "ok expect:screen=group expect:focus=Theme ok expect:focus=Theme", geometry)

    def test_compact_confirmations_show_their_whole_text_first(self):
        # A confirmation whose text doesn't fit whole above its choices (the compact layout's 8x16 rows) shows it on
        # pages of its own first; OK turns a page, then from the last one shows the choices (decided Nov 28), so
        # "This can't be undone" and "Back up first" are read before the choice. Back leaves; a digit picks nothing yet. The full layout's
        # confirmations hold their text above the choices: no page
        reset = "ok 9 row:Factory_reset ok "
        foreign = "foreign quick 2 long:ok "
        for geometry in ("160x128iL2T1-panels", "160x128-panels"):
            with self.subTest(geometry=geometry):
                # Down to the page's end (the knob or Down; OK goes there too), then OK to the choices
                self.run_script(reset + "expect:screen=confirm expect:confirmpage=1 expect:layout=0 down down down "
                                "expect:shows=undone expect:confirmpage=1 ok expect:confirmpage=0 "
                                "expect:focus=No,_keep_settings", geometry)
                self.run_script(reset + "back expect:screen=group", geometry)
                self.run_script(foreign + "expect:screen=codeplug-foreign expect:confirmpage=1 down down down "
                                "expect:shows=first. expect:confirmpage=1 ok expect:confirmpage=0 "
                                "expect:focus=Cancel", geometry)
                self.run_script("ok 4 ctx up up up up ok 4 expect:screen=zonedel expect:confirmpage=1 rows "
                                "expect:confirmpage=0 expect:focus=No,_keep_it", geometry)
                self.run_script("zoneoffer:9991234 ctx expect:confirmpage=1 expect:depth=1 2 expect:depth=1 "
                                "expect:confirmpage=1 rows 2 expect:depth=2", geometry)
                # The crash report's question after a restart reads whole before Send report and Not now; Crash log
                # opened from the menu is its list
                self.run_script("crash:ask wait:2500 expect:screen=crash expect:confirmpage=1 rows "
                                "expect:confirmpage=0 expect:focus=Send_report", geometry)
                self.run_script("crash:on ok 9 row:Crash_log ok expect:screen=crash expect:confirmpage=0", geometry)
                # OK pressed again before the page is drawn (keys queued while the UI was busy) turns nothing: the
                # warning shows before the choices
                self.run_script("ok 9 row:Factory_reset queued:ok,ok expect:screen=confirm expect:confirmpage=1 "
                                "expect:shows=undone", geometry)
                # A message banner over the page: OK turns nothing until it has gone and the page shows uncovered
                self.run_script(foreign + "msg:9991234,Meet_at_the_north_lot ok ok ok expect:confirmpage=1 "
                                "expect:screen=codeplug-foreign wait:9000 rows expect:confirmpage=0 expect:focus=Cancel",
                                geometry)
                # An offer withdrawn while its text is open leaves the page for the screen's empty state
                self.run_script("zoneoffer:9991234 ctx expect:confirmpage=1 zoneexpire wait:1500 "
                                "expect:confirmpage=0 expect:shows=No_share_waiting", geometry)
                self.run_script("zoneoffer:9991234 ctx ok expect:confirmpage=1 zoneexpire wait:1500 "
                                "expect:shows=No_share_waiting", geometry)
                # The choices after the last page: drawn before they take a key, so a second OK queued behind the
                # last page's sends or imports nothing; Back still leaves
                self.run_script("crash:ask wait:2500 queued:ok,ok expect:confirmpage=0 expect:crash_sends=0 "
                                "expect:focus=Send_report ok expect:crash_sends=1", geometry)
                self.run_script("crash:ask wait:2500 queued:ok,back expect:screen=home expect:crash_sends=0", geometry)
        # OK turns one page at a time: on 158 x 127 during a call (the strip takes a line) Spanish's Start new text has
        # seven lines, three a page, so its fourth ("contactos,": what it erases) shows on the second page, before
        # the choices
        self.run_script("ok 8 1 row:Language ok down ok long:back foreign quick 2 long:ok rx:9991234,91,g "
                        "expect:hides=contactos, ok expect:shows=contactos, expect:confirmpage=1 ok expect:shows=copia. "
                        "expect:confirmpage=1 ok expect:confirmpage=0", "160x128iL2T1-panels", lang="es")
        for geometry in (GEOMETRY, "240x320i10x5"):
            with self.subTest(geometry=geometry):
                self.run_script(reset + "expect:confirmpage=0 expect:shows=undone expect:focus=No,_keep_settings",
                                geometry)
                self.run_script(foreign + "expect:confirmpage=0 expect:shows=first. expect:focus=Cancel", geometry)
        # The page and the choices are the offer's that was read (its text and its serial): another offer, after the
        # choices, after the empty state, with the same text, or just before a key, is read from its first page, and
        # nothing imports it unread; a withdrawn one shows the empty state (decided Nov 28)
        z = "zoneoffer:9991234 ctx "
        for geometry in ("160x128iL2T1-panels", "160x128-panels", "220x176iR10-panels"):
            with self.subTest(geometry=geometry):
                # Replaced at the choices, or after the empty state: the page again; 1 picks nothing
                self.run_script(z + "rows zoneoffer:9995678 back expect:confirmpage=1 expect:shows=Zone_Club_net 1 "
                                "expect:depth=1 expect:zs_imports=0", geometry)
                self.run_script(z + "zoneexpire wait:1500 expect:shows=No_share_waiting zoneoffer:9995678 back "
                                "expect:confirmpage=1 1 expect:depth=1 expect:zs_imports=0", geometry)
                # The same text with a new serial is another offer too
                self.run_script(z + "rows zoneoffer:9991234 back expect:confirmpage=1 1 expect:zs_imports=0",
                                geometry)
                # Replaced between a drawn frame and the next key: that OK turns nothing, at the choices or on the page
                self.run_script(z + "rows zoneswap:9995678 queued:ok expect:confirmpage=1 expect:zs_imports=0",
                                geometry)
                self.run_script(z + "zoneswap:9991234 queued:ok expect:confirmpage=1", geometry)
                # Only the offer's text changing (its serial the same): read again too
                self.run_script(z + "rows zoneswap:9995678,same wait:1500 expect:confirmpage=1", geometry)
                # Add to zone, opened by Import, takes only the offer that was read: a newer one goes back to its page
                self.run_script("zoneoffer:9991234,c ctx rows 1 zoneoffer:9991234,c back ok expect:depth=1 "
                                "expect:zs_imports=0", geometry)
                self.run_script("zoneoffer:9991234,c ctx rows 1 ok expect:zs_imports=1", geometry)
                # The offer read through imports
                self.run_script(z + "rows 1 expect:zs_imports=1", geometry)
        for geometry in ("160x128iL2T1-panels", "160x128-panels"):
            with self.subTest(geometry=geometry):
                # A newer offer starts at its first page, also with the same text
                for src in ("9991234", "9995678"):
                    self.run_script(z + "ok expect:confirmpage=1 expect:hides=Zone_Club_net zoneoffer:" + src +
                                    " back expect:confirmpage=1 expect:shows=Zone_Club_net", geometry)
                self.run_script(z + "ok zoneswap:9995678,same wait:1500 expect:confirmpage=1 "
                                "expect:shows=Zone_Club_net", geometry)
                # Two OKs queued at the last page: the choices, nothing imported
                self.run_script(z + "ok queued:ok,ok expect:confirmpage=0 expect:zs_imports=0", geometry)

    def run_sim(self, binary, lang, geometry, script):
        if not binary.exists():
            self.skipTest(binary.name + " not built")
        run = subprocess.run([binary, "--geom", geometry, "--script", script], capture_output=True, text=True,
                             errors="replace", timeout=15, env=dict(os.environ, UI_LANG=lang))
        self.assertEqual(run.returncode, 0, run.stdout + run.stderr)

    def test_offer_choices_are_their_frames_offer(self):
        # The confirmation's page, read position and drawn choices belong to the screen they were read on: a newer
        # offer opened from another screen above it and left unread doesn't make the earlier screen's choices its own.
        # Back there, the newer offer is read from its first page (the compact layout) or its choices are drawn first
        # (the full layouts): a key before that imports nothing. An action takes the offer whose text was drawn, in
        # both looks: one replaced since is drawn before Import or Reject act
        nested = "zoneoffer:9991234 ctx rows 2 zoneexpire wait:1500 zoneoffer:9995678 ctx "
        for geometry in ("160x128iL2T1-panels", "160x128-panels", "220x176iR10-panels", GEOMETRY, "240x320i10x5"):
            with self.subTest(geometry=geometry):
                self.run_script(nested + "back queued:back,1 expect:depth=1 expect:zs_imports=0", geometry)
                self.run_script(nested + "back queued:back,ok,ok expect:depth=1 expect:zs_imports=0", geometry)
        for lang, binary in (("en", SIM), ("fr", SIM.with_name("uiSimFr")), ("zh", SIM_ZH)):
            for geometry in ("160x128iL2T1-panels", "160x128-panels", "220x176iR10-panels"):
                with self.subTest(lang=lang, geometry=geometry):
                    # Cancelled on its first page, the newer offer's page again back on the first screen: 1 imports
                    # nothing until it is read (Chinese on 210 x 176 fits whole above the choices: they are drawn)
                    self.run_sim(binary, lang, geometry, nested + "back queued:back,1 expect:depth=1 "
                                 "expect:zs_imports=0")
                    script = nested + "back back "
                    if lang != "zh" or geometry != "220x176iR10-panels":
                        script += "expect:confirmpage=1 1 expect:depth=1 expect:zs_imports=0 "
                    self.run_sim(binary, lang, geometry, script + "rows 1 expect:zs_imports=1")
        for geometry in ("160x128-panels", GEOMETRY, "320x240", "160x128"):
            with self.subTest(geometry=geometry, action=True):
                self.run_script("zoneoffer:9991234 ctx zoneswap:9995678 queued:1 expect:depth=1 expect:zs_imports=0 "
                                "rows 1 expect:zs_imports=1", geometry)
                self.run_script("zoneoffer:9991234 ctx zoneswap:9995678 queued:3 expect:depth=1 rows down down 3 "
                                "expect:depth=0 expect:toast=Offer_rejected", geometry)

    def test_fresh_choices_take_no_key_before_their_first_frame(self):
        # A confirmation's choices take a key only once they were drawn uncovered, also where its whole text fits above
        # them from the start (decided Nov 28): keys queued while the screen opened, before its first frame, pick
        # nothing; Back still leaves. The crash report's question and a channel offer, in English, French and Chinese,
        # on the compact classes and the full layouts
        sims = (("en", SIM), ("fr", SIM.with_name("uiSimFr")), ("zh", SIM_ZH))
        for lang, binary in sims:
            for geometry in ("160x128iL2T1-panels", "160x128-panels", "220x176iR10-panels", GEOMETRY, "240x320i10x5"):
                with self.subTest(lang=lang, geometry=geometry):
                    self.run_sim(binary, lang, geometry, "crash:ask queuedopen:ok,ok expect:screen=crash "
                                 "expect:crash_sends=0 rows ok expect:crash_sends=1")
                    self.run_sim(binary, lang, geometry, "crash:ask queuedopen:back expect:screen=home "
                                 "expect:crash_sends=0")
                    self.run_sim(binary, lang, geometry, "zoneoffer:9991234,c queued:ctx,3 expect:depth=1 rows down down 3 "
                                 "expect:depth=0")
                    self.run_sim(binary, lang, geometry, "zoneoffer:9991234,c queued:ctx,ok,ok expect:depth=1 "
                                 "expect:zs_imports=0")
                    self.run_sim(binary, lang, geometry, "zoneoffer:9991234,c queued:ctx,back expect:depth=0 "
                                 "expect:zs_imports=0")

    def test_offer_draw_reads_it_once(self):
        # A draw of the offer's confirmation reads the offer once and draws its page or its choices from that read:
        # withdrawn by another task right after any read, the screen shows that read or the empty state, never a
        # second read's missing text. A key reads only its serial: no more reads than frames
        for geometry in ("160x128iL2T1-panels", "160x128-panels", "220x176iR10-panels", GEOMETRY, "240x320i10x5",
                         "320x240", "160x128"):
            for n in range(1, 9):
                with self.subTest(geometry=geometry, gone_after=n):
                    self.run_script("zoneoffer:9991234 ctx zonegone:%d down down zoneexpire wait:1500 "
                                    "expect:shows=No_share_waiting" % n,
                                    geometry)
                    self.run_script("zoneoffer:9991234 ctx rows zonegone:%d down down zoneexpire wait:1500 "
                                    "expect:shows=No_share_waiting" % n, geometry)
            with self.subTest(geometry=geometry, reads=True):
                self.run_script("zoneoffer:9991234 ctx zsreads:0 down down up expect:zs_extra=0 rows zsreads:0 down "
                                "up queued:down,up expect:zs_extra=0", geometry)

    def test_wrap_is_the_same_in_a_build_with_chinese(self):
        # A build with Chinese wraps by character (ui_wrap_line's CJK path) but breaks an English or Italian line where
        # the build without it does: before a space, so the two refusals that fit two lines only with the word ending
        # at the line's end keep it there ("Encrypted channels" / "can't send text", "Canale ripetitore:" / "PTT off")
        # on both 160 px classes, in the Chinese simulator (which has Italian too)
        if not SIM_ZH.exists():
            self.skipTest("uiSimZh not built")
        for geometry in ("160x128-panels", "160x128iL2T1-panels"):
            with self.subTest(geometry=geometry, lang="en"):
                self.run_sim(SIM_ZH, "en", geometry, "pttrefuse:27 pttdown expect:shows=Encrypted_channels "
                             "expect:shows=can't_send_text expect:cuts=0 expect:layout=0")
            with self.subTest(geometry=geometry, lang="it"):
                self.run_sim(SIM_ZH, "it", geometry, "pttrefuse:17 pttdown expect:shows=Canale_ripetitore: "
                             "expect:shows=PTT_off expect:cuts=0 expect:layout=0")

    def test_compact_refused_ptt_reason_wraps_onto_two_lines(self):
        # On the 160 px classes a refused PTT's reason too wide for the call line wraps onto the second one, which
        # gives way to it (decided Nov 28): every reason (pttrefuse:<n>, the view of a radio that refused for reason
        # n) shows whole over at most two lines in every language, inside the screen, nothing cut. A word that ends
        # at the line's end stays on it where the rest would not fit the second line otherwise ("Encrypted channels" /
        # "can't send text", "Canale ripetitore:" / "PTT off" on panels' own 146 and 148 px lines). Only a text two
        # lines don't hold is cut, at its end: Italian's "La radio ha rifiutato di trasmettere"
        sims = {"en": SIM, "es": SIM, "it": SIM.with_name("uiSimIt"), "fr": SIM.with_name("uiSimFr"), "zh": SIM_ZH}
        names = {1: "rxonly", 6: "nocodec", 17: "sfrrpt", 19: "refused"}
        three_lines = {"it": (19,)}
        for lang, binary in sims.items():
            for geometry in ("160x128-panels", "160x128iL2T1-panels"):
                for n in range(1, 28):
                    with self.subTest(lang=lang, geometry=geometry, reason=n):
                        cuts = 1 if n in three_lines.get(lang, ()) else 0
                        self.run_sim(binary, lang, geometry, "pttrefuse:%d pttdown expect:txdeny=%s expect:layout=0 "
                                     "expect:cuts=%d" % (n, names.get(n, n), cuts))
                # A repeater channel keeps the reference body in panels' frame: there the reason's first line takes
                # the details row. (On 158 px that body's zone name is the one text cut, as without a refusal)
                cut = 1 if geometry == "160x128iL2T1-panels" else 0
                for n in (17, 24, 26):
                    with self.subTest(lang=lang, geometry=geometry, reason=n, body="reference"):
                        self.run_sim(binary, lang, geometry, "sfrrpt pttrefuse:%d pttdown expect:txdeny=%s "
                                     "expect:layout=0 expect:cuts=%d" % (n, names.get(n, n), cut))
        # There too what two lines don't hold is cut at its end, not in its middle (Italian's radio refusal)
        self.run_sim(sims["it"], "it", "160x128-panels", "sfrrpt pttrefuse:19 pttdown expect:txdeny=refused "
                     "expect:layout=0 expect:shows=La_radio_ha expect:shows=rifiutato_di expect:cuts=1")
        for geometry in ("160x128-panels", "160x128iL2T1-panels"):
            with self.subTest(geometry=geometry, lines=True):
                self.run_script("pttrefuse:26 pttdown expect:shows=Try_again_on_a expect:shows=DMR_channel "
                                "expect:hides=Try_again_on_a_DMR", geometry)
                self.run_script("sfrrpt pttdown expect:shows=Repeater_channel: expect:shows=PTT_off "
                                "expect:hides=TS1 expect:hides=channel:_PTT", geometry)
                # No refusal: the details row is back
                self.run_script("sfrrpt pttdown pttup wait:3000 expect:shows=TS1", geometry)
        # The 210 px compact class keeps the one line it had before the wrap (decided Nov 28): a reason too wide for it
        # is cut at its end there, the second line left alone. Italian's and Spanish's generic refusals are the ones
        # the wrap changed on that class; the 160 px classes wrap them
        for lang, binary, line, rest, second in (
                ("it", sims["it"], "La_radio_ha_rifiutato", "trasmettere", "rifiutato"),
                ("es", SIM, "La_radio_no_quiso", "transmitir", "transmitir")):
            with self.subTest(lang=lang, one_line_210=True):
                self.run_sim(binary, lang, "220x176iR10-panels", "pttrefuse pttdown expect:txdeny=refused "
                             "expect:layout=0 expect:cuts=1 expect:shows=" + line + " expect:hides=" + rest)
                self.run_sim(binary, lang, "160x128-panels", "pttrefuse pttdown expect:txdeny=refused "
                             "expect:layout=0 expect:shows=" + second)
        # One line where it fits: the 210 px compact class, the full layouts and the original look are as they were
        for geometry in ("220x176iR10-panels", "320x240iR10-panels", "240x320i10x5", "320x240", "160x128"):
            with self.subTest(geometry=geometry, one_line=True):
                self.run_script("sfrrpt pttdown expect:layout=0 expect:shows=Repeater_channel:_PTT_off", geometry)
                self.run_script("pttrefuse:11 pttdown expect:layout=0 expect:shows=Hotspot_mode:_PTT_off", geometry)

    def test_confirmation_follows_a_theme_changed_under_it(self):
        # Page or choices is decided as the confirmation is drawn, from the theme in use then (decided Nov 28): Quick
        # opens over any screen and its 0 opens Settings, so Theme can change with a confirmation still open under it.
        # Back on it in panels' compact layout its text is read from its first page, whatever the look it was opened in:
        # never a cut warning over choices that take a key. Back on it in the original look it is that look's list
        to_original = "ok 8 1 row:Theme ok long:back "
        to_panels = "quick 0 1 row:Theme ok back back back "
        for geometry in ("160x128-panels", "160x128iL2T1-panels"):
            with self.subTest(geometry=geometry):
                self.run_script(to_original + "ok 9 row:Factory_reset ok expect:confirmpage=0 " + to_panels +
                                "expect:screen=confirm expect:confirmpage=1 2 expect:factoryreset=0 "
                                "down down down expect:shows=undone rows expect:confirmpage=0 "
                                "expect:shows=Yes,_reset down ok expect:factoryreset=1", geometry)
                self.run_script(to_original + "foreign quick 2 long:ok " + to_panels +
                                "expect:screen=codeplug-foreign expect:confirmpage=1", geometry)
                self.run_script("ok 9 row:Factory_reset ok expect:confirmpage=1 quick 0 1 row:Theme ok "
                                "back back back expect:screen=confirm expect:confirmpage=0 "
                                "expect:focus=No,_keep_settings", geometry)
                # There and back: opened and read in panels, shown as the original look's list, then in panels again
                # it is measured again as it is drawn (nothing about it is new), and read again from its first page
                self.run_script("ok 9 row:Factory_reset ok rows expect:confirmpage=0 quick 0 1 row:Theme ok "
                                "back back back expect:confirmpage=0 quick 0 1 row:Theme ok "
                                "back back back expect:screen=confirm expect:confirmpage=1 down down down "
                                "expect:shows=undone", geometry)
        for geometry in ("160x128-panels", "160x128iL2T1-panels", "220x176iR10-panels"):
            with self.subTest(geometry=geometry, offer=True):
                # In the original look the 160 px classes cut its text above the choices: their first frame (2)
                cut = 0 if geometry == "220x176iR10-panels" else 2
                self.run_script(to_original + "zoneoffer:9991234 ctx expect:confirmpage=%d " % cut + to_panels +
                                "expect:confirmpage=1 1 expect:depth=1 expect:zs_imports=0 rows 1 "
                                "expect:zs_imports=1", geometry)
                # The keys queued behind the last Back reach the confirmation before its first frame in panels
                self.run_script(to_original + "zoneoffer:9991234 ctx quick 0 1 row:Theme ok back back "
                                "queued:back,1,ok,ok expect:depth=1 expect:zs_imports=0", geometry)

    def test_deciding_screens_take_no_key_before_they_are_drawn(self):
        # In every look a confirmation's choices, and Add to zone (its OK writes the codeplug at once), take a key only
        # once the screen was drawn with no banner over it since it came on top (decided Nov 28). Back still leaves.
        # The crash report's question in the original look; a channel offer's Import with a second OK queued behind it
        for geometry in ("320x240", "160x128", "240x320", "220x176"):
            with self.subTest(geometry=geometry, look="original"):
                self.run_script("crash:ask queuedopen:ok,1 expect:screen=crash expect:crash_sends=0 ok "
                                "expect:crash_sends=1", geometry)
                self.run_script("crash:ask queuedopen:back expect:screen=home expect:crash_sends=0", geometry)
                self.run_script("zoneoffer:9991234 queued:ctx,1 expect:depth=1 expect:zs_imports=0 rows 1 "
                                "expect:zs_imports=1", geometry)
                self.run_script("ok 9 row:Factory_reset queued:ok,down,ok expect:screen=confirm "
                                "expect:factoryreset=0", geometry)
        self.run_script("ok 8 1 row:Theme ok reboot crash:ask queuedopen:ok expect:screen=crash "
                        "expect:crash_sends=0 ok expect:crash_sends=1", "160x128-panels")
        offer = "zoneoffer:9991234,c ctx rows "
        for geometry in ("160x128iL2T1-panels", "160x128-panels", "220x176iR10-panels", GEOMETRY, "240x320i10x5",
                         "320x240", "160x128"):
            with self.subTest(geometry=geometry, add_to_zone=True):
                for keys in ("ok,ok", "1,ok", "1,down,down,ok", "1,2"):
                    self.run_script(offer + "queued:" + keys + " expect:depth=2 expect:zs_imports=0 ok expect:zs_imports=1",
                                    geometry)
                self.run_script(offer + "queued:1,back expect:depth=1 expect:zs_imports=0", geometry)
                # Back on it from a screen above (Quick): not before its next clear frame. Under a message banner
                # neither Import's 1 nor the list's OK acts (a row acts only uncovered); once it has gone they do
                self.run_script(offer + "1 quick queued:back,ok expect:zs_imports=0 ok expect:zs_imports=1", geometry)
                self.run_script(offer + "msg:9991234,Hi queued:1,ok expect:depth=1 expect:zs_imports=0 wait:9000 1 "
                                "expect:depth=2 msg:9991234,Hi ok expect:zs_imports=0 wait:9000 ok expect:zs_imports=1",
                                geometry)

    def presses(self, binary, lang, geometry, script):
        """The presses the simulator counted for script (its last line, "presses N")."""
        if not binary.exists():
            self.skipTest(binary.name + " not built")
        run = subprocess.run([binary, "--geom", geometry, "--script", script], capture_output=True, text=True,
                             errors="replace", timeout=15, env=dict(os.environ, UI_LANG=lang))
        self.assertEqual(run.returncode, 0, run.stdout + run.stderr)
        return int((run.stdout + run.stderr).strip().split()[-1])

    def frame_bytes(self, binary, lang, geometry, script):
        """The PNG the simulator writes after script, as bytes (the same frame gives the same bytes)."""
        if not binary.exists():
            self.skipTest(binary.name + " not built")
        with tempfile.TemporaryDirectory() as temp:
            image = Path(temp) / "frame.png"
            run = subprocess.run([binary, "--geom", geometry, "--scale", "1", "--out", image, "--script", script],
                                 capture_output=True, text=True, errors="replace", timeout=15,
                                 env=dict(os.environ, UI_LANG=lang))
            self.assertEqual(run.returncode, 0, run.stdout + run.stderr)
            return image.read_bytes()

    def test_key_bursts_pick_only_what_was_drawn(self):
        # A screen that decides acts only on what was drawn uncovered (decided Nov 28): keys queued faster than the
        # frames (the UI busy, the knob spun) never skip a line of a confirmation's text or pick a row not on screen.
        # On the pages Down scrolls no further than the first line not drawn yet, so a burst of Downs shows the page
        # OK would have (the same frame), and an OK and a 1 queued behind it turn and import nothing. A Down queued
        # past the rows on screen, or a digit for a row below them, focuses that row and shows it, and the next key
        # picks it. Five languages, the compact classes and the full layouts, both looks (the narrow original classes
        # read the text after their first frame); checks by row place, so they hold in every language
        sims = (("en", SIM), ("es", SIM), ("it", SIM.with_name("uiSimIt")), ("fr", SIM.with_name("uiSimFr")),
                ("zh", SIM_ZH))
        original = "ok 8 1 row:Theme ok long:back "
        burst = "queued:" + ",".join(["down"] * 12)
        # Large text and a call's strip leave three pages of the longest offer on the 160 px classes (two in Chinese):
        # a burst from the first page used to land on the last, the middle page (the sender's ID) never drawn
        busy = "ok 8 1 row:Large_text ok long:back rx:9991234,91,g zoneoffer:9991234,long ctx "
        for lang, binary in sims:
            for geometry in ("160x128-panels", "160x128iL2T1-panels"):
                with self.subTest(lang=lang, geometry=geometry, burst=True):
                    page2 = self.frame_bytes(binary, lang, geometry, busy + "ok")
                    self.assertEqual(self.frame_bytes(binary, lang, geometry, busy + burst), page2)
                    self.assertEqual(self.frame_bytes(binary, lang, geometry, busy + burst + ",ok"), page2)
                    # Every key of the burst is pressed, the 1 at its end included
                    self.assertEqual(self.presses(binary, lang, geometry, busy + burst + ",ok,1"),
                                     self.presses(binary, lang, geometry, busy + burst + ",ok") + 1)
                    self.run_sim(binary, lang, geometry, busy + burst + ",ok,1 expect:confirmpage=1 "
                                 "expect:zs_imports=0 rows 1 expect:zs_imports=1")
                    # A page drawn under a banner isn't read: Downs pressed while a message covers the text stop at
                    # the first line not read, as OK after the banner shows
                    covered = busy + "msg:9991234,Hi " + "down " * 12 + "wait:9000"
                    self.assertEqual(self.frame_bytes(binary, lang, geometry, covered),
                                     self.frame_bytes(binary, lang, geometry, busy + "msg:9991234,Hi wait:9000 ok"))
                    # A replacement offer is read from nothing: an offer read to its choices, swapped and its first
                    # page drawn, then a burst stops on the page with the new sender's name, and OK and 1 queued
                    # behind it import nothing (English: the sender's page is the second there)
                    if lang == "en":
                        self.run_sim(binary, lang, geometry, busy + "ok ok zoneswap:9995678 wait:1500 " + burst +
                                     " expect:shows=Maximilia queued:ok,1 expect:zs_imports=0")
            # The original look on 128 x 64 (two pages there): its first frame, then the text's pages the same way
            for geometry in ("128x64",):
                with self.subTest(lang=lang, geometry=geometry, burst=True, look="original"):
                    open_ = busy + "expect:confirmpage=2 ok "
                    page2 = self.frame_bytes(binary, lang, geometry, open_ + "ok")
                    self.assertEqual(self.frame_bytes(binary, lang, geometry, open_ + burst), page2)
                    self.assertEqual(self.presses(binary, lang, geometry, open_ + burst + ",ok,1"),
                                     self.presses(binary, lang, geometry, open_ + burst + ",ok") + 1)
                    self.run_sim(binary, lang, geometry, open_ + burst + ",ok,1 expect:zs_imports=0 rows 1 "
                                 "expect:zs_imports=1")
        hidden = 0
        geometries = ("160x128iL2T1-panels", "160x128-panels", "220x176iR10-panels", GEOMETRY, "240x320i10x5",
                      "128x64", "160x120i5", "160x128", "220x176", "240x320", "320x240")
        for lang, binary in sims:
            for geometry in geometries:
                looks = ("",) if "panels" not in geometry and not geometry.endswith("i10x5") else ("", original)
                for look in looks:
                    with self.subTest(lang=lang, geometry=geometry, look=look or "native", rows=True):
                        # Use anyway (the third choice) reached by two queued Downs: where the choices' first frame
                        # didn't draw it, the OK behind them shows it focused and writes nothing; the next OK uses
                        # it (no question at the next save). Where it was drawn the OK picks it at once
                        foreign = look + "foreign quick 2 long:ok rows "
                        then = "expect:screen=quick expect:writes=0 long:ok expect:writes=1"
                        try:
                            self.run_sim(binary, lang, geometry, foreign + "expect:shownrow2=0")
                            self.run_sim(binary, lang, geometry, foreign + "queued:down,down,ok "
                                         "expect:screen=codeplug-foreign expect:writes=0 expect:focusrow=2 "
                                         "expect:shownrow2=1 expect:focusdrawn=1 ok " + then)
                            hidden += 1
                        except AssertionError:
                            self.run_sim(binary, lang, geometry, foreign + "expect:shownrow2=1 queued:down,down,ok " +
                                         then)
                        # Reject (3) on an offer whose Reject row wasn't drawn: shown and focused first, then 3 again
                        # rejects it
                        offer = look + "zoneoffer:9991234 ctx rows "
                        try:
                            self.run_sim(binary, lang, geometry, offer + "expect:shownrow2=0")
                            self.run_sim(binary, lang, geometry, offer + "3 expect:depth=1 expect:zs_pending=1 "
                                         "expect:focusrow=2 expect:shownrow2=1 expect:focusdrawn=1 3 expect:depth=0 "
                                         "expect:zs_pending=0")
                            hidden += 1
                        except AssertionError:
                            self.run_sim(binary, lang, geometry, offer + "expect:shownrow2=1 3 expect:depth=0 "
                                         "expect:zs_pending=0")
        self.assertGreater(hidden, 0)
        # A row drawn only under a banner isn't drawn: Use anyway reached by Downs while a message covers the choices
        # takes no OK until a frame without the banner shows it
        for geometry in ("128x64", "160x128-panels"):
            with self.subTest(geometry=geometry, banner=True):
                self.run_script("foreign quick 2 long:ok rows expect:shownrow2=0 msg:9991234,Hi queued:down,down "
                                "wait:200 ok expect:screen=codeplug-foreign expect:writes=0 wait:9000 "
                                "expect:screen=codeplug-foreign expect:focusrow=2 expect:shownrow2=1 ok "
                                "expect:screen=quick expect:writes=0", geometry)
        # Ordinary lists keep their behavior: Down queued past the rows on screen and OK open the row reached
        for geometry in ("160x128-panels", GEOMETRY, "128x64"):
            with self.subTest(geometry=geometry, ordinary=True):
                self.run_script("ok 8 queued:up,up,ok expect:screen=group", geometry)

    def test_volume_bar_covers_a_confirmation_like_a_banner(self):
        # The knob's volume bar is drawn over the screen (at the top where no hint row is drawn): a confirmation's page
        # drawn under it isn't read, so OK doesn't turn it and 1 imports nothing until the bar goes, in both looks.
        # The original look on 160 x 128: the first frame under the bar takes no OK, then the text's page under it
        # (its first line hidden) takes none either
        knob = "hints:off knob:3 wait:5000 zoneoffer:9991234,long ctx "
        with self.subTest(geometry="160x128"):
            self.run_script(knob + "knob:5 ok expect:confirmpage=2 1 expect:zs_imports=0 wait:3500 ok "
                            "expect:confirmpage=1 expect:shows=Mountain knob:6 expect:hides=Mountain ok "
                            "expect:confirmpage=1 1 expect:zs_imports=0 wait:3500 expect:shows=Mountain ok "
                            "expect:confirmpage=0 rows 1 expect:zs_imports=1", "160x128")
        # Panels' compact reader: OK under the bar leaves the first page as it was
        for geometry in ("160x128-panels", "160x128iL2T1-panels"):
            with self.subTest(geometry=geometry):
                self.run_script(knob + "knob:5 ok expect:confirmpage=1 1 expect:zs_imports=0", geometry)
                self.assertEqual(self.frame_bytes(SIM, "en", geometry, knob + "knob:5 ok 1 wait:3500"),
                                 self.frame_bytes(SIM, "en", geometry, knob + "knob:5 wait:3500"))
                # Downs under the bar scroll no further than the first line not drawn uncovered: with Large text and a
                # call's strip (three pages) they show the second page, the one OK turns to, not the last
                busy = ("ok 8 1 row:Large_text ok long:back hints:off knob:3 wait:5000 rx:9991234,91,g "
                        "zoneoffer:9991234,long ctx ")
                self.assertEqual(self.frame_bytes(SIM, "en", geometry, busy + "knob:5 " + "down " * 12 + "wait:3500"),
                                 self.frame_bytes(SIM, "en", geometry, busy + "knob:5 wait:3500 ok"))
        # The choices of a replacement offer drawn only under the bar (the full classes, where the text fits above them)
        # aren't seen: 1 imports nothing until the bar goes and they are drawn
        for geometry in ("320x240", "240x320", "220x176", "320x240iR10-panels"):
            with self.subTest(geometry=geometry, replaced=True):
                self.run_script("knob:3 wait:5000 zoneoffer:9991234 ctx rows knob:5 zoneswap:9995678 wait:1500 1 "
                                "expect:zs_imports=0 expect:zs_pending=2 wait:3500 rows 1 expect:zs_imports=1",
                                geometry)
        # Under the bar Import's 1 opens nothing, and Add to zone (it writes the codeplug at once) takes no OK; once
        # the bar has gone they do
        for geometry, read in (("160x128", ""), ("128x64", ""), ("160x128-panels", "ok rows "),
                               ("160x128iL2T1-panels", "ok rows ")):
            with self.subTest(geometry=geometry, zone=True):
                self.run_script("hints:off knob:3 wait:5000 zoneoffer:9991234,c ctx " + read + "knob:5 1 expect:depth=1 "
                                "wait:3500 1 expect:depth=2 knob:6 ok expect:zs_imports=0 wait:3500 ok "
                                "expect:zs_imports=1", geometry)

    def test_add_to_zone_takes_only_its_own_offer(self):
        # Add to zone imports the offer whose Import opened it, from that list only, into the zone picked there:
        # channel A's list (Simplex, zone 1, focused) left under channel B's offer and B's own Add to zone, both backed
        # out of, doesn't import B into A's selection. OK there goes back to the offer, B is read, and B's own list
        # imports it into the zone picked in it (Hotspots, zone 2), never A's. Every class, both looks, five languages
        sims = (("en", SIM), ("es", SIM), ("it", SIM.with_name("uiSimIt")), ("fr", SIM.with_name("uiSimFr")),
                ("zh", SIM_ZH))
        original = "ok 8 1 row:Theme ok long:back "
        panels = ("160x128iL2T1-panels", "160x128-panels", "220x176iR10-panels", "320x240iR10-panels", "240x320i10x5")
        cases = [(g, "") for g in panels] + [(g, original) for g in panels] + \
            [(g, "") for g in ("128x64", "160x120i5", "160x128", "220x176", "320x240", "240x320")]
        for lang, binary in sims:
            for geometry, look in cases:
                with self.subTest(lang=lang, geometry=geometry, look=look and "original"):
                    self.run_sim(binary, lang, geometry, look + "zoneoffer:9991234,c ctx rows 1 down zoneexpire "
                                 "wait:1500 zoneoffer:9995678,c ctx rows 1 back back expect:depth=2 ok "
                                 "expect:zs_imports=0 expect:depth=1 expect:zs_pending=2 rows 1 expect:depth=2 down "
                                 "down ok expect:zs_imports=1 expect:zs_into=2")
                    # One offer: the zone picked, the first or the one Down reached
                    self.run_sim(binary, lang, geometry, look + "zoneoffer:9991234,c ctx rows 1 ok expect:zs_into=0")
                    self.run_sim(binary, lang, geometry, look + "zoneoffer:9991234,c ctx rows 1 down ok "
                                 "expect:zs_into=1")

    def test_focus_label_is_empty_on_a_confirmation_text_page(self):
        # The debug link's rendered focus (ui.focus_label) follows the frame: Preview focused on the cut original
        # offer's first frame, nothing on the text page 1 opens (no row is drawn there), Preview again on the choices
        for geometry in ("128x64", "160x128"):
            with self.subTest(geometry=geometry):
                self.run_script("zoneoffer:9991234,long ctx down expect:confirmpage=2 expect:shows=Preview "
                                "expect:dlfocus=Preview 1 expect:confirmpage=1 expect:hides=Preview expect:dlfocus= "
                                "rows expect:confirmpage=0 expect:shows=Preview expect:dlfocus=Preview", geometry)

    def test_add_to_zone_takes_no_key_before_its_first_frame(self):
        # A Down queued behind Import, before Add to zone was drawn, moves nothing: its first frame focuses the first
        # zone (Local repeaters), and only a Down pressed on that frame focuses the next (Simplex). The first-frame
        # guard does this alone; the rows cleared on push stop only a pick, not a move
        for geometry in ("320x240", "160x128-panels", "128x64", GEOMETRY):
            with self.subTest(geometry=geometry):
                self.run_script("zoneoffer:9991234,c ctx rows queued:1,down expect:depth=2 "
                                "expect:dlfocus=Local_repeaters expect:zs_imports=0 down expect:dlfocus=Simplex",
                                geometry)

    def test_choice_acts_only_when_uncovered(self):
        # A choice acts only if its row is uncovered when the key acts (decided Nov 29), not only when a frame drew it
        # before: a banner that came over the drawn choices holds the keys under it. Factory reset with a call alert
        # over its choices: Up and OK queued under it reset nothing, and once the alert has gone the highlighted Yes is
        # shown and OK resets. A zone offer's Import (1) and Reject (3) under a message banner likewise wait for it
        reset = "ok 9 row:Factory_reset ok "
        then = ("alert:9991234 queued:up,ok expect:factoryreset=0 wait:10000 expect:banner= expect:dlfocus=Yes,_reset "
                "ok expect:factoryreset=1")
        for geometry, read in (("160x128", ""), ("128x64", "ok ok expect:confirmpage=0 rows "),
                               ("160x128-panels", "ok expect:confirmpage=0 rows "), (GEOMETRY, "rows ")):
            with self.subTest(geometry=geometry, flow="reset"):
                self.run_script(reset + read + then, geometry)
        for geometry in (GEOMETRY, "320x240", "160x128-panels", "128x64"):
            with self.subTest(geometry=geometry, flow="import"):
                self.run_script("zoneoffer:9991234 ctx rows msg:9991234,Hi queued:1 expect:zs_imports=0 "
                                "expect:zs_pending=1 wait:9000 expect:banner= 1 expect:zs_imports=1", geometry)
        for geometry in ("320x240", "240x320i10x5"):
            with self.subTest(geometry=geometry, flow="reject"):
                self.run_script("zoneoffer:9991234 ctx rows expect:shownrow2=1 msg:9991234,Hi queued:3 "
                                "expect:zs_pending=1 wait:9000 expect:banner= 3 expect:zs_pending=0", geometry)
        # A digit under a cover does nothing, not even focus the row it names: 3 (Reject) under a message banner or the
        # volume bar leaves Import focused, so the OK after the cover imports, as with no 3 (Codex R8-01)
        for geometry in (GEOMETRY, "320x240", "160x128-panels", "128x64"):
            for over, gone in (("msg:9991234,Hi", "wait:9000 expect:banner="), ("knob:50 knob:60", "wait:3500")):
                with self.subTest(geometry=geometry, flow="covered digit", over=over):
                    self.run_script("zoneoffer:9991234 ctx rows expect:dlfocus=Import " + over + " 3 "
                                    "expect:zs_pending=1 " + gone + " expect:dlfocus=Import ok expect:zs_imports=1",
                                    geometry)
        # The volume bar covers while it is on the screen, also after its timer ran out: a screen capture holding the
        # frames across its end leaves it drawn, and OK or 1 waits for the frame without it (Codex R7-01)
        held = "knob:50 knob:60 wait:2500 capture:1000 wait:600 expect:volbar=-1 "
        for geometry, read in (("160x128", ""), ("128x64", "ok ok expect:confirmpage=0 rows "),
                               ("160x128-panels", "ok expect:confirmpage=0 rows "), (GEOMETRY, "rows ")):
            with self.subTest(geometry=geometry, flow="reset, volume bar held"):
                self.run_script(reset + read + "up expect:dlfocus=Yes,_reset " + held + "ok expect:factoryreset=0 "
                                "wait:1000 ok expect:factoryreset=1", geometry)
        for geometry in (GEOMETRY, "128x64"):
            with self.subTest(geometry=geometry, flow="import, volume bar held"):
                self.run_script("zoneoffer:9991234 ctx rows " + held + "1 expect:zs_imports=0 wait:1000 1 "
                                "expect:zs_imports=1", geometry)

    def test_two_line_toast_covers_like_a_banner(self):
        # A toast too long for one line takes a second above it, over the screen's last line: a confirmation's page or
        # rows drawn under it aren't seen, as under a banner or the volume bar. The 128 x 64 original look with the M
        # key map: a side key's notice over the long offer's first frame or its text page, then OK and 1 import
        # nothing until the notice has gone and the text was read. Both 160 px panels classes: 9 shows a two-line
        # notice, and Reject or Use anyway reached under it by two Downs takes no key until it has gone
        def mono(script):
            run = subprocess.run([SIM, "--geom", "128x64", "--map", "M", "--script", script], capture_output=True,
                                 text=True, errors="replace", timeout=15)
            self.assertEqual(run.returncode, 0, run.stdout + run.stderr)
        offer = "zoneoffer:16777215,long ctx "
        with self.subTest(geometry="128x64", over="first frame"):
            mono(offer + "expect:hides=set_up long:user3 ok ok 1 expect:zs_imports=0 wait:3500 expect:confirmpage=2 "
                 "ok expect:confirmpage=1 expect:shows=set_up ok expect:confirmpage=0 rows 1 expect:zs_imports=1")
        with self.subTest(geometry="128x64", over="page"):
            mono(offer + "ok expect:confirmpage=1 long:user3 expect:hides=set_up ok expect:confirmpage=1 1 "
                 "expect:zs_imports=0 wait:3500 expect:shows=set_up ok expect:confirmpage=0 rows 1 "
                 "expect:zs_imports=1")
        for geometry in ("160x128-panels", "160x128iL2T1-panels"):
            with self.subTest(geometry=geometry, choice="Reject"):
                self.run_script("zoneoffer:9991234 ctx rows expect:hides=Reject 9 down down expect:focus=Reject "
                                "expect:hides=Reject 3 expect:zs_pending=1 ok expect:zs_pending=1 wait:3500 "
                                "expect:shows=Reject 3 expect:zs_pending=0", geometry)
            with self.subTest(geometry=geometry, choice="Use anyway"):
                self.run_script("foreign quick 2 long:ok rows expect:hides=Use_anyway 9 down down "
                                "expect:focus=Use_anyway expect:hides=Use_anyway ok expect:screen=codeplug-foreign "
                                "expect:writes=0 wait:3500 expect:shows=Use_anyway ok expect:screen=quick "
                                "expect:writes=0 long:ok expect:writes=1", geometry)

    def test_original_look_reads_a_cut_warning_before_its_choices(self):
        # In the original look a confirmation whose text doesn't fit above its choices keeps its first frame, the
        # choices under the cut text, but they take no key yet: OK or a digit shows the text whole on the pages panels'
        # compact layout reads it on, and from the last one the choices take a key (decided Nov 28). The longest offer on
        # the narrow original classes (native, and the 160 px panels classes switched to it), five languages: the first
        # frame hides its last word and 1 imports nothing; the pages show it; then 1 imports
        sims = (("en", SIM, b"not_set_up"), ("es", SIM, b"configurar"), ("it", SIM.with_name("uiSimIt"), b"configurato"),
                ("fr", SIM.with_name("uiSimFr"), "configuré".encode("latin-1")), ("zh", SIM_ZH, "置".encode()))
        original = "ok 8 1 row:Theme ok long:back "
        # Chinese's last word, 设置, wraps over two lines on some of these pages: the first frame hides its last
        # character, and the pages show both characters in order (the texts drawn, joined)
        for lang, binary, end in sims:
            shown = "expect:joined=设置".encode() if lang == "zh" else b"expect:shows=" + end
            for geometry, look in (("128x64", ""), ("160x128", ""), ("160x120i5", ""), ("160x128-panels", original),
                                   ("160x128iL2T1-panels", original)):
                with self.subTest(lang=lang, geometry=geometry):
                    script = (look + "zoneoffer:9991234,long ctx expect:confirmpage=2 expect:layout=0 "
                              "expect:hides=").encode() + end + \
                        b" 1 expect:depth=1 expect:zs_imports=0 expect:confirmpage=1 expect:layout=0 " + \
                        b"down " * 12 + shown + b" expect:layout=0 rows expect:layout=0 1 " \
                        b"expect:zs_imports=1"
                    self.run_sim(binary, lang, geometry, script)
        # Factory reset on 128 x 64 hid "This can't be undone" under its choices: now it shows before they act. A digit
        # on the first frame opens the text too; the full classes keep the text above the choices, as before
        self.run_script("ok 9 row:Factory_reset ok expect:confirmpage=2 expect:hides=undone 2 expect:factoryreset=0 "
                        "expect:confirmpage=1 expect:shows=undone ok expect:confirmpage=0 down ok "
                        "expect:factoryreset=1", "128x64")
        for lang, binary in (("es", SIM), ("it", SIM.with_name("uiSimIt"))):
            self.run_sim(binary, lang, "128x64", "ok 9 row:Factory_reset ok expect:confirmpage=2 queued:ok,ok,down,ok "
                         "expect:factoryreset=0 expect:confirmpage=1 rows down ok expect:factoryreset=1")
        for geometry in ("160x128", "160x120i5", "220x176", "240x320", "320x240"):
            with self.subTest(geometry=geometry, fits=True):
                self.run_script("ok 9 row:Factory_reset ok expect:confirmpage=0 expect:shows=undone down ok "
                                "expect:factoryreset=1", geometry)
        # Back leaves from the first frame and from a page
        self.run_script("ok 9 row:Factory_reset ok back expect:screen=group", "128x64")
        self.run_script("ok 9 row:Factory_reset ok ok back expect:screen=group", "128x64")

    def test_covered_replacement_offer_takes_no_key(self):
        # An offer withdrawn and replaced under the new one's banner: the frames drawn under the banner don't make its
        # choices seen, so Back (the banner) and a 1 or 3 queued with it import or reject nothing, in both looks; drawn
        # uncovered, the replacement is read and takes them (decided Nov 28)
        original = "ok 8 1 row:Theme ok long:back "
        for geometry in ("320x240", "240x320", "220x176", "160x128", "128x64", GEOMETRY, "240x320i10x5",
                         "220x176iR10-panels", "160x128-panels"):
            looks = ("",) if "panels" not in geometry and not geometry.endswith("i10x5") else ("", original)
            for look in looks:
                with self.subTest(geometry=geometry, look=look or "native"):
                    # Withdrawn first (its empty state drawn), or replaced while its choices were on screen
                    for swap in (look + "zoneoffer:9991234 ctx rows zoneexpire wait:1500 zoneoffer:9995678 ",
                                 look + "zoneoffer:9991234 ctx rows zoneoffer:9995678 "):
                        self.run_script(swap + "queued:back,1 expect:depth=1 expect:zs_imports=0 rows 1 "
                                        "expect:zs_imports=1", geometry)
                        self.run_script(swap + "queued:back,3 expect:depth=1 expect:zs_pending=2", geometry)

    def test_offer_guards_each_have_their_check(self):
        # The lines of the offer's guards a wrong version of which the other tests let through (the adversarial check's
        # surviving mutants). A newer offer under its own banner: the choices drawn under it are not drawn, so Back and
        # a queued 1 import nothing (the full layouts, where the text fits above them)
        z = "zoneoffer:9991234 ctx "
        for geometry in (GEOMETRY, "240x320i10x5"):
            with self.subTest(geometry=geometry, banner=True):
                self.run_script(z + "zoneoffer:9995678 queued:back,1 expect:depth=1 expect:zs_imports=0 1 "
                                "expect:zs_imports=1", geometry)
        # A key looks at the offer waiting now, not the one last read: with a newer one in its place Down moves
        # nothing on choices that are no longer its own (the focus is still Import once it is read)
        for geometry in ("160x128-panels", "220x176iR10-panels", GEOMETRY, "240x320i10x5"):
            with self.subTest(geometry=geometry, serial=True):
                self.run_script(z + "rows zoneswap:9995678 queued:down rows expect:focus=Import", geometry)
        # Reject drops the offer read, by its serial: none waits after it, and one replaced since stays
        for geometry in ("160x128-panels", GEOMETRY, "320x240", "160x128"):
            with self.subTest(geometry=geometry, reject=True):
                self.run_script(z + "rows down down expect:zs_pending=1 3 expect:toast=Offer_rejected expect:zs_pending=0",
                                geometry)
                self.run_script(z + "rows zoneswap:9995678 queued:3 expect:zs_pending=2", geometry)

    def test_longest_offer_text_is_whole(self):
        # An offer's text with the longest names and counts (two 16-character names, an 8-digit ID, 80 channels, both
        # counts) is 134 bytes in English and 143 in Spanish: all of it reaches the screen, to its last word, on the
        # pages the panels theme reads it on in every class (the full layouts page it too: it doesn't fit above the
        # choices). Each last word is compared whole, in the simulator's encoding: Latin-1 for French ("configuré",
        # whose last letter a shortened text would lose), UTF-8 for Chinese
        ends = (("en", SIM, b"not_set_up"), ("es", SIM, b"configurar"), ("it", SIM.with_name("uiSimIt"), b"configurato"),
                ("fr", SIM.with_name("uiSimFr"), "configuré".encode("latin-1")), ("zh", SIM_ZH, "设置".encode()))
        for lang, binary, end in ends:
            for geometry in ("160x128iL2T1-panels", "160x128-panels", "220x176iR10-panels", GEOMETRY, "240x320i10x5"):
                with self.subTest(lang=lang, geometry=geometry):
                    if lang == "zh" and geometry in (GEOMETRY, "240x320i10x5"):
                        script = "zoneoffer:9991234,long ctx expect:confirmpage=0"  # it fits above the choices
                    else:
                        script = "zoneoffer:9991234,long ctx expect:confirmpage=1 " + "down " * 12
                    self.run_sim(binary, lang, geometry, (script + " expect:shows=").encode() + end)

    def test_crossed_key_is_only_a_receive_warning(self):
        plain = "rx:9991234,3100,g"
        encrypted = "rx:9991234,3100,e"
        incompatible = "rx:9991234,3100,i"
        for profile in ("", AMATEUR):
            def key_colors(script):
                frame = self.render_frame(profile + script + " expect:layout=0")
                # The operating marks: the strip's right half, left of the GPS pin
                pixels = [frame[y][x * 3:x * 3 + 3]
                          for y in range(STRIP_H - 1) for x in range(150, 245)]
                # A red slash, and a key in the strip's ink (dimmed under the slash)
                return (any(r > 140 and g < 100 and b < 100 for r, g, b in pixels),
                        any(max(r, g, b) < 70 for r, g, b in pixels))

            with self.subTest(profile=profile or "commercial"):
                for script in ("", plain, encrypted + " rxend"):
                    self.assertEqual(key_colors(script), (False, False))
                self.assertEqual(key_colors(encrypted), (True, False))
                for script in ("", plain, encrypted, incompatible + " rxend"):
                    self.assertEqual(key_colors("prototype:crypt_basic " + script), (False, True))
                self.assertEqual(key_colors("prototype:crypt_basic " + incompatible), (True, False))
    def test_encryption_key_has_its_large_bow_on_the_left(self):
        frame = self.render_frame("prototype:crypt_arc4 expect:shows=ARC4 expect:layout=0")
        key_columns = []
        for x in range(150, 245):
            count = 0
            for y in range(0, 13):  # the key, in the strip's ink; its ARC4 label is below it
                count += max(frame[y][x * 3:x * 3 + 3]) < 70
            if count:
                key_columns.append((x, count))
        middle = (key_columns[0][0] + key_columns[-1][0]) / 2
        self.assertGreater(sum(n for x, n in key_columns if x < middle),
                           sum(n for x, n in key_columns if x > middle))
    def test_profile_display_has_a_left_heading_and_roomier_rows(self):
        frame = self.render_frame("ok 8 1 expect:layout=0")
        heading = [(x, y) for y in range(STRIP_H, ROWS_Y) for x in range(8, 124)
                   if frame[y][x * 3] < 110]
        self.assertLess(min(x for x, _ in heading), 26)
        self.assertGreaterEqual(max(y for _, y in heading) - min(y for _, y in heading), 14)
        # One row height, five rows on the display: the row panels start every ROW_H pixels.
        self.assertEqual(row_starts(frame, 16), [ROWS_Y + 2 + ROW_H * k for k in range(5)])
        # The theme's rows, Brightness and Backlight, then Language above the Theme row (the press budgets, decided
        # Nov 28); the battery's rows are in Settings > Power (Nov 29)
        self.run_script("ok 8 1 expect:count=10 expect:focus=Display_profile down down down expect:focus=Brightness "
                        "down expect:focus=Backlight down expect:focus=Language down expect:focus=Theme "
                        "up up up up up up up expect:focus=Talkgroup_name_first up expect:focus=Hint_row "
                        "up expect:focus=Large_text expect:hides=Battery_saver expect:layout=0")
    def test_settings_grid_icons_digits_and_pages(self):
        first = self.render_frame("ok 8 expect:layout=0")
        display = self.render_frame("ok 8 1 expect:layout=0")

        def inked(frame, top, bottom, left, width=24):
            return any(max(frame[y][x * 3:x * 3 + 3]) < 70 for y in range(top, bottom) for x in range(left, left + width))

        # Two equal columns of tiles, three a column from the strip down (the title in the bar), the icon at the tile's
        # left (its 24 px canvas from 4 px in)
        left_icon, right_icon = 7 + 4, 7 + 144 + 8 + 4
        for k in range(1, 3):
            y = STRIP_H + TILE_H * k
            self.assertTrue(inked(first, y, y + TILE_H, left_icon))
            self.assertTrue(inked(first, y, y + TILE_H, right_icon))
        # Shortcut 3 (Audio, one line) belongs in its tile's vertical center, its digit right of the icon
        row3 = STRIP_H + 2 * TILE_H
        digit_rows = [y for y in range(row3, row3 + TILE_H) for x in range(37, 45)
                      if max(first[y][x * 3:x * 3 + 3]) < 150]
        self.assertLess(abs(sum(digit_rows) / len(digit_rows) - (row3 + TILE_H / 2)), 4)
        # The privacy key (6, the second column's third tile) has its bow on the left
        key_sides = [set(), set()]
        for y in range(row3, row3 + TILE_H):
            for x in range(right_icon, right_icon + 24):
                if max(first[y][x * 3:x * 3 + 3]) < 70:
                    key_sides[x >= right_icon + 10].add(y)
        self.assertGreater(len(key_sides[0]), len(key_sides[1]))
        # Display's rows have no icons
        self.assertFalse(inked(display, ROWS_Y, HINT_Y, 12, 4))
        # Two pages of six: groups 1-9, Radio info (no digit) and Find (0), in shortcut order down the left column,
        # then the right; the title and the page in the bar between Open and Back, no hint. Programming is Menu 9, not
        # a group
        self.run_script("ok 8 expect:bar=Open|Back|Settings_1/2 expect:hides=1-9_open "
                        "expect:shows=Display expect:hides=Power expect:layout=0 "
                        "down down down down down expect:focus=Privacy "
                        "down expect:focus=Security_&_keypad_lock expect:bar=Open|Back|Settings_2/2 "
                        "expect:shows=Power expect:shows=Radio_info "
                        "expect:shows=Find expect:hides=Programming "
                        "expect:layout=0 up up up up up up up expect:focus=Find up expect:focus=Radio_info "
                        "expect:layout=0 down down expect:focus=Display "
                        "7 expect:screen=group expect:shows=Security_&_keypad_lock "
                        "back expect:focus=Security_&_keypad_lock")
        # Security & keypad lock: whole in its tile (two lines of 9x18) and as its group's title
        self.run_script("ok 8 7 expect:shows=Security_&_keypad_lock expect:layout=0")
        self.run_script("ok 8 up up expect:shows=Security_& expect:shows=keypad_lock expect:layout=0")

    def test_profile_settings_submenus_use_roomy_headings(self):
        groups = [("8 1", 10), ("8 2", 6), ("8 3", 3), ("8 4", 9), ("8 5", 4), ("8 6", 2), ("8 7", 2), ("8 8", 11),
                  ("8 9", 3), ("9", 7), ("8 up up ok", 6), ("8 2 row:Alert_tones ok", 8), ("8 2 row:Signaling_tones ok", 9),
                  ("6 4", 8), ("7 3", 3), ("7 5", 5)]
        for shortcut, count in groups:
            with self.subTest(shortcut=shortcut):
                self.run_script(f"ok {shortcut} expect:screen=group expect:count={count} expect:layout=0 "
                                "up expect:layout=0")
        self.run_script("ok 8 1 row:Backlight ok expect:screen=pick expect:layout=0")
        self.run_script("ok 8 1 row:Brightness ok expect:screen=group expect:layout=0")
        sound = self.render_frame("ok 8 2")
        heading_ink = sum(sound[y][x * 3] < 110 for y in range(39, 49) for x in range(16, 100))
        self.assertGreater(heading_ink, 75)

    def test_profile_menu_has_rounded_tinted_rows_and_icons(self):
        # The main menu: three columns of tiles in the keypad's order (1 2 3 across) from the strip down, inset 2 px,
        # each column as wide as its widest word in 9x18 needs (Connections, Programming)
        menu = self.render_frame("ok expect:layout=0")
        top = STRIP_H + 1  # the first tile's panel
        self.assertTrue(any(max(rgb) - min(rgb) > 70 for y in range(top, top + TILE_H - 4)
                            for x in range(12, 26) for rgb in [menu[y][x * 3:x * 3 + 3]]))
        # A tile begins with a curved corner and the unselected fill is distinctly tinted.
        self.assertEqual(menu[top][2 * 3:3 * 3], menu[top][:3])
        self.assertNotEqual(menu[top + 6][2 * 3:3 * 3], menu[top + 6][:3])
        tint = menu[top + TILE_H + 10][150 * 3:151 * 3]
        self.assertLess(tint[0], 230)
        self.assertNotEqual(tint, menu[top + TILE_H + 10][:3])
        self.run_script("ok expect:count=9 up expect:focus=Programming 8 expect:screen=settings")
        self.run_script("ok expect:shows=Menu expect:shows=Contacts expect:shows=Messages expect:shows=Call_log "
                        "expect:shows=Zones expect:shows=Scan_& expect:shows=Roam expect:shows=Location "
                        "expect:shows=Connections "
                        "expect:shows=Settings expect:shows=Programming expect:hides=1/9 expect:layout=0")
        # Down follows the numbers: 1 2 3 across the first row
        self.run_script("ok expect:focus=Contacts down expect:focus=Messages down expect:focus=Call_log "
                        "down expect:focus=Zones")
        # The tiles show their values, as in every theme, on the line with the icon and the digit: unread messages in
        # its form that fits; Scan & Roam's tile shows no scan (the strip does) and Zones' no zone name (Home shows the
        # zone)
        self.run_script("msg:9991234,Hello scankey wait:9000 ok "
                        "expect:shows=Messages expect:shows=1_new expect:shows=Scan_& expect:hides=Scanning "
                        "expect:layout=0")
        self.run_script("ok expect:hides=Local_repeaters expect:hides=Off expect:layout=0")
        # tile 4: the second row's first, its first line right of the digit
        zones = self.render_frame("ok expect:layout=0")
        self.assertFalse(any(max(zones[y][x * 3:x * 3 + 3]) < 120
                             for y in range(STRIP_H + TILE_H + 8, STRIP_H + TILE_H + 26)
                             for x in range(46, 100)))
        self.run_script("ok 8 1 row:Language ok down ok long:back ok "
                        "expect:shows=Conexiones expect:layout=0")
        self.run_script("ok down down down down down down down expect:focus=Settings expect:layout=0")
        self.run_script("ok expect:shows=Zones 4 "
                        "expect:screen=zones expect:shows=Local_repeaters")
        settings = self.render_frame("ok up up expect:focus=Settings expect:layout=0")
        # Settings is the third row's second tile
        gy, gx = STRIP_H + 2 * TILE_H, 111 + 3
        gear = {row[x * 3:x * 3 + 3] for row in settings[gy:gy + TILE_H] for x in range(gx, gx + 13)}
        # in the accent (the focused tile), no black outline: it is the theme's ink on any other tile, Day and Night
        self.assertIn(bytes(rgb565((36, 79, 136))), gear)
        self.assertNotIn(bytes(3), gear)
    def test_inbox_hints_follow_the_focused_action(self):
        # Two labels, one per soft key: what OK and Back do. The # reply hint (not a soft key) is in the bar's middle,
        # which follows the focused row
        self.run_script("ok 2 expect:bar=Open|Back| expect:hides=OK_compose ok expect:screen=compose")
        self.run_script("msg:9991234,Hello wait:9000 ok 2 expect:bar=Open|Back|#_reply down "
                        "expect:bar=Open|Back| expect:hides=OK_compose expect:layout=0")
    def test_profile_menu_sections_use_roomy_headings_and_rows(self):
        sections = (
            ("ok 1", "Contacts", "contacts", 31),
            ("msg:9991234,Meet_at_the_north_lot wait:9000 ok 2", "Messages", "messages", 2),
            ("call:9991234,3100,g wait:11000 ok 3", "Call_log", "recent", 1),
            ("ok 4", "Zones", "zones", 5),
            ("ok 5", "Scan", "scan-menu", 2),
            ("ok 6", "Location", "location", 4),
            ("ok 7", "Connections", "connections", 5),
            ("ok 9 ok", "Channels", "channels", 41),
        )
        top = ROWS_Y + 2
        for script, heading, screen, count in sections:
            with self.subTest(screen=screen):
                frame = self.render_frame(
                    f"{script} expect:screen={screen} expect:count={count} "
                    f"expect:shows={heading} expect:layout=0"
                )
                heading_ink = sum(frame[y][x * 3] < 110 for y in range(STRIP_H, ROWS_Y) for x in range(16, 100))
                self.assertGreater(heading_ink, 75)
                self.assertEqual(frame[top][7 * 3:8 * 3], frame[top][:3])
                self.assertNotEqual(frame[top][10 * 3:11 * 3], frame[top][:3])
                # The scroll position n/N where the list has more than five rows
                self.run_script(f"{script} down up expect:count={count} expect:layout=0 " +
                                (f"expect:shows=/{count}" if count > 5 else f"expect:hides=/{count}"))
    def test_nested_profile_lists_share_the_roomy_heading(self):
        for script, screen in (("ok 1 down ctx", "actions"), ("ok 9 ok ok", "channel"),
                               ("ok 4 down ctx", "zone"), ("ok 5 2", "roaming")):
            with self.subTest(screen=screen):
                frame = self.render_frame(f"{script} expect:screen={screen} expect:layout=0")
                ink = sum(frame[y][x * 3] < 110 for y in range(39, 49) for x in range(16, 100))
                self.assertGreater(ink, 75)

    def test_home_footer_separates_menu_and_quick_hints(self):
        frame = self.render_frame("expect:layout=0")

        def footer_ink(left, right):
            return sum(min(row[x * 3:x * 3 + 3]) > 220 for row in frame[211:236] for x in range(left, right))

        self.assertGreater(footer_ink(15, 90), 40)
        self.assertGreater(footer_ink(225, 296), 40)
        self.assertEqual(footer_ink(137, 174), 0)
        label_rows = [y for y in range(202, 236)
                      if any(min(frame[y][x * 3:x * 3 + 3]) > 220 for x in range(15, 99))]
        self.assertGreaterEqual(max(label_rows) - min(label_rows) + 1, 18)
    def test_theme_switch_applies_the_colors_again(self):
        # Colors belongs to the reference theme. Light set in Original, then Panels and back to Original: the switch
        # applies the appearance settings again, so Home is light, not the dark it would keep without that
        light = ("ok 8 1 row:Theme ok long:back ok 8 1 row:Colors ok row:Light ok row:Theme ok "
                 "expect:focus=Theme ok long:back expect:screen=home")
        for x, y in ((250, 130), (150, 180)):
            self.assertEqual(self.render_frame(light)[y][x * 3:x * 3 + 3], b"\xff\xff\xff")
        self.assertEqual(self.render_frame("ok 8 1 row:Theme ok long:back")[130][750:753], b"\x00\x00\x00")

    def test_theme_switch_applies_night_again(self):
        # Day/Night belongs to panels. Night saved, then Original and back to Panels through Settings > Display > Theme:
        # the switch applies it again, so Home is the Night frame a radio started in Night draws, not the Day one
        night = self.render_frame("daynight:night")
        self.assertNotEqual(night, self.render_frame(""))
        self.assertEqual(self.render_frame("daynight:night ok 8 1 row:Theme ok "
                                           "expect:shows=Original ok long:back expect:screen=home"),
                         night)

    def test_find_lists_settings_before_radio_info(self):
        # Find's three settings rows: "GPS" lists GPS clock, GPS and Answer GPS requests, Radio info's GPS value
        # after them and so left out
        self.run_script("4 7 7 row:Answer_GPS_requests ok expect:screen=group expect:focus=Answer_GPS_requests")

    def test_menu_pages_and_footer_match_home(self):
        # The bar names what OK and Back do; a grid has its title between them, a list the hint's other groups
        self.run_script("ok expect:bar=Open|Back|Menu expect:hides=1-9_open expect:shows=Settings "
                        "down down down down down down down expect:focus=Settings ok expect:screen=settings "
                        "expect:bar=Open|Back|Settings_1/2 1 expect:screen=group "
                        "expect:bar=Change|Back| row:Backlight ok expect:screen=pick expect:bar=Select|Back|")
        home = self.render_frame("")
        for screen in ("ok", "ok 8", "ok 8 1", "ok 8 1 row:Backlight ok"):
            frame = self.render_frame(screen + " expect:layout=0")
            for y in range(198, 240):	# the bar's pane at x 12, clear of its rounded ends and of its labels
                self.assertEqual(frame[y][36:39] == home[216][36:39], BAR_Y <= y < 236)
    def test_strip_marks_stay_inside_the_pane(self):
        # The strip's pane covers y 2 to 28 (inside the 29 px strip, 2 px of the screen's color above it). Every mark,
        # the battery's cap included, is inside it with 2 px clear above and below: rows 0-1 are the screen's color
        # and rows 2-3 and 27-28 the pane's, from the marks' left edge to their right one. Home and a list, both
        # layouts, Day and Night, an empty strip and two crowded ones (8x16 mode word, the clock, privacy, the lock)
        crowds = ("", GPS_CLOCK + "long:back gps:fix mon prototype:crypt_arc4 msg:9991234,Hello wait:9000 scankey "
                  "wait:3000 lockkey wait:3000 rx:9991234,3100,g battery:5 wait:2000 ",
                  GPS_CLOCK + "long:back gps:fix mon vox:on roam:searching prototype:bt_connected "
                  "prototype:record_on prototype:dstar_on prototype:crypt_aes msg:9991234,Hello rxonly:on scankey "
                  "wait:9000 ")
        for profile in ("", AMATEUR, NIGHT, AMATEUR + NIGHT):
            for crowd in crowds:
                for screen in ("", "ok 1"):
                    frame = self.render_frame(profile + crowd + screen)
                    surround, pane = frame[0][:3], frame[15][6 * 3:7 * 3]
                    for y in (0, 1, 2, 3, STRIP_H - 2, STRIP_H - 1):
                        want = surround if y < 2 else pane
                        stray = [x for x in range(10, len(frame[y]) // 3 - 10) if frame[y][x * 3:x * 3 + 3] != want]
                        self.assertEqual(stray, [], f"{profile + crowd + screen!r}: row {y}")
    def test_strip_marks_stay_inside_the_pane_while_they_move(self):
        # The marks that move stay in the pane at every step: the scan zigzag's gap (13 steps of 100 ms) and the
        # roaming dot (8 of 125 ms). Before step 5 two roaming frames reached rows 3 and 27
        for profile in ("", NIGHT):
            for start, steps, ms in (("scankey wait:2000 ", 13, 100), ("roam:searching wait:2000 ", 8, 125)):
                for k in range(steps):
                    script = profile + start + f"wait:{k * ms}"
                    frame = self.render_frame(script)
                    surround, pane = frame[0][:3], frame[15][6 * 3:7 * 3]
                    for y in (0, 1, 2, 3, STRIP_H - 2, STRIP_H - 1):
                        want = surround if y < 2 else pane
                        stray = [x for x in range(10, len(frame[y]) // 3 - 10) if frame[y][x * 3:x * 3 + 3] != want]
                        self.assertEqual(stray, [], f"{script!r}: row {y}")

    def test_tile_icons_stay_inside_their_tiles_in_the_theme_ink(self):
        # The Menu (3x3, tiles 55 px high and 2 px apart, from the strip down; each column as wide as its widest word
        # needs) and both Settings pages, Day and Night: each tile's first and last rows are clear across its icon, and
        # its icon (with the digit and the label beside and under it) is in the theme's ink, the focused tile's in the
        # accent: no tints, no fixed colors (the gear's black outline)
        menu, settings = ((2, 107), (111, 198), (202, 307)), ((7, 150), (159, 302))
        for profile, key in (("", ""), (NIGHT, "night")):
            fg, accent = PANELS_INK[key][:2]
            for screen, spans, right in (("ok", menu, 28), ("ok 8", settings, 30),
                                         ("ok 8 down down down down down down", settings, 30)):
                frame = self.render_frame(profile + screen)
                if screen == "ok":
                    self.assertEqual(panel_runs(frame, 10, STRIP_H), [(30, 84), (87, 141), (144, 198)])
                for x0, x1 in spans:
                    for top, bottom in panel_runs(frame, x0 + 5, STRIP_H):
                        panel = pixel(frame, x1 - 4, top + 2)
                        focus = pixel(frame, x0 + 1, (top + bottom) // 2) == accent
                        where = f"{profile + screen!r}: tile at {x0},{top}"
                        for y in (top, bottom):
                            stray = [x for x in range(x0 + 5, x0 + right) if pixel(frame, x, y) != panel]
                            self.assertEqual(stray, [], f"{where}: row {y}")
                        for y in range(top + 1, bottom):
                            for x in range(x0 + 4, x0 + right):
                                p = pixel(frame, x, y)
                                self.assertTrue(near_segment(p, panel, fg) or (focus and near_segment(p, panel, accent)),
                                                f"{where}: {p} at {x},{y}")

    def test_strip_privacy_key_in_the_theme_ink(self):
        # The privacy key and its AES label in the strip's ink, Day and Night (it was green); without a usable key on an
        # encrypted call, the key in the dim ink with a red slash
        for profile, key in (("", ""), (NIGHT, "night")):
            fg, _, dim, tx = PANELS_INK[key]
            for script, warning in (("prototype:crypt_aes", False), ("prototype:crypt_aes ok 1", False),
                                    ("rx:9991234,91,e", True)):
                frame = self.render_frame(profile + script)
                pane, red = frame[15][6 * 3:7 * 3], 0
                for y in range(4, STRIP_H - 2):
                    for x in range(10, len(frame[y]) // 3 - 10):
                        p = pixel(frame, x, y)
                        ok = near_segment(p, pane, fg) or (warning and (near_segment(p, pane, dim) or
                                                                       near_segment(p, pane, tx, 30)))
                        self.assertTrue(ok, f"{profile + script!r}: {p} at {x},{y}")
                        red += warning and near_segment(p, tx, tx, 30)
                if warning:
                    self.assertGreaterEqual(red, 10, f"{profile + script!r}: no red slash")

    def test_menu_status_uses_larger_mode_and_device_marks(self):
        for screen in ("ok", "ok 8", "ok 8 1 row:Backlight ok"):
            frame = self.render_frame("gps:fix " + screen + " expect:layout=0")
            for x0, x1, height in ((5, 60, 14), (246, 270, 15), (277, 305, 22)):
                ink = [y for y in range(1, 28) if any(
                    max(frame[y][x * 3:x * 3 + 3]) < 180 for x in range(x0, x1))]
                self.assertGreaterEqual(max(ink) - min(ink) + 1, height)
        self.run_script("gps:fix prototype:bt_connected mon vox:on roam:ready "
                        "msg:9991234,Hello wait:9000 prototype:crypt_aes ok 8 "
                        "rx:9991234,3100,g,Morgan_Reed expect:shows=DMR expect:hides=RX "
                        "expect:shows=AES expect:layout=0")

    def test_submenu_rows_align_with_main_menu_edges(self):
        # The main menu's tiles span x 2 to 307 (three columns, each as wide as its widest word in 9x18 needs)
        frame = self.render_frame("ok expect:layout=0")
        for outside, inside in ((1, 2), (308, 307)):
            self.assertTrue(any(row[outside * 3:outside * 3 + 3] != row[inside * 3:inside * 3 + 3]
                                for row in frame[75:180]))
        # Every list's rows and the Settings grid span x 7 to 302
        for screen in ("ok 1", "ok 1 down ctx", "ok 2",
                       "call:9991234,3100,g wait:11000 ok 3", "ok 4", "ok 4 down ctx",
                       "ok 5", "ok 5 2", "ok 6", "ok 7", "ok 8", "ok 8 1", "ok 8 1 row:Backlight ok", "ok 9 ok", "ok 9 ok ok"):
            with self.subTest(screen=screen):
                frame = self.render_frame(screen + " expect:layout=0")
                for outside, inside in ((6, 7), (303, 302)):
                    self.assertTrue(any(
                        row[outside * 3:outside * 3 + 3] != row[inside * 3:inside * 3 + 3]
                        for row in frame[75:180]))

    def test_soft_key_bar_has_two_labels(self):
        # Exactly two labels, one per soft key: what OK and Back do on the screen, from the keys it declares; the groups
        # for other keys (#, 0-9, PTT, hold OK) between them, in a smaller font where the labels leave less room
        for script, bar in (("ok 1", "Talk|Back|0-9_find__#_more"), ("ok 9 ok ok", "Change|Back|Hold_OK_save"),
                            ("ok 4", "Go|Back|#_channels__0-9_find"), ("ok 9 ok", "Open|Back|#_go__0-9_find"),
                            ("msg:9991234,Hello wait:9000 ok 2", "Open|Back|#_reply")):
            with self.subTest(screen=script):
                self.run_script(f"{script} expect:bar={bar} expect:layout=0")
                frame = self.render_frame(script)
                # The bar's labels: white ink at its two ends, the middle's between them
                ink = [x for x in range(8, 302) if any(min(frame[y][x * 3:x * 3 + 3]) > 220 for y in range(206, 232))]
                self.assertTrue(ink and min(ink) < 60 and max(ink) > 250)
        # Call log: OK talks; the PTT and # groups between the labels
        self.run_script("call:9991234,3100,g wait:11000 ok 3 expect:bar=Talk|Back|PTT_talk__#_more expect:layout=0")
        # Quick: its title alone between the labels (the full layout's grids), no hint
        self.run_script("quick expect:bar=Change|Back|Quick expect:hides=Hold_OK_save expect:layout=0")
        # The value editor: Save and Cancel
        self.run_script("ok 8 1 row:Brightness ok expect:bar=Save|Cancel| expect:hides=OK_save expect:layout=0")

    def test_banner_over_dual_watch_cuts_no_line(self):
        # A banner over dual watch Home starts in a gap between lines: no line of the panes or the hint row is partly
        # under it (the first layout attempt cut pane A's second line), in both layouts and both palettes
        for profile in ("", AMATEUR):
            for theme in ("", NIGHT):
                with self.subTest(profile=profile or "Commercial", theme=theme or "Day"):
                    self.run_script(profile + theme + "quick 7 ctx 3 5 ok wait:3000 expect:dual=1 battery:5 wait:2000 "
                                    "expect:shows=charge_soon expect:layout=0")

    def test_dual_watch_lists_the_calls_heard(self):
        # Dual watch Home lists the calls heard under its panes in every panels class, newest first, as many as the
        # room gives (2 rows at 310 x 240 and 210 x 176, 4 for Commercial at 220 x 310, 1 on 160 px), with the layout
        # check on; a call coming in shows the caller in its pane in both profiles, Commercial included
        calls = ("quick 7 ctx 3 5 ok wait:3000 tune:b call:9991234,91,g tune:a call:9997777,3100,g "
                 "tune:b call:9990001,91,g tune:a call:9990002,3100,g wait:3000 expect:dual=1 ")
        newest = ("9990002", "9990001", "Q4WAB_Eve", "Q1ABC_Joe")
        rows = {"320x240iR10": (2, 2), "240x320i10x5": (4, 2), "220x176iR10-panels": (2, 2),
                "160x128-panels": (1, 1), "160x128iL2T1-panels": (1, 1)}
        for geometry, counts in rows.items():
            for profile, n in zip(("", AMATEUR), counts):
                with self.subTest(geometry=geometry, profile="Amateur" if profile else "Commercial"):
                    self.run_script(profile + calls + "".join(" expect:shows=" + t for t in newest[:n]) +
                                    "".join(" expect:hides=" + t for t in newest[n:]) + " expect:layout=0", geometry)
                    self.run_script(profile + calls + "tune:b rx:9991234,91,g wait:2500 expect:shows=Q1ABC_Joe "
                                    "expect:shows=Receiving_on_B expect:layout=0", geometry)

    def test_dual_watch_two_receivers_short_form(self):
        # Two receivers, a call on each, on the compact layout's one line under the panes: "Receiving on A and B" is
        # too wide for its 148 px, so the line takes its short form, B kept, not the heard pane's line alone
        for geometry in ("160x128-panels", "160x128iL2T1-panels"):
            for profile in ("", AMATEUR):
                with self.subTest(geometry=geometry, profile="Amateur" if profile else "Commercial"):
                    self.run_script(profile + "receivers:2 quick 7 ctx 3 5 ok wait:3000 rxa:9991234,3100,g "
                                    "rxb:9997777,91,g wait:1000 expect:shows=A_and_B_receiving "
                                    "expect:hides=Receiving_on_A expect:layout=0", geometry)

    def test_quick_words_fit_a_third_of_the_screen(self):
        # The names in 9x18, as the original look's: tile 8 is the decided name without the spaces (TG/Contact, 90 px);
        # tile 5 on DMR "DMR monitor" (99 px) is too wide for a third of the screen and takes the tile's own short
        # form; Brightness and Color code whole
        self.run_script("quick expect:shows=TG/Contact expect:shows=DMon expect:shows=Brightness "
                        "expect:shows=Color_code expect:layout=0")

    def test_list_bar_says_what_ok_and_back_do(self):
        # A list's bar names what OK and Back do there, from the screen's keys or its row's (a settings row: Change,
        # whether it switches or opens a list; a page: Open); the other keys' groups between them:
        # (screen, its script, the bar)
        cases = (
            ("compose", "ok 2 ok", "Send|Back|"),
            ("zones", "ok 4", "Go|Back|#_channels__0-9_find"),
            ("contacts", "ok 1", "Talk|Back|0-9_find__#_more"),
            ("picker", "quick 8", "Use|Back|Hold_OK_set"),
            ("chzones", "ok 9 ok ok up up up up ok", "Change|Back|"),
            ("channel", "ok 9 ok ok", "Change|Back|Hold_OK_save"),
            ("contactedit", "ok 1 ok", "Change|Back|Hold_OK_save"),
            ("discard", "ok 9 ok ok down down down down down down down down ok back", "Select|Keep_editing|"),
            ("dual_pick", "quick 7 ctx 3", "Watch|Back|0-9_find"),
            ("fixed-pos", "ok 6 4 row:Fixed_position ok", "Change|Back|"),
            ("zone_share_to", "ok 4 ctx down down ctx 5", "Send|Back|0-9_find_or_ID"),
            ("dmr-id", "ok 9 row:DMR_ID_and_name ok", "Edit|Back|0-9_type"),
            ("hwopt", "hwopt ok 9 row:Hardware ok", "Next|Back|Hold_OK_store"),
            ("group", "ok 8 1 row:GPS_clock", "Change|Back|"),
            ("channels", "ok 9 ok", "Open|Back|#_go__0-9_find"),
            ("group", "ok 9", "Open|Back|"),
            ("group", "ok 8 1", "Change|Back|"),
            ("pick", "ok 8 1 row:Backlight ok", "Select|Back|"),
            ("messages", "msg:9991234,Hello wait:9000 ok 2", "Open|Back|#_reply"),
        )
        for screen, script, bar in cases:
            with self.subTest(screen=screen, script=script):
                # (a screen name with "_" can't be checked: the simulator reads "_" in an expected value as a space)
                check = "" if "_" in screen else f"expect:screen={screen} "
                self.run_script(f"{script} {check}expect:bar={bar} expect:layout=0")

    def test_hint_row_off_keeps_the_soft_keys(self):
        # Hint row off hides only the bar's middle: the bar and its two labels stay on every screen, a grid's title
        # stays, and lists keep five rows
        off = "ok 8 1 row:Hint_row ok long:back "
        self.run_script(off + "expect:bar=Menu|Back| expect:layout=0 "
                        "ok 1 expect:bar=Talk|Back| expect:hides=#_more expect:layout=0")
        self.run_script(off + "quick expect:bar=Change|Back|Quick expect:layout=0")
        self.run_script(off + "ok expect:bar=Open|Back|Menu 8 expect:bar=Open|Back|Settings_1/2 expect:layout=0")
        # ... and on the screens drawn through ui_draw_bottom (the GPS pages, text pages, volume, freq trim)
        self.run_script(off + "ok 6 1 expect:screen=gps expect:bar=|Back| expect:layout=0")
        frame = self.render_frame(off + "ok 8 1")
        self.assertEqual(row_starts(frame, 16), [ROWS_Y + 2 + ROW_H * k for k in range(5)])
        on = self.render_frame("ok 8 1")
        for y in range(BAR_Y + 2, 234):
            self.assertEqual(frame[y][150 * 3:151 * 3], on[y][150 * 3:151 * 3])

    def test_home_menu_label_wherever_ok_opens_the_menu(self):
        # OK opens the menu on Home in the reply window, while scanning, in dual watch and in digital monitor: the left
        # label says Menu; the right one what Back does there (the right soft key does Back's job by default); the
        # state's other groups between them where they fit
        for script, bar in (("call:9991234,91,g ", "Menu|End_reply|#_caller"), ("scankey wait:2000 ", "Menu|Stop_scan|#_skip"),
                            ("quick 7 ctx 3 5 ok wait:3000 ", "Menu|Stop|#_options"),
                            ("mon wait:3000 ", "Menu|Monitor_off|")):
            with self.subTest(script=script):
                self.run_script(script + f"expect:bar={bar} expect:layout=0 ok expect:screen=hub")
        # Keys locked: the bar has the unlock sentence in large text (as in step 2), Hint row on or off; the sentence is
        # the bar's, so the channel pane reaches the bar as with no hint row
        for off in ("", "ok 8 1 row:Hint_row ok long:back "):
            self.run_script(off + "lockkey wait:3000 expect:shows=to_unlock expect:hides=Menu expect:layout=0")
        locked, unlocked = self.render_frame("lockkey wait:3000"), self.render_frame("")
        for y in range(HINT_Y - 2, BAR_Y - 4):
            self.assertEqual(locked[y][20 * 3:21 * 3], unlocked[y][20 * 3:21 * 3], y)

    def test_hint_structure_survives_translation(self):
        # The bar finds the OK and Back keys' groups by structure (ui_hint_split's two-space groups, a group starting
        # with the key's name), so every catalog's hint keeps the English form's groups and their keys: OK as it is,
        # Back as that catalog's HINT_BACK
        import re
        lang_dir = Path(__file__).resolve().parents[2] / "core/ui/lang"

        def parse(path):
            out, cur, key = {}, {}, None
            for line in path.read_text(encoding="utf-8").splitlines():
                m = re.match(r'(msgctxt|msgid|msgstr) "(.*)"$', line)
                if m:
                    key = m.group(1)
                    cur[key] = m.group(2)
                    if key == "msgstr":
                        out[cur.get("msgctxt")] = (cur.get("msgid"), cur["msgstr"])
                        cur = {}
                elif line.startswith('"') and key:
                    cur[key] = cur.get(key, "") + line[1:-1]
            return out

        def forms(text):
            m = re.fullmatch(r"\{(.*)\}", text)
            return m.group(1).split("|") if m else [text]

        def keys(form, back):
            return [("OK" if g == "OK" or g.startswith("OK ") else "Back" if g.startswith(back) else "-")
                    for g in form.split("  ") if g]

        for po in sorted(lang_dir.glob("*.po")):
            catalog = parse(po)
            back = catalog["HINT_BACK"][1]
            for key, (english, text) in catalog.items():
                if not key or "HINT" not in key or key == "SET_LABEL_HINT_ROW" or not text:
                    continue
                with self.subTest(catalog=po.name, key=key):
                    want = [keys(f, "Back") for f in forms(english)]
                    for form in forms(text):
                        self.assertIn(keys(form, back), want, f"{text!r} for {english!r}")

    def run_script(self, script, geometry=GEOMETRY, lang=None):
        env = dict(os.environ, UI_LANG=lang) if lang else None
        run = subprocess.run([SIM, "--geom", geometry, "--script", script],
                             capture_output=True, text=True, errors="replace", timeout=15, env=env)
        self.assertEqual(run.returncode, 0, run.stdout + run.stderr)

    def test_narrow_hints_take_their_short_forms(self):
        # A hint too wide for a 160 px row takes its short form ({long|short}) before its last groups go: the OK action
        # stays where the long form would lose it (the reference row, 150 and 160 px; the compact panels row, 148 px)
        cases = (
            ("160x120i5", "ok 9 row:DMR_ID_and_name ok", ["OK_edit/save", "0-9_type"], []),
            ("160x128", "ok 6 3 ok", ["OK_track", "#_TLE"], ["Up_Down"]),
            ("160x128-panels", "quick", ["0_Settings"], ["All_settings"]),
            ("220x176iR10-panels", "quick", ["0_Settings", "Hold_OK_save"], ["All_settings"]),
        )
        for geometry, script, shown, hidden in cases:
            with self.subTest(geometry=geometry, script=script):
                self.run_script(script + "".join(" expect:shows=" + t for t in shown) +
                                "".join(" expect:hides=" + t for t in hidden), geometry)

    def test_negative_choices_in_red_and_changed_values_in_green(self):
        # Panels draws a choice that removes, discards or resets something in bright red (Day #CC0000, Night #FF6060),
        # and a value an editor changed from the one stored in bright green (Day #007018, Night #60E070), on the focused
        # row too, in its full and compact layouts (decided Nov 29; green Nov 30), the exact color on a 16-color panel.
        # The original look draws them as before: amber where the row was amber, else in its usual ink. Each case: the
        # screen, the text (its start: the compact layout shortens a long label), the keys that move the focus onto or
        # off its row, and whether it is a changed value; on the compact layout's discard question only the focused row
        # shows
        cases = (("ok 9 up ok rows", "Yes,_reset", "down", False),
                 ("ok 9 ok ok down down down down down down down down ok back rows down", "Yes,_discard", "", False),
                 ("ok 4 ctx up up up up ok row:Delete_zone ok rows", "Yes,_delete", "down", False),
                 ("ok 4 ctx up up up up ok row:Delete_zone", "Delete_zone", "up", False),
                 ("ok 4 ctx ctx row:Remove_from_zone", "Remove_from", "up", False),
                 ("foreign quick 2 long:ok rows", "Start_new", "down", False),
                 ("zoneoffer:9991234 ctx rows down down", "Reject", "up", False),
                 ("ok 9 ok ok down down down down down down down down ok", "2", "down", True),
                 ("8 8 8 8 down down ok row:Type ok", "Private", "up", True),
                 ("hwopt ok 9 row:Hardware ok ok", "V1*", "down", True))
        for geometry in (GEOMETRY, "240x320i10x5", "160x128-panels", "220x176iR10-panels"):
            for night, red, green in (("", "cc0000", "007018"), ("daynight:night ", "ff6060", "60e070")):
                for script, text, move, changed in cases:
                    ink = green if changed else red
                    with self.subTest(geometry=geometry, night=night, text=text):
                        self.run_script(night + script + " expect:ink=%s@%s %s expect:ink=%s@%s" % (text, ink, move,
                                        text, ink), geometry)
        # Without the flags these rows would be in the palette's own colors, and the rows around them still are
        self.run_script("ok 9 up ok rows expect:ink=No,_keep_settings@172835")
        self.run_script("zoneoffer:9991234 ctx rows expect:ink=Import@172835")
        for script, text, ink in (("ok 9 up ok rows", "Yes,_reset", "f0a800"), ("zoneoffer:9991234 ctx rows",
                                  "Import", "f8fcf8"), ("ok 4 ctx up up up up ok", "Delete_zone", "f0a800"),
                                  ("8 8 8 8 down down ok row:Type ok up", "Private", "a8a8a8")):
            with self.subTest(look="original", text=text):
                self.run_script(script + " expect:ink=%s@%s" % (text, ink), "320x240")

    def test_display_choices_are_native_and_survive_reboot(self):
        # Display profile and Day/Night have two values each: OK switches to the other in place (Nov 29), as GPS clock
        # flips on OK
        self.run_script(
            "ok 8 1 expect:shows=Profile expect:hides=GUI_profile expect:shows=Commercial "
            "expect:bar=Change|Back| ok expect:screen=group expect:focus=Display_profile expect:shows=Amateur "
            "down expect:shows=Day ok expect:screen=group expect:focus=Day/Night expect:shows=Night "
            "down expect:focus=GPS_clock ok expect:shows=On reboot "
            "expect:screen=home ok 8 1 expect:shows=Amateur expect:shows=Night down down expect:focus=GPS_clock "
            "expect:shows=On"
        )
        self.run_script("ok 8 1 expect:hides=Display_profile expect:shows=Colors", "320x240")
        # Theme, the row under Language where more than one theme fits: OK switches to the other look, in use at once,
        # its own appearance rows first in the list, and kept across a restart
        self.run_script("ok 8 1 row:Language down expect:focus=Theme expect:shows=Panels ok expect:screen=group "
                        "expect:focus=Theme expect:shows=Original expect:hides=Day/Night reboot expect:screen=home "
                        "ok 8 1 expect:focus=Colors expect:hides=Day/Night row:Theme expect:shows=Original ok "
                        "expect:focus=Theme long:back ok 8 1 expect:focus=Display_profile "
                        "expect:shows=Day/Night expect:hides=Colors")
        # A display panels doesn't fit (150 x 120) has no Theme row, and Language stays lower down; one it fits in its
        # compact layout (220 x 176) has it, under Language
        self.run_script("ok 8 1 expect:hides=Theme expect:focus=Colors", "160x120i5")
        self.run_script("ok 8 1 expect:focus=Colors row:Language down expect:focus=Theme expect:shows=Original",
                        "220x176")

    def test_new_radio_default_writes_nothing(self):
        # A start that finds no settings of its own (a new radio, or a read of the newest record that failed) turns
        # Talkgroup name first on as a default: in force (Amateur's talk line leads with the name), but no setting is
        # written, so nothing is saved over a record that may still be there (radioCoreTest has the store's side)
        self.run_script("expect:setwrites=0 " + AMATEUR + "expect:shows=USA_ reboot expect:setwrites=0")

    def test_talkgroup_order_key_and_setting_in_both_themes(self):
        # Talkgroup name first (the key and Settings > Display) works in every theme. A new radio that starts in the
        # panels theme starts with it on: Amateur Home's talk line reads "USA · TG 3100", then "TG 3100 · USA". One
        # whose display picks the reference theme starts with it off, panels built in or not (160x120i5), as does the
        # simulator's reference class (320x240). The key's toast says the new order
        for geometry, toast in ((GEOMETRY, "Talkgroup_number_first"), ("320x240", "Talkgroup_name_first"),
                                ("160x120i5", "Talkgroup_name_first")):
            with self.subTest(geometry=geometry):
                self.run_script("labelkey expect:toast=" + toast, geometry)
        # Only a new radio: after a restart the stored choice stays, off here
        self.run_script("labelkey reboot labelkey expect:toast=Talkgroup_name_first")
        # A factory reset sets it as the theme the radio restarts in (the build's default where it fits) asks, whatever
        # theme is in use when it is reset
        for geometry, script, want in ((GEOMETRY, "", "1"), (GEOMETRY, "ok 8 1 row:Theme ok long:back ", "1"),
                                       ("160x120i5", "", "0"), ("220x176", "", "1")):
            with self.subTest(geometry=geometry, script=script):
                self.run_script(script + "ok 9 up ok down ok expect:resetnamefirst=" + want, geometry)
        self.run_script(AMATEUR + "expect:shows=USA_ expect:hides=3100_ "
                        "labelkey expect:shows=3100_ expect:hides=USA_ "
                        "ok 8 1 row:Talkgroup_name_first expect:shows=Off ok long:back expect:shows=USA_")
        after_call_back = "ok 8 8 row:SK3_hold ok " + "down " * 14 + "ok "
        for geometry in (GEOMETRY, "320x240"):
            with self.subTest(geometry=geometry):
                self.run_script(after_call_back + "expect:set47=12 ok down ok expect:set47=19", geometry)

    def test_gps_clock_obeys_fix_and_native_receiver_setting(self):
        self.run_script(
            GPS_CLOCK + "back back back expect:hides=14:08 "
            "gps:fix expect:shows=14:08 ok 8 1 expect:shows=14:08 back back back "
            "gps:searching expect:hides=14:08 gps:fix "
            "ok 6 4 expect:focus=GPS ok back back back expect:hides=14:08"
        )
        setup = GPS_CLOCK + "long:back gps:fix "
        for profile in ("", AMATEUR):
            with self.subTest(profile=profile or "Commercial"):
                clock = self.render_frame(profile + setup +
                                          "expect:shows=21_Nov expect:shows=14:08 expect:layout=0")
                plain = self.render_frame(profile + "gps:fix expect:layout=0")
                # In the status strip, as on every screen; nothing under the strip changes, compared by ink: the
                # clock's anti-aliased shades can leave the 16-color palette fewer blends for the edges below
                self.assertNotEqual(clock[:STRIP_H], plain[:STRIP_H])
                self.assertEqual(ink_map(clock[STRIP_H:]), ink_map(plain[STRIP_H:]))
                # ... and on a list
                self.run_script(profile + setup + "ok 1 expect:shows=21_Nov expect:shows=14:08 expect:layout=0")
    def test_profiles_keep_call_context_on_home(self):
        # The channel's name is the main line. Commercial shows the talk target only where it isn't the channel's own;
        # a call shows the caller and the talkgroup; Amateur shows the target and the details always
        self.run_script(
            "expect:centered=COUNTY_DMR expect:centered=Local_repeaters expect:hides=USA expect:hides=TS1 "
            "rx:9991234,3100,g,Morgan_Reed expect:centered=COUNTY_DMR expect:centered=Morgan_Reed "
            "expect:shows=TG_3100 expect:hides=Receiving rxend expect:hides=Morgan_Reed "
            + AMATEUR + "expect:centered=COUNTY_DMR expect:centered=USA expect:shows=TG_3100 "
            "expect:shows=TS1"
        )
        # The reply window's target differs from the channel's: Commercial shows it
        self.run_script("call:9991234,91,g expect:centered=COUNTY_DMR expect:centered=World")
    def test_layout_with_crowded_status_bar_and_notifications(self):
        for theme in ("", NIGHT):
            with self.subTest(theme="Night" if theme else "Day"):
                self.run_script(
                    theme + "expect:layout=0 "
                    "quick 7 ctx 3 5 ok wait:3000 "
                    "expect:dual=1 expect:shows=USA expect:hides=TS1 expect:hides=TG_3100 expect:hides=MHz "
                    "mondown monup vox:on rxonly:on roam:searching prototype:bt_connected "
                    "prototype:record_on prototype:dstar_on prototype:crypt_aes "
                    "prototype:talkaround_on msg:9991234,Hello expect:layout=0 "
                    "wait:9000 expect:layout=0"
                )
        self.run_script(
            GPS_CLOCK + "long:back gps:fix mon vox:on roam:searching "
            "prototype:bt_connected prototype:record_on prototype:dstar_on prototype:crypt_arc4 "
            "prototype:talkaround_on msg:9991234,Hello rxonly:on scankey wait:9000 "
            "expect:shows=D-STAR expect:shows=ARC4 expect:shows=14:08 expect:layout=0"
        )
        # The clock comes right after the states every theme shows (QA, step 4 review, B1): with privacy, an unread
        # message and a scan it stays, the mode word taking the smaller font first
        self.run_script(GPS_CLOCK + "long:back gps:fix msg:9991234,Hello wait:9000 prototype:crypt_aes scankey "
                        "wait:3000 expect:shows=14:08 expect:layout=0 ok 1 expect:shows=14:08 expect:layout=0")
        # ... and a list strip whose mode word must take 8x16 for the clock to fit: it does, before the clock goes
        self.run_script(GPS_CLOCK + "long:back gps:fix mon msg:9991234,Hello wait:9000 prototype:crypt_aes "
                        "scankey wait:3000 ok 1 lockkey wait:3000 expect:screen=contacts expect:shows=14:08 "
                        "expect:layout=0")

    def test_home_clock_moves_to_the_mode_bar_in_a_crowd(self):
        # Where Home's strip has no room for the clock, it is at the mode bar's right end (as in step 2); with room,
        # in the strip. A list can drop it in the worst crowd. With step 5's marks Home's strip holds the clock beside
        # every state ranked before it (receiving with signal bars, the monitor, ARC4 privacy, an unread message, a scan
        # and the lock), so the mode bar keeps no clock there; with NO TX as well it does. A list's strip, which has the
        # mode word too, drops it
        crowd = ("gps:fix mon prototype:crypt_arc4 msg:9991234,Hello wait:9000 scankey wait:3000 lockkey wait:3000 "
                 "rx:9991234,3100,g ")
        setup = GPS_CLOCK + "long:back "
        for profile in ("", AMATEUR):
            with self.subTest(profile=profile or "Commercial"):
                def clock_in_mode_bar(script):
                    # The mode bar's right half, with the clock and without (the strip's scan mark moves with time)
                    frame = self.render_frame(profile + setup + script + "expect:shows=14:08 expect:layout=0")
                    plain = self.render_frame(profile + script)
                    return any(frame[y][160 * 3:300 * 3] != plain[y][160 * 3:300 * 3] for y in range(STRIP_H + 2, 54))
                self.assertFalse(clock_in_mode_bar("gps:fix "), "the clock in the strip")
                self.assertFalse(clock_in_mode_bar(crowd), "the clock in the crowded strip")
                # NO TX (PTT on a receive-only channel) joins that crowd: the strip has no room left, the mode bar has it
                self.assertTrue(clock_in_mode_bar(crowd + "rxonly:on pttdown "), "the clock in the mode bar")
        self.run_script(setup + crowd.replace("lockkey wait:3000 ", "") + "ok 1 expect:screen=contacts "
                        "expect:hides=14:08 expect:layout=0")

    def test_strip_words_in_12x24_stay_clear_of_home_mode_bar(self):
        # TX on Home is a 12x24 word in the strip: its cell ends above the mode bar's text (934d80c5), both layouts
        for profile in ("", AMATEUR):
            self.run_script(profile + "pttdown expect:shows=TX expect:layout=0")

    def test_strip_words_take_8x16_before_an_item_drops(self):
        # On a list (the strip has the mode word) VOX, RX, the monitor and the clock fit only with the words in 8x16:
        # the words shrink, and VOX, the last of them, stays
        self.run_script(GPS_CLOCK + "long:back gps:fix vox:on rxonly:on mon ok 1 expect:screen=contacts "
                        "expect:shows=VOX expect:shows=RX expect:shows=14:08 expect:layout=0")

    def test_scan_gap_moves_along_the_zigzag(self):
        # The scan mark's 13 steps of 100 ms (a gap moving along the stroke, then the arrowhead out) are 13 different
        # strips, Day and Night
        for profile in ("", NIGHT):
            strips = {tuple(self.render_frame(profile + f"scankey wait:2000 wait:{k * 100}")[2:STRIP_H - 1])
                      for k in range(13)}
            self.assertEqual(len(strips), 13, f"{profile!r}: the scan mark doesn't step")

    def test_strip_marks_keep_their_gap(self):
        # The strip's icons start at their ink, the canvas offset taken off (panels_strip_icon): from the scan mark,
        # the unread mail, the lock and the pin to the power letter and the battery, each pair of neighbors is the
        # strip's 4 px gap apart (5 where an anti-aliased edge fades)
        for script in ("gps:fix msg:9991234,Hello wait:9000 lockkey wait:3000",
                       "gps:fix mon msg:9991234,Hello wait:9000 scankey wait:3000"):
            frame = self.render_frame(script)
            pane = frame[15][6 * 3:7 * 3]
            inked = [any(frame[y][x * 3:x * 3 + 3] != pane for y in range(4, STRIP_H - 2)) for x in range(155, 302)]
            runs = [x + 155 for x in range(len(inked)) if inked[x] and (x == 0 or not inked[x - 1])]
            ends = [x + 155 for x in range(len(inked)) if inked[x] and (x == len(inked) - 1 or not inked[x + 1])]
            gaps = [start - end - 1 for end, start in zip(ends, runs[1:])]
            self.assertGreaterEqual(len(gaps), 3, f"{script!r}: {runs}")
            self.assertTrue(all(4 <= g <= 5 for g in gaps), f"{script!r}: gaps {gaps}")

    @unittest.skipUnless(SIM_ZH.exists(), "uiSimZh not built (make -C tests/host uiSimZh)")
    def test_chinese_bar_labels_at_their_height_and_unlock_sentence_centered(self):
        # A bar with Chinese text puts both labels at the Chinese text's height (the 8x16 font's cell), centered on the
        # bar; Home's unlock sentence is centered on the bar
        bar = range(BAR_Y, BAR_Y + 32)
        for script in ("", "ok", "ok 8"):
            frame = self.render_frame(script, SIM_ZH, "zh")
            ground = frame[BAR_Y + 2][8 * 3:9 * 3]
            rows = [y for y in bar if any(frame[y][x * 3:x * 3 + 3] != ground for x in range(14, 40))]
            self.assertTrue(rows and max(rows) - min(rows) + 1 <= 16, f"{script!r}: OK's ink rows {rows}")
            self.assertLessEqual(abs((min(rows) + max(rows)) / 2 - (BAR_Y + 15.5)), 4, f"{script!r}: rows {rows}")
        frame = self.render_frame("lockkey wait:5000", SIM_ZH, "zh")
        ground = frame[BAR_Y + 2][8 * 3:9 * 3]
        cols = [x for x in range(6, 304) if any(frame[y][x * 3:x * 3 + 3] != ground for y in range(BAR_Y + 4, BAR_Y + 28))]
        self.assertLessEqual(abs((min(cols) + max(cols)) / 2 - 155), 2, f"the unlock sentence spans {min(cols)}-{max(cols)}")

    def test_commercial_crowded_status_keeps_the_clock_and_device_icons(self):
        setup = (
            GPS_CLOCK + "long:back gps:fix quick 7 ctx 3 5 ok wait:3000 "
            "expect:dual=1 roam:ready prototype:bt_connected prototype:dstar_on "
            "prototype:crypt_arc4 prototype:talkaround_on lockkey wait:3000"
        )
        check = " expect:shows=21_Nov expect:shows=14:08 expect:shows=ARC4 expect:layout=0"
        # (an unread message: a mark that comes before the clock, so it has room in this crowd)
        crowded = ink_map(self.render_frame(setup + " vox:on prototype:record_on msg:9991234,Hello wait:9000" + check))
        toggled = ink_map(self.render_frame(setup + " vox:on prototype:record_on wait:9000" + check))
        self.assertTrue(crowded[:STRIP_H] != toggled[:STRIP_H], "a mark should change the strip")
        self.assertTrue(crowded[STRIP_H:BAR_Y] == toggled[STRIP_H:BAR_Y], "Home under the strip stays")
    def test_operational_activity_stays_visible(self):
        self.run_script("dlmode:p25 p25t:1 expect:shows=Finding_system")
        self.run_script("t3 dlpos:3 t3state:fallback expect:shows=Fallback")
        self.run_script("aprstx expect:shows=TX_APRS aprsend expect:hides=TX_APRS")

    def test_narrow_display_short_forms(self):
        # The 220 x 310 display (240x320i10x5) in the panels theme, the look it starts in: the Menu in two columns, so
        # every label is whole in 9x18, Programming and Connections on one line, one page
        narrow, panels = "240x320i10x5", ""	# its radio starts in panels
        self.run_script(panels + "ok expect:screen=hub expect:shows=Connections expect:hides=Links "
                        "expect:shows=Contacts expect:shows=Messages expect:shows=Call_log expect:shows=Location "
                        "expect:shows=Settings expect:shows=Programming expect:shows=Scan_&_Roam "
                        "expect:bar=Open|Back|Menu expect:cuts=0 expect:layout=0", narrow)
        self.run_script(panels + "ok 7 expect:screen=connections expect:shows=Connections expect:layout=0", narrow)
        # Quick in two columns: its names in 9x18, whole where a tile holds them; a CTCSS tone whole
        self.run_script(panels + "quick expect:shows=Timeslot expect:shows=TG/Contact expect:shows=Color_code "
                        "expect:layout=0", narrow)
        self.run_script(panels + "down quick expect:shows=T100.0 expect:layout=0", narrow)
        # Display profile's row takes its short form beside its value; the full width keeps the long one
        self.run_script(panels + "ok 8 1 expect:shows=Profile expect:hides=Display_p expect:shows=Commercial "
                        "expect:layout=0", narrow)
        # Dual watch: a pane's line that 12x24 would cut takes 8x16, whole
        self.run_script(panels + "quick 7 wait:3000 expect:shows=County_fire expect:shows=Local_repeaters "
                        "expect:layout=0", narrow)

    def test_gui_switch_keeps_channel_and_display_preferences(self):
        self.run_script(
            "down ok 8 1 row:Display_profile ok gui:original expect:screen=home "
            "expect:shows=Valley_rpt expect:freq=147060000 "
            "ok 8 1 expect:hides=Display_profile gui:prototype expect:screen=home "
            "expect:centered=Valley_rpt ok 8 1 expect:shows=Amateur"
        )

    def test_session_keeps_native_menu_state_and_reports_bad_input(self):
        with tempfile.TemporaryDirectory() as temp:
            image = Path(temp) / "ui.png"
            run = subprocess.run(
                [SIM, "--geom", GEOMETRY, "--interactive", "--out", image],
                input="ok expect:screen=hub\nnot-a-key\nexpect:screen=hub\nback expect:screen=home\n",
                capture_output=True, text=True, timeout=15,
            )
            self.assertEqual(run.returncode, 0, run.stderr)
            replies = run.stdout.splitlines()
            self.assertEqual(len(replies), 5, run.stdout)
            self.assertEqual(replies[:2], ["OK", "OK"])
            self.assertTrue(replies[2].startswith("ERROR"), run.stdout)
            self.assertEqual(replies[3:], ["OK", "OK"])
            data = image.read_bytes()
            self.assertEqual(data[:8], b"\x89PNG\r\n\x1a\n")
            self.assertEqual(int.from_bytes(data[16:20], "big"), 620)
            self.assertEqual(int.from_bytes(data[20:24], "big"), 480)


if __name__ == "__main__":
    unittest.main()

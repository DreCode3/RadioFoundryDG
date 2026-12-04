<!-- SPDX-License-Identifier: MIT -->

# CS120D bring-up checklist

The first checks of the CS120D port (`make BOARD=cs120d`) on the radio, what each proves, and what to change when one
fails. Hardware facts: [hardware-cs120d.md](../spec/hardware-cs120d.md). Nothing has run on a radio yet.

The first image is the bring-up screen (`CS120D_BRINGUP=1`, the default until the UI has 128x32 layouts): no PC link,
no RF, no codec, and nothing written to the data flash. The radio driver refuses to transmit, so PTT does nothing.

## 0. Before anything

1. **Recovery first.** Have the vendor's updater and your stock update file ready. Holding PTT and the top key at
   power-on enters update mode before the loader starts any firmware ([hardware-cs120d.md](../spec/hardware-cs120d.md)
   2.1); flashing the stock file there brings the stock firmware back.
2. **Calibration backup.** Keep your saved copy of the factory calibration record. This image never writes the data
   flash, but the backup is the only way back from a mistake.
3. Build: `make BOARD=cs120d` (csky-elf GCC: `tools/build-csky-toolchain.sh`).
4. Wrap the image for the vendor's updater, with your stock file:
   `python3 tools/usb_bulk_loader.py wrap --stock STOCK.bin build/cs120d/rfoundry_cs120d.bin OUT.bin`.
   `python3 tools/usb_bulk_loader.py check STOCK.bin` first checks the stock file. Keep the wrapped file to yourself,
   like the stock file.
5. Flash `OUT.bin` with the vendor's updater in update mode, as you would the stock file.

## 1. Power and display

For five seconds after power-on the screen shows the pattern: a one-pixel border on all four edges, a filled square and
`TOP LEFT` in the top left corner, `RadioFoundry bring-up` below it, and a ruler along the bottom edge with a tick
every 16 columns, taller every 64. Then it shows the readings (sections 3 to 6).

| Step | Expect | If not |
|---|---|---|
| Switch on | The radio stays on | Power hold `PIN_POWER_HOLD` (PTB0). Turns off after a moment: the power switch logic in `power_cs120d.c` misreads POW_DET; note the `Pwr` reading if you saw it |
| Picture | The pattern, upright and readable | Blank: the controller's init (`display_cs120d.c`, `st7567.c`), the display pins, `io_init` in `board.c`; mirrored left to right: `seg_reverse`; upside down: `com_reverse`; faint or black: `contrast`, `regulator`, `bias` |
| Border | All four edges, nothing cut | Left edge missing or garbage at the right: `col_offset` (count the columns lost; the ruler's ticks help) |
| Backlight | Steps 100, 50, 20, 100 percent over the five seconds, then stays on | Never on: `PIN_BACKLIGHT` (PTA16) or the PWM1 settings in `display_cs120d.c`; on but never dims: PWM doesn't reach the pin, switch it as a GPIO instead |
| LEDs | TX LED one second, RX LED one second, both off one second, repeating | `PIN_LED_TX` (PTB12), `PIN_LED_RX` (PTB13) |

## 2. Data flash

The bottom line reads `Flash EF4018 ok` for a Winbond W25Q128 (another maker's 16 MB chip shows its own ID and
`ok`). `000000 none` or `FFFFFF none`: the chip doesn't answer. Check `PIN_FLASH_CS` (PTA18) and the SPI0 pins in
`io_init` ([hardware-cs120d.md](../spec/hardware-cs120d.md) 7).

## 3. Keys

The top line names the keys held; the second shows the raw lines in hex. Raw bit = strobe x 4 + input for the keypad
(strobes K5 to K9 are 0 to 4, inputs K1 to K4 are 0 to 3), then bit 20 PTT, 21 the accessory jack's PTT, 22 the top
key, 23 SK1, 24 SK2.

Press every key in turn and write down the name shown and the raw value. For the six front keys also note where each
sits on the radio. A key whose name is wrong: fix `map` in `input_cs120d.c`. No raw bit at all: the strobe direction
may be the wrong way round (the file's header comment).

## 4. Channel switch

`Sw` on the second line is the switch's four contacts in hex. Turn it through every position from the first and
write down the code at each. The list becomes the code-to-position table.

## 5. Battery

`Bat` is ADC channel 3, raw (0 to 1023). Measure the battery voltage with a meter at the same time and write down both.
A second pair at a different charge checks that the scale is linear.

## 6. Power switch

`Pwr` is ADC channel 7 (POW_DET). Write it down with the radio on, then turn the knob off: the radio should switch off
within a few seconds. If it stays on, the reading after the turn is what `power_cs120d.c` needs.

## Results

Send the notes back: they go into [hardware-cs120d.md](../spec/hardware-cs120d.md) and the board's seed record.

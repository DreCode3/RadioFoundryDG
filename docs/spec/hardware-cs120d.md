<!-- SPDX-License-Identifier: MIT -->
<!-- Copyright (c) 2026 The RadioFoundry Authors -->
# Connect Systems CS120D (V2 board)

The CS120D is Connect Systems' name for the Covalue DR5810S, a DMR handheld on the HR_C7000 SoC. This page covers one
build of it: the UHF (400 to 480 MHz) model on the V2 board (AK1590 synthesizer, AK2365A IF receiver), hardware
version V1.4, loader R2.04, stock firmware V2.01.65. Radios with the later BK4819 board (stock firmware V3.x) are a
different board and are not covered.

Sources, marked in each section:

- **Schematic:** the manufacturer's public V2 service manual (schematics, parts list and placement drawing).
- **SoC guide:** the manufacturer's public HR_C7000 documents.
- **Clean-room spec:** a specification written for this port from the stock firmware, its update tools and USB
  captures of one radio, under [CLEANROOM.md](../CLEANROOM.md). It holds facts only and is not in this repository.
- **Radio:** checked on the radio. Nothing on this page is yet.

## 1. Identity

The radio reports its hardware, loader, firmware and radio-data versions to the vendor's PC software over USB (2.4).
The vendor classes hardware below V2.0 with firmware V2.0x.xx as the AK1590/AK2365A board. The board's silkscreen
reads `DR5800-2V02`. (Schematic, clean-room spec.)

## 2. Loader and program flash

### 2.1 Update mode

The loader reads PTT (PTB15) and the top key (PTB11) before it starts the application. With both held at power-on it
enters update mode, and the LED cycles red, green and orange. It does not check the application first, so a broken
application can be replaced this way. Without the keys it jumps to `0x0300C000` whatever is there. (Clean-room spec,
from a loader file of the same version label; the radio's own loader has not been read.)

### 2.2 Handoff

The loader jumps to `0x0300C000` without resetting the stack, interrupts or clocks. It runs the SoC from the PLL with
feedback divider 28 and post dividers 2 and 2, but its reference divider field holds 0, outside the SoC guide's range
of 1 to 63, so the CPU clock is not established. It sets APB to a quarter of the CPU clock and the flash controller's
clock divider to 4, and leaves quad mode as it found it. RadioFoundry therefore moves to the oscillator and programs
the PLL, the bus dividers and the flash controller itself (`HRC_LOADER_RECLOCK`). No watchdog use was found in the
loader or the stock application. (Clean-room spec, SoC guide.)

### 2.3 Program flash

Program flash is an 8 MB W25Q64-class chip (IC402), mapped at `0x03000000`. The loader occupies the area below
`0x0300C000`. The stock application occupies `[0x0300C000, 0x0308C68C)`.

The loader's update erases 4 KB sectors from `0x0300C000` by the block count it is sent and writes 44 bytes a block.
Its write routine writes nothing that starts at or above `0x03200000`, so images up to 2,047,980 bytes fit. What lies
between `0x0308D000` and `0x03200000` is not known: until a read of the chip shows it, test images stay inside the
stock application's area. `0x03800000` is the flash controller's data port, not stored data. (Schematic, clean-room
spec.)

### 2.4 Update protocol

The loader and the stock application talk to the PC on USB, VID:PID `1206:0227`, bulk endpoints OUT `0x02` and IN
`0x81`. Every frame is 64 bytes: `0xA1`, a big-endian command, two 16-bit fields, a payload length, up to 53 payload
bytes, a big-endian 16-bit sum of bytes 0 to 60 plus the footer, and the footer `0xA4`. A reply's command is the
request's with bit 15 set.

| Command | Mode | Use |
| --- | --- | --- |
| `0x43`, `0x42`, `0x44` | Update | Start, one 44-byte block, finish |
| `0x06` | Normal | Version information: five replies of 52 bytes make a 256-byte block. Radio data at `0x10`, hardware at `0x40`, loader at `0x78`, firmware at `0x94`, NUL-terminated ASCII |
| `0x60` | Normal | Calibration read: ten replies of 52 bytes; reply i holds record bytes from 52 × i |
| `0x64` | Normal | Calibration write. Never sent by RadioFoundry |

The vendor's update file is a 128-byte header, the image under a repeating 256-byte XOR transform, and two trailer
bytes the updater never sends. The transform can be derived from the stock V2.01.65 file itself and checked by its
SHA-256, `201fd139a54f7bcfab9b2cfa0742999eb030965f2e0e274a6e056c3ea0b29ab7`; it is never stored in this repository.
(Clean-room spec, USB captures of one radio.)

[tools/usb_bulk_loader.py](../../tools/usb_bulk_loader.py) wraps a RadioFoundry image in this format, taking the
transform and header from the owner's stock file each time. It sets the length at `0x14`, keeps `0x6C` to `0x6F` zero,
pads the image to whole 44-byte blocks with `0xFF` and writes a zero trailer. It refuses an image whose erase would pass
`0x0308D000`, the end of what the stock update erases, unless asked, and any image whose erase would pass `0x03200000`:
at most 528,352 and 2,047,980 bytes.

## 3. Pins

GPIO numbers are pin indices: 0 to 31 bank A, 32 to 63 bank B, 64 to 95 bank C. The full map is
[boards/cs120d/pins.h](../../boards/cs120d/pins.h). (Schematic; start-up order from the clean-room spec.)

### 3.1 Power and rails

| Pin | Net | Use |
| --- | --- | --- |
| PTB0 | POW_C | Power hold. The stock firmware drives it high first |
| PTB1 | 5RC | Receive rail. Stock drives it high, after PTB3 and PTB6 |
| PTB3 | SAVE | 5C control. Stock drives it low |
| PTB6 | 5TC | Transmit rail. Stock drives it low |
| PTB2, PTB4, PTB5 | | Microphone power, speaker control, audio control |
| PTB12, PTB13 | | TX and RX LEDs |
| PTA16 | LAMP | Backlight, high = on; also the SoC's PWM1 output. Stock only switches it |

### 3.2 Keys

PTT (PTB15), the accessory jack's PTT (PTB23), the top key (PTB11) and the side keys SK1 (PTB17) and SK2 (PTB16) are
direct inputs with pull-ups, low when pressed. The channel switch has four contacts on PTB7 to PTB10, low when closed;
its code for each position is to be measured on the radio.

The keypad has nine lines: K1 PTB24, K2 PTC13, K3 PTC14, K4 PTC12, K5 PTC11, K6 PTC10, K7 PTC9, K8 PTC8, K9 PTC7.
Each key joins one of K1 to K4 to one of K5 to K9:

| | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| K5 | front K1 | front K2 | front K3 | front K4 |
| K6 | 3 | 6 | 9 | # |
| K7 | 2 | 5 | 8 | 0 |
| K8 | 1 | 4 | 7 | * |
| K9 | front K5 | front K6 | | |

Where the six front keys sit on the radio is not yet recorded, so the key map gives them provisional roles.

### 3.3 Analog inputs

| ADC channel | Net |
| --- | --- |
| 0 | VOX |
| 1 | DCS-IN |
| 2 | DTMF |
| 3 | BATT, through a divider whose ratio is to be measured |
| 4 | KEYB-DET |
| 5 | RSSI, from the AK2365A |
| 6 | BUSY |
| 7 | POW_DET |

## 4. PC link

The accessory jacks carry the SoC's own USB lines: D+ on the 2.5 mm jack and D− on the 3.5 mm jack, each through
22 Ω, with no USB-to-serial bridge. UART0 can reach the same contacts only through two resistors the parts list
omits, so no serial port is assumed. The SoC's USB controller has no RadioFoundry driver yet, so this port has no PC
link until one is written. Stock uses endpoints `0x81`, `0x02`, `0x83` and `0x04`. (Schematic, clean-room spec.)

## 5. Display

A 128 x 32 monochrome LCD with an ST7565R-class controller, driven over a write-only serial bus on GPIO: reset PTC2,
chip select PTC3, command or data PTC4, clock PTC5, data PTC6. The stock firmware sets bias 1/9, regulator ratio 3,
electronic volume `0x38`, start line 0 and normal segment and common order, and draws 128 columns from column 0 in
four pages. The fitted controller and the panel's orientation are to be checked on the radio. (Schematic, clean-room
spec.)

## 6. RF

| Part | Lines |
| --- | --- |
| AK1590 synthesizer | Select PTB18, data PTB19, lock detect PTB20, clock PTB21 |
| AK2365A IF receiver | Power down PTA23, reset PTA24, clock PTA25, data PTA26, chip select PTA27; RSSI on ADC channel 5 |
| Switches | VCO switch PTB22, RF APC switch PTB14 |

The radio driver is not written yet. (Schematic, clean-room spec.)

## 7. Data flash

The data flash is a 16 MB W25Q128-class chip (IC401), alone on its bus:

| Chip pin | SoC pin | Use here |
| --- | --- | --- |
| `/CS` | PTA18, pulled up by 100 kΩ | GPIO, low = selected |
| `CLK`, `DI`, `DO` | PTA20, PTA21, PTA22 | SPI0 clock, master out and master in |
| `/WP`, `/HOLD` | none, tied high | |

PTA18 is also SPI0's own chip-select output; this build keeps it a GPIO and gives the other three pins to the SPI0
controller. Stock drives all four pins as GPIO. The program flash is on the SoC's separate program-flash interface.
(Schematic, SoC guide, clean-room spec.)

The stock firmware uses:

| Address | Contents |
| --- | --- |
| `0x1000` | The 512-byte factory calibration record, in a 4 KB sector it erases and rewrites whole. It carries no checksum |
| `0x3000` | One 4 KB sector, purpose unknown |
| `0x28000` to about `0x99000` | The codeplug |
| `0xC00000` onward | Records |
| `0xFD0000` | Records |
| `0xFD1000` | A six-byte identity record the loader reads at every start |
| `0xFD2000` to `0xFEC000` | Loader staging and records |

No range is known to be free, so this build writes nothing to the chip: its write floor is the chip's end, and its
settings and codeplug areas are read-only placeholders. (Clean-room spec.)

## 8. Codec

The stock codec's code is the same as the GD-88's. Its tables differ, and stock copies them to modem SRAM
`[0x180051B8, 0x18007FF0)`. RadioFoundry's codec slot is `[0x031E8000, 0x03200000)`, the top of the loader's write
range, and the code runs in the SRAM window `[0x44E00, 0x58000)`. The codec profile for the stock V2.01.65 file is not
written yet. (Clean-room spec.)

## 9. Bring-up state

Written from the schematic and not yet run: the board's pins and start-up levels, the display, the keys, the power
hold and switch, and diagnostics lines with the raw key, channel switch, battery, power-detect and RSSI readings. The
radio driver is a stub that refuses to transmit. Open: the radio driver, the USB driver, storage, the battery scale,
the channel switch's codes and the front keys' places.

Until the UI has 128 x 32 layouts the default build shows a bring-up screen in place of the core's drawing
(`CS120D_BRINGUP`, `bringup_cs120d.c`): an orientation and column pattern, then the keys held, the raw key and switch
lines, the raw battery and power-detect readings and the data flash's ID. The bench steps are in
[cs120d-bringup.md](../testing/cs120d-bringup.md).

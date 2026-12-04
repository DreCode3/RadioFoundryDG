// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The RadioFoundry Authors
// CS120D (V2 board) pin map by GPIO pin index (0-31 bank A, 32-63 B, 64-95 C), from the manufacturer's public V2
// schematic (docs/spec/hardware-cs120d.md 3). None is checked on the radio yet; levels marked "stock" are the ones the
// stock firmware sets at start-up
#ifndef CS120D_PINS_H
#define CS120D_PINS_H

#define PIN_BACKLIGHT		0x10	// PTA16, LAMP: high = on. Also the SoC's PWM1 output
#define PIN_FLASH_CS		0x12	// data flash chip select, low = selected (provisional: the other HR_C7000 boards' pin)
#define PIN_IF_PDN		0x17	// PTA23, AK2365A power down
#define PIN_IF_RSTN		0x18	// PTA24, AK2365A reset, low = in reset
#define PIN_IF_CLK		0x19	// PTA25, AK2365A serial clock
#define PIN_IF_DATA		0x1A	// PTA26, AK2365A serial data
#define PIN_IF_CS		0x1B	// PTA27, AK2365A chip select

#define PIN_POWER_HOLD		0x20	// PTB0, POW_C: high keeps the radio on (stock: high first)
#define PIN_RX_RAIL		0x21	// PTB1, 5RC: the receive rail (stock: high, last)
#define PIN_MIC_POWER		0x22	// PTB2
#define PIN_SAVE		0x23	// PTB3, 5C save control (stock: low)
#define PIN_SPK_CTRL		0x24	// PTB4, speaker control
#define PIN_AF_CTRL		0x25	// PTB5, audio frequency control
#define PIN_TX_RAIL		0x26	// PTB6, 5TC: the transmit rail (stock: low)
#define PIN_CHSW0		0x27	// PTB7-PTB10: the channel switch's four contacts, low = closed
#define PIN_KEY_TOP		0x2B	// PTB11, top (alarm) key, low = pressed. With PTT at power-on: update mode
#define PIN_LED_TX		0x2C	// PTB12, high = on (provisional)
#define PIN_LED_RX		0x2D	// PTB13, high = on (provisional)
#define PIN_APC_SW		0x2E	// PTB14, RF APC switch
#define PIN_KEY_PTT		0x2F	// PTB15, PTT, low = pressed
#define PIN_KEY_SK2		0x30	// PTB16, side key 2, low = pressed
#define PIN_KEY_SK1		0x31	// PTB17, side key 1, low = pressed
#define PIN_PLL_CS		0x32	// PTB18, AK1590 select
#define PIN_PLL_DATA		0x33	// PTB19, AK1590 data
#define PIN_PLL_LD		0x34	// PTB20, AK1590 lock detect
#define PIN_PLL_CLK		0x35	// PTB21, AK1590 clock
#define PIN_VCO_SW		0x36	// PTB22, VCO switch
#define PIN_KEY_EXT_PTT		0x37	// PTB23, PTT on the accessory jack, low = pressed
#define PIN_KEY_K1		0x38	// PTB24, keypad line K1

#define PIN_LCD_RESET		0x42	// PTC2, low = reset
#define PIN_LCD_CS		0x43	// PTC3, low = selected
#define PIN_LCD_DC		0x44	// PTC4, low = command
#define PIN_LCD_CLK		0x45	// PTC5, a bit is taken on the rising edge
#define PIN_LCD_DATA		0x46	// PTC6, MSB first
#define PIN_KEY_K9		0x47	// PTC7-PTC14: keypad lines K9, K8, K7, K6, K5, K4, K2, K3
#define PIN_KEY_K8		0x48
#define PIN_KEY_K7		0x49
#define PIN_KEY_K6		0x4A
#define PIN_KEY_K5		0x4B
#define PIN_KEY_K4		0x4C
#define PIN_KEY_K2		0x4D
#define PIN_KEY_K3		0x4E

// ADC channels (hardware-cs120d.md 3.3)
#define ADC_BATTERY		3u	// BATT, through a divider whose ratio is not yet measured
#define ADC_RSSI		5u	// AK2365A RSSI
#define ADC_POWER_DETECT	7u	// POW_DET

// The keypad (hardware-cs120d.md 3.2): every key joins one of K1-K4 to one of K5-K9. This build drives K5-K9 low one
// at a time and reads K1-K4
#define KEY_STROBES		5
#define KEY_INPUTS		4

#endif

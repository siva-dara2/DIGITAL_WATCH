
# LPC2129 Multi-Function Digital Watch ⌚

A digital watch built on the LPC2129 (ARM7) in Embedded C, with a 20x4 LCD interface.

## Features
- 🕒 Clock and date using the on-chip RTC
- ⏰ Alarm with PWM-driven buzzer
- ⏱️ Stopwatch with 10 ms resolution (Timer1)
- 🧮 Calculator with 4x4 keypad (+, −, ×, ÷)
- 🐉 Dragon Game with custom LCD characters and live score

## Hardware
- LPC2129 development board
- 20x4 character LCD
- 4 push switches
- 4x4 matrix keypad
- Buzzer

## Pin Connections
| Component | Pin |
|---|---|
| SW1 | P0.16 |
| SW2 (EINT1) | P0.14 |
| SW3 (EINT2) | P0.15 |
| SW4 (EINT3) | P0.20 |
| Buzzer (PWM5) | P0.21 |
| Keypad rows | P1.20 – P1.23 |
| Keypad columns | P1.16 – P1.19 |
| LCD | See `lcd.h` |

## How to Use
Press **SW1** on the clock screen to open the menu.

| Switch | Menu option |
|---|---|
| SW1 | Alarm |
| SW2 | Stopwatch |
| SW3 | Calculator |
| SW4 | Dragon Game |

- **Alarm:** SW1 increases the value, SW2 confirms (hour, then minute). SW1 stops the buzzer.
- **Stopwatch:** SW1 starts and stops, SW2 exits.
- **Calculator:** Enter up to 4 digits, an operator, the second number, then `=`. Press `0` to calculate again.
- **Dragon Game:** SW1 jumps over the cactus.

## Build and Flash
1. Create a Keil µVision project for the LPC2129.
2. Add `WATCH.c` and the LCD source files.
3. Build the HEX file and flash it using Flash Magic.

## Known Limitations
- The alarm is delayed while the menu or another app is open.
- Date and time reset to the values in `RTC_INIT()` after a reset.

## Future Improvements
- Set date and time using the keypad
- Bluetooth time sync through UART

## Author
**Dasari Siva Sankara Vara Prasad**
B.E. ECE, Bharath University

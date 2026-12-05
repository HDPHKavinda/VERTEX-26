
# Practical 02 — Buzzer Control

**VERTEX IoT Workshop | Embedded Output Control**

## Objective

Make a buzzer sound with an ESP32 GPIO pin using `tone()`, and stop it with `noTone()`.

## Learning Outcomes

- Configure a GPIO pin as an output.
- Make a sound with `tone()` and stop it with `noTone()`.
- Use `delay()` to control timing.
- Understand the difference between an active and a passive buzzer.

## Components Required

- ESP32 development board
- 1 passive buzzer module, 3 pins (from the kit)
- Breadboard
- Jumper wires
- USB data cable
- Computer with Arduino IDE 2.0 or later

## Wiring

![Practical 02 wiring](wiring.png)

| Component | Connection |
|---|---|
| Buzzer module **VCC** | ESP32 5V (pin marked VIN or 5V) |
| Buzzer module **I/O** | ESP32 GPIO 19 |
| Buzzer module **GND** | ESP32 GND |

> Follow the labels printed on your buzzer module (**VCC**, **I/O**, **GND**). The pin order can differ.

## Software Setup

1. Open Arduino IDE.
2. Select the appropriate ESP32 board and serial port.
3. Open `template.ino`.
4. Complete the missing code sections.
5. Verify and upload the sketch.
6. Listen for the buzzer's ON/OFF pattern.

## Expected Output

The buzzer sounds for about 500 milliseconds, stays silent for about one second, and repeats.

## Understanding the Code

- `setup()` runs once after startup or reset.
- `loop()` repeats continuously.
- `pinMode()` configures the GPIO pin.
- `tone(BUZZER_PIN, 2000)` starts a 2000 Hz sound.
- `noTone(BUZZER_PIN)` stops it.
- `delay()` controls how long the program waits.

## Important Concept

Our kit uses a **passive buzzer**: just setting the pin HIGH makes no sound. It needs a fast switching signal, which `tone()` creates. (An **active** buzzer is a different part that beeps by itself when powered.)

The buzzer will be triggered by a push button in Practical 03.

## Challenges

1. Change how long the sound lasts.
2. Change the pitch: try 1000, 2000 and 2700.
3. Create a short beep followed by a longer pause.
4. Explain how the buzzer practical builds on the LED practical.

## Troubleshooting

**No sound**
- Check the wiring: VCC → 5V/VIN, I/O → GPIO 19, GND → GND.
- Confirm that the correct GPIO is used.
- Make sure the code uses `tone()`. `digitalWrite()` alone gives no sound on this buzzer.
- Verify its voltage and current requirements.

**Unexpected behavior**
- Check for loose connections.
- Verify the selected board and upload port.
- Confirm that the code matches the connected GPIO.

## Files

> The code files are added to this folder **during the workshop**. When the team tells you, download the repository again (or run `git pull`).

- `template.ino` — participant starter code
- `solution.ino` — complete reference implementation

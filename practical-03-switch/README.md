
# Practical 03 — Switch Input (Push Button)

**VERTEX IoT Workshop | Reading an Input**

## Objective

Read a push button with an ESP32 and show its state in the Serial Monitor. While the button is pressed, the LED and the buzzer are ON. When it is released, both are OFF.

## Learning Outcomes

By completing this practical, participants will learn to:

- Connect a push button to a GPIO pin.
- Configure a pin as an input with `INPUT_PULLUP`.
- Read a pin with `digitalRead()`.
- Make a decision with `if` and `else`.
- Print messages to the Serial Monitor.
- Understand why a pressed button reads LOW.

## Components Required

- ESP32 development board
- Breadboard
- 1 push button (4 legs)
- 1 red LED
- 1 × 220 Ω resistor
- 1 passive buzzer module (3 pins)
- Jumper wires
- USB data cable
- Computer with Arduino IDE 2.0 or later

## Wiring

![Practical 03 wiring](wiring.png)

| Component | Connection |
|---|---|
| Push button, one leg | ESP32 GPIO 18 |
| Push button, the diagonally opposite leg | GND |
| ESP32 GPIO 23 | 220 Ω resistor |
| Resistor other end | LED anode (long leg) |
| LED cathode (short leg) | GND |
| Buzzer module **VCC** | ESP32 5V (pin marked VIN or 5V) |
| Buzzer module **I/O** | ESP32 GPIO 19 |
| Buzzer module **GND** | ESP32 GND |

```
ESP32 GPIO 18 ──── button ──── GND
ESP32 GPIO 23 ──── 220 Ω ──── LED (+) ... LED (−) ──── GND
ESP32 5V/VIN  ──── buzzer module VCC
ESP32 GPIO 19 ──── buzzer module I/O
ESP32 GND     ──── buzzer module GND
```

- The button needs **no resistor**. We use the ESP32's built-in pull-up (`INPUT_PULLUP`).
- These are the same pins as Practical 04 and the final challenge, so you can keep the same wiring.
- **3-pin button module instead of a 4-leg button?** VCC → 3V3, GND → GND, OUT → GPIO 18. The same code works.
- **A 4-leg button:** the two legs that are side by side are already connected inside the button. Use two **diagonal** legs. Then the circuit is only closed when you press.

## New Idea: Reading an Input

In Practicals 01 and 02 we only **wrote** to pins (`digitalWrite`). Now we **read** a pin with `digitalRead()`.

`INPUT_PULLUP` turns on a small resistor inside the ESP32 that pulls the pin up to 3.3 V:

| Button | What the pin reads | Why |
|---|---|---|
| Not pressed | HIGH | the pull-up holds the pin at 3.3 V |
| Pressed | **LOW** | the button connects the pin to GND |

So **pressed = LOW**. This is the opposite of what many people expect.

> Follow the labels printed on your buzzer module (**VCC**, **I/O**, **GND**). The pin order can differ.

## The Buzzer: Ready-Made Helpers

The buzzer is passive, so it needs `tone()`. `tone()` should be started only once, not again on every loop.
The sketch already contains two helpers that handle this:

- `buzzerOn()` starts the sound.
- `buzzerOff()` stops it.

## Software Setup

1. Open Arduino IDE.
2. Select the ESP32 board and serial port.
3. Open `template.ino`.
4. Fill in each blank. The comment above it explains what to write.
5. Verify and upload the sketch.
6. Open the **Serial Monitor** and set it to **115200**.
7. Press and release the button.

## Expected Output

| Button | Serial Monitor | LED | Buzzer |
|---|---|---|---|
| Held down | `Switch PRESSED` | ON | sounds |
| Released | `Switch NOT PRESSED` | OFF | silent |

The message repeats about ten times a second.

**Tip:** check the Serial Monitor first. If the message changes when you press, the switch works, and any other problem is in the LED or buzzer part.

## Challenges

1. Make the buzzer beep 3 times on each press. (Use `buzzerOn()`, `delay()`, `buzzerOff()`.)
2. **Toggle mode:** one press turns LED and buzzer ON, the next press turns them OFF. (A hint is in the comment at the end of `solution.ino`, when it is added.)
3. Add **debounce** so one press is never counted twice.

## Troubleshooting

**The LED is always on**
- The button is probably wired to the wrong legs. Legs side by side are already connected. Use diagonal legs.

**Nothing happens**
- Check that one button leg goes to GPIO 18 and the other to GND.
- Check that `BUTTON_PIN` is 18 and that you set it to `INPUT_PULLUP`.
- Check the LED direction and the resistor.

**The buzzer is silent**
- Make sure you call `buzzerOn()`. `digitalWrite()` alone gives no sound on a passive buzzer.
- Check the module wiring: VCC → 5V/VIN, I/O → GPIO 19, GND → GND.

**Serial Monitor is empty or shows strange symbols**
- Set the Serial Monitor to **115200**.
- Check that you added `Serial.begin(115200);` in `setup()`.

**It always says `Switch PRESSED` (or never does)**
- Always: use two **diagonal** legs of the button.
- Never: check the GPIO 18 and GND wires.

**Sketch does not upload**
- Check the selected board and serial port.
- Use a USB data cable.

## Files

> The code files are added to this folder **during the workshop**. When the team tells you, download the repository again (or run `git pull`).

- `template.ino` — participant starter code
- `solution1.ino` — first step: the switch and the LED
- `solution.ino` — complete reference implementation

## Safety

Disconnect USB power before changing wiring. Always use a current-limiting resistor with the LED.

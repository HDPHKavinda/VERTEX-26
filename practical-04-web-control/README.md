
# Practical 04 — Web-Based IoT Control

**VERTEX IoT Workshop | A Website Inside Your ESP32**

## The Big Idea

You can put a small **website inside the ESP32**. Your phone opens it, you press a button, and a real
LED switches on. The page can also show what the ESP32 **reads**, such as a switch.

```
 OUTPUT (page -> ESP32)
 1. PAGE    The ESP32 sends a web page to your phone.
 2. BUTTON  You press "Red LED ON" -> the page sends data in the address:
               /control?device=red&state=on
 3. CATCH   The ESP32 catches that address in handleControl(),
            reads device = red and state = on, and switches the pin.
 4. REPLY   The ESP32 answers "red turned on" -> the page shows it.

 INPUT (switch -> buzzer and page)
 5. You press the switch -> the ESP32 sounds the buzzer at once (no phone needed).
 6. The page asks  /switch  twice every second and shows PRESSED or RELEASED.
```

You will **not** write Wi-Fi or server code. That part is ready.

**Your practical:** the Red LED, Blue LED, buzzer and switch already work. **You add the Green and Yellow LEDs.**

## Learning Outcomes

By completing this practical, participants will be able to:

- Explain how a web page can live inside a microcontroller.
- Design a simple HTML page and preview it in VS Code.
- Explain how a button sends data in the address (`/control?device=red&state=on`).
- Read that data on the ESP32 with `server.arg()` and control a GPIO pin.
- See how an **input** (the switch) sounds the buzzer and shows its state on the web page.

## Components Required

- ESP32 development board
- 4 LEDs: red, blue, green, yellow
- 4 × 220 Ω resistors
- 1 passive buzzer module (3 pins)
- 1 push button (switch)
- Breadboard and jumper wires
- USB data cable
- Computer with Arduino IDE 2.0 or later, and VS Code
- Phone or computer with a web browser
- Local Wi-Fi network (2.4 GHz)

## Wiring

![Practical 04 wiring](wiring.png)

| Component | ESP32 connection |
|---|---|
| Red LED anode through 220 Ω resistor | GPIO 23 |
| Blue LED anode through 220 Ω resistor | GPIO 22 |
| Green LED anode through 220 Ω resistor | GPIO 21 |
| Yellow LED anode through 220 Ω resistor | GPIO 4 |
| All LED cathodes (short legs) | GND |
| Buzzer module **VCC** | 5V (pin marked VIN or 5V) |
| Buzzer module **I/O** | GPIO 19 |
| Buzzer module **GND** | GND |
| Switch, one leg | GPIO 18 |
| Switch, the diagonally opposite leg | GND |

- Every LED needs its own resistor. This protects the ESP32.
- Follow the labels printed on your buzzer module (**VCC**, **I/O**, **GND**). The pin order can differ.
- A 3-pin button module: VCC → 3V3, GND → GND, OUT → GPIO 18.

## Files

> The code files are added to this folder **during the workshop**. When the team tells you, download the repository again (or run `git pull`).

| File | What it is |
|---|---|
| `page.html` | The web page on its own. Open and design it in **VS Code** |
| `template.ino` | Your starter sketch, with **2 small tasks** (A, B) |
| `solution.ino` | The finished sketch, for help and comparison |

## How the Sketch Is Organised

| Part | What it does | Do you change it? |
|---|---|---|
| **PART 1 — Settings** | Wi-Fi name/password, which pin is which | Only the Wi-Fi name and password |
| **PART 2 — The web page** | The HTML page and a little JavaScript | **Task A** |
| **PART 3 — Catch the button, read the switch** | `handleRoot()`, `handleControl()`, `checkSwitch()`, `handleSwitch()`, `updateBuzzer()` | **Task B** |
| **PART 4 — Start-up** | Pins, joining Wi-Fi, printing the address, starting the web server | No |
| **PART 5 — Loop** | Answers the phone, reads the switch, plays the buzzer | No |

## Step 1 — Design the Page in VS Code

1. Open the `practical-04-web-control` folder in VS Code and click **`page.html`**.
2. Preview it: install the **"Live Preview"** extension (Microsoft), then right-click `page.html` → **Show Preview**, or double-click the file to open it in a browser.
3. Press a button. In preview mode the page shows what it **would** send:
   `Preview: the ESP32 would receive  /control?device=red&state=on`
4. Do **Task A** in `page.html`. Save. The preview updates.

## Step 2 — Your 2 Tasks

### Task A — HTML: add the Green and Yellow LED buttons (PART 2)

Each LED has a title and two buttons (ON and OFF). Look at the Red LED lines, then write the same
for **green** and for **yellow**.

Check it in the preview, then copy your page into **PART 2** of `template.ino`, between
`R"rawliteral(` and `)rawliteral"` (or make the same change directly in PART 2).

### Task B — C++: catch the two new LEDs (PART 3, `handleControl()`)

Under the `YOUR TASK B` comment, add one line for **green** and one for **yellow**.
Look at the Blue line above it. The pin names are in PART 1.

After uploading, all four LEDs can be switched from your phone.

## Step 3 — Upload and Test

1. In **PART 1**, type the Wi-Fi name and password given by the workshop team.
2. Arduino IDE: select the ESP32 board and port. **Upload**.
3. Open **Serial Monitor** at **115200**. Wait for `Open this address on your phone: http://192.168.x.y`
4. Phone on the **same Wi-Fi** → type that address.
5. Press each button: all four LEDs and the buzzer. Then hold the switch: the buzzer sounds and the page changes. Release it.

## How It Works

**A button sends data (PART 2, JavaScript):**

```javascript
const url = '/control?device=' + device + '&state=' + state;
const response = await fetch(url);            // send it to the ESP32
status.textContent = await response.text();   // show the ESP32's reply
```

**The ESP32 catches it (PART 3):**

```cpp
String device = server.arg("device");   // "red"
String state  = server.arg("state");    // "on"
```

**The page reads the switch (PART 2, ready):**

```javascript
setInterval(readSwitch, 500);   // ask /switch twice every second
```

**The buzzer** is passive, so the ESP32 uses `tone()` and `noTone()`. Two things can ask for it: the web button
(`webBuzzer`) and the switch (`switchPressed`). The ready function `updateBuzzer()` sounds it if **either** is true.

## Challenges

1. Change the page title, heading and button colours.
2. Add an **ALL OFF** button. (Hint: a new device name like `all`.)
3. When the switch is pressed, also light the red LED.
4. Explain, in your own words, how pressing a button on your phone turns on a real LED.

## Troubleshooting

**The preview shows "Preview: ..."** — That is correct on your computer. It only really works on the ESP32's address.

**ESP32 cannot connect to Wi-Fi** — Check name and password in PART 1; the network must be 2.4 GHz; read Serial Monitor.

**Webpage does not open on the phone** — Use the exact address from Serial Monitor; same network; some networks block devices from seeing each other (client isolation).

**"Unknown device: green" or "Unknown device: yellow"** — Task B is missing or has a typo.

**The switch always says PRESSED / the buzzer never stops** — Wrong switch legs: use diagonal legs.

**LED stays off** — Check wiring, the LED direction and the GPIO number.

**No buzzer sound** — Check the module wiring: VCC → 5V/VIN, I/O → GPIO 19, GND → GND.

**Sketch does not compile** — Board must be an ESP32; your Task A lines must stay between `R"rawliteral(` and `)rawliteral"`.

## Safety and Network Notes

- Disconnect USB power before changing wiring.
- Never connect an LED without a resistor. Never connect 5V or 3V3 directly to GND.
- This control page has no password. Use it only on the workshop network.

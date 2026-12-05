# VERTEX 2026 — IoT Workshop

A hands-on IoT workshop by the IEEE Robotics and Automation Society (RAS) Student Branch Chapter of IIT.

The practical files are added **during the workshop**. When the team tells you, download the repository
again (**Code → Download ZIP**) or run `git pull`.

| Practical | Topic |
|---|---|
| [01](practical-01-led/) | LED blinking |
| [02](practical-02-buzzer/) | Buzzer |
| [03](practical-03-switch/) | Switch (push button) |
| [04](practical-04-web-control/) | Web control: a website inside the ESP32 |

## Kit pin map

| Part | GPIO |
|---|---|
| Red LED (main LED) | 23 |
| Blue LED | 22 |
| Green LED | 21 |
| Yellow LED | 4 |
| Buzzer module I/O (VCC → 5V/VIN, GND → GND) | 19 |
| Switch (other side to GND) | 18 |

Every LED needs its own 220 Ω resistor.

![VERTEX kit wiring](assets/kit-wiring.png)

## You need

- Arduino IDE 2.0 or later with ESP32 board support (board: **ESP32 Dev Module**)
- VS Code (for Practical 04)
- A USB data cable

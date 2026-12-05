# Grand Finale: Team Node

**VERTEX IoT Workshop | Many devices, one game**

Your ESP32 is your team's game terminal. All teams play the same hidden word at the same time.

```
your phone -- your board's own Wi-Fi -- your ESP32 -- workshop Wi-Fi -- game controller
```

## Wiring

The same as the practicals. See the [kit wiring](../assets/kit-wiring.png).

| Part | ESP32 pin | Job in the game |
|---|---|---|
| Red LED + 220 ohm | GPIO 23 | The main LED: link status and every event |
| Blue LED + 220 ohm | GPIO 22 | Extra colour |
| Green LED + 220 ohm | GPIO 21 | Extra colour |
| Yellow LED + 220 ohm | GPIO 4 | Extra colour |
| Buzzer | GPIO 19 | Short beeps |

## Upload the code

If your board already has the game code, skip this and go to **Connect your phone**.

1. Open `solution.ino` in Arduino IDE. If it asks to put the file in its own folder, click **OK**.
2. Fill in the settings at the top. The organisers give you the values.

```cpp
const char* WIFI_SSID = "YOUR_WIFI_NAME";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
const char* NODE_ID = "N01";            // your team's node ID
const char* TEAM_NAME = "My Team";      // no double quotes
```

3. Use **your** node ID. Two boards must never have the same one.
4. Board: **ESP32 Dev Module**. Select the port and upload.
5. Open Serial Monitor at **115200**. It prints your phone steps.

## Connect your phone

Your phone joins **your board**, not the workshop Wi-Fi.

1. Turn **off mobile data**.
2. Join the Wi-Fi **`VERTEX-N07`** (use your node ID). The password is `HOTSPOT_PASSWORD` in the code.
3. If the phone says **"no internet"**, choose to **stay connected**.
4. Open **`http://192.168.4.1`** in the browser. If Serial Monitor shows a different address, use that one.
5. When a mission is running, **tap a letter** to guess.

Up to 4 phones can join one board.

## Scoring

| Guess | Points |
|---|---|
| Correct letter | +10 for each time it is in the word |
| The letter that completes the word | +30 bonus |
| Wrong letter | -5 (never below 0) |
| Already guessed, too fast (under 2 s), or no mission running | 0 |

## What the red LED tells you

| Red LED | Meaning |
|---|---|
| Fast blink | No workshop Wi-Fi |
| Slow blink | Wi-Fi is fine, but no game controller yet |
| On | Linked and ready |

## Problems

| Problem | Do this |
|---|---|
| No `VERTEX-N..` Wi-Fi on the phone | The board must join the workshop Wi-Fi first. Check the name and password, then press **EN** |
| The page does not open | Turn off mobile data and VPN. Check the phone is still on your board's Wi-Fi. Type `http://`, not `https://` |
| "NO LINK TO GAME" | Wait a few seconds. If it stays, tell an organiser |
| "Wait for the mission" | Normal. You can guess only while a mission is running |

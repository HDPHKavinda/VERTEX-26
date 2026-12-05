/*
   VERTEX IoT Workshop
   Practical 04: Web-Based IoT Control

   Big idea: you can put a small WEBSITE inside the ESP32.
     1. The ESP32 sends a web page to your phone.          (PART 2)
     2. You press a button -> the page sends data:
          /control?device=red&state=on                      (PART 2, JavaScript)
     3. The ESP32 catches it and switches the pin.          (PART 3, handleControl)
     4. The ESP32 sends a reply -> the page shows it.       (PART 3, server.send)
     Input too: pressing the switch sounds the buzzer, and the page asks /switch to show it.

   The Red LED, Blue LED, buzzer and switch already work.
   Your job: add the GREEN and YELLOW LEDs. Look for  YOUR TASK A and B.
     TASK A (PART 2, HTML): add the buttons   - tip: do it first in page.html in VS Code
     TASK B (PART 3, C++):  catch "green" and "yellow" in handleControl()
*/

#include <WiFi.h>
#include <WebServer.h>

// ============ PART 1 - Settings: your Wi-Fi, and which pin does what ============
const char* WIFI_SSID = "YOUR_WIFI_NAME";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

const int RED_PIN = 23;
const int BLUE_PIN = 22;
const int GREEN_PIN = 21;
const int YELLOW_PIN = 4;
const int BUZZER_PIN = 19;   // passive buzzer: needs tone()
const int SWITCH_PIN = 18;   // input: the other side of the switch goes to GND

WebServer server(80);   // the ESP32's web server (port 80 = normal web address)

// ============ PART 2 - The web page (HTML + a little JavaScript) ============
// Same page as page.html. Design it in VS Code first, then copy it here,
// between  R"rawliteral(  and  )rawliteral"
const char webpage[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>VERTEX IoT Control</title>
  <style>
    body {
      font-family: Arial, sans-serif;
      text-align: center;
      margin: 24px;
      background: #f3f6fb;
    }
    h1 { color: #123d78; }
    .panel {
      max-width: 420px;
      margin: auto;
      padding: 18px;
      background: white;
      border-radius: 14px;
    }
    button {
      padding: 13px 15px;
      margin: 6px 3px;
      border: 0;
      border-radius: 8px;
      background: #174ea6;
      color: white;
      font-size: 15px;
      cursor: pointer;
    }
    #status { overflow-wrap: anywhere; }
  </style>
</head>
<body>
  <div class="panel">
    <h1>VERTEX IoT Control</h1>
    <p>Control devices connected to your ESP32.</p>

    <h3>Red LED</h3>
    <button onclick="control('red','on')">ON</button>
    <button onclick="control('red','off')">OFF</button>

    <h3>Blue LED</h3>
    <button onclick="control('blue','on')">ON</button>
    <button onclick="control('blue','off')">OFF</button>

    <!-- YOUR TASK A: add the GREEN LED and YELLOW LED buttons here.
         Look at the Red LED lines above: a title and two buttons.
         Change the title, and change  red  to  green  or  yellow. -->

    <h3>Buzzer</h3>
    <button onclick="control('buzzer','on')">ON</button>
    <button onclick="control('buzzer','off')">OFF</button>

    <p id="status">Ready</p>

    <h3>Switch (input)</h3>
    <p id="switch">Switch: ...</p>
  </div>

  <script>
    // Preview mode: the page is open on your computer (VS Code / browser), not on the ESP32.
    const preview = location.protocol === 'file:' ||
                    location.hostname === '127.0.0.1' || location.hostname === 'localhost';

    // OUTPUT: a button calls control('red','on').
    // This puts the data into the address:  /control?device=red&state=on
    // and sends it to the ESP32. The ESP32's reply is shown on the page.
    async function control(device, state) {
      const status = document.getElementById('status');
      const url = '/control?device=' + device + '&state=' + state;

      if (preview) {
        status.textContent = 'Preview: the ESP32 would receive  ' + url;
        return;
      }

      status.textContent = 'Sending ' + url + ' ...';
      try {
        const response = await fetch(url);          // send the data to the ESP32
        status.textContent = await response.text(); // show the ESP32's reply
      } catch (error) {
        status.textContent = 'No answer. Is your phone on the same Wi-Fi as the ESP32?';
      }
    }

    // INPUT: ask the ESP32 about the switch, twice every second (ready, no changes needed).
    async function readSwitch() {
      const box = document.getElementById('switch');
      if (preview) {
        box.textContent = 'Preview: the page would ask  /switch';
        return;
      }
      try {
        const response = await fetch('/switch');
        box.textContent = await response.text();
      } catch (error) {
        box.textContent = 'Switch: no answer';
      }
    }
    setInterval(readSwitch, 500);
    readSwitch();
  </script>
</body>
</html>
)rawliteral";

// ============ PART 3 - Catch the button: read the data, switch the pin, reply ============

// Values shared by the functions below
bool webBuzzer = false;       // true = the web page switched the buzzer ON
bool switchPressed = false;   // true = the switch is being held
bool buzzing = false;         // is the buzzer sounding right now?
String switchText = "Switch: not read yet";   // what the page shows

// Ready: the buzzer sounds when the web button OR the switch asks for it.
// tone() is started only once, not again on every loop.
void updateBuzzer() {
  bool wanted = webBuzzer || switchPressed;
  if (wanted && !buzzing) { tone(BUZZER_PIN, 2000); buzzing = true; }
  if (!wanted && buzzing) { noTone(BUZZER_PIN); buzzing = false; }
}

// Someone opened the ESP32's address -> send them the web page.
void handleRoot() {
  server.send(200, "text/html", webpage);
}

// A button was pressed -> the address was  /control?device=red&state=on
void handleControl() {
  String device = server.arg("device");   // the data after  device=   e.g. "red"
  String state  = server.arg("state");    // the data after  state=    "on" or "off"

  // Which pin belongs to this device?  (-1 = unknown device)
  int pin = -1;
  if (device == "red") pin = RED_PIN;
  else if (device == "blue") pin = BLUE_PIN;
  // YOUR TASK B: catch the GREEN LED and the YELLOW LED here.
  // Look at the Blue line above and write one line like it for each.

  else if (device == "buzzer") pin = BUZZER_PIN;

  if (pin == -1) {
    server.send(404, "text/plain", "Unknown device: " + device);
    return;
  }

  // Switch it. For the buzzer we only remember the wish; updateBuzzer() plays it.
  if (pin == BUZZER_PIN) {
    webBuzzer = (state == "on");
  } else {
    if (state == "on") digitalWrite(pin, HIGH);
    else digitalWrite(pin, LOW);
  }
  Serial.println(device + " " + state);

  // Reply to the page. The page shows this text under the buttons.
  server.send(200, "text/plain", device + " turned " + state);
}

// INPUT: runs all the time (from loop). Pressing the switch sounds the buzzer.
void checkSwitch() {
  // Same idea as Practical 03: pressed = LOW.
  if (digitalRead(SWITCH_PIN) == LOW) {
    switchPressed = true;                 // this sounds the buzzer
    switchText = "Switch: PRESSED";
  } else {
    switchPressed = false;
    switchText = "Switch: RELEASED";
  }
}

// The page asks  /switch  twice a second -> reply with the switch position
void handleSwitch() {
  server.send(200, "text/plain", switchText);
}

// ============ PART 4 - Start-up (ready, no changes needed) ============
// Runs once: set up the pins, join Wi-Fi, print the address, start the web server.
void setup() {
  Serial.begin(115200);

  // Outputs: 4 LEDs and the buzzer, everything starts OFF
  pinMode(RED_PIN, OUTPUT);
  pinMode(BLUE_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(YELLOW_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(RED_PIN, LOW);
  digitalWrite(BLUE_PIN, LOW);
  digitalWrite(GREEN_PIN, LOW);
  digitalWrite(YELLOW_PIN, LOW);
  // Input: the switch (pressed = LOW)
  pinMode(SWITCH_PIN, INPUT_PULLUP);

  // Wi-Fi: join the network (wait up to 20 seconds, else restart and try again)
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to Wi-Fi");
  unsigned long startTime = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startTime < 20000) {
    delay(500);
    Serial.print(".");
  }
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("\nWi-Fi connection failed. Restarting...");
    delay(1000);
    ESP.restart();
  }

  // The address to type on your phone
  Serial.println("\nWi-Fi connected.");
  Serial.print("Open this address on your phone: http://");
  Serial.println(WiFi.localIP());

  // Web server: which function answers which address
  server.on("/", HTTP_GET, handleRoot);            // the page
  server.on("/control", HTTP_GET, handleControl);  // the buttons (output)
  server.on("/switch", HTTP_GET, handleSwitch);    // the switch (input)
  server.begin();
  Serial.println("Web server started.");
}

// ============ PART 5 - Loop (ready) ============
// Runs again and again: answer the phone, read the switch, play or stop the buzzer.
void loop() {
  server.handleClient();
  checkSwitch();      // the switch
  updateBuzzer();
  delay(10);          // small pause (also steadies the switch)
}

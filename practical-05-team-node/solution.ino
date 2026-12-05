/*
 * VERTEX IoT Workshop
 * Grand Finale - Team Node
 * Reference Solution
 *
 * Your ESP32 is your team's terminal:
 *   - It joins the workshop Wi-Fi and talks to the game controller (Pico 2 W) over UDP.
 *   - It also makes its own Wi-Fi hotspot, for example VERTEX-N07.
 *   - It hosts a small webpage. Join the hotspot with a phone and open the page
 *     to see the word and send guesses. The phone does not join the workshop Wi-Fi.
 *   - It flashes LEDs and plays the buzzer when the game sends a command
 *     (mission start, win, fail, podium places...).
 *
 * Protocol (one short text line per UDP packet, port 4210):
 *   Node -> Pico   HB <node>                  heartbeat every 2 s
 *                  GS <node> <seq> <letter>   guess
 *                  AK <node> <cmd>            "I got your command"
 *   Pico -> Node   HA <phase> <masked> <left> heartbeat reply, e.g. HA ACTIVE B_A/ON 4
 *                  RS <seq> <result> <score>  guess result: OK NO DU IN CD NA UK
 *                  CM <cmd>                   command: ST PA WN FL P3 P2 P1 EN ID
 */

#include <WiFi.h>
#include <WiFiUdp.h>
#include <WebServer.h>

// ---------------- Settings: fill these in for your team ----------------
const char* WIFI_SSID = "YOUR_WIFI_NAME";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
const char* PICO_IP = "";               // "" = find the game controller automatically (recommended)
                                        // or a fixed address, e.g. "192.168.1.10"
const char* NODE_ID = "N01";            // your team's node ID (given by the organisers)
const char* TEAM_NAME = "My Team";      // shown on your phone page only (no double quotes)
// Password of your board's own hotspot. Same on every board. At least 8 characters.
const char HOTSPOT_PASSWORD[] = "vertex2026";
static_assert(sizeof(HOTSPOT_PASSWORD) > 8, "HOTSPOT_PASSWORD needs at least 8 characters");

// ---------------- Pins (kit pin map, same as the practicals) ----------------
const int RED_PIN = 23;      // main LED: shows every event, and the link status. Enough on its own
const int BLUE_PIN = 22;     // extra colour (optional)
const int GREEN_PIN = 21;    // extra colour (optional)
const int YELLOW_PIN = 4;    // extra colour (optional)
const int BUZZER_PIN = 19;   // passive buzzer: sound with tone()

// ---------------- Game constants (do not change) ----------------
const uint16_t GAME_PORT = 4210;
const unsigned long HEARTBEAT_MS = 2000;
// No reply? Send the same guess again after a random wait. Random, so that boards which
// pressed at the same moment do not all try again at the same moment.
const unsigned long RETRY_MIN_MS = 250;
const unsigned long RETRY_MAX_MS = 700;
const int MAX_TRIES = 6;
const unsigned long COOLDOWN_MS = 2000; // the Pico ignores faster guesses from one node
const unsigned long LINK_TIMEOUT_MS = 6000;
const int HOTSPOT_MAX_PHONES = 4;
const unsigned long ROUTER_RETRY_MS = 20000; // router lost: try again this often

WiFiUDP udp;
WebServer server(80);

// ---------------- Game state seen by this node ----------------
char phase[12] = "OFFLINE";
char masked[32] = "-";
int attemptsLeft = 0;
int score = 0;
char lastResult[48] = "No guesses yet";
unsigned long lastHeartbeatSent = 0;
unsigned long lastReplyAt = 0;           // last HA from the Pico
unsigned long cooldownUntil = 0;

// Where the game controller is. With PICO_IP = "" the node broadcasts its heartbeat
// on the router network and locks onto whoever answers with HA.
IPAddress picoAddr;
bool picoKnown = false;
bool picoFixed = false;

// our own hotspot
char hotspotName[16] = "";               // "VERTEX-" + node ID
bool hotspotOn = false;

// guess in flight
uint16_t seq = 1;
bool guessPending = false;
uint16_t pendingSeq = 0;
char pendingLetter = 'A';
int tries = 0;
unsigned long lastTryAt = 0;
unsigned long retryWait = 300;          // how long to wait after this try (set on every send)

// last command (the Pico resends until it gets an AK; play each pattern once)
char lastCmd[4] = "";
unsigned long lastCmdAt = 0;

// ================================================================
//  LED + buzzer patterns (non-blocking, so Wi-Fi keeps working)
// ================================================================
// The buzzer is PASSIVE, so each beep has a pitch (tone). Rule: SHORT beeps only (40-50 ms);
// updatePattern() also cuts any beep after MAX_BEEP_MS. Mistakes, End and start-up are silent.
// The RED LED shows every event, so one LED is enough. The other colours add effects if wired.
// One step: which LEDs are on, buzzer pitch in Hz (0 = silent), and how long the step lasts.
// A step with ms = 0 ends the pattern.
struct Step {
  uint8_t leds;
  uint16_t freq;
  uint16_t ms;
};

const uint8_t LR = 1, LB = 2, LG = 4, LY = 8, ALL = 15;    // red, blue, green, yellow
const uint16_t LOW_T = 1500, MID_T = 2000, HIGH_T = 2700;  // buzzer pitches
const unsigned long MAX_BEEP_MS = 80;

// Your guess
const Step PAT_OK[]     = {{LR | LG, MID_T, 50}, {LR | LG, 0, 300}, {0, 0, 0}};               // 1 bip, red+green
const Step PAT_NO[]     = {{LR, LOW_T, 50}, {0, 0, 90}, {LR, LOW_T, 50}, {LR, 0, 250}, {0, 0, 0}}; // 2 low bips
const Step PAT_REJECT[] = {{LR, 0, 60}, {0, 0, 60}, {LR, 0, 60}, {0, 0, 0}};                  // silent red flicker
// Commands from the game controller
const Step PAT_START[]  = {{LR | LB, MID_T, 50}, {0, 0, 100}, {LR | LG, MID_T, 50}, {0, 0, 100},
                           {LR | LY, MID_T, 50}, {LR | LY, 0, 150}, {0, 0, 0}};               // 3 bips + colours
const Step PAT_PAUSE[]  = {{ALL, MID_T, 50}, {ALL, 0, 300}, {0, 0, 0}};                       // 1 bip, all LEDs
const Step PAT_WON[]    = {{LR | LG, LOW_T, 40}, {0, 0, 60}, {LR | LG, MID_T, 40}, {0, 0, 60},
                           {LR | LG, MID_T, 40}, {0, 0, 60}, {LR | LG, HIGH_T, 40},
                           {LR | LG, 0, 400}, {0, 0, 0}};                                     // 4 rising bips
const Step PAT_FAIL[]   = {{LR, LOW_T, 50}, {LR, 0, 300}, {0, 0, 150}, {LR, LOW_T, 50}, {LR, 0, 300}, {0, 0, 150},
                           {LR, LOW_T, 50}, {LR, 0, 300}, {0, 0, 0}};                         // 3 slow low bips
const Step PAT_P3[]     = {{LR | LY, LOW_T, 50}, {0, 0, 120}, {LR | LY, LOW_T, 50}, {LR | LY, 0, 300},
                           {0, 0, 150}, {LR | LY, 0, 150}, {0, 0, 150}, {LR | LY, 0, 300}, {0, 0, 0}}; // yellow
const Step PAT_P2[]     = {{LR | LB, LOW_T, 50}, {0, 0, 120}, {LR | LB, MID_T, 50}, {0, 0, 350},
                           {LR | LB, LOW_T, 50}, {0, 0, 120}, {LR | LB, MID_T, 50}, {LR | LB, 0, 300},
                           {0, 0, 150}, {LR | LB, 0, 300}, {0, 0, 0}};                        // blue, 2 tunes
const Step PAT_P1[]     = {                                                                   // 3 x rising tune + LED party
    {LR | LB, LOW_T, 40}, {0, 0, 60}, {LR | LG, MID_T, 40}, {0, 0, 60}, {LR | LY, HIGH_T, 40}, {0, 0, 300},
    {LR | LB, LOW_T, 40}, {0, 0, 60}, {LR | LG, MID_T, 40}, {0, 0, 60}, {LR | LY, HIGH_T, 40}, {0, 0, 300},
    {LR | LB, LOW_T, 40}, {0, 0, 60}, {LR | LG, MID_T, 40}, {0, 0, 60}, {LR | LY, HIGH_T, 40}, {0, 0, 300},
    {LR | LB, 0, 100}, {LG, 0, 100}, {LR | LY, 0, 100}, {LB, 0, 100}, {LR | LG, 0, 100}, {LY, 0, 100},
    {ALL, 0, 150}, {0, 0, 150}, {ALL, 0, 150}, {0, 0, 150}, {ALL, 0, 400}, {0, 0, 0}};
const Step PAT_END[]    = {{ALL, 0, 400}, {0, 0, 300}, {ALL, 0, 400}, {0, 0, 300},
                           {ALL, 0, 400}, {0, 0, 0}};                                         // silent, 3 slow blinks
const Step PAT_ID[]     = {{ALL, 0, 80}, {0, 0, 80}, {ALL, 0, 80}, {0, 0, 80}, {ALL, 0, 80}, {0, 0, 80},
                           {ALL, 0, 80}, {0, 0, 80}, {ALL, 0, 80}, {0, 0, 80}, {ALL, 0, 80}, {0, 0, 80},
                           {ALL, 0, 80}, {0, 0, 80}, {ALL, 0, 80}, {0, 0, 80}, {ALL, 0, 80}, {0, 0, 80},
                           {ALL, 0, 80}, {0, 0, 0}};                                          // silent, fast blink
const Step PAT_BOOT[]   = {{LR, 0, 120}, {LB, 0, 120}, {LG, 0, 120}, {LY, 0, 120}, {0, 0, 0}}; // start-up: silent sweep

const Step* patNow = nullptr;
int patIndex = 0;
unsigned long patStepEnd = 0;
unsigned long patStepStart = 0;

bool toneOn = false;

void buzzer(uint16_t freq) {          // 0 = silent
  if (freq) {
    tone(BUZZER_PIN, freq);
    toneOn = true;
  } else if (toneOn) {
    noTone(BUZZER_PIN);
    toneOn = false;
  }
}

void showLeds(uint8_t mask) {
  digitalWrite(RED_PIN, (mask & LR) ? HIGH : LOW);
  digitalWrite(BLUE_PIN, (mask & LB) ? HIGH : LOW);
  digitalWrite(GREEN_PIN, (mask & LG) ? HIGH : LOW);
  digitalWrite(YELLOW_PIN, (mask & LY) ? HIGH : LOW);
}

bool linkedToPico() {
  return lastReplyAt != 0 && millis() - lastReplyAt < LINK_TIMEOUT_MS;
}

void playPattern(const Step* p) {
  patNow = p;
  patIndex = 0;
  showLeds(p[0].leds);
  buzzer(p[0].freq);
  patStepStart = millis();
  patStepEnd = patStepStart + p[0].ms;
}

void updatePattern() {
  if (patNow == nullptr) {
    // No pattern: the red LED shows the link.
    // fast blink = no Wi-Fi, slow blink = Wi-Fi but no game controller, solid = linked
    bool on;
    if (WiFi.status() != WL_CONNECTED) on = (millis() / 150) % 2 == 0;
    else if (linkedToPico()) on = true;
    else on = (millis() / 500) % 2 == 0;
    digitalWrite(RED_PIN, on ? HIGH : LOW);
    return;
  }
  // Safety: never let one beep run longer than MAX_BEEP_MS
  if (patNow[patIndex].freq && millis() - patStepStart >= MAX_BEEP_MS) buzzer(0);
  if ((long)(millis() - patStepEnd) < 0) return;
  patIndex++;
  const Step& s = patNow[patIndex];
  if (s.ms == 0) {           // end of pattern
    patNow = nullptr;
    buzzer(0);
    showLeds(0);
    return;
  }
  showLeds(s.leds);
  buzzer(s.freq);
  patStepStart = millis();
  patStepEnd = patStepStart + s.ms;
}

// ================================================================
//  Wi-Fi: the router (to reach the game) + our own hotspot (for the phone)
// ================================================================
// The ESP32 has one radio, so our hotspot always uses the router's channel.
// That is why the hotspot starts only after the router is connected.

// True if the two address ranges share addresses.
bool rangesOverlap(IPAddress a, IPAddress maskA, IPAddress b, IPAddress maskB) {
  for (int i = 0; i < 4; i++) {
    uint8_t m = maskA[i] & maskB[i];
    if ((a[i] & m) != (b[i] & m)) return false;
  }
  return true;
}

// True if this address is on the router's network (so not on our hotspot).
bool onRouterNetwork(IPAddress ip) {
  if (WiFi.status() != WL_CONNECTED) return false;
  return rangesOverlap(ip, WiFi.subnetMask(), WiFi.localIP(), WiFi.subnetMask());
}

// The router network's "everyone" address, for example 192.168.8.255.
// A packet sent there goes out to the router, never to our hotspot.
IPAddress routerBroadcast() {
  IPAddress me = WiFi.localIP(), mask = WiFi.subnetMask(), all;
  for (int i = 0; i < 4; i++) all[i] = me[i] | (uint8_t)~mask[i];
  return all;
}

void startHotspot() {
  // Hotspot addresses to try. Use the first one that does not clash with the router.
  const IPAddress choices[] = {IPAddress(192, 168, 4, 1), IPAddress(192, 168, 44, 1), IPAddress(10, 44, 0, 1)};
  const IPAddress hotspotMask(255, 255, 255, 0);
  IPAddress address = choices[0];
  for (const IPAddress& c : choices) {
    if (!rangesOverlap(c, hotspotMask, WiFi.localIP(), WiFi.subnetMask())) {
      address = c;
      break;
    }
  }
  snprintf(hotspotName, sizeof(hotspotName), "VERTEX-%s", NODE_ID);
  WiFi.mode(WIFI_AP_STA);        // router connection and hotspot at the same time
  hotspotOn = WiFi.softAPConfig(address, address, hotspotMask) &&
              WiFi.softAP(hotspotName, HOTSPOT_PASSWORD, WiFi.channel(), 0, HOTSPOT_MAX_PHONES);
}

void printPhoneSteps() {
  if (hotspotOn) {
    Serial.println("\n---------- PHONE STEPS ----------");
    Serial.println("1. Turn OFF mobile data on your phone.");
    Serial.printf("2. Join this Wi-Fi:  %s\n", hotspotName);
    Serial.printf("   Password:         %s\n", HOTSPOT_PASSWORD);
    Serial.println("3. Phone says \"no internet\"? Choose to stay connected.");
    Serial.print("4. Open this page:   http://");
    Serial.println(WiFi.softAPIP());
    Serial.println("---------------------------------");
    Serial.print("Backup, only for a device on the router Wi-Fi: http://");
  } else {
    Serial.println("The hotspot did NOT start. Tell an organiser.");
    Serial.print("Backup: join the router Wi-Fi and open http://");
  }
  Serial.println(WiFi.localIP());
}

// Router lost? Try again now and then. Searching all the time would keep
// changing the radio channel and disturb the phone on our hotspot.
bool routerUp = true;
unsigned long nextRouterTry = 0;

void keepRouterLink() {
  if (WiFi.status() == WL_CONNECTED) {
    if (routerUp) return;
    routerUp = true;
    Serial.println("Router connected again.");
    // The router may now use the same addresses as our hotspot: move the hotspot
    if (!hotspotOn || rangesOverlap(WiFi.softAPIP(), IPAddress(255, 255, 255, 0), WiFi.localIP(), WiFi.subnetMask())) {
      startHotspot();
    }
    printPhoneSteps();
    return;
  }
  if (routerUp) {
    routerUp = false;
    nextRouterTry = millis() + 2000;
    Serial.println("Router lost. Trying again...");
  }
  if ((long)(millis() - nextRouterTry) >= 0) {
    nextRouterTry = millis() + ROUTER_RETRY_MS;
    WiFi.reconnect();
  }
}

// ================================================================
//  UDP messages
// ================================================================
void sendLine(const char* line) {
  if (WiFi.status() != WL_CONNECTED) return;   // no router: nowhere to send
  // Not found yet: ask everyone on the router network. Found: send only to the controller.
  IPAddress dest = picoKnown ? picoAddr : routerBroadcast();
  udp.beginPacket(dest, GAME_PORT);
  udp.print(line);
  udp.endPacket();
}

void sendHeartbeat() {
  char msg[16];
  snprintf(msg, sizeof(msg), "HB %s", NODE_ID);
  sendLine(msg);
  lastHeartbeatSent = millis();
}

void sendGuessPacket() {
  // Same seq on every try, so the Pico can tell a resend from a new guess.
  char msg[32];
  snprintf(msg, sizeof(msg), "GS %s %u %c", NODE_ID, pendingSeq, pendingLetter);
  sendLine(msg);
  tries++;
  lastTryAt = millis();
  retryWait = RETRY_MIN_MS + esp_random() % (RETRY_MAX_MS - RETRY_MIN_MS + 1);
  Serial.printf("Guess %c sent (seq %u, try %d)\n", pendingLetter, pendingSeq, tries);
}

void sendAck(const char* cmd) {
  char msg[16];
  snprintf(msg, sizeof(msg), "AK %s %s", NODE_ID, cmd);
  sendLine(msg);
}

// Start a new guess. Returns a short message for the phone page.
const char* startGuess(char letter) {
  if (WiFi.status() != WL_CONNECTED) return "Wi-Fi not connected";
  if (!picoKnown) return "Game controller not found yet";
  if (guessPending) return "Still sending the last guess";
  if ((long)(millis() - cooldownUntil) < 0) return "Cooldown: wait a moment";
  if (letter >= 'a' && letter <= 'z') letter = letter - 'a' + 'A';
  if (letter < 'A' || letter > 'Z') return "Pick one letter A-Z";
  seq = (seq % 65535) + 1;
  pendingSeq = seq;
  pendingLetter = letter;
  tries = 0;
  guessPending = true;
  sendGuessPacket();
  return "Sent";
}

void updateGuessRetry() {
  if (!guessPending || millis() - lastTryAt < retryWait) return;
  if (tries < MAX_TRIES) {
    sendGuessPacket();
  } else {
    guessPending = false;
    snprintf(lastResult, sizeof(lastResult), "%c: no reply from the game. Try again.", pendingLetter);
    Serial.printf("No reply after %d tries\n", MAX_TRIES);
    playPattern(PAT_REJECT);
  }
}

void handleResult(uint16_t rseq, const char* res, int newScore) {
  if (!guessPending || rseq != pendingSeq) return;   // old or duplicate reply
  guessPending = false;
  int points = newScore - score;
  score = newScore;
  char l = pendingLetter;
  if (strcmp(res, "OK") == 0) {
    snprintf(lastResult, sizeof(lastResult), "%c: correct! +%d", l, points);
    playPattern(PAT_OK);
  } else if (strcmp(res, "NO") == 0) {
    snprintf(lastResult, sizeof(lastResult), "%c: wrong (%d)", l, points);
    playPattern(PAT_NO);
  } else if (strcmp(res, "DU") == 0) {
    snprintf(lastResult, sizeof(lastResult), "%c: already guessed, 0 points", l);
    playPattern(PAT_REJECT);
  } else if (strcmp(res, "IN") == 0) {
    snprintf(lastResult, sizeof(lastResult), "%c: invalid", l);
    playPattern(PAT_REJECT);
  } else if (strcmp(res, "CD") == 0) {
    snprintf(lastResult, sizeof(lastResult), "%c: too fast, wait 2 s", l);
    playPattern(PAT_REJECT);
  } else if (strcmp(res, "NA") == 0) {
    snprintf(lastResult, sizeof(lastResult), "%c: mission not active", l);
    playPattern(PAT_REJECT);
  } else {
    snprintf(lastResult, sizeof(lastResult), "%c: node %s is not registered", l, NODE_ID);
    playPattern(PAT_REJECT);
  }
  if (strcmp(res, "OK") == 0 || strcmp(res, "NO") == 0 || strcmp(res, "DU") == 0 || strcmp(res, "IN") == 0) {
    cooldownUntil = millis() + COOLDOWN_MS;
  }
  Serial.printf("Result: %s (score %d)\n", lastResult, score);
}

void handleCommand(const char* cmd) {
  bool needsAck = strcmp(cmd, "WN") == 0 || strcmp(cmd, "FL") == 0 || strcmp(cmd, "P3") == 0 ||
                  strcmp(cmd, "P2") == 0 || strcmp(cmd, "P1") == 0 || strcmp(cmd, "EN") == 0;
  if (needsAck) sendAck(cmd);

  // The Pico resends a command if our AK was lost. Don't replay the same pattern.
  bool repeat = strcmp(cmd, lastCmd) == 0 && millis() - lastCmdAt < 3000;
  strncpy(lastCmd, cmd, sizeof(lastCmd) - 1);
  lastCmdAt = millis();
  if (repeat) return;

  Serial.printf("Command: %s\n", cmd);
  if (strcmp(cmd, "ST") == 0) playPattern(PAT_START);
  else if (strcmp(cmd, "PA") == 0) playPattern(PAT_PAUSE);
  else if (strcmp(cmd, "WN") == 0) playPattern(PAT_WON);
  else if (strcmp(cmd, "FL") == 0) playPattern(PAT_FAIL);
  else if (strcmp(cmd, "P3") == 0) playPattern(PAT_P3);
  else if (strcmp(cmd, "P2") == 0) playPattern(PAT_P2);
  else if (strcmp(cmd, "P1") == 0) playPattern(PAT_P1);
  else if (strcmp(cmd, "EN") == 0) playPattern(PAT_END);
  else if (strcmp(cmd, "ID") == 0) playPattern(PAT_ID);
}

void readUdp() {
  int size = udp.parsePacket();
  while (size > 0) {
    char buf[64];
    IPAddress from = udp.remoteIP();
    int n = udp.read(buf, sizeof(buf) - 1);
    buf[n > 0 ? n : 0] = '\0';
    // Ignore anyone who is not our controller. While searching, only the router side counts.
    bool stranger = picoKnown ? (from != picoAddr) : !onRouterNetwork(from);
    if (stranger) {
      size = udp.parsePacket();
      continue;
    }

    // Split the line into words: type + up to 3 values
    char* words[4] = {nullptr, nullptr, nullptr, nullptr};
    int count = 0;
    char* save = nullptr;
    for (char* w = strtok_r(buf, " \r\n", &save); w && count < 4; w = strtok_r(nullptr, " \r\n", &save)) {
      words[count++] = w;
    }
    if (count == 4 && strcmp(words[0], "HA") == 0) {
      if (!picoKnown) {
        picoAddr = from;
        picoKnown = true;
        Serial.print("Found the game controller at ");
        Serial.println(picoAddr);
      }
      strncpy(phase, words[1], sizeof(phase) - 1);
      strncpy(masked, words[2], sizeof(masked) - 1);
      attemptsLeft = atoi(words[3]);
      if (lastReplyAt == 0) Serial.println("Linked to the game controller.");
      lastReplyAt = millis();
    } else if (count == 4 && strcmp(words[0], "RS") == 0) {
      handleResult((uint16_t)atoi(words[1]), words[2], atoi(words[3]));
    } else if (count == 2 && strcmp(words[0], "CM") == 0) {
      handleCommand(words[1]);
    }
    size = udp.parsePacket();
  }
}

// ================================================================
//  Phone webpage
// ================================================================
const char webpage[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>VERTEX Terminal</title>
<style>
  body{margin:0;background:#0a110c;color:#e6ece4;font-family:system-ui,Arial,sans-serif;text-align:center}
  .top{padding:12px;border-bottom:1px solid #24382b;letter-spacing:.15em;font-weight:700}
  .top small{display:block;letter-spacing:.05em;font-weight:400;color:#8ea196}
  .box{max-width:460px;margin:auto;padding:14px}
  .ph{display:inline-block;margin:6px 0 14px;padding:6px 14px;border:2px solid #47d17a;color:#47d17a;font-weight:700;letter-spacing:.12em}
  .ph.bad{border-color:#d65a4a;color:#d65a4a}.ph.gold{border-color:#d4b25a;color:#d4b25a}.ph.dim{border-color:#8ea196;color:#8ea196}
  .word{font-size:34px;font-weight:700;letter-spacing:.25em;margin:8px 0;font-family:monospace;word-break:break-all}
  .row{display:flex;justify-content:space-around;color:#8ea196;margin:10px 0}
  .row b{display:block;color:#e6ece4;font-size:22px}
  .kb{display:grid;grid-template-columns:repeat(7,1fr);gap:6px;margin:14px 0}
  .kb button{padding:0;height:58px;font-size:26px;font-weight:700;background:#111b14;color:#e6ece4;border:2px solid #47d17a;border-radius:8px;touch-action:manipulation}
  .kb button:disabled{opacity:.4;border-color:#24382b}
  .kb button.got{opacity:1;background:#1d4a2c;border-color:#1d4a2c;color:#8ea196}
  .kb button.sel{opacity:1;background:#47d17a;color:#0a110c;border-color:#47d17a}
  .tip{font-size:14px;color:#8ea196}
  #msg{min-height:24px;margin:12px 0;font-size:18px}
  .link{font-size:13px;color:#8ea196;margin-top:10px}.link.off{color:#d65a4a}
</style>
</head>
<body>
<div class="top">VERTEX TERMINAL<small id="who">-</small></div>
<div class="box">
  <div id="phase" class="ph dim">CONNECTING</div>
  <div id="word" class="word">-</div>
  <div class="row"><div>Attempts left<b id="left">-</b></div><div>Team score<b id="score">0</b></div></div>
  <div id="tip" class="tip">-</div>
  <div id="kb" class="kb"></div>
  <div id="msg">Ready</div>
  <div id="link" class="link">-</div>
</div>
<script>
  let pick = '', busy = false, s = {};
  const kb = document.getElementById('kb');
  'ABCDEFGHIJKLMNOPQRSTUVWXYZ'.split('').forEach(c => {
    const b = document.createElement('button'); b.textContent = c; b.id = 'k' + c;
    b.onclick = () => send(c); kb.appendChild(b);
  });
  // One tap on a letter sends it as your team's guess.
  async function send(c) {
    if (busy) return;
    pick = c; busy = true; draw();
    let reply;
    try { reply = await (await fetch('/guess?letter=' + c)).text(); }
    catch (e) { reply = 'Lost the ESP32. Same Wi-Fi?'; }
    document.getElementById('msg').textContent = reply;
    await new Promise(done => setTimeout(done, 400));
    busy = false; await poll();
    pick = ''; draw();
  }
  function draw() {
    const word = (s.masked || '-').replace(/\//g, ' ');
    document.getElementById('who').textContent = (s.team || '') + ' · ' + (s.node || '');
    const ph = document.getElementById('phase');
    ph.textContent = s.link ? s.phase : 'NO LINK TO GAME';
    ph.className = 'ph ' + (!s.link ? 'bad' : s.phase === 'ACTIVE' ? '' : s.phase === 'LOST' ? 'bad' :
      (s.phase === 'WON' || s.phase === 'PODIUM' || s.phase === 'COMPLETE') ? 'gold' : 'dim');
    document.getElementById('word').textContent = word.split('').join('');
    document.getElementById('left').textContent = s.link ? s.left : '-';
    document.getElementById('score').textContent = s.score;
    const shown = new Set(word.replace(/[_ ]/g, ''));
    const cd = Math.ceil((s.cd || 0) / 1000);
    const ready = s.link && s.phase === 'ACTIVE' && !busy && !s.busy && cd === 0;
    'ABCDEFGHIJKLMNOPQRSTUVWXYZ'.split('').forEach(c => {
      const b = document.getElementById('k' + c);
      b.className = (c === pick ? 'sel' : '') + (shown.has(c) ? ' got' : '');
      b.disabled = shown.has(c) || !ready;
    });
    document.getElementById('tip').textContent = s.busy || busy ? 'Sending...' : cd > 0 ? 'Wait ' + cd + ' s' :
      !s.link ? 'No link to the game' : s.phase !== 'ACTIVE' ? 'Wait for the mission' : 'Tap a letter to guess';
    if (!busy && s.last) document.getElementById('msg').textContent = s.last;
    const l = document.getElementById('link');
    l.textContent = s.link ? 'Linked to game controller' : 'Not linked: check Wi-Fi / game controller';
    l.className = 'link' + (s.link ? '' : ' off');
  }
  async function poll() {
    try { s = await (await fetch('/state')).json(); } catch (e) { s.link = false; }
    draw();
  }
  setInterval(poll, 1000); poll();
</script>
</body>
</html>
)rawliteral";

void handleRoot() {
  server.send(200, "text/html", webpage);
}

void handleState() {
  // Small JSON for the phone page. TEAM_NAME must not contain double quotes.
  long cd = (long)(cooldownUntil - millis());
  if (cd < 0) cd = 0;
  char json[256];
  snprintf(json, sizeof(json),
           "{\"node\":\"%s\",\"team\":\"%s\",\"link\":%s,\"phase\":\"%s\",\"masked\":\"%s\","
           "\"left\":%d,\"score\":%d,\"last\":\"%s\",\"busy\":%s,\"cd\":%ld}",
           NODE_ID, TEAM_NAME, linkedToPico() ? "true" : "false", phase, masked,
           attemptsLeft, score, lastResult, guessPending ? "true" : "false", cd);
  server.send(200, "application/json", json);
}

void handleGuess() {
  if (!server.hasArg("letter") || server.arg("letter").length() != 1) {
    server.send(400, "text/plain", "Pick one letter");
    return;
  }
  const char* msg = startGuess(server.arg("letter")[0]);
  server.send(200, "text/plain", msg);
}

// ================================================================
//  Setup + loop
// ================================================================
void setup() {
  Serial.begin(115200);

  pinMode(RED_PIN, OUTPUT);
  pinMode(BLUE_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(YELLOW_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  showLeds(0);
  buzzer(0);

  // Start the guess counter at a random number. After a reboot, the Pico still remembers
  // our last seq; starting at 1 again could look like a resend of an old guess.
  seq = (esp_random() % 60000) + 1;

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);          // power saving off: commands arrive without delay
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to Wi-Fi");
  unsigned long startTime = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startTime < 20000) {
    digitalWrite(RED_PIN, !digitalRead(RED_PIN));
    delay(250);
    Serial.print(".");
  }
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("\nWi-Fi connection failed. Restarting...");
    delay(1000);
    ESP.restart();
  }
  Serial.println("\nWi-Fi connected.");
  WiFi.setAutoReconnect(false);  // from now on keepRouterLink() retries
  startHotspot();                // after the router, so both use the same channel
  if (PICO_IP[0] != '\0' && picoAddr.fromString(PICO_IP)) {
    picoKnown = true;
    picoFixed = true;
  }
  Serial.printf("Node %s (%s). Game controller: %s, port %u\n", NODE_ID, TEAM_NAME,
                picoFixed ? PICO_IP : "auto-find", GAME_PORT);
  printPhoneSteps();
  Serial.println("Test: type a letter here and press Enter to send a guess.");

  udp.begin(GAME_PORT);
  server.on("/", HTTP_GET, handleRoot);
  server.on("/state", HTTP_GET, handleState);
  server.on("/guess", HTTP_GET, handleGuess);
  server.begin();

  sendHeartbeat();
  playPattern(PAT_BOOT);   // silent: a board that restarts must not beep
}

// Test without a phone: type ONE letter in Serial Monitor and press Enter.
// Only a line that is exactly one letter counts, so noise on a loose USB cable
// can never send a guess by itself.
char serialLine[8];
int serialLen = 0;

void readSerialGuess() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r' || c == '\n') {
      if (serialLen == 1) {
        char l = serialLine[0];
        if ((l >= 'A' && l <= 'Z') || (l >= 'a' && l <= 'z')) {
          Serial.printf("Serial guess %c: %s\n", l, startGuess(l));
        }
      }
      serialLen = 0;
    } else if (serialLen < (int)sizeof(serialLine)) {
      serialLine[serialLen++] = c;
    } else {
      serialLen = sizeof(serialLine);   // too long: ignore until the next Enter
    }
  }
}

void loop() {
  keepRouterLink();
  server.handleClient();
  readSerialGuess();
  readUdp();
  if (millis() - lastHeartbeatSent >= HEARTBEAT_MS) sendHeartbeat();
  updateGuessRetry();
  updatePattern();
  // Lost the controller (e.g. it rebooted with a new IP): search again
  if (!picoFixed && picoKnown && lastReplyAt != 0 && millis() - lastReplyAt > LINK_TIMEOUT_MS) {
    picoKnown = false;
    Serial.println("Lost the game controller. Searching again...");
  }
  if (WiFi.status() != WL_CONNECTED && lastReplyAt != 0 && millis() - lastReplyAt > LINK_TIMEOUT_MS) {
    strcpy(phase, "OFFLINE");
  }
}

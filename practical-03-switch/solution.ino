
/*
 * VERTEX IoT Workshop
 * Practical 03: Switch Input (Push Button)
 * Reference Solution
 */

const int BUTTON_PIN = 18;
const int LED_PIN = 23;
const int BUZZER_PIN = 19;

// Ready to use: start and stop the buzzer sound.
// tone() must be started only once, so we remember if it is already sounding.
bool buzzing = false;

void buzzerOn() {
  if (!buzzing) {
    tone(BUZZER_PIN, 2000);
    buzzing = true;
  }
}

void buzzerOff() {
  if (buzzing) {
    noTone(BUZZER_PIN);
    buzzing = false;
  }
}

void setup() {
  // Configure the button as an input with the internal pull-up resistor.
  // Not pressed = HIGH, pressed = LOW.
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  // Configure the LED and the buzzer as outputs.
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  // Start the Serial Monitor.
  Serial.begin(115200);
}

// Method 1: hold to sound (use this one)
void loop() {
  // Read the button.
  int state = digitalRead(BUTTON_PIN);

  // LOW means the button is pressed.
  if (state == LOW) {
    // Button pressed: show it, then turn the LED and the buzzer ON.
    Serial.println("Switch PRESSED");
    digitalWrite(LED_PIN, HIGH);
    buzzerOn();
  } else {
    // Button released: show it, then turn both OFF.
    Serial.println("Switch NOT PRESSED");
    digitalWrite(LED_PIN, LOW);
    buzzerOff();
  }

  // Wait a little, so the messages are easy to read.
  delay(100);
}

/* Method 2: toggle (challenge). Replace loop() with this:

bool isOn = false;
bool lastState = HIGH;

void loop() {
  bool state = digitalRead(BUTTON_PIN);
  if (lastState == HIGH && state == LOW) {  // new press
    isOn = !isOn;
    digitalWrite(LED_PIN, isOn);
    if (isOn) buzzerOn();
    else buzzerOff();
    delay(200);                              // simple debounce
  }
  lastState = state;
}
*/

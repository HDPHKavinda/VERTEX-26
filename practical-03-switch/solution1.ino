/*
 * VERTEX IoT Workshop
 * Practical 03: Switch Input (Push Button)
 * Solution 1: the switch and the LED
 */

const int BUTTON_PIN = 18;
const int LED_PIN = 23;

void setup() {
  // The switch is an input with the internal pull-up: pressed = LOW.
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  // The LED is an output.
  pinMode(LED_PIN, OUTPUT);

  // Start the Serial Monitor.
  Serial.begin(115200);
}

void loop() {
  // Read the switch and print the value (0 = pressed, 1 = not pressed).
  int state = digitalRead(BUTTON_PIN);
  Serial.println(state);

  // Pressed: LED ON. Released: LED OFF.
  if (state == LOW) {
    digitalWrite(LED_PIN, HIGH);
    Serial.println("Switch PRESSED");
  } else {
    digitalWrite(LED_PIN, LOW);
    Serial.println("Switch NOT PRESSED");
  }

  // Wait a little, so the messages are easy to read.
  delay(100);
}

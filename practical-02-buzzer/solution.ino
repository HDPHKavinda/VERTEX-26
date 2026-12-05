
/*
 * VERTEX IoT Workshop
 * Practical 02: Buzzer Control
 * Reference Solution
 */

const int BUZZER_PIN = 19;

void setup() {
  // Configure the GPIO pin to control the buzzer.
  pinMode(BUZZER_PIN, OUTPUT);
}

void loop() {
  // Start the sound (2000 Hz).
  tone(BUZZER_PIN, 2000);

  // Keep it sounding for half a second.
  delay(500);

  // Stop the sound.
  noTone(BUZZER_PIN);

  // Wait one second before repeating.
  delay(1000);
}

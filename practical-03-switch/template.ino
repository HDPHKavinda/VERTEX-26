
/*
   VERTEX IoT Workshop
   Practical 03: Switch Input (Push Button)

   Goal: Read the button and show its state in the Serial Monitor.
   When the button is pressed, turn the LED and the buzzer ON.
   When the button is released, turn both OFF.

   Connections:
   Button  -> GPIO 18 and GND   (no resistor, we use INPUT_PULLUP)
   Red LED -> GPIO 23 (through a 220 ohm resistor) and GND
   Buzzer module: VCC -> 5V (VIN), I/O -> GPIO 19, GND -> GND
 */

const int BUTTON_PIN = 18;  // GPIO connected to the push button
const int LED_PIN = 23;     // GPIO connected to the red LED
const int BUZZER_PIN = 19;  // GPIO connected to the buzzer

/*
   Ready to use (no changes needed):
   buzzerOn() starts the buzzer sound and buzzerOff() stops it.
   tone() must be started only once, so these functions remember
   if the buzzer is already sounding.
 */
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
  /*
     Configure the button pin as INPUT_PULLUP.

     This is our first INPUT. The ESP32 will read this pin
     instead of controlling it.

     INPUT_PULLUP switches on a small resistor inside the ESP32.
     It pulls the pin up to HIGH when nothing is pressed.
     When you press the button, it connects the pin to GND,
     so the pin reads LOW.

     Example:
     pinMode(BUTTON_PIN, INPUT_PULLUP);
   */


  /*
     Configure the LED pin and the buzzer pin as OUTPUT.
     The ESP32 must control both of them.

     Example:
     pinMode(LED_PIN, OUTPUT);
   */


  /*
     Start the Serial Monitor.

     The ESP32 can send text to your computer through the USB cable.
     115200 is the speed. The Serial Monitor must use the same number.

     Example:
     Serial.begin(115200);
   */

}

void loop() {
  /*
     Read the button using digitalRead() and keep the answer
     in a variable called state.

     digitalRead() returns HIGH or LOW.
     Remember:
     Button NOT pressed = HIGH
     Button pressed = LOW

     Example:
     int state = digitalRead(BUTTON_PIN);
   */


  /*
     Use if and else to decide what to do.

     If the button is pressed, print "Switch PRESSED",
     turn the LED ON and call buzzerOn().

     Otherwise, print "Switch NOT PRESSED",
     turn the LED OFF and call buzzerOff().

     Example:
     if (state == LOW) {
       Serial.println("Switch PRESSED");
       digitalWrite(LED_PIN, HIGH);
     } else {
       digitalWrite(LED_PIN, LOW);
     }
   */


  // Wait a little, so the messages are easy to read.
  delay(100);
}

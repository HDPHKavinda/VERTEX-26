
/*
   VERTEX IoT Workshop
   Practical 02: Buzzer Control
 */

const int BUZZER_PIN = 19;  // GPIO connected to the buzzer

void setup() {
  /*
     Configure the buzzer pin as an OUTPUT.
    
     pinMode() tells the ESP32 whether a GPIO pin will
     receive a signal or send a signal to a device.
    
     Example:
     pinMode(BUZZER_PIN, OUTPUT);
   */

}

void loop() {
  /*
     Make the buzzer sound using tone().

     Our buzzer is a passive buzzer. It needs a signal that
     switches very fast, and tone() creates that signal.

     tone(pin, frequency) starts the sound.
     The frequency is in Hertz (Hz): a bigger number sounds higher.
     noTone(pin) stops the sound.

     delay() pauses the program for the specified number
     of milliseconds.

     Example:
     tone(BUZZER_PIN, 2000);
     delay(500);
     noTone(BUZZER_PIN);
     delay(1000);
   */

}

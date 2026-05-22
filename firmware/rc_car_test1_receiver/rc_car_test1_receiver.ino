/*
  RC Car — Test 1: Receiver Readout
  ----------------------------------
  Verifies the FlySky FS-GR3E receiver is wired correctly and bound.
  No motors are driven. Run with Arduino on USB, no LiPo needed.

  Hardware:
    Receiver CH1 signal -> Arduino A4 (steering input)
    Receiver CH2 signal -> Arduino A5 (throttle input)
    Receiver V+         -> L298N #1 5V terminal (chained from regulator)
    Receiver GND        -> Arduino GND

  Open Serial Monitor at 9600 baud. With the transmitter on and sticks
  centered, you should see CH1 and CH2 reading ~1500 microseconds.
  Push the sticks and the numbers should swing between ~1000 and ~2000.
*/

const uint8_t CH1_PIN = A4;   // steering
const uint8_t CH2_PIN = A5;   // throttle

// pulseIn timeout in microseconds. FlySky sends a pulse every ~20 ms,
// so 25000 us is plenty without hanging the loop if the pulse is missed.
const unsigned long PULSE_TIMEOUT_US = 25000;

void setup() {
  Serial.begin(9600);
  pinMode(CH1_PIN, INPUT);
  pinMode(CH2_PIN, INPUT);
  Serial.println(F("RC Car Test 1: Receiver Readout"));
  Serial.println(F("Turn on the FlySky transmitter. Push sticks to see values change."));
}

void loop() {
  // pulseIn() measures how long the receiver's signal pin is HIGH.
  // FlySky outputs ~1000 us (stick full one way) to ~2000 us (full other way),
  // with ~1500 us at center.
  unsigned long ch1 = pulseIn(CH1_PIN, HIGH, PULSE_TIMEOUT_US);
  unsigned long ch2 = pulseIn(CH2_PIN, HIGH, PULSE_TIMEOUT_US);

  Serial.print(F("CH1 (steering): "));
  Serial.print(ch1);
  Serial.print(F(" us    CH2 (throttle): "));
  Serial.print(ch2);
  Serial.println(F(" us"));

  delay(100);  // 10 Hz print rate, easy to read
}

/*
  RC Car — Full Driving Sketch (Tank Steering)
  --------------------------------------------
  Reads steering (CH1) and throttle (CH2) from a FlySky FS-GR3E receiver,
  mixes them tank-style, and drives 4 brushed DC motors through two L298N
  H-bridges. Includes a failsafe that stops the car if the radio link drops.

  Hardware pin map (matches the wiring we built):

    L298N #1 (front pair):
      ENA -> D5    (FL speed, PWM)
      IN1 -> D7    (FL direction A)
      IN2 -> D8    (FL direction B)
      IN3 -> D4    (FR direction A)
      IN4 -> D12   (FR direction B)
      ENB -> D6    (FR speed, PWM)

    L298N #2 (rear pair):
      ENA -> D9    (RL speed, PWM)
      IN1 -> A0    (RL direction A)
      IN2 -> A1    (RL direction B)
      IN3 -> A2    (RR direction A)
      IN4 -> A3    (RR direction B)
      ENB -> D10   (RR speed, PWM)

    Receiver:
      CH1 signal -> A4   (steering, wheel)
      CH2 signal -> A5   (throttle, trigger)

  Tank steering math (right side / left side intentional):
    left  = throttle + steering
    right = throttle - steering

    Throttle forward, wheel center -> both sides forward     (straight)
    Throttle forward, wheel right  -> left faster than right (arcs right)
    Wheel hard right, no throttle  -> left fwd, right reverse(spin in place)

  If a wheel runs backwards on first power-up, flip its INVERT_* flag below
  and re-upload. No rewiring needed.
*/

// =============================================================================
// USER-TUNABLE CONFIGURATION
// =============================================================================

// Flip these to true if a given motor spins the wrong direction at first test.
const bool INVERT_FL = false;
const bool INVERT_FR = false;
const bool INVERT_RL = false;
const bool INVERT_RR = false;

// Maximum motor PWM (0..255). Start low for first runs; raise once it drives
// predictably. 150 is roughly 60% duty cycle, plenty for a Machine Shop demo.
const uint8_t MAX_PWM = 150;

// Receiver pulse parameters
const unsigned long PULSE_CENTER_US = 1500;   // stick at rest
const unsigned long PULSE_MIN_US    = 1000;   // stick full one way
const unsigned long PULSE_MAX_US    = 2000;   // stick full other way
const unsigned long PULSE_DEADBAND  = 40;     // +/- around center treated as zero
const unsigned long PULSE_VALID_LOW  = 900;   // below this = bad/no signal
const unsigned long PULSE_VALID_HIGH = 2100;  // above this = bad/no signal

// pulseIn() timeout. FlySky pulses every ~20 ms; 25000 us is safe.
const unsigned long PULSE_TIMEOUT_US = 25000;

// Print debug values to Serial Monitor (set false once driving works fine)
const bool DEBUG_SERIAL = true;

// =============================================================================
// PIN MAP (don't change unless rewiring)
// =============================================================================

// L298N #1 - front motors
const uint8_t FL_ENA = 5;    // PWM speed
const uint8_t FL_IN1 = 7;
const uint8_t FL_IN2 = 8;
const uint8_t FR_IN3 = 4;
const uint8_t FR_IN4 = 12;
const uint8_t FR_ENB = 6;    // PWM speed

// L298N #2 - rear motors
const uint8_t RL_ENA = 9;    // PWM speed
const uint8_t RL_IN1 = A0;
const uint8_t RL_IN2 = A1;
const uint8_t RR_IN3 = A2;
const uint8_t RR_IN4 = A3;
const uint8_t RR_ENB = 10;   // PWM speed

// Receiver
const uint8_t CH_STEER = A4;
const uint8_t CH_THROT = A5;

// =============================================================================
// SETUP
// =============================================================================

void setup() {
  // Motor pins
  pinMode(FL_ENA, OUTPUT); pinMode(FL_IN1, OUTPUT); pinMode(FL_IN2, OUTPUT);
  pinMode(FR_ENB, OUTPUT); pinMode(FR_IN3, OUTPUT); pinMode(FR_IN4, OUTPUT);
  pinMode(RL_ENA, OUTPUT); pinMode(RL_IN1, OUTPUT); pinMode(RL_IN2, OUTPUT);
  pinMode(RR_ENB, OUTPUT); pinMode(RR_IN3, OUTPUT); pinMode(RR_IN4, OUTPUT);

  // Receiver inputs
  pinMode(CH_STEER, INPUT);
  pinMode(CH_THROT, INPUT);

  // Start stopped, just in case
  stopAll();

  if (DEBUG_SERIAL) {
    Serial.begin(9600);
    Serial.println(F("RC Car Driving Sketch online. Tank steering."));
    Serial.println(F("Waiting for transmitter signal..."));
  }
}

// =============================================================================
// MAIN LOOP
// =============================================================================

void loop() {
  // Read receiver pulses
  unsigned long steerPulse = pulseIn(CH_STEER, HIGH, PULSE_TIMEOUT_US);
  unsigned long throtPulse = pulseIn(CH_THROT, HIGH, PULSE_TIMEOUT_US);

  // FAILSAFE: if either channel is out of valid range, stop the car.
  // pulseIn returns 0 on timeout (radio off, wire loose, etc).
  bool signalGood =
       steerPulse >= PULSE_VALID_LOW  && steerPulse <= PULSE_VALID_HIGH
    && throtPulse >= PULSE_VALID_LOW  && throtPulse <= PULSE_VALID_HIGH;

  if (!signalGood) {
    stopAll();
    if (DEBUG_SERIAL) {
      Serial.print(F("FAILSAFE: steer="));
      Serial.print(steerPulse);
      Serial.print(F(" throt="));
      Serial.println(throtPulse);
    }
    return;  // skip motor mixing this cycle
  }

  // Convert pulses to signed values in range [-MAX_PWM, +MAX_PWM] with deadband.
  int steer = pulseToSpeed(steerPulse);
  int throt = pulseToSpeed(throtPulse);

  // Tank-style mix: left = throt + steer, right = throt - steer.
  int leftCmd  = throt + steer;
  int rightCmd = throt - steer;

  // Clip to MAX_PWM range. If the sum exceeds MAX_PWM, scale both sides down
  // together so the turn direction is preserved.
  int maxMag = max(abs(leftCmd), abs(rightCmd));
  if (maxMag > MAX_PWM) {
    leftCmd  = (long)leftCmd  * MAX_PWM / maxMag;
    rightCmd = (long)rightCmd * MAX_PWM / maxMag;
  }

  // Drive each motor. Left side (FL + RL) gets leftCmd; right side (FR + RR)
  // gets rightCmd. Front and rear on the same side always get the same command.
  driveMotor(leftCmd,  FL_ENA, FL_IN1, FL_IN2, INVERT_FL);
  driveMotor(leftCmd,  RL_ENA, RL_IN1, RL_IN2, INVERT_RL);
  driveMotor(rightCmd, FR_ENB, FR_IN3, FR_IN4, INVERT_FR);
  driveMotor(rightCmd, RR_ENB, RR_IN3, RR_IN4, INVERT_RR);

  if (DEBUG_SERIAL) {
    Serial.print(F("steer=")); Serial.print(steer);
    Serial.print(F(" throt=")); Serial.print(throt);
    Serial.print(F(" L="));     Serial.print(leftCmd);
    Serial.print(F(" R="));     Serial.println(rightCmd);
  }
}

// =============================================================================
// HELPERS
// =============================================================================

// Map a 1000..2000 us pulse to -MAX_PWM..+MAX_PWM with deadband at center.
int pulseToSpeed(unsigned long pulse) {
  long diff = (long)pulse - (long)PULSE_CENTER_US;
  if (abs(diff) < (long)PULSE_DEADBAND) return 0;
  long span = (long)(PULSE_MAX_US - PULSE_CENTER_US);  // 500 us each side
  long out = diff * (long)MAX_PWM / span;
  if (out >  MAX_PWM) out =  MAX_PWM;
  if (out < -MAX_PWM) out = -MAX_PWM;
  return (int)out;
}

// Drive one motor given a signed speed. Positive = forward, negative = reverse.
// `invert` flips the direction (use it when a motor turns out to be wired
// the wrong way around so you don't have to rewire).
void driveMotor(int speed, uint8_t enPin, uint8_t inA, uint8_t inB, bool invert) {
  if (invert) speed = -speed;

  if (speed > 0) {
    digitalWrite(inA, HIGH);
    digitalWrite(inB, LOW);
    analogWrite(enPin, speed);
  } else if (speed < 0) {
    digitalWrite(inA, LOW);
    digitalWrite(inB, HIGH);
    analogWrite(enPin, -speed);
  } else {
    // Coast (both low). Active braking would set both HIGH; we coast to be
    // gentle on the gearboxes and battery.
    digitalWrite(inA, LOW);
    digitalWrite(inB, LOW);
    analogWrite(enPin, 0);
  }
}

void stopAll() {
  // Set all enable pins to 0 PWM. Direction pins don't matter when EN=0.
  analogWrite(FL_ENA, 0);
  analogWrite(FR_ENB, 0);
  analogWrite(RL_ENA, 0);
  analogWrite(RR_ENB, 0);
  digitalWrite(FL_IN1, LOW); digitalWrite(FL_IN2, LOW);
  digitalWrite(FR_IN3, LOW); digitalWrite(FR_IN4, LOW);
  digitalWrite(RL_IN1, LOW); digitalWrite(RL_IN2, LOW);
  digitalWrite(RR_IN3, LOW); digitalWrite(RR_IN4, LOW);
}

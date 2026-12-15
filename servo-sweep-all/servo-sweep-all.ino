// Sweeps all 8 servos together, back and forth, forever.
// Pins and pulse range match sesame-firmware-main.ino.
// A full 0-180 sweep can drive an assembled leg into the frame; narrow
// SWEEP_MIN / SWEEP_MAX before running it on a built robot.

#include <ESP32Servo.h>

const int servoPins[8] = {3, 5, 7, 9, 11, 12, 16, 18};
const int PULSE_MIN_US = 732;
const int PULSE_MAX_US = 2929;

const int SWEEP_MIN = 0;
const int SWEEP_MAX = 180;
const int STEP_DEG = 1;
const int STEP_MS = 15;

Servo servos[8];

void writeAll(int angle) {
  for (int i = 0; i < 8; i++) servos[i].write(angle);
}

void setup() {
  Serial.begin(115200);

  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);

  for (int i = 0; i < 8; i++) {
    servos[i].setPeriodHertz(50);
    servos[i].attach(servoPins[i], PULSE_MIN_US, PULSE_MAX_US);
  }
  writeAll(SWEEP_MIN);
  delay(500);
}

void loop() {
  for (int a = SWEEP_MIN; a <= SWEEP_MAX; a += STEP_DEG) {
    writeAll(a);
    delay(STEP_MS);
  }
  Serial.println(SWEEP_MAX);
  for (int a = SWEEP_MAX; a >= SWEEP_MIN; a -= STEP_DEG) {
    writeAll(a);
    delay(STEP_MS);
  }
  Serial.println(SWEEP_MIN);
}

#pragma once

#include <Arduino.h>

enum ServoName : uint8_t {
  R1 = 0, 
  R2 = 1,
  L1 = 2,
  L2 = 3,
  R4 = 4,
  R3 = 5,
  L3 = 6,
  L4 = 7
};

const String ServoNames[]={"R1","R2","L1","L2","R4","R3","L3","L4"};

inline int servoNameToIndex(const String& servo) {
  if (servo == "L1") return L1;
  if (servo == "L2") return L2;
  if (servo == "L3") return L3;
  if (servo == "L4") return L4;
  if (servo == "R1") return R1;
  if (servo == "R2") return R2;
  if (servo == "R3") return R3;
  if (servo == "R4") return R4;
  return -1;
}

// External globals and helpers used by movement/pose sequences
extern int frameDelay;
extern int walkCycles;
extern String currentCommand;

extern void setServoAngle(uint8_t channel, int angle);
extern void delayServicing(unsigned long ms);
extern bool pressingCheck(String cmd, int ms);

// Pose/animation prototypes
void runRestPose();
void runStandPose();
void runWavePose();
void runDancePose();
void runSwimPose();
void runPointPose();
void runPushupPose();
void runBowPose();
void runCutePose();
void runFreakyPose();
void runWormPose();
void runShakePose();
void runShrugPose();
void runDeadPose();
void runCrabPose();
void runWalkPose();
void runWalkBackward();
void runTurnLeft();
void runTurnRight();

// ====== POSES ======
// Sweep servos (R1, R2, L1, L2) are mounted upside down. Subtrim keeps the
// stand commands as the mechanical stand, so each sweep target is the old
// angle reflected through that stand: R1/L2 = 270 - angle, R2/L1 = 90 - angle.
// Stand is the fixed point. Lift angles are unchanged.
inline void runRestPose() { 
  Serial.println(F("REST")); 
  setServoAngle(R1, 180);
  setServoAngle(R2, 0);
  setServoAngle(L1, 0);
  setServoAngle(L2, 180);
  setServoAngle(R4, 90);
  setServoAngle(R3, 90);
  setServoAngle(L3, 90);
  setServoAngle(L4, 90);
}

inline void runStandPose() { 
  Serial.println(F("STAND")); 
  setServoAngle(R1, 135); 
  setServoAngle(R2, 45); 
  setServoAngle(L1, 45); 
  setServoAngle(L2, 135); 
  setServoAngle(R4, 0); 
  setServoAngle(R3, 180); 
  setServoAngle(L3, 0); 
  setServoAngle(L4, 180); 
}

inline void runWavePose() { 
  Serial.println(F("WAVE")); 
  runStandPose(); 
  delayServicing(200);
  setServoAngle(R4, 80); setServoAngle(L3, 180); 
  setServoAngle(L2, 180); setServoAngle(R1, 170); 
  delayServicing(200);
  setServoAngle(L3, 180); 
  delayServicing(300); 
  for (int i = 0; i < 4; i++) { 
    setServoAngle(L3, 180); delayServicing(300); 
    setServoAngle(L3, 100); delayServicing(300); 
  } 
  runStandPose(); 
  if (currentCommand == "wave") currentCommand = "";
}

inline void runDancePose() { 
  Serial.println(F("DANCE")); 
  setServoAngle(R1, 180); setServoAngle(R2, 0); 
  setServoAngle(L1, 0); setServoAngle(L2, 180); 
  setServoAngle(R4, 160); setServoAngle(R3, 160); 
  setServoAngle(L3, 10); setServoAngle(L4, 10); 
  delayServicing(300); 
  for (int i = 0; i < 5; i++) { 
    setServoAngle(R4, 115); setServoAngle(R3, 115); 
    setServoAngle(L3, 10); setServoAngle(L4, 10); 
    delayServicing(300); 
    setServoAngle(R4, 160); setServoAngle(R3, 160); 
    setServoAngle(L3, 65); setServoAngle(L4, 65); 
    delayServicing(300); 
  } 
  runStandPose(); 
  if (currentCommand == "dance") currentCommand = "";
}

inline void runSwimPose() { 
  Serial.println(F("SWIM")); 
  setServoAngle(R1, 180); setServoAngle(R2, 0); 
  setServoAngle(L1, 0); setServoAngle(L2, 180); 
  setServoAngle(R4, 90); setServoAngle(R3, 90); 
  setServoAngle(L3, 90); setServoAngle(L4, 90); 
  for (int i = 0; i < 4; i++) { 
    setServoAngle(R1, 135); setServoAngle(R2, 45); 
    setServoAngle(L1, 45); setServoAngle(L2, 135); 
    delayServicing(400); 
    setServoAngle(R1, 180); setServoAngle(R2, 0); 
    setServoAngle(L1, 0); setServoAngle(L2, 180); 
    delayServicing(400); 
  } 
  runStandPose(); 
  if (currentCommand == "swim") currentCommand = "";
}

inline void runPointPose() { 
  Serial.println(F("POINT")); 
  setServoAngle(L2, 180); setServoAngle(R1, 135); 
  // Reflected R2 target is -10, which is past the stop.
  setServoAngle(R2, 0); setServoAngle(L4, 180); 
  setServoAngle(L1, 65); setServoAngle(L3, 145);
  setServoAngle(R4, 80); setServoAngle(R3, 170); 
  delayServicing(2000); 
  runStandPose(); 
  if (currentCommand == "point") currentCommand = "";
}

inline void runPushupPose() {
  Serial.println(F("PUSHUP"));
  runStandPose(); 
  delayServicing(200);
  setServoAngle(L1, 90);
  setServoAngle(R1, 90);
  setServoAngle(L3, 90);
  setServoAngle(R3, 90);
  delayServicing(500);
  for (int i = 0; i < 4; i++) {
    setServoAngle(L3, 0);
    setServoAngle(R3, 180);
    delayServicing(600);
    setServoAngle(L3, 90);
    setServoAngle(R3, 90);
    delayServicing(500);
  }
  runStandPose();
  if (currentCommand == "pushup") currentCommand = "";
}

inline void runBowPose() {
  Serial.println(F("BOW"));
  runStandPose(); 
  delayServicing(200);
  setServoAngle(L1, 90);
  setServoAngle(R1, 90);
  setServoAngle(L3, 0);
  setServoAngle(R3, 180);
  setServoAngle(L2, 90);
  setServoAngle(R2, 90);
  setServoAngle(R4, 0);
  setServoAngle(L4, 180);
  delayServicing(600);
  setServoAngle(L3, 90);
  setServoAngle(R3, 90);
  delayServicing(3000);
  runStandPose();
  if (currentCommand == "bow") currentCommand = "";
}

inline void runCutePose() {
  Serial.println(F("CUTE"));
  runStandPose(); 
  delayServicing(200);
  setServoAngle(L2, 110);
  setServoAngle(R2, 70);
  setServoAngle(R4, 180);
  setServoAngle(L4, 0);

  setServoAngle(L1, 90);
  setServoAngle(R1, 90);
  setServoAngle(L3, 180);
  setServoAngle(R3, 0);
  delayServicing(200);
  for (int i = 0; i < 5; i++) {
    setServoAngle(R4, 180);
    setServoAngle(L4, 45);
    delayServicing(300);
    setServoAngle(R4, 135);
    setServoAngle(L4, 0);
    delayServicing(300);
  }
  runStandPose();
  if (currentCommand == "cute") currentCommand = "";
}

inline void runFreakyPose() {
  Serial.println(F("FREAKY"));
  runStandPose(); 
  delayServicing(200);
  setServoAngle(L1, 90);
  setServoAngle(R1, 90);
  setServoAngle(L2, 90);
  setServoAngle(R2, 90);
  setServoAngle(R4, 90);
  setServoAngle(R3, 0);
  delayServicing(200);
  for (int i = 0; i < 3; i++) {
    setServoAngle(R3, 25);
    delayServicing(400);
    setServoAngle(R3, 0);
    delayServicing(400);
  }
  runStandPose();
  if (currentCommand == "freaky") currentCommand = "";
}

inline void runWormPose() {
  Serial.println(F("WORM"));
  runStandPose();
  delayServicing(200);
  setServoAngle(R1, 90); setServoAngle(R2, 90); setServoAngle(L1, 90); setServoAngle(L2, 90);
  setServoAngle(R4, 90); setServoAngle(R3, 90); setServoAngle(L3, 90); setServoAngle(L4, 90);
  delayServicing(200);
  for(int i=0; i<5; i++) {
    setServoAngle(R3, 45); setServoAngle(L3, 135); setServoAngle(R4, 45); setServoAngle(L4, 135);
    delayServicing(300);
    setServoAngle(R3, 135); setServoAngle(L3, 45); setServoAngle(R4, 135); setServoAngle(L4, 45);
    delayServicing(300);
  }
  runStandPose();
  if (currentCommand == "worm") currentCommand = "";
}

inline void runShakePose() {
  Serial.println(F("SHAKE"));
  runStandPose();
  delayServicing(200);
  setServoAngle(R1, 135); setServoAngle(L1, 45); setServoAngle(L3, 90); setServoAngle(R3, 90);
  setServoAngle(L2, 180); setServoAngle(R2, 0);
  delayServicing(200);
  for(int i=0; i<5; i++) {
    setServoAngle(R4, 45); setServoAngle(L4, 135);
    delayServicing(300);
    setServoAngle(R4, 0); setServoAngle(L4, 180);
    delayServicing(300);
  }
  runStandPose();
  if (currentCommand == "shake") currentCommand = "";
}

inline void runShrugPose() {
  Serial.println(F("SHRUG"));
  runStandPose();
  delayServicing(200);
  setServoAngle(R3, 90); setServoAngle(R4, 90); setServoAngle(L3, 90); setServoAngle(L4, 90);
  delayServicing(1000);
  setServoAngle(R3, 0); setServoAngle(R4, 180); setServoAngle(L3, 180); setServoAngle(L4, 0);
  delayServicing(1500);
  runStandPose();
  if (currentCommand == "shrug") currentCommand = "";
}

inline void runDeadPose() {
  Serial.println(F("DEAD"));
  runStandPose();
  delayServicing(200);
  setServoAngle(R3, 90); setServoAngle(R4, 90); setServoAngle(L3, 90); setServoAngle(L4, 90);
  if (currentCommand == "dead") currentCommand = "";
}

inline void runCrabPose() {
  Serial.println(F("CRAB"));
  runStandPose();
  delayServicing(200);
  setServoAngle(R1, 180); setServoAngle(R2, 0); setServoAngle(L1, 0); setServoAngle(L2, 180);
  setServoAngle(R4, 0); setServoAngle(R3, 180); setServoAngle(L3, 45); setServoAngle(L4, 135);
  for(int i=0; i<5; i++) {
    setServoAngle(R4, 45); setServoAngle(R3, 135); setServoAngle(L3, 0); setServoAngle(L4, 180);
    delayServicing(300);
    setServoAngle(R4, 0); setServoAngle(R3, 180); setServoAngle(L3, 45); setServoAngle(L4, 135);
    delayServicing(300);
  }
  runStandPose();
  if (currentCommand == "crab") currentCommand = "";
}

// --- MOVEMENT ANIMATIONS ---
// --- REMASTERED MOVEMENT BY @SAIREOUS ---
//
// Same sweep reflection as the poses above. Endpoints stay in 0-180;
// the ones nearest the stops are L1 12, R2 14, and L2 164.

inline void runWalkPose() {
  Serial.println(F("WALK FWD ALIVE FAST V5"));

  if (!pressingCheck("forward", frameDelay)) return;

  setServoAngle(R3, 143);
  setServoAngle(L4, 148);
  if (!pressingCheck("forward", frameDelay)) return;

  while (currentCommand == "forward") {
    // A swings forward while grounded B pushes the body forward.
    // Front legs use a slightly longer stride than rear legs.
    setServoAngle(R1, 100);
    setServoAngle(L2, 164);
    setServoAngle(L1, 12);
    setServoAngle(R2, 72);
    if (!pressingCheck("forward", frameDelay)) return;

    // Soft, simultaneous support exchange: A lands while B lifts.
    setServoAngle(R3, 171);
    setServoAngle(L4, 176);
    setServoAngle(L3, 38);
    setServoAngle(R4, 42);
    if (!pressingCheck("forward", frameDelay)) return;

    // B swings forward while grounded A pushes the body forward.
    setServoAngle(L1, 80);
    setServoAngle(R2, 14);
    setServoAngle(R1, 168);
    setServoAngle(L2, 106);
    if (!pressingCheck("forward", frameDelay)) return;

    // B lands while A lifts. The next cycle continues immediately without
    // returning to the rigid stand pose.
    setServoAngle(L3, 10);
    setServoAngle(R4, 14);
    setServoAngle(R3, 143);
    setServoAngle(L4, 148);
    if (!pressingCheck("forward", frameDelay)) return;
  }

  runStandPose();
}

inline void runWalkBackward() {
  Serial.println(F("WALK BACK ALIVE FAST V5"));

  if (!pressingCheck("backward", frameDelay)) return;

  setServoAngle(R3, 143);
  setServoAngle(L4, 148);
  if (!pressingCheck("backward", frameDelay)) return;

  while (currentCommand == "backward") {
    // A swings backward while grounded B pushes the body backward.
    setServoAngle(R1, 168);
    setServoAngle(L2, 106);
    setServoAngle(L1, 80);
    setServoAngle(R2, 14);
    if (!pressingCheck("backward", frameDelay)) return;

    // A lands while B lifts.
    setServoAngle(R3, 171);
    setServoAngle(L4, 176);
    setServoAngle(L3, 38);
    setServoAngle(R4, 42);
    if (!pressingCheck("backward", frameDelay)) return;

    // B swings backward while grounded A pushes the body backward.
    setServoAngle(L1, 12);
    setServoAngle(R2, 72);
    setServoAngle(R1, 100);
    setServoAngle(L2, 164);
    if (!pressingCheck("backward", frameDelay)) return;

    // B lands while A lifts for the next uninterrupted cycle.
    setServoAngle(L3, 10);
    setServoAngle(R4, 14);
    setServoAngle(R3, 143);
    setServoAngle(L4, 148);
    if (!pressingCheck("backward", frameDelay)) return;
  }

  runStandPose();
}

inline void runTurnLeft() {
  Serial.println(F("TURN LEFT IN PLACE FAST V5"));
  const int turnDelay = frameDelay + 35;

  if (!pressingCheck("left", turnDelay)) return;

  // Lift A first so Frame 1 spreads all four legs outward from stand.
  setServoAngle(R3, 143);
  setServoAngle(L4, 148);
  if (!pressingCheck("left", turnDelay)) return;

  while (currentCommand == "left") {
    // Wide frame: lifted A resets outward; grounded B twists the body left.
    setServoAngle(R1, 115);
    setServoAngle(L2, 115);
    setServoAngle(L1, 65);
    setServoAngle(R2, 65);
    if (!pressingCheck("left", turnDelay)) return;

    // A lands and B lifts without pausing the rhythm.
    setServoAngle(R3, 171);
    setServoAngle(L4, 176);
    setServoAngle(L3, 38);
    setServoAngle(R4, 42);
    if (!pressingCheck("left", turnDelay)) return;

    // Inward frame: lifted B resets; grounded A completes the leftward twist.
    setServoAngle(L1, 25);
    setServoAngle(R2, 25);
    setServoAngle(R1, 155);
    setServoAngle(L2, 155);
    if (!pressingCheck("left", turnDelay)) return;

    setServoAngle(L3, 10);
    setServoAngle(R4, 14);
    setServoAngle(R3, 143);
    setServoAngle(L4, 148);
    if (!pressingCheck("left", turnDelay)) return;
  }

  runStandPose();
}

inline void runTurnRight() {
  Serial.println(F("TURN RIGHT IN PLACE FAST V5"));
  const int turnDelay = frameDelay + 35;

  if (!pressingCheck("right", turnDelay)) return;

  // Lift B first so Frame 1 spreads all four legs outward from stand (mirroring turn left).
  setServoAngle(L3, 38);
  setServoAngle(R4, 42);
  if (!pressingCheck("right", turnDelay)) return;

  while (currentCommand == "right") {
    // Wide frame: lifted B resets outward; grounded A twists the body right.
    setServoAngle(L1, 65);
    setServoAngle(R2, 65);
    setServoAngle(R1, 115);
    setServoAngle(L2, 115);
    if (!pressingCheck("right", turnDelay)) return;

    // B lands and A lifts without pausing the rhythm.
    setServoAngle(L3, 10);
    setServoAngle(R4, 14);
    setServoAngle(R3, 143);
    setServoAngle(L4, 148);
    if (!pressingCheck("right", turnDelay)) return;

    // Inward frame: lifted A resets; grounded B completes the rightward twist.
    setServoAngle(R1, 155);
    setServoAngle(L2, 155);
    setServoAngle(L1, 25);
    setServoAngle(R2, 25);
    if (!pressingCheck("right", turnDelay)) return;

    setServoAngle(R3, 171);
    setServoAngle(L4, 176);
    setServoAngle(L3, 38);
    setServoAngle(R4, 42);
    if (!pressingCheck("right", turnDelay)) return;
  }

  runStandPose();
}

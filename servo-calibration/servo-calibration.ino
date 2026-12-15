// Servo calibration web UI for the Sesame robot (Lolin S2 Mini).
//
// Starts its own access point with a captive portal, the same way
// sesame-firmware-main does. Join the network and the calibration page opens
// (or browse to 192.168.4.1). Finds servoSubtrim[] for sesame-firmware-main:
// put each leg in the stand pose, jog until it matches mechanically, then
// "Zero" and copy the subtrim line.
//
// Servos have no position feedback. Reported angles are the last commanded ones.

#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESP32Servo.h>
#include "calibration-page.h"

#define AP_SSID "Sesame-Calibration"
#define AP_PASS "12345678"  // Must be at least 8 characters

// Must match sesame-firmware-main.ino, or the offsets will not carry over.
const int servoPins[8] = {3, 5, 7, 9, 11, 12, 16, 18};
const int PULSE_MIN_US = 732;
const int PULSE_MAX_US = 2929;

const char* const servoNames[8] = {"R2", "R4", "R1", "R3", "L1", "L3", "L2", "L4"};

// runStandPose() in movement-sequences.h. This is the joint zero.
int standAngle[8];

int standAngleForName(const char* name) {
  if (strcmp(name, "R1") == 0 || strcmp(name, "L2") == 0) return 135;
  if (strcmp(name, "R2") == 0 || strcmp(name, "L1") == 0) return 45;
  if (strcmp(name, "R4") == 0 || strcmp(name, "L3") == 0) return 0;
  if (strcmp(name, "R3") == 0 || strcmp(name, "L4") == 0) return 180;
  return 90;
}

// One horn tooth. Offsets past this should be fixed by re-clocking the horn.
const int TOOTH_DEG = 14;

DNSServer dnsServer;
const byte DNS_PORT = 53;
WebServer server(80);

Servo servos[8];
bool attached[8];
int commanded[8];   // last angle sent to each servo (the "current angle")
int offset[8];      // commanded - stand, updated whenever a servo moves
int8_t saved[8];    // offsets recorded with Zero

struct Sweep {
  bool active;
  int ch;
  int minAngle;
  int maxAngle;
  int step;
  unsigned long stepMs;
  int phase;  // 0 = approach min, 1 = rise to max, 2 = fall to min
  unsigned long lastStep;
} sweep;

struct PinTest {
  bool active;
  int ch;
  int origin;
  int a1;
  int a2;
  int step;
  unsigned long lastStep;
} pinTest;

const unsigned long PIN_TEST_STEP_MS = 250;

void moveTo(int ch, int angle) {
  angle = constrain(angle, 0, 180);
  if (attached[ch]) servos[ch].write(angle);
  commanded[ch] = angle;
  offset[ch] = angle - standAngle[ch];
}

void stopSweep() {
  if (!sweep.active) return;
  sweep.active = false;
  moveTo(sweep.ch, standAngle[sweep.ch]);
}

void stopPinTest(bool restore = true) {
  if (!pinTest.active) return;
  pinTest.active = false;
  if (restore) moveTo(pinTest.ch, pinTest.origin);
}

// Attaches the servo on ch (if detached) and wiggles it gently around its
// current angle so the user can see which motor is wired to that pin.
void startPinTest(int ch) {
  stopSweep();
  stopPinTest(true);
  if (!attached[ch]) {
    servos[ch].attach(servoPins[ch], PULSE_MIN_US, PULSE_MAX_US);
    attached[ch] = true;
  }
  int origin = commanded[ch];
  int a1, a2;
  if (origin <= 25) {
    a1 = origin + 25;
    a2 = origin;
  } else if (origin >= 155) {
    a1 = origin - 25;
    a2 = origin;
  } else {
    a1 = origin + 20;
    a2 = origin - 20;
  }
  pinTest = {true, ch, origin, a1, a2, 0, millis()};
  moveTo(ch, a1);
}

void updatePinTest() {
  if (!pinTest.active || millis() - pinTest.lastStep < PIN_TEST_STEP_MS) return;
  pinTest.lastStep = millis();
  pinTest.step++;
  if (pinTest.step == 1) {
    moveTo(pinTest.ch, pinTest.a2);
  } else if (pinTest.step == 2) {
    moveTo(pinTest.ch, pinTest.a1);
  } else if (pinTest.step == 3) {
    moveTo(pinTest.ch, pinTest.origin);
  } else {
    pinTest.active = false;
  }
}

// Sweeps min -> max -> min until stopped. Called every loop().
void updateSweep() {
  if (!sweep.active || millis() - sweep.lastStep < sweep.stepMs) return;
  sweep.lastStep = millis();

  int a = commanded[sweep.ch];
  if (sweep.phase == 0) {
    if (a > sweep.minAngle) a = max(a - sweep.step, sweep.minAngle);
    else if (a < sweep.minAngle) a = min(a + sweep.step, sweep.minAngle);
    if (a == sweep.minAngle) sweep.phase = 1;
  } else if (sweep.phase == 1) {
    a = min(a + sweep.step, sweep.maxAngle);
    if (a == sweep.maxAngle) sweep.phase = 2;
  } else {
    a = max(a - sweep.step, sweep.minAngle);
    if (a == sweep.minAngle) sweep.phase = 1;
  }
  moveTo(sweep.ch, a);
}

String subtrimLine() {
  String s = "int8_t servoSubtrim[8] = {";
  for (int ch = 0; ch < 8; ch++) {
    s += String(saved[ch]);
    if (ch < 7) s += ", ";
  }
  return s + "};";
}

String signedStr(int v) {
  return (v >= 0 ? "+" : "") + String(v);
}

// Every endpoint answers with the full state, plus an optional message,
// warnings array, or error. Strings passed in must not contain quotes.
void sendState(int code = 200, const String& error = "", const String& message = "",
               const String& warningsJson = "") {
  String json;
  json.reserve(1150);
  json += "{\"sweep\":{\"active\":";
  json += sweep.active ? "true" : "false";
  json += ",\"ch\":" + String(sweep.active ? sweep.ch : -1) + "}";
  json += ",\"test\":{\"active\":";
  json += pinTest.active ? "true" : "false";
  json += ",\"ch\":" + String(pinTest.active ? pinTest.ch : -1) + "}";
  json += ",\"subtrim\":\"" + subtrimLine() + "\"";
  json += ",\"servos\":[";
  for (int ch = 0; ch < 8; ch++) {
    if (ch > 0) json += ",";
    json += "{\"name\":\"" + String(servoNames[ch]) + "\"";
    json += ",\"pin\":" + String(servoPins[ch]);
    json += ",\"angle\":" + String(commanded[ch]);
    json += ",\"stand\":" + String(standAngle[ch]);
    json += ",\"offset\":" + String(offset[ch]);
    json += ",\"saved\":" + String(saved[ch]);
    json += ",\"attached\":" + String(attached[ch] ? "true" : "false") + "}";
  }
  json += "]";
  if (error.length()) json += ",\"error\":\"" + error + "\"";
  if (message.length()) json += ",\"message\":\"" + message + "\"";
  if (warningsJson.length()) json += ",\"warnings\":" + warningsJson;
  json += "}";
  server.send(code, "application/json", json);
}

// Accepts "0".."7" or a servo name such as "R1" / "l3". Returns -1 if invalid.
int argChannel() {
  String v = server.arg("ch");
  if (v.length() == 1 && v[0] >= '0' && v[0] <= '7') return v[0] - '0';
  for (int i = 0; i < 8; i++) {
    if (v.equalsIgnoreCase(servoNames[i])) return i;
  }
  return -1;
}

bool argInt(const char* name, int& out) {
  if (!server.hasArg(name)) return false;
  String v = server.arg(name);
  char* end;
  long value = strtol(v.c_str(), &end, 10);
  if (v.length() == 0 || *end != '\0') return false;
  out = (int)value;
  return true;
}

// Returns the channel, or sends a 400 and returns -1.
int requireChannel() {
  int ch = argChannel();
  if (ch < 0) sendState(400, "Unknown servo. Use 0-7 or R1, R2, L1, L2, R4, R3, L3, L4.");
  return ch;
}

void handleRoot() {
  server.send(200, "text/html", calibration_html);
}

void handleState() {
  sendState();
}

void handleStand() {
  stopSweep();
  stopPinTest(false);
  for (int ch = 0; ch < 8; ch++) moveTo(ch, standAngle[ch]);
  sendState(200, "", "All servos at stand angle, offsets 0.");
}

void handleSet() {
  int ch = requireChannel();
  if (ch < 0) return;
  int angle;
  if (!argInt("angle", angle)) { sendState(400, "angle is required."); return; }
  if (sweep.active && sweep.ch == ch) stopSweep();
  if (pinTest.active && pinTest.ch == ch) stopPinTest(false);
  moveTo(ch, angle);
  sendState();
}

void handleJog() {
  int ch = requireChannel();
  if (ch < 0) return;
  int d;
  if (!argInt("d", d)) { sendState(400, "d is required."); return; }
  if (sweep.active && sweep.ch == ch) stopSweep();
  if (pinTest.active && pinTest.ch == ch) stopPinTest(false);
  moveTo(ch, commanded[ch] + d);
  sendState();
}

void handleSweep() {
  int ch = requireChannel();
  if (ch < 0) return;
  int minA = 0, maxA = 180, step = 2, ms = 30;
  if ((server.hasArg("min") && !argInt("min", minA)) || (server.hasArg("max") && !argInt("max", maxA)) ||
      (server.hasArg("step") && !argInt("step", step)) || (server.hasArg("ms") && !argInt("ms", ms))) {
    sendState(400, "min, max, step, and ms must be whole numbers.");
    return;
  }
  minA = constrain(minA, 0, 180);
  maxA = constrain(maxA, 0, 180);
  if (minA >= maxA || step < 1 || ms < 1) {
    sendState(400, "Sweep needs min below max, step of at least 1, and ms of at least 1.");
    return;
  }
  if (!attached[ch]) { sendState(400, "Servo is detached. Attach it first."); return; }
  stopSweep();
  stopPinTest(pinTest.ch != ch);
  sweep = {true, ch, minA, maxA, step, (unsigned long)ms, 0, millis()};
  sendState();
}

void handleSweepStop() {
  stopSweep();
  sendState();
}

void handleTest() {
  int ch = requireChannel();
  if (ch < 0) return;
  startPinTest(ch);
  sendState(200, "", "Testing Pin " + String(servoPins[ch]) + " (index " + String(ch) + ").");
}

void handleZero() {
  int ch = requireChannel();
  if (ch < 0) return;
  saved[ch] = (int8_t)offset[ch];

  String warnings = "[";
  if (abs(offset[ch]) > TOOTH_DEG) {
    warnings += "\"Offset is more than one horn tooth (about 14 deg). Re-clock the horn and jog again.\"";
  }
  if ((standAngle[ch] == 0 || standAngle[ch] == 180) && offset[ch] != 0) {
    if (warnings.length() > 1) warnings += ",";
    warnings += "\"" + String(servoNames[ch]) + " is a lift servo. The firmware clamps angle + subtrim to 0-180, so poses that drive it to " +
                String(180 - standAngle[ch]) + " lose " + String(abs(offset[ch])) +
                " deg of travel. Keep this near 0 unless the foot must sit inside the stop.\"";
  }
  warnings += "]";

  String message = String(servoNames[ch]) + " subtrim recorded: " + signedStr(saved[ch]);
  sendState(200, "", message, warnings.length() > 2 ? warnings : "");
}

void handleAttach() {
  int ch = requireChannel();
  if (ch < 0) return;
  bool on = server.arg("on") != "0";
  if (on && !attached[ch]) {
    servos[ch].attach(servoPins[ch], PULSE_MIN_US, PULSE_MAX_US);
    attached[ch] = true;
    moveTo(ch, commanded[ch]);
  } else if (!on && attached[ch]) {
    if (sweep.active && sweep.ch == ch) stopSweep();
    if (pinTest.active && pinTest.ch == ch) stopPinTest(false);
    servos[ch].detach();
    attached[ch] = false;
  }
  sendState();
}

void handleAttachAll() {
  bool on = server.arg("on") != "0";
  stopSweep();
  stopPinTest(false);
  for (int ch = 0; ch < 8; ch++) {
    if (on && !attached[ch]) {
      servos[ch].attach(servoPins[ch], PULSE_MIN_US, PULSE_MAX_US);
      attached[ch] = true;
      moveTo(ch, commanded[ch]);
    } else if (!on && attached[ch]) {
      servos[ch].detach();
      attached[ch] = false;
    }
  }
  sendState(200, "", on ? "All servos attached." : "All servos detached.");
}

// Unmatched routes: JSON 404 for API paths, captive-portal page for everything else.
void handleNotFound() {
  if (server.uri().startsWith("/api/")) {
    server.send(404, "application/json", "{\"error\":\"Not found\"}");
    return;
  }
  handleRoot();
}

void setup() {
  Serial.begin(115200);

  WiFi.persistent(false);
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  IPAddress myIP = WiFi.softAPIP();
  Serial.print("AP ");
  Serial.print(AP_SSID);
  Serial.print(" created. IP: ");
  Serial.println(myIP);

  dnsServer.start(DNS_PORT, "*", myIP);

  server.on("/", handleRoot);
  server.on("/api/state", handleState);
  server.on("/api/stand", handleStand);
  server.on("/api/set", handleSet);
  server.on("/api/jog", handleJog);
  server.on("/api/sweep", handleSweep);
  server.on("/api/sweep/stop", handleSweepStop);
  server.on("/api/test", handleTest);
  server.on("/api/zero", handleZero);
  server.on("/api/attach", handleAttach);
  server.on("/api/attach/all", handleAttachAll);
  server.onNotFound(handleNotFound);
  server.begin();

  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);

  for (int ch = 0; ch < 8; ch++) {
    standAngle[ch] = standAngleForName(servoNames[ch]);
    servos[ch].setPeriodHertz(50);
    servos[ch].attach(servoPins[ch], PULSE_MIN_US, PULSE_MAX_US);
    attached[ch] = true;
    saved[ch] = 0;
    moveTo(ch, standAngle[ch]);
  }

  Serial.println("Calibration page ready.");
}

void loop() {
  dnsServer.processNextRequest();
  server.handleClient();
  updateSweep();
  updatePinTest();
}

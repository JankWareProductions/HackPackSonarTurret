// Sentry Sonar with remote override
#include <Arduino.h>
#include <Servo.h>
#define DECODE_NEC
#include <IRremote.hpp>

const byte TRIG = A0, ECHO = A1, BUZZ = A2, LED = A5;
const byte TRIG2 = A3, ECHO2 = A4;
const bool USE_SENSOR2 = true;             // false if you only have one sensor
const byte IR_PIN = 9, YAW_PIN = 10, PITCH_PIN = 11, ROLL_PIN = 12;

// remote buttons
const byte BTN_LEFT = 0x08, BTN_RIGHT = 0x5A, BTN_UP = 0x18, BTN_DOWN = 0x52, BTN_OK = 0x1C;
const byte BTN_1 = 0x45, BTN_2 = 0x46, BTN_3 = 0x47, BTN_4 = 0x44, BTN_5 = 0x40,
           BTN_6 = 0x43, BTN_7 = 0x07, BTN_8 = 0x15, BTN_9 = 0x09, BTN_0 = 0x19,
           BTN_STAR = 0x16, BTN_HASH = 0x0D;

const char PASSCODE[] = "2468";
const bool START_LOCKED = false;

const int RANGE_CM = 40;
const unsigned long MANUAL_MS = 5000;   // back to sweeping after this long with no button

Servo yaw, pitch, roll;
int dir = 1, steps = 0, pitchVal = 100;
bool manual = false;
bool alerted = false;
bool armed = false, shotDone = false;       // auto-fire state
long lastCm = 999;
unsigned long alertStart = 0;
unsigned long lastPress = 0;

long ping(byte trig, byte echo) {
  delay(60);                               // let old echoes die out
  if (digitalRead(echo) == HIGH) {         // unstick a sensor that missed its echo
    pinMode(echo, OUTPUT); digitalWrite(echo, LOW); delayMicroseconds(200);
    pinMode(echo, INPUT);
  }
  digitalWrite(trig, LOW);  delayMicroseconds(2);
  digitalWrite(trig, HIGH); delayMicroseconds(10);
  digitalWrite(trig, LOW);
  long us = pulseIn(echo, HIGH, 25000);
  return us ? us / 58 : 999;               // 999 = no echo
}

long distanceCm() {
  long cm = ping(TRIG, ECHO);
  Serial.print(cm);
  if (USE_SENSOR2) {
    long cm2 = ping(TRIG2, ECHO2);
    Serial.print("  ");
    Serial.print(cm2);
    cm = max(cm, cm2);                     // both must see it to count
  }
  Serial.println();
  lastCm = cm;
  return cm;
}

bool intruder() {
  long d = distanceCm();
  if (d > RANGE_CM) return false;
  d = distanceCm();
  if (d > RANGE_CM) return false;
  return true;
}

void blip(int ms) {                        // square wave: works with a passive buzzer
  digitalWrite(LED, HIGH);
  unsigned long start = millis();
  while (millis() - start < (unsigned long)ms) {
    digitalWrite(BUZZ, HIGH); delayMicroseconds(250);
    digitalWrite(BUZZ, LOW);  delayMicroseconds(250);
  }
  digitalWrite(LED, LOW);
}

bool locked = START_LOCKED;
char entry[5] = "";
byte entered = 0;

// ---------- stock-style actions ----------
void fireOne() { roll.write(180); delay(160); roll.write(90); }
void fireAll() { roll.write(180); delay(960); roll.write(90); }   // one full turn, 6 darts

void nodYes() {
  for (int i = 0; i < 3; i++) { pitch.write(pitchVal + 15); delay(200); pitch.write(pitchVal - 15); delay(200); }
  pitch.write(pitchVal);
}

void shakeNo() {
  for (int i = 0; i < 3; i++) { yaw.write(140); delay(150); yaw.write(40); delay(150); }
  yaw.write(90);
}

void roulette() {
  yaw.write(random(2) ? 135 : 45); delay(random(300, 1500)); yaw.write(90);
  delay(1000);                               // dramatic pause
  fireOne();
}

// ---------- YOUR functions: put code inside any of these ----------
void custom1() { roulette(); }
void custom2() { nodYes(); }
void custom3() { shakeNo(); }
void custom4() { }
void custom5() { }
void custom6() { }
void custom7() { }
void custom8() { }
void custom9() { }
void custom0() {                             // arm / disarm auto-fire
  armed = !armed;
  shotDone = false;
  if (armed) { blip(600); nodYes(); }        // long beep + nod = ARMED
  else       { blip(80);  shakeNo(); }       // short beep + shake = safe
}

char digitFor(byte cmd) {
  const byte codes[] = {BTN_0, BTN_1, BTN_2, BTN_3, BTN_4, BTN_5, BTN_6, BTN_7, BTN_8, BTN_9};
  for (byte i = 0; i < 10; i++) if (codes[i] == cmd) return '0' + i;
  return 0;
}

void tryPasscode(char d) {
  entry[entered++] = d;
  blip(40);
  if (entered < 4) return;
  entered = 0;
  if (strcmp(entry, PASSCODE) == 0) { locked = false; nodYes(); }
  else shakeNo();
}

void handleRemote() {
  if (!IrReceiver.decode()) return;
  byte cmd = IrReceiver.decodedIRData.command;
  bool held = IrReceiver.decodedIRData.flags & IRDATA_FLAGS_IS_REPEAT;
  IrReceiver.resume();

  if (locked) {                              // only the passcode works
    char d = digitFor(cmd);
    if (d && !held) tryPasscode(d);
    return;
  }

  bool arrow = cmd == BTN_LEFT || cmd == BTN_RIGHT || cmd == BTN_UP || cmd == BTN_DOWN;
  if (held && !arrow) return;                // one action per press

  switch (cmd) {
    case BTN_LEFT:  yaw.write(180); break;   // swap 180 and 0 if reversed
    case BTN_RIGHT: yaw.write(0);   break;
    case BTN_UP:    pitchVal = constrain(pitchVal + 8, 60, 140); pitch.write(pitchVal); break;
    case BTN_DOWN:  pitchVal = constrain(pitchVal - 8, 60, 140); pitch.write(pitchVal); break;
    case BTN_OK:    fireOne(); break;
    case BTN_STAR:  fireAll(); break;
    case BTN_HASH:  armed = false; locked = true; entered = 0; yaw.write(90); shakeNo(); return;
    case BTN_1: custom1(); break;
    case BTN_2: custom2(); break;
    case BTN_3: custom3(); break;
    case BTN_4: custom4(); break;
    case BTN_5: custom5(); break;
    case BTN_6: custom6(); break;
    case BTN_7: custom7(); break;
    case BTN_8: custom8(); break;
    case BTN_9: custom9(); break;
    case BTN_0: custom0(); break;
    default: return;
  }
  manual = true;
  lastPress = millis();
}

void setup() {
  Serial.begin(9600);
  pinMode(TRIG, OUTPUT); pinMode(ECHO, INPUT);
  pinMode(TRIG2, OUTPUT); pinMode(ECHO2, INPUT);
  pinMode(BUZZ, OUTPUT); pinMode(LED, OUTPUT);
  yaw.attach(YAW_PIN); pitch.attach(PITCH_PIN); roll.attach(ROLL_PIN);
  yaw.write(90); roll.write(90); pitch.write(pitchVal);
  IrReceiver.begin(IR_PIN, ENABLE_LED_FEEDBACK);
  randomSeed(analogRead(A7));
  delay(3000);
}

void loop() {
  handleRemote();

  if (manual) {
    if (millis() - lastPress > 150) yaw.write(90);      // button released
    if (millis() - lastPress > MANUAL_MS) manual = false;
    return;
  }

  if (millis() - alertStart > 5000) alerted = false;  // always re-arm after 5 s

  if (intruder()) {
    if (!alerted) {                          // beep once per detection
      alerted = true;
      alertStart = millis();
      for (int i = 0; i < 3; i++) { blip(80); delay(120); }
    }
    if (armed && !shotDone && lastCm >= 10) {   // ignore glitchy tiny readings
      for (int i = 0; i < 5; i++) {
        blip(300); delay(200);
        if (IrReceiver.decode()) return;         // any button cancels
      }
      fireOne();                                 // no re-check: always fires
      shotDone = true;
    }
    if (millis() - alertStart < 3000) return;  // watch for 3 s, then move on
  } else {
    alerted = false;
    shotDone = false;                        // view is clear: ready again
  }
  yaw.write(90 + dir * 30); delay(90);
  yaw.write(90);            delay(120);
  if (++steps >= 12) { steps = 0; dir = -dir; }
}

# Sentry Sonar

An ultrasonic sentry add-on for the CrunchLabs Hack Pack RF Turret. The turret sweeps the room, beeps when something gets close, and can optionally fire a foam dart. The remote overrides it at any time.

This is an unofficial project, not affiliated with CrunchLabs.

## Features
- Automatic sweep and detection (40 cm range by default)
- Remote override, returning to sweep after 5 seconds without a press
- Optional auto-fire with a five-beep warning, off at every power-up
- Passcode lock
- Optional second sensor to cut false alarms
- Spare buttons for your own functions

## Parts
| Qty | Part |
|---|---|
| 1 | Hack Pack turret with remote |
| 1–2 | HC-SR04 ultrasonic sensor |
| 1 | 2-pin 5 V buzzer |
| 6 (10 with two sensors) | Male-to-female jumper wires |
| 1 per sensor | 3D-printed bracket (`sonar_faceplate.3mf`, PETG works well) |
| | Foam mounting tape |

Optional: LED, 220 Ω resistor and 2 male-to-male jumpers. A Nano expansion shield if you run out of breadboard holes.

## Wiring
Unplug power before wiring.

| Connection | Nano pin |
|---|---|
| Sensor 1 TRIG / ECHO | A0 / A1 |
| Sensor 2 TRIG / ECHO (optional) | A3 / A4 |
| Sensor VCC / GND | 5V / GND |
| Buzzer + / − | A2 / GND |
| LED, through resistor (optional) | A5 |

## Setup
1. Print the bracket and fit the sensor from behind, pins up.
2. Tape it to a part that turns with the turret, facing the way the darts fly.
3. In `sentry_sonar_remote.ino`, set `USE_SENSOR2` to `false` if you have one sensor.
4. Upload with the CrunchLabs IDE (or Arduino IDE with the Servo and IRremote libraries).

## Controls
| Button | Action |
|---|---|
| Arrows | Aim |
| OK | Fire one dart |
| * | Fire all |
| # | Lock the remote (default passcode: 2468) |
| 0 | Arm or disarm auto-fire |
| 1 / 2 / 3 | Roulette / nod / shake |
| 4–9 | Empty, for `custom4()` to `custom9()` |

## Auto-fire
When armed, a reading between 10 and 40 cm starts five warning beeps. **It then fires even if the target has moved.** Press any button during the warning to cancel. It needs a clear view before it can fire again.

## Troubleshooting
Open the Serial Monitor at 9600 baud to see each reading in cm.

| Reading | Meaning |
|---|---|
| 999 | No echo: check wiring, and `USE_SENSOR2` |
| Stuck around 2 | Sensor blocked, faulty or miswired |
| Small with nothing in front | Sensor is seeing part of the turret |

## Safety
Use foam darts only. Never aim at faces or pets, and keep auto-fire disarmed when people could walk into its path.

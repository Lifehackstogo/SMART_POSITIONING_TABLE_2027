# SMART POSITIONING TABLE 2027

**Lifehackstogo — DIY ESP32 Wi-Fi controlled positioning table**

A homemade wooden rotating serving table upgraded with a six-wire stepper motor, rubber-wheel friction drive and an ESP32 web interface. Select a position, enter a custom angle, rotate the table in either direction and adjust its speed directly from a phone or tablet.

## Video

- Original mechanical build: [DIY rotating serving plate](https://youtu.be/_qJZzaz_ZB8)
- New SMART POSITIONING TABLE 2027: see the Lifehackstogo YouTube channel.

## Features

- Local Wi-Fi access point; no internet connection required.
- Graphical live angle indicator and eight preset positions.
- Custom position from 0° to 360°.
- 0° at the right; positive angles counterclockwise.
- Large colored controls: left, stop, right.
- Adjustable stepping speed (1–100%).
- SET ZERO assigns the current position as 0°.
- 360° test and configurable table-revolution calibration.
- Open-loop position estimate based on commanded steps; no encoder.

## Hardware

| Component | Prototype |
|---|---|
| Controller | ESP32 DevKit (classic ESP32, GPIO 16–19) |
| Motor driver | 2 × ULN2003, reused from SMART SORTING MACHINE |
| Motor | Six-wire unipolar stepper motor from the previous project |
| Motor power | 9 V DC in this prototype; use a suitable protected/current-limited supply |
| Friction wheel | 18 mm diameter |
| Table | Homemade, 54.8 cm diameter |
| Controls | Smartphone or tablet over ESP32 Wi-Fi |

The servo and inductive sensor from the SMART SORTING MACHINE are disconnected. The motor is the previously working six-wire motor, not the four-wire bipolar replacement.

## Wiring

![Wiring diagram](WIRING_DIAGRAM.png)

| ESP32 | Driver logical input | Motor winding end (driver output) |
|---|---|---|
| GPIO16 | A1 / IN1 | Red |
| GPIO17 | A2 / IN2 | White |
| GPIO18 | B1 / IN3 | Blue |
| GPIO19 | B2 / IN4 | Yellow |

Connect the two verified motor center taps to the suitable positive motor supply, common the ESP32 and driver grounds with the motor supply negative, and connect both ULN2003 COM/clamp-diode terminals to the positive motor supply. Power the ESP32 separately through USB. **Do not connect motor leads or 9 V to ESP32 GPIO or its 5 V input.** Physical input/output channel numbers on each driver module and the two center-tap colors were not documented; check them against the real assembly before connecting. The drawing shows the logical connections, not a verified module pinout. Use the motor manufacturer's voltage/current specification; 9 V is only the documented prototype supply. Do not use this circuit for a four-wire bipolar stepper without an appropriate bipolar driver. Keep hands away from the rotating drive wheel.

ULN2003 reference: [Texas Instruments datasheet](https://www.ti.com/lit/ds/symlink/uln2003a.pdf).

## Arduino installation

1. Install the Espressif ESP32 board package in Arduino IDE.
2. Open `SMART_POSITIONING_TABLE_2027.ino` in a sketch folder of the same name.
3. Select the appropriate classic ESP32 Dev Module and serial port.
4. Upload the sketch with the motor power disconnected.
5. Connect the phone/tablet to the local AP:

   | Setting | Value |
   |---|---|
   | Network | Lifehackstogo-Table |
   | Demo password | Table2027 |
   | Dashboard | http://192.168.4.1 |

   Change the demo AP password for your own installation.
6. Verify wiring and current limits, then power the driver. Set a physical reference point, tap SET ZERO, and use the 360° test at low speed.

## Calibration

The documented prototype used **6089 commanded steps per complete table revolution**. The four-phase single-coil sequence is 1 → 3 → 2 → 4 (logical driver inputs). The default step interval is 5030 µs, adjustable from 8000 to 2000 µs. The geometric ratio of the 548 mm table and 18 mm rubber wheel is approximately 30.44:1; the actual step count depends on the motor and friction drive.

Adjust the steps-per-table-revolution value if a 360° test does not return to the reference mark. SET ZERO defines the current mechanical position manually. Calibration is stored in RAM; adjust the default in the sketch for permanent use. The table has no encoder or automatic reference switch: slip, missed steps or movement while the motor is released can affect actual position. The on-screen angle is calculated, not independently measured.

## Source files

- `SMART_POSITIONING_TABLE_2027.ino` — ESP32 firmware and embedded browser interface.
- `WIRING_DIAGRAM.png` — logical wiring diagram.

**Release note:** This public sketch reconstructs the documented settings of the working prototype; the original final source was not available verbatim. It preserves the confirmed GPIOs, phase order, calibration, angle convention and direction commands. The reconstructed dashboard/firmware has not been tested on the physical table. Verify first at low speed. The wiring diagram is likewise a logical reconstruction.

---

**Lifehackstogo** — DIY electronics, Arduino and ESP32 projects.

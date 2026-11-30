# V4 — one L298N per car

Both firmware variants now use two motor channels on one L298N. The diagrams are functional pin maps; actual module pin locations may differ.

## A — No encoders

![One L298N without encoders](no-encoders.svg)

## B — Two rear encoders

![One L298N with rear encoders](rear-encoders.svg)

| ESP32 | L298N terminal |
|---|---|
| GPIO25 | ENA |
| GPIO26 | IN1 |
| GPIO27 | IN2 |
| GPIO33 | ENB |
| GPIO32 | IN3 |
| GPIO23 | IN4 |
| GND | GND |

Channel A drives the left side (OUT1/OUT2); channel B drives the right side (OUT3/OUT4). One motor per side is shown. If the car has four motors, a teacher must verify the combined stall current of each same-side pair and the module's current/thermal ratings before any pair is connected. No independent front/rear control.

Rear encoder A inputs are GPIO34 (left) and GPIO35 (right), with 3.3 V-safe signals and shared ground. Open-collector outputs require suitable external pull-ups to 3.3 V; 5 V push-pull outputs require level translation. Encoder supply depends on the sensor datasheet.

Remove ENA/ENB jumpers for PWM. Use enable pulldowns, a correctly rated motor supply, separate regulated ESP32 power, common ground and an independent motor-power cutoff. Follow the exact module's logic supply jumper instructions. Disconnect power before wiring; have a teacher verify the circuit and test on stands.

See [installation and calibration guide](../README.md). This pin map matches the revised source but has not been tested on physical hardware.

# Swarm V4 — wiring diagrams

These diagrams match the GPIO constants in both V4 `RobotConfig.h` files. Use the same connections on each of the eight cars, choosing the appropriate firmware variant.

## A — No encoders

![Motor wiring without encoders](no-encoders.svg)

## B — Two rear encoders

![Motor wiring with rear encoders](rear-encoders.svg)

## Notes

- Both versions use a classic ESP32 DevKit and two L298N modules per car. This is a functional pin map, not a drawing of actual pin positions.
- GPIO34/35 require 3.3 V-safe encoder signals. Encoder supply voltage, wire colors and level shifting depend on the actual encoder datasheet.
- Confirm the driver module's logic-power jumper configuration and the motor supply, fuse and cutoff ratings with an experienced teacher. Disconnect power before wiring and bench-test with wheels elevated.
- The pin mapping was checked against the repository; the physical hardware has not been tested.

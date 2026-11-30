# Swarm Step 1 — command-based map (no encoders)

This is a **separate single-car development prototype**, not a replacement for the eight-car V4 firmware. It uses one L298N and no encoder hardware. The robot reports the commanded motor interval, completion/cancellation and an estimated pose. It cannot detect actual movement, a blocked wheel, slip, physical heading or collision. **Do not use this map for autonomous navigation, collision avoidance or return-to-home.**

## 1. Start with one ESP32

1. Install Arduino IDE 2 and the Espressif `esp32` Arduino board package 3.x. In Preferences > Additional Boards Manager URLs, add `https://espressif.github.io/arduino-esp32/package_esp32_index.json` if needed. Select **ESP32 Dev Module** (classic ESP32-WROOM) and your USB serial port.
2. Unzip the entire project and open `CommandMap/CommandMap.ino`. Keep all four headers in that folder. In `RobotConfig.h`, leave `DEVICE_ROLE` at **0** and set a unique AP password of at least 8 characters. Verify and upload with motor power disconnected. Serial Monitor: 115200 baud.
3. Use the same one-L298N pin map as the swarm repository. Have your teacher check motor and driver ratings, power wiring and cutoff before connecting power. Use a stable stand with wheels raised for first tests.
4. Connect your phone to `Swarm-Step1`, stay connected even if the phone says no internet, and browse **http://192.168.4.1**. No external server or internet is needed.
5. Begin with a short forward command on the stand. Check that motor output stops at the end of the interval. Test STOP and disconnect the dashboard during a command. Confirm loss of browser heartbeat cancels output. Then, under supervision on a clear floor, check approximate distances and headings against physical measurements.

## 2. Existing wiring — one L298N

| Driver terminal | ESP32 |
|---|---|
| ENA | GPIO25 |
| IN1 | GPIO26 |
| IN2 | GPIO27 |
| ENB | GPIO33 |
| IN3 | GPIO32 |
| IN4 | GPIO23 |
| GND | common GND |

Channel A controls left drive (OUT1/OUT2); channel B controls right drive (OUT3/OUT4). One motor per side is assumed. If four motors are powered, have an experienced teacher verify combined same-side stall current and module thermal/current ratings first; a single L298N may not be sufficient. The ESP32 needs appropriate regulated power; motor supply must match the driver and motors. Use a common ground, remove ENA/ENB PWM jumpers, add enable pulldowns, and follow your module's logic supply instructions. Do not connect motor voltage to ESP32 GPIOs. Provide a physical motor-power disconnect independent of Wi-Fi and never change wiring with power applied. No connections to GPIO34/35 are needed.

## 3. How the map works

The default model assumes **10 cm/s straight travel** and **60°/s in-place rotation**, using two fixed modest PWM commands (`DRIVE_PWM` and `TURN_PWM`, both 95/255). These are example parameters, not measured properties of your motors. The code converts requested distance/angle to time, rounded to milliseconds, and limits every command to five seconds (default maximum 50 cm or 300°). Longer commands are rejected rather than silently truncated.

- Start at (0,0), facing positive Y, with positive heading clockwise.
- A 20 cm forward command runs for 2 seconds. During that interval the local firmware increments modeled Y toward 20 cm.
- A right turn of 90° runs for 1.5 seconds and changes heading to 90°.
- Another forward 20 cm increments X toward 20 cm. The map displays the resulting model pose near (20,20).
- Reverse decreases position along the current heading; total modeled path increases by the absolute distance. A turn changes heading but not center path distance.
- The STOP button cancels an active command and preserves the partial model travel. Browser heartbeat loss also stops the timed command; in ESP-NOW mode the robot additionally has a radio command watchdog.
- Set home while stationary resets X, Y, heading and accumulated path. It does **not** move the robot to home. Power cycling the car resets the model; refreshing the page does not reset the car, but clears the browser's history/path samples. The browser only draws points from received statuses; it does not extrapolate while offline.

Output status distinguishes HTTP acceptance, waiting for robot acknowledgement (ESP-NOW mode), motor command running, completed programmed interval, cancelled and fault. Completion is **NOT** verification of actual movement. The dashboard keeps the last received position stale if disconnected. The model will still advance if a motor is disconnected or jammed while a command is applied: this is expected, and is the reason encoders are the next milestone.

### Optional supervised calibration

With a teacher, use short commands on a clear measured floor and compare the actual distance with the model. At a fixed PWM, divide the physically observed travel by the elapsed commanded seconds for a starting estimate of `NOMINAL_CM_S`. For turns, compare the actual change in orientation with the elapsed time for `NOMINAL_DEG_S`. Reflash the car and the gateway (if used) with matching values. These measurements improve a nominal model only; different battery charge, loads and surfaces change real movement. Do not try to increase speed to compensate for an overloaded driver.

## 4. Optional ESP-NOW mode — two ESP32s, one driving car

This is a second configuration of the same sketch, **not** the V4 M1/M2 protocol. The gateway board only hosts the phone dashboard and does not drive any motors. The driving car computes the pose locally and sends status to the gateway. You can test standalone role 0 without a second board.

1. Flash each board with motor power disconnected and open its Serial Monitor to record the printed **Station MAC**. Role 0 can print the MAC without pairing. Do not use the AP MAC.
2. For the gateway set `DEVICE_ROLE` to **1**. Set its `PEER_MAC` byte array to the driving car's station MAC (example format `{0x12,0x34,0x56,0x78,0x9A,0xBC}`; replace with the real values).
3. For the driving car set `DEVICE_ROLE` to **2**. Set its `PEER_MAC` to the gateway's station MAC. Keep both on channel 6 and use the same model configuration and build. Upload both boards. Only the role 2 board connects to L298N.
4. Connect the phone to the gateway's `Swarm-Step1` network and browse `http://192.168.4.1`. Wait until the dashboard is synchronized before commanding the car.
5. The gateway sends the instruction repeatedly as a heartbeat, and the car uses session and command ID to avoid re-running the same command. It sends status about every 150 ms. Gateway waits for the matching robot status before accepting another command. If the radio heartbeat is lost during a run, the car stops after the configured nominal 450 ms timeout (actual scheduling/radio behavior needs bench verification). Browser loss also stops gateway commands. Test both on stands before ground operation.

If pairing fails: check the Station MAC byte arrays, role values, channel, clean regulated power and serial output. All-zero PEER_MAC is deliberately rejected. This demo uses fixed-peer MAC checks but **unencrypted, unauthenticated ESP-NOW** and local HTTP; do not run in untrusted environments. Software stopping is not safety-certified; physical cutoff remains necessary.

## 5. Verification

Run `bash tests/run_checks.sh` from the project root on a machine with g++, Python 3 and Node.js. It checks pure model math, packet validation, simulated receiver duplicate handling and watchdog cancellation, all three role configurations against host API stubs, and embedded JS syntax. See `TEST_RESULTS.txt` for the executed checks. These tests do not establish actual Arduino compilation, browser rendering on your phone, real radio pairing, motor movement or distance accuracy. Actual Arduino-ESP32 board compilation and all physical acceptance tests remain outstanding.

### Acceptance before extending to eight robots

- [ ] Arduino Verify and upload on the chosen board(s).
- [ ] Correct direction, output stop and physical cutoff on an elevated-wheel bench.
- [ ] Correct model map sequence, home reset and negative coordinates after reverse.
- [ ] No repeated movement when a command is retransmitted; no automatic restart after loss.
- [ ] STOP and browser loss during a command cancel output and freeze the model; optional ESP-NOW radio loss also cancels.
- [ ] Compare the model to real travel on a clear supervised course, record discrepancies rather than claiming accuracy.

Next phase: replace the nominal model inputs with signed encoder displacement while keeping the dashboard/pose contract. Then integrate with the existing V4 eight-car network. No repository changes have been made by this package.

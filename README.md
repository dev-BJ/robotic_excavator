# ESP32 Robotic Excavator

PlatformIO firmware and mobile-friendly browser controller for a NodeMCU-32S (ESP32-WROOM-32), an Arduino Uno L293D Motor Shield V1-compatible board, and a PCA9685 16-channel PWM servo driver with four MG995 servos.

> **Important hardware correction:** The supplied project ZIP currently defines `SHIFT_DATA=12` in `include/Config.h`. GPIO12 is an ESP32 boot-strapping pin and may prevent boot/upload if pulled HIGH at reset. **Move the shield D8 / shift-data connection to GPIO13 and change `SHIFT_DATA=13` before use.** This README documents the recommended final wiring and explicitly notes the original value.

## Features

- ESP32-hosted Wi-Fi access point, HTTP dashboard and WebSocket control (no external router required).
- mDNS hostname `excavator.local` on devices that support discovery over the ESP32 AP; use the IP address as the reliable fallback.
- Four drive-motor channels via the shield's 74HC595 direction register and ESP32 LEDC PWM.
- Four servo joints through PCA9685: rotating base, shoulder, elbow, bucket wrist.
- Non-blocking application loop; arm targets advance one degree every 20 ms.
- Last **commanded** servo pose saved in ESP32 NVS (Preferences) after 2 seconds of no pose changes, then loaded on startup.
- Drive watchdog stops motors after 500 ms without another drive command; controller disconnect also stops motors.
- One active WebSocket controller at a time (see limitations below).

## Parts and power

- NodeMCU-32S ESP32 development board
- Arduino Uno L293D motor shield **V1-compatible** (74HC595 shift-register design, not V2/I²C)
- PCA9685 16-channel PWM servo driver, I²C address `0x40`
- Four MG995 servos, four DC drive motors, suitable chassis, level-shifting hardware as appropriate
- Properly rated **separate** DC motor supply and regulated **5–6 V servo supply** sized for simultaneous MG995 stall/peak loads; several amperes may be needed
- Common GND across ESP32, shield, PCA9685 and both external supplies

**Never** feed motor or servo current through the ESP32 3.3 V pin, its USB power path, or the PCA9685 logic VCC pin. PCA9685 `VCC` is logic supply (3.3 V); `V+` is servo power (5–6 V). Observe the shield's motor-power jumper arrangement and avoid backfeeding supplies. Power off before changing wiring. Test without the excavator linkage attached first.

## ESP32 ↔ L293D motor shield pin mapping

These are shield **Arduino header signal labels**, connected using jumper wires; the shield cannot be stacked directly on the ESP32.

| Motor shield Arduino pin | Shield signal | ESP32 GPIO | `Config.h` constant | Notes |
|---|---|---:|---|---|
| D3 | M2 PWM | 25 | `PWM_PINS[1]` | Motor 2 speed |
| D4 | `DIR_CLK` / shift clock | 17 | `SHIFT_CLK` | 74HC595 clock |
| D5 | M1 PWM | 16 | `PWM_PINS[0]` | Motor 1 speed |
| D6 | M4 PWM | 27 | `PWM_PINS[3]` | Motor 4 speed |
| D7 | `DIR_EN` / shift output enable | 14 | `SHIFT_EN` | Active LOW |
| D8 | `DIR_SER` / shift serial data | **13 (recommended)** | `SHIFT_DATA` | **Original project uses GPIO12; change both wiring and code** |
| D11 | M3 PWM | 23 | `PWM_PINS[2]` | Motor 3 speed |
| D12 | `DIR_LATCH` / shift latch | 19 | `SHIFT_LATCH` | 74HC595 latch |
| 5V / logic supply | Shield logic supply | Appropriate regulated 5 V | — | Check exact shield variant; do not connect to ESP32 3.3 V |
| GND | Common reference | GND | — | Required |

`PWM_PINS` order is **M1, M2, M3, M4** = `{16,25,23,27}`. The code's `drive(left,right)` currently pairs **M1+M2 as left**, **M3+M4 as right**; swap motor wiring or adjust `MotorShield::drive()` if your chassis uses a different physical arrangement. Direction bits in `MotorShield.cpp`: `A={2,1,5,0}`, `B={3,4,7,6}`.

### Logic-level shifting caveat

ESP32 outputs are 3.3 V, while a 5 V-powered 74HC595's HIGH-input threshold may not be guaranteed by 3.3 V. Use a suitable 3.3-to-5 V logic interface with fast, clean push-pull edges and common ground; **a common four-channel bidirectional MOSFET/I²C-style shifter may distort the shift-register clock**. If a clock signal only works when bypassing such a shifter, fix the level-interface design rather than assuming the 3.3 V-to-5 V connection is guaranteed by the datasheet. A suitable 74HCT/AHCT buffer powered at 5 V is one possible approach. Do not connect 5 V outputs to ESP32 GPIOs.

### ESP32 boot and upload pins

- **GPIO12 (MTDI): avoid for shift data**. An external HIGH at reset may select the wrong flash supply voltage and prevent boot. Recommended replacement: GPIO13.
- Keep GPIO0 and GPIO2 free of externally forced levels during flashing; GPIO0 LOW at reset enters download mode.
- Avoid external loads that interfere with GPIO5 and GPIO15 strapping at reset.
- Leave GPIO1 (UART0 TX) and GPIO3 (UART0 RX) available for USB serial flashing/monitoring.
- GPIO16/17 are available on the specified ESP32-WROOM-32 NodeMCU-32S; check if changing to a board with PSRAM.
- For troubleshooting, disconnect shield signal connections and external motor/servo power, then retry upload over a known data-capable USB cable.

## ESP32 ↔ PCA9685 wiring

| PCA9685 terminal | Connection | Notes |
|---|---|---|
| VCC | ESP32 3.3 V | Logic power |
| GND | Common GND | Include servo supply negative |
| SDA | GPIO21 | `SDA_PIN=21` |
| SCL | GPIO22 | `SCL_PIN=22` |
| OE | GND | Enables outputs (active LOW) |
| V+ | External regulated 5–6 V | Servo power; **not** ESP32 3.3 V |

PCA9685 address: `0x40`; frequency: 50 Hz. Connect servo grounds, power and signal in the correct orientation. The software's channel assignments are:

| PCA9685 channel | Joint | Initial configured angle range | Default home |
|---:|---|---|---:|
| 0 | Rotating base | 0–180° | 90° |
| 1 | Shoulder | 20–160° | 90° |
| 2 | Elbow | 20–160° | 90° |
| 3 | Wrist / bucket | 20–160° | 90° |

Servo pulse configuration is initially 1000–2000 µs mapped over 0–180°. **Calibrate each joint's safe mechanical range and pulse endpoints before connecting load or moving to a saved pose.** Startup immediately commands the saved target; this is not a sensor-confirmed position.

## PlatformIO project layout

```text
RoboticExcavator/
├── platformio.ini
├── include/
│   ├── Config.h             # Pins, Wi-Fi, servo limits, timeouts
│   ├── MotorShield.h
│   ├── ServoController.h
│   ├── PoseStorage.h
│   └── WebController.h
├── src/
│   ├── main.cpp             # Setup and non-blocking loop
│   ├── MotorShield.cpp      # 74HC595 and LEDC drive outputs
│   ├── ServoController.cpp  # PCA9685 servo targets and stepping
│   ├── PoseStorage.cpp      # Preferences/NVS pose persistence
│   └── WebController.cpp    # AP, HTTP, mDNS, WebSocket protocol
└── data/
    ├── index.html
    ├── style.css
    └── app.js
```

`platformio.ini` in the supplied project:

```ini
[env:esp32dev]
platform = https://github.com/pioarduino/platform-espressif32.git
board = esp32dev
framework = arduino
monitor_speed = 115200
board_build.filesystem = littlefs
lib_deps =
  adafruit/Adafruit PWM Servo Driver Library @ ^3.0.2
  links2004/WebSockets @ ^2.6.1
```

The `esp32dev` target is used for the NodeMCU-32S ESP32-WROOM-32. The code uses Arduino-ESP32 3.x LEDC calls (`ledcAttach`, `ledcWrite`); check the installed platform/core if building against a different version.

## Initial configuration

In `include/Config.h`, **change** the original line:

```cpp
constexpr uint8_t SHIFT_CLK=17, SHIFT_EN=14, SHIFT_DATA=12, SHIFT_LATCH=19;
```

to:

```cpp
constexpr uint8_t SHIFT_CLK=17, SHIFT_EN=14, SHIFT_DATA=13, SHIFT_LATCH=19;
```

Also move the corresponding jumper from ESP32 GPIO12 to GPIO13. Set a unique, strong hotspot password (8+ characters) in `AP_PASSWORD`. Configure `SERVO_MIN_ANGLE`, `SERVO_MAX_ANGLE`, `SERVO_MIN_US`, `SERVO_MAX_US`, and `SERVO_HOME` for your actual mechanical build. The supplied defaults are starting values, **not validated safe limits**.

## Build, flash and upload the website

1. Open the extracted `RoboticExcavator` folder in VS Code with the PlatformIO extension.
2. Verify and adjust `include/Config.h`, especially `SHIFT_DATA=13`, and check wiring/power.
3. Connect the NodeMCU-32S via a data-capable USB cable. Disconnect external motor/servo power for the initial upload.
4. Build and upload firmware using PlatformIO (`pio run -t upload`). If the automatic reset fails, hold **BOOT**, initiate upload, release BOOT when the connection starts; use EN/RESET if necessary.
5. Upload the website files from `data/` with **PlatformIO: Upload Filesystem Image**, or `pio run -t uploadfs`. **Firmware upload alone does not upload HTML/CSS/JS.**
6. Open serial monitor at **115200 baud** (`pio device monitor -b 115200`) and look for the printed AP IP.
7. Reconnect properly regulated external motor/servo power and reboot, with moving parts clear.

## Connect to the dashboard

| Setting | Default |
|---|---|
| Hotspot SSID | `Excavator-Control` |
| Hotspot password | `excavator123` (**change it**) |
| Web dashboard | `http://192.168.4.1/` |
| mDNS alternative | `http://excavator.local/` (device-dependent) |
| HTTP port | 80 |
| WebSocket endpoint | `ws://192.168.4.1:81/` (browser uses the page's hostname) |

The hotspot does not provide internet access; a phone may prompt you to stay connected. If `.local` discovery fails, use `192.168.4.1`.

## Browser controls and protocol

`data/app.js` implements the dashboard: four servo sliders, home button, directional hold-to-drive controls, speed slider, stop button, and connection status. Messages are plain UTF-8 WebSocket text:

| Browser → ESP32 | Meaning |
|---|---|
| `drive,left,right` | Signed speed for left/right groups, each -255…255; refresh while driving |
| `servo,joint,angle` | Joint index 0…3 and angle within configured limits |
| `stop` | Stop DC drive motors; does **not** halt/disable servos |
| `home` | Set all four servo targets to configured home angles |

The server sends `{"type":"state","angles":[90,90,90,90]}` on connection and after a target change. These are **target angles**, not measured actual positions. The browser transmits a held drive command approximately every 100 ms. The drive-speed slider scales the directional button values. Server rejects oversized (>80-byte), malformed or out-of-range messages.

## Runtime behavior and safety limits

- Main loop calls `web.update()` and `servos.update()` without `delay()`. HTTP/WebSocket handling is polled; this is **not** an asynchronous web-server implementation.
- Servos step toward target by one degree per 20 ms. Direction changes cut motor PWM before changing shift-register state.
- Motors stop if drive refresh has not arrived for 500 ms or when the controlling WebSocket disconnects.
- Browser sends `stop` when the direction button is released, window loses focus, or document becomes hidden.
- Only one WebSocket client can become the active controller. A client that has issued a servo or home command can retain ownership until disconnect; the drive watchdog stops motion but **does not release that ownership**. This is a current implementation limitation.
- Pose is written to NVS after 2 seconds without further target changes, reducing unnecessary flash writes. Sudden power loss before save may lose the latest target changes.
- NVS records **last commanded targets**; MG995 servos provide no actual position feedback. Startup commands the saved pose immediately. Ensure unobstructed motion.
- This is a prototype, **not a safety-rated emergency-stop system**. Provide a physical power cutoff, fuse, accessible emergency stop, and appropriate supervision. WebSocket or Wi-Fi can fail.
- The AP is password-protected but there is no separate dashboard login or encrypted HTTPS/WSS in this prototype. Anyone with hotspot credentials can attempt control.

## Troubleshooting

| Symptom | Checks |
|---|---|
| Upload fails or board won't boot when shield connected | First move D8 shift data off GPIO12 to GPIO13 in **both** hardware and `Config.h`; inspect strapping pins, shifter bias and USB cable. Disconnect peripherals and test a simple upload. |
| Upload succeeds but page returns `Upload LittleFS data` | Run **Upload Filesystem Image** (`pio run -t uploadfs`). |
| Hotspot works but `excavator.local` fails | Use `http://192.168.4.1/`; mDNS support varies by client/AP environment. |
| Motors behave incorrectly or only one output works | Confirm shield is V1-compatible, motor PWM/header mapping, common GND, 5 V logic power and 74HC595 data/clock/latch/enable signals. The common MOSFET level shifter may distort clock edges. |
| Wrong drive direction | Check M1/M2 left, M3/M4 right assumption, motor polarity and `MotorShield::drive()` grouping. |
| Servo jitter / ESP32 resets under load | Use adequately rated separate servo/motor supplies, shared ground, appropriate wiring/decoupling. Do not power MG995s from USB or ESP32. |
| Arm moves dangerously at startup | Remove mechanical load; calibrate home, angle limits and pulse endpoints; saved pose is commanded on boot. |
| Second browser cannot control | Disconnect the current controlling WebSocket; ownership is not released by drive timeout alone. |
| Abnormal motor behavior | Connect SHIFT_CLK directly to ESP32 pin. |

## License / testing status

Prototype firmware and documentation for your build. Verify all connections against the **actual shield revision** and test each channel independently before operating the assembled excavator. No claim of hardware validation is made.

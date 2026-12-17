<div align="center">

# 🏠👂 Listening Home

### An Arduino alert system for deaf and hard-of-hearing people

*Turns the sounds of a home into light, vibration and text, and lets the resident answer a visitor without speaking.*

![Arduino Uno](https://img.shields.io/badge/Arduino-Uno%20R3-00979D?logo=arduino&logoColor=white)
![Language](https://img.shields.io/badge/C%2B%2B-AVR-00599C?logo=cplusplus&logoColor=white)
![Version](https://img.shields.io/badge/version-v0.8-blue)
![Flash](https://img.shields.io/badge/Flash-29.4KB%20%2F%2032KB-orange)
![RAM](https://img.shields.io/badge/RAM-1.2KB%20%2F%202KB-orange)

</div>

---

## 🎬 Demo

<!--
  To add the video:
  1. On GitHub, open README.md and click the ✏️ (Edit) button.
  2. Drag your .mp4 file (up to 10 MB) into the editor, right below this comment.
     GitHub uploads it and inserts a link that plays inline.
  3. Delete the "coming soon" line below and commit.
  Larger video? Upload it to YouTube and use:
  [![Watch the demo](https://img.youtube.com/vi/VIDEO_ID/hqdefault.jpg)](https://www.youtube.com/watch?v=VIDEO_ID)
-->

> 📹 *Demo video coming soon.*

---

## ✨ How it works

A visitor presses a button that says who they are (**package**, **guest**, **technician**, **urgent**) or knocks on the door. Inside, the resident gets:

- 💡 an **LED** in the event's color
- 📳 a **vibration pattern** you can recognize with your eyes closed
- 📟 a **message on the LCD** with the event type and time

The resident confirms or replies with an **IR remote**. If nobody responds within **30 seconds**, the alert escalates. A **fire detector** interrupts everything else.

---

## 📚 Table of contents

1. [Features](#-features)
2. [Hardware](#-hardware)
3. [Pin map](#-pin-map)
4. [Build and upload](#-build-and-upload)
5. [Architecture](#-architecture)
6. [Events and priorities](#-events-and-priorities)
7. [State machine](#-state-machine)
8. [Remote control](#-remote-control)
9. [UART protocol](#-uart-protocol)
10. [Door screen (web)](#-door-screen-web)
11. [Fault handling](#-fault-handling)
12. [Measured results](#-measured-results)
13. [Test sketches](#-test-sketches)
14. [Issues found and fixed](#-issues-found-and-fixed)
15. [Known limitations and future work](#-known-limitations-and-future-work)

---

## 🚀 Features

**Core system**
- 4 visitor buttons + a knock sensor on the door
- RGB LED and vibration motor: a distinct color and pattern for every event
- LCD showing the event type and time
- Confirm and reply with an IR remote
- Escalation after 30 seconds with no response
- Priorities: a more important event interrupts a less important one, and no event is ever lost
- UART: every event is reported, with commands and error checking
- Defined fault: a disconnected fire detector is detected in under one second

**Extensions**

| Extension | What it does |
|---|---|
| 🔥 Fire detector | Fast temperature rise (or above 55°C) → emergency mode that overrides everything |
| 📋 "What did I miss" log | The last 16 events, including which ones escalated |
| 🌙 Night mode | A light sensor detects darkness → the LED dims to 20% |
| ⏰ Alarm clock | Vibration that gradually gets stronger, at a set time |
| 🛡️ Armed mode | A motion sensor alerts on movement in the house while armed |

---

## 🔧 Hardware

Built with the **Freenove Ultimate Starter Kit** (Arduino Uno R3).

| Component | Qty | Role |
|---|:---:|---|
| Arduino Uno | 1 | Controller |
| Large push button | 4 | Visitor buttons |
| SW-18020P vibration switch | 1 | Door knock sensor |
| RGB LED (common anode) | 1 | Green + blue |
| 5mm red LED | 1 | Red (replaces a burnt-out channel, see [issues](#-issues-found-and-fixed)) |
| DC motor + hot-glue weight | 1 | Vibration motor |
| L293D | 1 | Motor driver |
| LCD1602 + I2C adapter | 1 | Display |
| IR receiver + remote | 1 | Confirm and reply |
| 10kΩ NTC thermistor | 1 | Fire detector |
| LDR | 1 | Night mode |
| HC-SR501 | 1 | Motion sensor |
| 220Ω resistors | 3 | LEDs |
| 10kΩ resistors | 2 | Voltage dividers for the thermistor and LDR |
| 0.1µF capacitor | 1 | Noise filtering on the motor terminals |

> [!IMPORTANT]
> Connect the motor with a long cable (20–30 cm) and place it on a soft surface, away from the breadboard. See [issues found](#-issues-found-and-fixed).

📐 Full wiring guide: [`WIRING.md`](WIRING.md), or open `WIRING.html` in a browser.

---

## 📍 Pin map

| Pin | Component | Notes |
|---|---|---|
| D0, D1 | UART | 115200 baud |
| D2 | Vibration switch | INT0, FALLING, internal pull-up |
| D3 | IR receiver | IRremote uses Timer2 |
| D4 | "Technician" button | PCINT20, internal pull-up |
| D5 | Red LED | PWM, Timer0 |
| D6 | RGB green | PWM, Timer0 |
| D7 | "Urgent" button | PCINT23, internal pull-up |
| D8 | 74HC595 ST_CP | Reserved for the matrix (unused) |
| D9 | RGB blue | PWM, Timer1 |
| D10 | L293D EN1 | PWM, Timer1 (also SS, set as OUTPUT) |
| D11, D13 | SPI | Reserved for the matrix (unused) |
| D12 | HC-SR501 OUT | |
| A0 | Thermistor | Divider: 5V – 10kΩ – A0 – NTC – GND |
| A1 | LDR | Divider: 5V – 10kΩ – A1 – LDR – GND |
| A2 | "Package" button | PCINT10, internal pull-up |
| A3 | "Guest" button | PCINT11, internal pull-up |
| A4, A5 | I2C (SDA, SCL) | LCD at address 0x27 |

All pin numbers are defined only in [`config.h`](config.h). The application layer never uses pin numbers directly.

---

## 🛠️ Build and upload

**Libraries** (Arduino IDE → Library Manager):

| Library | Author | Version |
|---|---|---|
| IRremote | shirriff, z3t0, ArminJo | 4.7.1 |
| LiquidCrystal I2C | Frank de Brabander | 1.1.2 |
| Wire | Arduino (built in) | — |

**Steps**
1. Clone the repo and **rename the folder to `beit_shomea`** (Arduino IDE requires the folder name to match the `.ino` file):
   ```bash
   git clone https://github.com/NaamaLaufer/listening-home.git beit_shomea
   ```
2. Open `beit_shomea/beit_shomea.ino` (all `.cpp`/`.h` files open as tabs).
3. Tools → Board → **Arduino Uno**, and Tools → Port.
4. Click **Upload**.
5. Open the Serial Monitor at **115200** baud, line ending **New Line**.
6. The first line should read `BEIT SHOMEA v0.8 full`.

**Build stats** (avr-gcc 7.3, `-Os`, no LTO): Flash 29,444 / 32,256 bytes, static RAM 1,242 / 2,048 bytes. The numbers are smaller in the Arduino IDE (with LTO).

---

## 🏗️ Architecture

```
┌───────────────────── beit_shomea.ino ──────────────────────────┐
│  Main loop with no delay(): each task runs when its time is up  │
│  Every pass: IR, UART, one LCD operation                        │
│  10ms: buttons + knock   50ms: PIR   100ms: vibe/blink/escalate │
│  250ms: thermistor   1s: clock/LCD/night/alarm   5s: STS        │
└─────────────────────────────────────────────────────────────────┘
        │                                    │
┌───────┴────────── App ───────────┐  ┌─────┴────── HAL ───────────┐
│ app_state   state machine, mask, │  │ hal_buttons  PCINT+debounce │
│             outputs, display     │  │ hal_knock    INT0+grouping  │
│ app_events  event table (Flash)  │  │ hal_ir       IRremote       │
│ app_ext     night, alarm, armed  │  │ hal_outputs  RGB + motor    │
│ app_uart    command parser       │  │ hal_lcd      char queue     │
│ app_log     ring log (16)        │  │ hal_sensors  NTC/LDR/PIR    │
│ app_clock   software clock       │  └─────────────────────────────┘
└──────────────────────────────────┘
                 config.h – all pins, thresholds and timings
```

**Design principles**
- **No `delay()`** in the main loop, **no `String`** and no `malloc`: memory use is fixed and known in advance.
- **Short ISRs:** they only record "what happened and when" (a `micros()` timestamp). All decisions happen in the main loop.
- **Shared variables** with ISRs are `volatile` and read inside a critical section (`noInterrupts()`), because reading 4 bytes on an 8-bit CPU is not atomic.
- **Outputs are derived from state:** a single function (`render()`) sets the color and vibration from the state and the most important event.
- **Non-blocking LCD:** writing a full line takes 10.7ms, so only one I2C operation (a character or a cursor move) is sent per loop pass.
- **Strings in Flash** (`F()`, `PROGMEM`) to save RAM.

---

## 🚨 Events and priorities

A higher bit means a higher priority. Each vibration pattern is 16 slots of 100ms (leftmost bit first).

| Bit | Event | Color | Pattern | How it feels |
|:---:|---|---|---|---|
| 8 | `FIRE` | 🔴 Red, fast blink | `0xFFF0`, full power | Strong, almost continuous |
| 7 | `FIRE_SENSOR` (faulty detector) | 🔴 Red, slow blink | `0xF0F0` | Long, pause, long |
| 6 | `MOTION` (while armed) | 🟣 Purple | `0xCCCC` | Fast pulses |
| 5 | `URGENT` | ⚪ White, blinking | `0xEEEE` | Fast triplets |
| 4 | `GUEST` | 🔵 Blue | `0xFC00` | One long buzz |
| 3 | `TECH` (technician) | 🟡 Yellow | `0xCCC0` | Three medium |
| 2 | `PACKAGE` | 🟢 Green | `0xA000` | Two short |
| 1 | `KNOCK` | 🩵 Cyan | `0x9200` | Three short, spread out |
| 0 | `ALARM` (alarm clock) | 🟠 Orange | `0xFF00`, rising power | Long and getting stronger |

Escalation and emergency use blinking white or red with pattern `0xFFF0` at full power. The 0.4 seconds of silence in each cycle are a **listening window** for the remote.

---

## 🔄 State machine

```
          self-test
 BOOT ─────────────────► IDLE ◄──────────────────────┐
                          │ event                    │ confirm + no events
                          ▼                          │
                       NOTIFY ────── confirm ────────┤ (more events → NOTIFY)
                          │ 30 s with no confirm     │
                          ▼                          │
                      ESCALATED ──── confirm ────────┘
      FIRE from any state
  ───────────────────► EMERGENCY ── confirm + normal temp for 30 s ──► IDLE/NOTIFY
```

- A new, higher-priority event interrupts the current one (back to `NOTIFY` with a fresh timer).
- Confirming closes the most important event, logs it, and moves to the next one (`NEXT,...`).
- During a fire, confirming alone does **not** silence the alarm: the temperature must also be normal for 30 seconds.

---

## 📺 Remote control

| Key | Action |
|---|---|
| Power | Confirm |
| 1 | Confirm + reply "I'm coming" (`COMING`) |
| 2 | Confirm + "One moment" (`WAIT`) |
| 3 | Confirm + "Leave it by the door" (`LEAVE`) |
| 4 | Confirm + "Not now" (`NOT_NOW`) |
| 5 | Confirm + "Thank you" (`THANKS`) |
| 0 | Arm / disarm |
| Menu | Browse the log on the LCD: each press shows the previous event (time, type, `MISSED` or the reply). Power or 8 seconds closes it. Also clears `MISSED` |

The NEC codes were measured with test sketch 4 and are defined in `config.h`.

---

## 💬 UART protocol

115200 baud, lines end with `\n`. Lowercase is converted to uppercase. Every command is answered with `OK` or `ERR <code>`.

<details>
<summary><b>Commands</b></summary>

| Command | Action |
|---|---|
| `STATUS` | Status line, and resets the `loopMaxUs` measurement |
| `LOG` | Print the log |
| `ACK` | Confirm (same as Power) |
| `TIME HH:MM:SS` | Set the clock |
| `FIRE n` | Fire rise threshold: n degrees in 10 seconds (1–20, default 5) |
| `SELFTEST` | Run the self-test (refused during an emergency) |
| `SIM <event>` | Simulate an event: ALARM, KNOCK, PACKAGE, TECH, GUEST, URGENT, MOTION, FIRE_SENSOR, FIRE |
| `NIGHT ON\|OFF\|AUTO` | Night mode |
| `ALARM HH:MM` / `ALARM OFF` | Alarm clock |
| `ARM` / `DISARM` | Armed mode |
| `HELP` | List all commands |

**Error codes:** `CMD_UNKNOWN`, `BAD_ARG`, `NO_EVENT`, `BUSY`, `TOO_LONG` (line over 32 characters; the buffer never overflows).

</details>

<details>
<summary><b>Messages from the system</b></summary>

| Message | Meaning |
|---|---|
| `EVT,<event>,HH:MM:SS` | New event |
| `ACK,<event>,HH:MM:SS[,REPLY=x][,ESCALATED]` | Event confirmed |
| `ESC,<event>,HH:MM:SS` | Escalation |
| `NEXT,<event>,...` | Next event in the queue |
| `EMG,FIRE,ALL_OUTPUTS_ON` / `CLEAR,FIRE,...` | Enter and leave emergency |
| `LAT,<source>,us=n` | Time from input (ISR) until the outputs turned on |
| `FLT,...` / `CLEAR_FLT,...` | Fault and recovery |
| `STS,...` | Status line, every 5 seconds |

**Example status line**
```
STS,IDLE,ev=0x0000,missed=0,t=20.4,night=0,light=380,armed=0,alarm=OFF,loopMaxUs=2336,ramFree=799
```

</details>

---

## 🚪 Door screen (web)

[`door_screen.html`](door_screen.html) is a browser page that connects to the board over USB (Web Serial) and shows what is happening, like a screen on the front door. Open it in **Chrome or Edge**, and close the Arduino Serial Monitor first, because only one program can use the port at a time.

---

## ⚠️ Fault handling

| Fault | Detection | Response |
|---|---|---|
| **Fire detector disconnected / shorted** | Reading above 1003 or below 20, 3 times in a row (750ms) | `FLT,TEMP_SENSOR`, a `FIRE_SENSOR` event, `FIRE SENSOR OFF` stays on the LCD, reminder every 10 minutes after confirming |
| **Noisy detector / loose contact** | A jump of more than 60 units between samples (~5°C in 250ms) | The reading is ignored for fire detection. Repeated jumps = fault |
| **Stuck button** | Held for more than 10 seconds | `FLT,BTN_STUCK`, its interrupt is disabled until it is released |
| **LCD disconnected** | I2C ping every second, 3ms timeout | `FLT,LCD`, reconnect attempt every 5 seconds. The rest of the system keeps working |
| **Self-vibration** | Motor running (or stopped less than 500ms ago) | Knock switch contacts are ignored |

---

## 📊 Measured results

Measured on the hardware, from the `LAT` and `STS` messages:

| Metric | Result | Target |
|---|---|---|
| Button press → LED + vibration | 21.5 – 30.6 ms | < 50 ms ✅ |
| Knock → LED + vibration | 2.8 – 5.8 ms | < 100 ms ✅ |
| Remote confirm → outputs stop | 0.16 ms | < 50 ms ✅ |
| Fire detected → all outputs in emergency | 0.15 ms | < 300 ms ✅ |
| Escalation | Exactly 30 s (05:13 → 05:43) | 30 s ✅ |
| Disconnected detector detected | < 1 s | < 1 s ✅ |
| Full LCD line write | 10.7 ms | (why the char queue exists) |
| Max loop pass | 1.4 – 3.3 ms (up to 7.1 ms while printing the log) | |
| Minimum free RAM | 799 bytes | |

---

## 🧪 Test sketches

Every component was tested on its own before integration:

| Sketch | Tests |
|---|---|
| `t01_buttons_knock` | 4 buttons (PCINT) + vibration switch (INT0), response time |
| `t02_rgb_haptic` | LED and motor: 9 colors and patterns |
| `t03_lcd` | I2C scan, line write time |
| `t04_ir_remote` / `t04b_ir_raw` | Remote codes; noise diagnosis |
| `t05_matrix` | 8×8 matrix (not integrated, see future work) |
| `t06_sensors` | Thermistor + disconnect detection, LDR, PIR |
| `t07_find_motor_pin` | Diagnosis: which pin actually drives the motor |

---

## 🐛 Issues found and fixed

| # | Problem | Cause | Fix |
|:---:|---|---|---|
| 1 | Remote not received while the motor vibrates | In test 4: electrical noise from the motor. During escalation: **mechanical vibration** of the board shifting contacts | A listening window in the vibration pattern (`0xFFF0`), and moving the motor away from the board on a long cable |
| 2 | The motor triggered itself in a loop | Vibration set off the knock switch → event → vibration | Mute the knock switch while vibrating and for 500ms after |
| 3 | Fake knock right at power-on | A stale INTF0 flag fired the interrupt the moment it was attached | Clear `EIFR` before `attachInterrupt`, and mute during BOOT |
| 4 | "Fire" while knocking | Loose thermistor contact → jumps in the reading → "fast rise" | Filter out impossible jumps + fire must last 3 seconds |
| 5 | Missing red color | The red channel of the RGB LED burnt out | A separate red LED, wired as common anode. **No code change**, thanks to the HAL layer |
| 6 | Wrong temperature reading (100°C) | A 220Ω resistor instead of 10kΩ, and breadboard rails split in the middle | Correct resistor + bridging the rails |
| 7 | Motor always on | 5V connected to the EN column | See known limitations |

---

## 🔭 Known limitations and future work

**Limitations**
- **L293D logic supply (pin 16):** the wire from a45 to 5V made the motor run constantly and was removed. The chip works, but gets its logic voltage through the IN1 pin (which is tied to 5V). This is a temporary workaround that does not follow the datasheet. The exact cause has not been found yet.
- **The log is not saved** after power-off (RAM). Saving to EEPROM is a possible improvement.
- **The clock resets** on every power-up and must be set with `TIME`. There is no RTC.
- **Remote range** drops when the motor is on the same surface as the board.

**Future work**
- **8×8 matrix on the door:** show the reply to the visitor as a symbol (✓ ⏳ ⬇ ✗ ☺). The hardware (2×74HC595) and the `t05_matrix` sketch are ready, and the firmware already records the reply (`REPLY=...`). Still needed: a breadboard redesign, and getting the longest loop pass under 1ms (non-blocking UART prints).
- A separate power supply for the motor (breadboard power module + 9V battery).
- Saving the log to EEPROM.

---

<div align="center">

Made with ❤️ for a home that listens.

</div>

# System Working Explanation — Archive Whistle System

## Overview

The Archive Whistle System is an Arduino-based audio playback controller built around the **DFPlayer Mini** MP3 module. It plays whistle sounds and pre-recorded announcements stored on a microSD card, with real-time volume adjustment via a potentiometer and play/pause control via a push button.

---

## System Flow

```
Power ON
   │
   ├── Arduino initialises SoftwareSerial (D10/D11 at 9600 baud)
   ├── DFPlayer detected? ──No──► Halt + blink LED error signal
   │           │
   │          Yes
   │           │
   ├── Set volume to STARTUP_VOLUME (20)
   ├── Play track 1 (0001.mp3) automatically
   │
   └── Enter main loop()
           │
           ├── handleVolume()  ── reads A0 every loop, maps to 0–30,
           │                      sends df.volume() only if changed by > 1
           │
           ├── handleButton()  ── reads D2, detects falling edge,
           │                      debounces 200 ms, toggles play/pause
           │
           └── handleDFPlayerFeedback() ── reads DFPlayer serial responses,
                                           prints status to Serial Monitor
```

---

## How Each Part Works

### 1. DFPlayer Mini Communication

The DFPlayer Mini has its own onboard microcontroller that manages the SD card, MP3 decoding, and DAC. The Arduino communicates with it over a **UART serial link at 9600 baud** using the `DFRobotDFPlayerMini` library.

Commands are sent as structured packets:
- `df.volume(n)` — set volume 0–30
- `df.play(n)` — play track n
- `df.pause()` — pause playback
- `df.start()` — resume from pause

The DFPlayer also sends back status packets (track finished, errors, card events). The `handleDFPlayerFeedback()` function reads these every loop and prints them to Serial Monitor for debugging.

### 2. Volume Control (Potentiometer)

The 10 kΩ potentiometer acts as a voltage divider across 5V and GND. The wiper (centre leg) feeds an analog voltage (0–5V) into pin A0.

`analogRead(A0)` returns a 10-bit value from 0 to 1023. This is mapped to the DFPlayer's volume range:

```
ADC value (0–1023)  →  map()  →  Volume (0–30)
```

**Dead-band filtering:** Without filtering, ADC noise causes the value to flicker by ±1–2 counts every loop. At 30 volume steps over 1024 ADC counts, each step spans ~34 ADC counts — so 1–2 counts of noise frequently crosses a volume boundary, triggering constant `df.volume()` commands. This floods the DFPlayer's serial buffer and causes audible clicks or hesitation.

The fix: only send a new volume command when the mapped value changes by **more than 1 unit** (`VOLUME_DEADBAND = 1`). This absorbs noise without adding any perceived lag to the knob.

### 3. Button Debounce

Mechanical push buttons don't produce a clean HIGH→LOW transition when pressed. The contacts bounce, generating multiple rapid transitions within the first ~10 ms. Without debounce, a single press can register as 5–20 button events.

The original firmware used `delay(300)` as a debounce — this works, but blocks the entire loop for 300 ms on every press, freezing volume updates and DFPlayer monitoring.

The enhanced firmware uses a **timestamp-based non-blocking debounce**:
1. Detect the falling edge (HIGH → LOW)
2. Record `millis()` at that moment
3. Only act if at least `DEBOUNCE_MS` (200 ms) has elapsed since the last accepted press
4. The loop continues running freely between button checks

### 4. Play / Pause Toggle

A `bool isPlaying` variable tracks the logical state. On each valid button press:

```
isPlaying == true  →  df.pause()  →  isPlaying = false
isPlaying == false →  df.start()  →  isPlaying = true
```

`df.start()` resumes from the exact position where `df.pause()` was called — it does not restart the track.

The `isPlaying` state is also updated by `handleDFPlayerFeedback()` when a `DFPlayerPlayFinished` event arrives — ensuring the flag stays accurate when a track ends naturally.

### 5. DFPlayer BUSY Pin

The DFPlayer's BUSY pin goes **LOW** while a track is actively playing and **HIGH** when idle. This is wired to D3 and can be read with `digitalRead(BUSY_PIN)`. It provides a hardware-level confirmation of playback state, independent of the serial communication channel — useful if the serial link becomes noisy.

---

## SD Card Requirements

| Requirement | Value |
|-------------|-------|
| Format | FAT32 |
| File naming | `0001.mp3`, `0002.mp3`, ... |
| Directory | Root (`/`) — no subfolders |
| Supported types | `.mp3`, `.wav` |
| Max files (root) | 255 |

Files must be copied in order. The DFPlayer indexes by write order, not filename sort order. If files are out of order, `df.play(1)` may not play `0001.mp3`. To fix: reformat the card and copy files freshly in the correct order.

---

## Serial Monitor Debug Output

Open Serial Monitor at **9600 baud** to see live system status:

```
=== Archive Whistle System ===
Initialising DFPlayer Mini...
DFPlayer Mini OK
Playing track 1 at volume 20
Volume: 19
Volume: 18
Volume: 15
Paused
Resumed
Track finished: 1
```

---

## Troubleshooting

| Symptom | Likely Cause | Fix |
|---------|-------------|-----|
| "DFPlayer not detected" on boot | Wiring error or missing 1kΩ resistor | Check D10/D11 wiring; confirm 1kΩ resistor on TX→RX line |
| No audio, no error | SD card issue | Reformat card as FAT32; rename files `0001.mp3` etc. |
| Loud buzzing / noise | Both DFPlayer GND pins not connected | Connect both GND pins (pins 7 and 10) |
| Volume knob unresponsive | Pot wired incorrectly | Centre leg → A0; outer legs → 5V and GND |
| Button triggers twice | Debounce needed | Already handled — if still occurs, increase `DEBOUNCE_MS` |
| Track plays once then stops | `isPlaying` not updated | `handleDFPlayerFeedback()` handles this — check it's in loop() |
| Choppy audio at high volume | Power supply too weak | Use 5V 1A adapter; avoid laptop USB port |

---

## Expansion Ideas

- **Multiple tracks via additional buttons** — add buttons on D4, D5 etc. and map each to `df.play(n)`
- **Automated timed whistles** — use `millis()` to trigger `df.play(1)` at fixed class intervals
- **RTC integration** — add a DS3231 module to trigger whistles at exact times of day
- **OLED display** — show current track name, volume level, and play state on a 128×64 OLED
- **IR remote control** — replace button with IR receiver for wireless control across the classroom

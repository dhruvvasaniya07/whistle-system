# 🔔 Archive Whistle System

An Arduino-based classroom whistle and announcement audio player using the **DFPlayer Mini** MP3 module. Plays pre-recorded audio files from a microSD card with real-time volume control and push-button play/pause.

> **THE SCHOOL CHALLENGE 2026**

---

## 📸 Overview

```
[Potentiometer] ──── A0
[Push Button]   ──── D2       [Arduino Uno / Nano]
                                    │
                         SoftwareSerial (D10 / D11)
                                    │
                           [DFPlayer Mini]
                                    │
                          [PAM8403 Amplifier]
                                    │
                              [Speaker]
```

Turn the knob to set volume. Press the button to play or pause. Audio files (whistle sounds, announcements) are stored on a microSD card inside the DFPlayer Mini.

---

## ✨ Features

| Feature | Details |
|---------|---------|
| 🎵 MP3 playback | DFPlayer Mini plays `.mp3` / `.wav` from microSD |
| 🔊 Live volume control | 10 kΩ potentiometer maps to DFPlayer volume 0–30 |
| ⏯ Play / Pause toggle | Push button with non-blocking timestamp debounce |
| 🔇 Dead-band filtering | Prevents ADC noise from flooding DFPlayer serial line |
| 📟 Serial debug output | Live status in Arduino IDE Serial Monitor (9600 baud) |
| ⚠️ DFPlayer error reporting | Track finish, file-not-found, and card events logged |
| 🔌 BUSY pin monitoring | Hardware pin confirms playback state independently |

---

## 🧰 Hardware Requirements

| Component | Model / Spec | Qty |
|-----------|-------------|-----|
| Microcontroller | Arduino Uno or Nano | 1 |
| MP3 Module | DFPlayer Mini | 1 |
| MicroSD Card | FAT32 formatted, any size | 1 |
| Potentiometer | 10 kΩ | 1 |
| Push Button | Normally open, momentary | 1 |
| Audio Amplifier | PAM8403 (3W×2) or similar | 1 |
| Speaker | 4Ω or 8Ω | 1 |
| Resistor | 1 kΩ (for DFPlayer RX line) | 1 |
| Power Supply | 5V 1A USB adapter | 1 |
| Jumper Wires | M-M, M-F | assorted |
| Breadboard | — | 1 |

**Estimated cost: ₹300 – ₹500**

---

## 📁 Repository Structure

```
archive-whistle-system/
├── README.md                         ← This file
├── LICENSE
├── .gitignore
│
├── code/
│   └── archive_whistle_system.ino    ← Main Arduino sketch (upload this)
│
├── docs/
│   ├── PIN_CONFIGURATION.md          ← Full wiring reference
│   └── WORKING_EXPLANATION.md        ← How the system works
│
├── diagrams/                         ← Circuit diagrams (add your own)
└── media/                            ← Photos / demo videos (add your own)
```

---

## 🚀 Setup Guide

### Step 1 — Prepare the SD Card

1. Format a microSD card as **FAT32**.
2. Name your audio files with 4-digit zero-padded numbers:
   ```
   0001.mp3   ← whistle sound (plays automatically on boot)
   0002.mp3   ← announcement 1
   0003.mp3   ← announcement 2
   ```
3. Copy files to the **root directory** (no subfolders).
4. Insert the card into the DFPlayer Mini's slot.

> ⚠️ Files must be copied **in order**. The DFPlayer indexes by write order, not filename. If files are out of order, reformat and recopy.

---

### Step 2 — Wire the Hardware

| DFPlayer Pin | Connect To |
|-------------|-----------|
| VCC | 5V |
| GND (both pins 7 & 10) | GND |
| RX | D11 **via 1 kΩ resistor** |
| TX | D10 |
| BUSY | D3 |
| SPK1 / SPK2 | Amplifier IN+ / IN− |

| Other Component | Connect To |
|----------------|-----------|
| Pot left leg | GND |
| Pot centre (wiper) | A0 |
| Pot right leg | 5V |
| Button leg 1 | D2 |
| Button leg 2 | GND |

Full wiring diagrams with notes: [`docs/PIN_CONFIGURATION.md`](docs/PIN_CONFIGURATION.md)

---

### Step 3 — Install Library & Upload

1. Open **Arduino IDE**.
2. Go to **Tools → Manage Libraries** → search `DFRobotDFPlayerMini` → Install.
3. Open `code/archive_whistle_system.ino`.
4. Select your board (**Tools → Board → Arduino Uno** or Nano) and COM port.
5. Click **Upload**.
6. Open **Serial Monitor at 9600 baud** — you should see:
   ```
   === Archive Whistle System ===
   Initialising DFPlayer Mini...
   DFPlayer Mini OK
   Playing track 1 at volume 20
   ```

---

## ⚙️ Configuration Constants

All tunable values are at the top of `archive_whistle_system.ino`:

| Constant | Default | What it controls |
|----------|---------|-----------------|
| `STARTUP_VOLUME` | 20 | Volume set at power-on (0–30) |
| `STARTUP_TRACK` | 1 | Track number played on boot |
| `VOLUME_MIN` | 0 | Minimum potentiometer volume |
| `VOLUME_MAX` | 30 | Maximum potentiometer volume |
| `VOLUME_DEADBAND` | 1 | Min change to trigger df.volume() |
| `DEBOUNCE_MS` | 200 | Button debounce window (ms) |

---

## 🔮 Future Improvements

- [ ] Multiple buttons — each mapped to a different announcement track
- [ ] Timed auto-play using `millis()` for fixed class bell intervals
- [ ] DS3231 RTC integration — trigger whistles at exact times of day
- [ ] OLED display — show track name, volume bar, and play/pause state
- [ ] IR remote control for wireless operation across the classroom
- [ ] Web interface via ESP8266/ESP32 to trigger announcements remotely

---

## 👨‍💻 Author

**Dhruv Vasaniya**
Electronics & Telecommunication Engineering (E&TC)
VIVA Institute of Technology, Mumbai University

---

## 📄 License

This project is open-source under the [MIT License](LICENSE).

# Pin Configuration — Archive Whistle System

Complete wiring reference for the Arduino Uno / Nano and all peripherals.

---

## Master Pin Table

| Arduino Pin | Connected To | Direction | Notes |
|-------------|-------------|-----------|-------|
| `D10` | DFPlayer Mini TX | INPUT | SoftwareSerial RX — receives status from DFPlayer |
| `D11` | DFPlayer Mini RX | OUTPUT | SoftwareSerial TX — **must use 1 kΩ series resistor** |
| `D2` | Push Button | INPUT | `INPUT_PULLUP` enabled — button connects pin to GND |
| `D3` | DFPlayer BUSY | INPUT | LOW = currently playing, HIGH = idle |
| `A0` | Potentiometer wiper | INPUT (analog) | Centre leg of 10 kΩ pot |
| `5V` | DFPlayer VCC, Pot VCC | POWER | — |
| `GND` | DFPlayer GND, Pot GND, Button GND | POWER | Common ground |

---

## DFPlayer Mini Wiring

```
DFPlayer Mini Pin       Arduino / Connection
─────────────────────────────────────────────
VCC  (pin 1)   ──────── 5V
GND  (pin 7)   ──────── GND
GND  (pin 10)  ──────── GND  (both GND pins must be connected)
RX   (pin 2)   ──1kΩ── D11  (resistor REQUIRED — protects DFPlayer)
TX   (pin 3)   ──────── D10
BUSY (pin 16)  ──────── D3   (optional — LOW while track plays)
SPK1 (pin 6)   ──────── Amplifier IN+ (or speaker +)
SPK2 (pin 8)   ──────── Amplifier IN- (or speaker -)
```

> ⚠️ The 1 kΩ resistor on the RX line is **not optional**. Without it, the DFPlayer's
> 3.3V UART logic can be damaged by the Arduino's 5V TX signal.

> ⚠️ Always connect **both** GND pins on the DFPlayer. Missing one causes audio noise.

---

## Potentiometer Wiring

```
10kΩ Pot
  Left leg  ──────── GND
  Centre (wiper) ──── A0
  Right leg ──────── 5V
```

Turning the pot from left to right maps volume from **0 (mute)** to **30 (max)**.

---

## Push Button Wiring

```
Button leg 1 ──────── D2
Button leg 2 ──────── GND
```

`INPUT_PULLUP` is enabled in firmware — no external pull-up resistor needed.
The pin reads **HIGH** normally and **LOW** when pressed.

---

## Audio Amplifier (PAM8403 or similar)

```
Amplifier IN+  ──────── DFPlayer SPK1
Amplifier IN-  ──────── DFPlayer SPK2
Amplifier VCC  ──────── 5V
Amplifier GND  ──────── GND
Amplifier OUT+ ──────── Speaker (+)
Amplifier OUT- ──────── Speaker (-)
```

> For low-volume testing only, a small 8Ω speaker can connect directly to SPK1/SPK2
> without an amplifier. For classroom use, the PAM8403 (3W per channel) is recommended.

---

## SD Card File Naming Convention

The DFPlayer Mini requires audio files to be named with **4-digit zero-padded numbers**
in the **root directory** of a **FAT32-formatted** microSD card:

```
SD Card root/
  0001.mp3    ← first whistle sound (played on boot)
  0002.mp3    ← second announcement
  0003.mp3    ← third announcement
  ...
```

- Format: FAT32 (not exFAT, not FAT16)
- Supported formats: `.mp3`, `.wav`
- Max filename: `0255.mp3` (DFPlayer supports up to 255 files in root)
- Copy files in order — the DFPlayer indexes by the order files were written to the card

---

## Power Notes

| Component | Voltage | Current (typical) |
|-----------|---------|------------------|
| Arduino Uno | 5V (USB) | 50 mA |
| DFPlayer Mini | 5V | 20–200 mA (during playback) |
| PAM8403 Amplifier | 5V | 50–600 mA (depends on volume) |
| Potentiometer | 5V | < 1 mA |

> Use a **5V 1A** USB power supply or wall adapter when running with an amplifier and speaker.
> USB from a laptop may brown out under load.

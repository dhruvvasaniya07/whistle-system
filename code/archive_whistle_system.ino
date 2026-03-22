/**
 * @file archive_whistle_system.ino
 * @brief Archive Whistle & Announcement System
 *
 * An Arduino-based audio playback system for classroom whistle
 * and announcement use. Uses a DFPlayer Mini MP3 module to play
 * audio files stored on a microSD card, with real-time volume
 * control via potentiometer and play/pause via push button.
 *
 * ── FEATURES ─────────────────────────────────────────────────
 *  • Whistle / announcement audio playback via DFPlayer Mini
 *  • Smooth volume control via 10k potentiometer (A0)
 *  • Play / Pause toggle via push button (D2)
 *  • Dead-band filtering prevents constant serial chatter
 *  • Non-blocking button debounce (no blocking delay)
 *  • DFPlayer status monitoring via BUSY pin
 *  • Serial debug output for troubleshooting
 *
 * ── HARDWARE ──────────────────────────────────────────────────
 *  • Arduino Uno / Nano
 *  • DFPlayer Mini MP3 module
 *  • MicroSD card (FAT32, files named 0001.mp3, 0002.mp3 ...)
 *  • 10kΩ potentiometer
 *  • Push button (normally open, to GND)
 *  • PAM8403 or similar audio amplifier + speaker
 *
 * ── SD CARD FILE FORMAT ───────────────────────────────────────
 *  Files MUST be named with 4-digit zero-padded numbers:
 *    0001.mp3  ← whistle sound (played on boot)
 *    0002.mp3  ← announcement 1
 *    0003.mp3  ← announcement 2
 *  Place files in the root directory of the SD card.
 *
 * ── WIRING QUICK REFERENCE ────────────────────────────────────
 *  DFPlayer RX  → D11 (via 1kΩ resistor)
 *  DFPlayer TX  → D10
 *  DFPlayer VCC → 5V
 *  DFPlayer GND → GND
 *  DFPlayer SPK1/SPK2 → Amplifier IN (or speaker directly)
 *  Potentiometer wiper → A0
 *  Button → D2 (other leg to GND, INPUT_PULLUP used)
 *
 * Author      : Dhruv Vasaniya
 * Institution : VIVA Institute of Technology, Mumbai University
 * Branch      : E&TC Engineering
 */

#include <SoftwareSerial.h>
#include <DFRobotDFPlayerMini.h>

// ═══════════════════════════════════════════════════════════════
//  PIN DEFINITIONS
// ═══════════════════════════════════════════════════════════════
#define DFPLAYER_RX_PIN   10    // Arduino RX ← DFPlayer TX
#define DFPLAYER_TX_PIN   11    // Arduino TX → DFPlayer RX (via 1kΩ)
#define POT_PIN           A0    // Volume potentiometer wiper
#define BUTTON_PIN         2    // Play/Pause button (INPUT_PULLUP)
#define BUSY_PIN           3    // DFPlayer BUSY — LOW when playing

// ═══════════════════════════════════════════════════════════════
//  TUNABLE CONSTANTS
// ═══════════════════════════════════════════════════════════════
#define VOLUME_MIN          0   // DFPlayer volume range: 0–30
#define VOLUME_MAX         30
#define STARTUP_VOLUME     20   // Volume set at boot
#define STARTUP_TRACK       1   // Track played on boot (0001.mp3)

/**
 * VOLUME_DEADBAND: pot must change by at least this many volume
 * units before a new df.volume() command is sent.
 * Without this, the ADC noise causes constant serial writes
 * every loop iteration, which audibly glitches the DFPlayer.
 * Value of 1 means ±1 unit hysteresis on the 0–30 scale.
 */
#define VOLUME_DEADBAND     1

/**
 * DEBOUNCE_MS: minimum milliseconds between two recognised
 * button presses. Prevents contact bounce from triggering
 * multiple play/pause toggles on a single physical press.
 */
#define DEBOUNCE_MS       200

// ═══════════════════════════════════════════════════════════════
//  OBJECTS
// ═══════════════════════════════════════════════════════════════
SoftwareSerial    dfSerial(DFPLAYER_RX_PIN, DFPLAYER_TX_PIN);
DFRobotDFPlayerMini df;

// ═══════════════════════════════════════════════════════════════
//  RUNTIME STATE
// ═══════════════════════════════════════════════════════════════
int           lastVolume      = -1;       // Last volume sent to DFPlayer
bool          isPlaying       = false;    // Logical play/pause state
bool          lastButtonState = HIGH;     // Previous raw button reading
unsigned long lastDebounceTime = 0;       // Timestamp of last button event


// ═══════════════════════════════════════════════════════════════
//  SETUP
// ═══════════════════════════════════════════════════════════════
void setup() {
  Serial.begin(9600);
  Serial.println(F("=== Archive Whistle System ==="));
  Serial.println(F("Initialising DFPlayer Mini..."));

  dfSerial.begin(9600);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(BUSY_PIN,   INPUT);

  // Attempt to start the DFPlayer — halt if not found
  if (!df.begin(dfSerial)) {
    Serial.println(F("ERROR: DFPlayer Mini not detected!"));
    Serial.println(F("Check wiring: VCC=5V, GND, RX via 1kΩ to D11, TX to D10."));
    Serial.println(F("Check SD card: FAT32 formatted, files named 0001.mp3 etc."));
    // Blink LED to signal error without blocking Serial
    pinMode(LED_BUILTIN, OUTPUT);
    while (true) {
      digitalWrite(LED_BUILTIN, HIGH); delay(200);
      digitalWrite(LED_BUILTIN, LOW);  delay(200);
    }
  }

  Serial.println(F("DFPlayer Mini OK"));

  df.volume(STARTUP_VOLUME);
  lastVolume = STARTUP_VOLUME;

  df.play(STARTUP_TRACK);
  isPlaying = true;

  Serial.print(F("Playing track "));
  Serial.print(STARTUP_TRACK);
  Serial.print(F(" at volume "));
  Serial.println(STARTUP_VOLUME);
}


// ═══════════════════════════════════════════════════════════════
//  MAIN LOOP
// ═══════════════════════════════════════════════════════════════
void loop() {
  handleVolume();
  handleButton();
  handleDFPlayerFeedback();
}


// ═══════════════════════════════════════════════════════════════
//  VOLUME CONTROL
//  Reads the potentiometer, maps to 0–30, and only sends a
//  volume command when the value changes by more than
//  VOLUME_DEADBAND units — prevents ADC noise flooding the
//  DFPlayer's serial line.
// ═══════════════════════════════════════════════════════════════
void handleVolume() {
  int potValue = analogRead(POT_PIN);
  int volume   = map(potValue, 0, 1023, VOLUME_MIN, VOLUME_MAX);

  if (abs(volume - lastVolume) > VOLUME_DEADBAND) {
    df.volume(volume);
    lastVolume = volume;
    Serial.print(F("Volume: "));
    Serial.println(volume);
  }
}


// ═══════════════════════════════════════════════════════════════
//  BUTTON — PLAY / PAUSE TOGGLE
//  Uses a non-blocking timestamp debounce instead of delay().
//  INPUT_PULLUP means the pin reads HIGH normally, LOW when pressed.
// ═══════════════════════════════════════════════════════════════
void handleButton() {
  bool buttonState = digitalRead(BUTTON_PIN);

  // Detect falling edge (HIGH → LOW = button pressed)
  if (buttonState == LOW && lastButtonState == HIGH) {
    unsigned long now = millis();
    if (now - lastDebounceTime >= DEBOUNCE_MS) {
      lastDebounceTime = now;
      togglePlayPause();
    }
  }

  lastButtonState = buttonState;
}

void togglePlayPause() {
  if (isPlaying) {
    df.pause();
    isPlaying = false;
    Serial.println(F("Paused"));
  } else {
    df.start();
    isPlaying = true;
    Serial.println(F("Resumed"));
  }
}


// ═══════════════════════════════════════════════════════════════
//  DFPLAYER FEEDBACK
//  Reads status messages from the DFPlayer's serial output and
//  prints them to Serial Monitor for debugging.
//  Call this every loop — it returns immediately if nothing new.
// ═══════════════════════════════════════════════════════════════
void handleDFPlayerFeedback() {
  if (!df.available()) return;

  uint8_t type  = df.readType();
  int     value = df.read();

  switch (type) {
    case DFPlayerPlayFinished:
      Serial.print(F("Track finished: "));
      Serial.println(value);
      isPlaying = false;
      break;

    case DFPlayerError:
      Serial.print(F("DFPlayer error: "));
      printDFPlayerError(value);
      break;

    case DFPlayerCardInserted:
      Serial.println(F("SD card inserted"));
      break;

    case DFPlayerCardRemoved:
      Serial.println(F("SD card removed!"));
      break;

    default:
      break;
  }
}

/** Print a human-readable DFPlayer error description. */
void printDFPlayerError(int code) {
  switch (code) {
    case Busy:           Serial.println(F("Module busy"));              break;
    case Sleeping:       Serial.println(F("Module sleeping"));          break;
    case SerialWrongStack: Serial.println(F("Serial stack error"));     break;
    case CheckSumNotMatch: Serial.println(F("Checksum mismatch"));      break;
    case FileIndexOut:   Serial.println(F("File index out of range"));  break;
    case FileMismatch:   Serial.println(F("File not found on SD"));     break;
    case Advertise:      Serial.println(F("Advertise error"));          break;
    default:             Serial.print(F("Unknown code: "));
                         Serial.println(code);                          break;
  }
}

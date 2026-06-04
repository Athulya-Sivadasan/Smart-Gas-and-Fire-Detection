/*
 * ============================================================
 *   Gas Leak & Temperature Monitor
 *   Sensors : MQ5 (Gas) + DHT11 (Temperature & Humidity)
 *   Outputs : White LED (startup) | Blue LED x2 | Buzzer
 * ============================================================
 *
 * PIN CONNECTIONS (based on circuit diagram)
 * ─────────────────────────────────────────
 *  DHT11 DATA          →  Digital Pin 2
 *  MQ5  AOUT           →  Analog  Pin A0
 *  MQ5  DOUT           →  Analog  Pin A1  (used as digital in)
 *  White LED (startup) →  Digital Pin 7
 *  Blue  LED 1 (mild)  →  Digital Pin 6
 *  Blue  LED 2 (heavy) →  Digital Pin 5
 *  Buzzer              →  Digital Pin 8
 *
 *  All LED cathodes and buzzer GND → Arduino GND
 *  DHT11 VCC / MQ5 VCC            → Arduino 5V
 *
 * BEHAVIOR
 * ─────────────────────────────────────────
 *  Startup  : White LED ON for 3 s while MQ5 warms up
 *  Normal   : All LEDs OFF, no buzzer
 *  Mild leak: Blue LED 1 ON  + low-freq  buzzer (500 Hz, 200 ms on / 800 ms off)
 *  Heavy lk : Blue LED 2 ON  + high-freq buzzer (2000 Hz, continuous)
 *  Serial   : Prints temperature, humidity and gas reading every second
 * ============================================================
 */

#include <DHT.h>

// ── Pin definitions ──────────────────────────────────────────
#define DHT_PIN       2
#define DHT_TYPE      DHT11

#define MQ5_AOUT      A0   // Analog voltage output
#define MQ5_DOUT      A1   // Digital threshold output (LOW = gas detected)

#define LED_WHITE     7    // Startup indicator
#define LED_BLUE1     6    // Mild leak
#define LED_BLUE2     5    // Heavy leak
#define BUZZER_PIN    8

// ── Gas thresholds (tune after MQ5 calibration) ──────────────
// ADC value range: 0 – 1023  (higher = more gas)
#define GAS_MILD_THRESHOLD   400   // above this → mild leak
#define GAS_HEAVY_THRESHOLD  700   // above this → heavy leak

// ── Buzzer tone frequencies ───────────────────────────────────
#define BUZZER_MILD_FREQ    500    // Hz  – low  tone for mild leak
#define BUZZER_HEAVY_FREQ   2000   // Hz  – high tone for heavy leak

// ── Timing for mild-leak intermittent buzzer (ms) ────────────
#define MILD_BUZZ_ON_TIME   200
#define MILD_BUZZ_OFF_TIME  800

// ── Objects & state ──────────────────────────────────────────
DHT dht(DHT_PIN, DHT_TYPE);

unsigned long lastSensorRead  = 0;
unsigned long lastBuzzerToggle = 0;
bool          buzzerState      = false;

// ─────────────────────────────────────────────────────────────
void setup() {
  Serial.begin(9600);
  Serial.println(F("=== Gas Leak & Temperature Monitor ==="));

  pinMode(LED_WHITE, OUTPUT);
  pinMode(LED_BLUE1, OUTPUT);
  pinMode(LED_BLUE2, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(MQ5_DOUT, INPUT);   // DOUT is a digital threshold pin

  // ── Startup sequence ──────────────────────────────────────
  Serial.println(F("Warming up sensors... please wait 3 seconds."));
  digitalWrite(LED_WHITE, HIGH);
  delay(3000);                // MQ5 warm-up & visual startup cue
  digitalWrite(LED_WHITE, LOW);
  Serial.println(F("Ready.\n"));

  dht.begin();
}

// ─────────────────────────────────────────────────────────────
void loop() {
  unsigned long now = millis();

  // ── Read sensors every 1 second ───────────────────────────
  if (now - lastSensorRead >= 1000) {
    lastSensorRead = now;

    // DHT11 reading
    float temperature = dht.readTemperature();   // Celsius
    float humidity    = dht.readHumidity();

    // MQ5 reading
    int  gasAnalog  = analogRead(MQ5_AOUT);       // 0–1023
    bool gasDigital = (digitalRead(MQ5_DOUT) == LOW); // LOW = threshold exceeded

    // Print to Serial Monitor
    if (isnan(temperature) || isnan(humidity)) {
      Serial.println(F("[DHT11] Read error – check wiring!"));
    } else {
      Serial.print(F("Temp: "));
      Serial.print(temperature, 1);
      Serial.print(F(" °C  |  Humidity: "));
      Serial.print(humidity, 1);
      Serial.print(F(" %  |  Gas (ADC): "));
      Serial.print(gasAnalog);
      Serial.print(F("  |  DOUT: "));
      Serial.println(gasDigital ? F("TRIGGERED") : F("OK"));
    }

    // ── Determine leak level ──────────────────────────────
    bool heavyLeak = (gasAnalog >= GAS_HEAVY_THRESHOLD) || gasDigital;
    bool mildLeak  = (!heavyLeak) && (gasAnalog >= GAS_MILD_THRESHOLD);

    // ── Update LEDs ───────────────────────────────────────
    digitalWrite(LED_WHITE, LOW);   // startup LED off during normal operation
    digitalWrite(LED_BLUE1, mildLeak  ? HIGH : LOW);
    digitalWrite(LED_BLUE2, heavyLeak ? HIGH : LOW);

    // ── Buzzer for heavy leak (continuous high-freq tone) ─
    if (heavyLeak) {
      tone(BUZZER_PIN, BUZZER_HEAVY_FREQ);
      buzzerState = true;             // mark as active
      Serial.println(F("⚠  HEAVY GAS LEAK DETECTED!"));
    } else if (!mildLeak) {
      // No leak – silence the buzzer
      noTone(BUZZER_PIN);
      buzzerState = false;
    }
    // Mild leak buzzer is handled in the non-blocking section below
  }

  // ── Non-blocking intermittent buzzer for mild leak ────────
  //    (only runs when mild leak is active)
  int  gasNow      = analogRead(MQ5_AOUT);
  bool heavyNow    = (gasNow >= GAS_HEAVY_THRESHOLD) || (digitalRead(MQ5_DOUT) == LOW);
  bool mildNow     = (!heavyNow) && (gasNow >= GAS_MILD_THRESHOLD);

  if (mildNow && !heavyNow) {
    unsigned long interval = buzzerState ? MILD_BUZZ_ON_TIME : MILD_BUZZ_OFF_TIME;
    if (now - lastBuzzerToggle >= interval) {
      lastBuzzerToggle = now;
      buzzerState = !buzzerState;
      if (buzzerState) {
        tone(BUZZER_PIN, BUZZER_MILD_FREQ);
      } else {
        noTone(BUZZER_PIN);
      }
    }
  }
}

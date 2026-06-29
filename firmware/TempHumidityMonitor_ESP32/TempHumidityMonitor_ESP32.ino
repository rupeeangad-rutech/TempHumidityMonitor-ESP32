// ─────────────────────────────────────────────────────────────────
//  Temperature & Humidity Monitor — ESP32
//
//  Components:
//    DHT22           → GPIO4   (digital, 10kΩ pull-up to 3V3 required)
//    I2C LCD 16x2    → GPIO21 SDA / GPIO22 SCL
//    Potentiometer   → GPIO34  (ADC1, input-only, sets temp threshold)
//    Piezo buzzer    → GPIO25
//
//  How it works:
//    - DHT22 is read every 2 seconds (its minimum safe sample interval).
//    - Potentiometer (0-4095 on ESP32's 12-bit ADC) maps to a
//      threshold temperature between 15°C and 40°C.
//    - LCD alternates between showing live readings and the
//      current alert threshold.
//    - Buzzer sounds continuously while temperature exceeds threshold.
//
//  Required libraries (Library Manager):
//    "DHT sensor library" by Adafruit  (+ "Adafruit Unified Sensor")
//    "LiquidCrystal I2C" by Frank de Brabander
// ─────────────────────────────────────────────────────────────────

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>

// ── Pin assignments ──────────────────────────────────────────────
const int PIN_DHT     = 4;
const int PIN_POT     = 34;   // ADC1_CH6, input-only
const int PIN_BUZZER  = 25;

const int PIN_SDA     = 21;
const int PIN_SCL     = 22;

// ── DHT22 setup ──────────────────────────────────────────────────
#define DHTTYPE DHT22
DHT dht(PIN_DHT, DHTTYPE);

// ── LCD (I2C address 0x27 — change to 0x3F if display stays blank) ──
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ── Timing ──────────────────────────────────────────────────────
const unsigned long READ_INTERVAL_MS    = 2000;  // DHT22 minimum interval
const unsigned long DISPLAY_SWITCH_MS   = 3000;  // Alternate LCD screens

unsigned long lastReadTime    = 0;
unsigned long lastDisplaySwap = 0;
bool          showThresholdScreen = false;

// ── Sensor state ──────────────────────────────────────────────────
float currentTempC   = NAN;
float currentHumidity = NAN;
float thresholdC      = 28.0;   // Default alert threshold

// ── ESP32 ADC ───────────────────────────────────────────────────
const int ADC_MAX = 4095;       // 12-bit ADC resolution

// ─────────────────────────────────────────────────────────────────
void setup() {
  Serial.begin(115200);

  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);

  // ADC config — ESP32 default is fine for a simple potentiometer read
  analogReadResolution(12);     // 0-4095

  Wire.begin(PIN_SDA, PIN_SCL); // ESP32 requires explicit pin assignment
  lcd.init();
  lcd.backlight();

  dht.begin();

  showLCD("Temp/Humidity", "Monitor - boot");
  Serial.println("ESP32 Temp & Humidity Monitor — ready.");
  delay(1500);
}

// ─────────────────────────────────────────────────────────────────
void loop() {
  unsigned long now = millis();

  // ── 1. Read potentiometer → threshold (every loop, cheap) ──────
  int potRaw = analogRead(PIN_POT);
  thresholdC = map(potRaw, 0, ADC_MAX, 1500, 4000) / 100.0;  // 15.00–40.00°C

  // ── 2. Read DHT22 on its required interval ──────────────────────
  if (now - lastReadTime >= READ_INTERVAL_MS) {
    lastReadTime = now;

    float h = dht.readHumidity();
    float t = dht.readTemperature();      // Celsius

    if (isnan(h) || isnan(t)) {
      Serial.println("DHT22 read failed — check wiring/pull-up resistor.");
    } else {
      currentTempC   = t;
      currentHumidity = h;

      Serial.print("Temp: ");
      Serial.print(currentTempC, 1);
      Serial.print(" C  |  Humidity: ");
      Serial.print(currentHumidity, 1);
      Serial.print(" %  |  Threshold: ");
      Serial.print(thresholdC, 1);
      Serial.println(" C");
    }
  }

  // ── 3. Buzzer alert ──────────────────────────────────────────────
  bool overThreshold = !isnan(currentTempC) && (currentTempC > thresholdC);
  digitalWrite(PIN_BUZZER, overThreshold ? HIGH : LOW);

  // ── 4. LCD — alternate between live readings and threshold ──────
  if (now - lastDisplaySwap >= DISPLAY_SWITCH_MS) {
    lastDisplaySwap = now;
    showThresholdScreen = !showThresholdScreen;
  }

  if (showThresholdScreen) {
    char line2[17];
    snprintf(line2, sizeof(line2), "Set: %.1fC", thresholdC);
    showLCD("Alert threshold", line2);
  } else {
    if (isnan(currentTempC)) {
      showLCD("Sensor error", "Check wiring");
    } else {
      char line1[17], line2[17];
      snprintf(line1, sizeof(line1), "Temp: %.1fC %s",
               currentTempC, overThreshold ? "!" : "");
      snprintf(line2, sizeof(line2), "Humidity: %.0f%%", currentHumidity);
      showLCD(line1, line2);
    }
  }

  delay(100);  // Small loop delay — ADC read + LCD write don't need to spin fast
}

// ─────────────────────────────────────────────────────────────────
void showLCD(const char* line1, const char* line2) {
  lcd.setCursor(0, 0);
  lcd.print("                ");  // Clear line without full lcd.clear() flicker
  lcd.setCursor(0, 0);
  lcd.print(line1);
  lcd.setCursor(0, 1);
  lcd.print("                ");
  lcd.setCursor(0, 1);
  lcd.print(line2);
}

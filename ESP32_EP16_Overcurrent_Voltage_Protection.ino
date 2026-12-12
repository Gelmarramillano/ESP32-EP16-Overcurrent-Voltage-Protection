#define BLYNK_TEMPLATE_ID   "TMPL6RmPiymse"
#define BLYNK_TEMPLATE_NAME "OverCurrentMonitor"
#define BLYNK_AUTH_TOKEN    "YOUR BLYNK TOKEN"

#include <Arduino.h>
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <SPI.h>
#include <U8g2lib.h>
#include <cstring>
#include <time.h>

const char* WIFI_SSID = "YOUR WI-FI NAME";
const char* WIFI_PASS = "YOUR WI-FI PASSWORD";

constexpr uint8_t PIN_OLED_SCK = 36;
constexpr uint8_t PIN_OLED_MOSI = 35;
constexpr uint8_t PIN_OLED_CS = 6;
constexpr uint8_t PIN_OLED_DC = 7;
constexpr uint8_t PIN_OLED_RST = 5;

constexpr uint8_t PIN_CT1_ADC = 1;
constexpr uint8_t PIN_CT2_ADC = 2;
constexpr uint8_t PIN_ZMPT_ADC = 4;
constexpr uint8_t PIN_RELAY1_IND = 10;
constexpr uint8_t PIN_RELAY2_IND = 11;
constexpr uint8_t PIN_LATCH_RESET = 9;
constexpr uint8_t PIN_BUZZER = 12;
constexpr uint8_t PIN_LED_ALARM = 8;

constexpr uint32_t BUZZER_FREQ_HZ = 2200;
constexpr uint32_t LED_BLINK_MS = 250;
constexpr uint32_t OLED_BLINK_MS = 750;
constexpr uint32_t SAMPLE_RATE_HZ = 6000;
constexpr uint32_t WINDOW_MS = 300;
constexpr uint32_t STARTUP_INHIBIT_MS = 1500;
constexpr uint32_t TRIP_DWELL_MS = 80;
constexpr uint32_t VOLTAGE_SAMPLE_STRIDE = 8;

constexpr float ARMED_MIN_A = 0.25f;
constexpr float FAST_TRIP_MARGIN = 0.25f;
constexpr float CT1_AMPS_PER_VOLT = 31.6792f;
constexpr float CT2_AMPS_PER_VOLT = 39.4764f;

// Set to zero to print unscaled GPIO4 RMS readings for calibration.
constexpr float AC_VOLTS_PER_ADC_VOLT = 349.4f;

float CT1_TRIP_A = 40.00f;
float CT2_TRIP_A = 30.00f;
float underVoltageLimit = 180.0f;
float overVoltageLimit = 250.0f;

#define VPIN_LED_R1     V3
#define VPIN_LED_R2     V4
#define VPIN_LED_ALM    V5
#define VPIN_A1         V6
#define VPIN_A2         V7
#define VPIN_AC_VOLTAGE V10

U8G2_SSD1309_128X64_NONAME2_F_4W_HW_SPI u8g2(
  U8G2_R0, PIN_OLED_CS, PIN_OLED_DC, PIN_OLED_RST
);

BlynkTimer uiTimer;
BlynkTimer sendTimer;

bool latched1 = false;
bool latched2 = false;
bool overVoltageLatched = false;
bool underVoltageLatched = false;
bool buzzerIsOn = false;
bool buzzerEnabled = true;

uint32_t aboveLimitSince1 = 0;
uint32_t aboveLimitSince2 = 0;
uint32_t bootMs = 0;
uint32_t lastBlink = 0;
bool blinkOn = false;
bool altFlip = false;

bool uiActive1 = false;
bool uiActive2 = false;
bool uiAlarm = false;
int lastRelay1 = -1;
int lastRelay2 = -1;
int lastAlarm = -1;

float lastA1 = 0.0f;
float lastA2 = 0.0f;
float lastVoltageAdcRms = 0.0f;
bool voltageSampleReady = false;

float mainsVolts() {
  return lastVoltageAdcRms * AC_VOLTS_PER_ADC_VOLT;
}

void setBuzzer(bool on) {
  if (on == buzzerIsOn) return;

  if (on) {
    tone(PIN_BUZZER, BUZZER_FREQ_HZ);
  } else {
    noTone(PIN_BUZZER);
  }
  buzzerIsOn = on;
}

void clearTripLatches() {
  const float volts = mainsVolts();

  if ((overVoltageLatched || underVoltageLatched) &&
      (!voltageSampleReady || volts < underVoltageLimit ||
       volts > overVoltageLimit)) {
    Serial.println(F("[RESET] Voltage is outside the limits"));
    return;
  }

  overVoltageLatched = false;
  underVoltageLatched = false;
  latched1 = false;
  latched2 = false;
  aboveLimitSince1 = 0;
  aboveLimitSince2 = 0;

  digitalWrite(PIN_RELAY1_IND, LOW);
  digitalWrite(PIN_RELAY2_IND, LOW);
  setBuzzer(false);
}

void pushBlinkToBlynk() {
  static bool flip = false;
  flip = !flip;
  digitalWrite(PIN_LED_ALARM, uiAlarm && flip ? HIGH : LOW);

  if (!Blynk.connected()) return;

  const int relay1 = uiActive1 ? 255 : 0;
  const int relay2 = uiActive2 ? 255 : 0;
  const int alarm = (uiAlarm && flip) ? 1 : 0;

  if (relay1 != lastRelay1) {
    Blynk.virtualWrite(VPIN_LED_R1, relay1);
    lastRelay1 = relay1;
  }
  if (relay2 != lastRelay2) {
    Blynk.virtualWrite(VPIN_LED_R2, relay2);
    lastRelay2 = relay2;
  }
  if (alarm != lastAlarm) {
    Blynk.virtualWrite(VPIN_LED_ALM, alarm);
    lastAlarm = alarm;
  }
}

void pushMeasurements() {
  if (Blynk.connected()) {
    Blynk.virtualWrite(VPIN_A1, lastA1);
    Blynk.virtualWrite(VPIN_A2, lastA2);
  }

  if (!voltageSampleReady) return;

  if (AC_VOLTS_PER_ADC_VOLT <= 0.0f) {
    Serial.print(F("[ZMPT] GPIO4 RMS volts: "));
    Serial.println(lastVoltageAdcRms, 5);
  } else if (Blynk.connected()) {
    Blynk.virtualWrite(VPIN_AC_VOLTAGE, mainsVolts());
  }
}

BLYNK_CONNECTED() {
  lastRelay1 = -1;
  lastRelay2 = -1;
  lastAlarm = -1;

  Blynk.syncVirtual(V12, V13);
  Blynk.virtualWrite(V14, buzzerEnabled ? 1 : 0);
  Serial.println(F("[BLYNK] Connected"));
}

BLYNK_WRITE(V0) {
  if (param.asInt() == 1) {
    clearTripLatches();
  }
}

BLYNK_WRITE(V1) {
  CT1_TRIP_A = constrain(param.asFloat(), 0.10f, 50.0f);
  Serial.print(F("[BLYNK] CT1_TRIP_A = "));
  Serial.println(CT1_TRIP_A, 2);
}

BLYNK_WRITE(V2) {
  CT2_TRIP_A = constrain(param.asFloat(), 0.10f, 50.0f);
  Serial.print(F("[BLYNK] CT2_TRIP_A = "));
  Serial.println(CT2_TRIP_A, 2);
}

BLYNK_WRITE(V12) {
  const float value = param.asFloat();

  if (value >= 100.0f && value <= 250.0f && value < overVoltageLimit) {
    underVoltageLimit = value;
    Serial.print(F("[V12] Under-voltage limit: "));
    Serial.println(underVoltageLimit, 1);
  } else {
    Blynk.virtualWrite(V12, underVoltageLimit);
    Serial.println(F("[V12] Invalid under-voltage limit"));
  }
}

BLYNK_WRITE(V13) {
  const float value = param.asFloat();

  if (value >= 200.0f && value <= 300.0f && value > underVoltageLimit) {
    overVoltageLimit = value;
    Serial.print(F("[V13] Over-voltage limit: "));
    Serial.println(overVoltageLimit, 1);
  } else {
    Blynk.virtualWrite(V13, overVoltageLimit);
    Serial.println(F("[V13] Invalid over-voltage limit"));
  }
}

BLYNK_WRITE(V14) {
  buzzerEnabled = param.asInt() == 1;
  if (!buzzerEnabled) {
    setBuzzer(false);
  }
}

void startNetwork() {
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Blynk.config(BLYNK_AUTH_TOKEN);
}

void serviceNetwork() {
  static bool wifiWasConnected = false;
  static uint32_t lastBlynkAttempt = 0;
  constexpr uint32_t RETRY_INTERVAL_MS = 5000;

  if (WiFi.status() != WL_CONNECTED) {
    if (wifiWasConnected) {
      Blynk.disconnect();
      Serial.println(F("[Wi-Fi] Disconnected"));
    }
    wifiWasConnected = false;
    return;
  }

  const uint32_t now = millis();

  if (!wifiWasConnected) {
    wifiWasConnected = true;
    Serial.print(F("[Wi-Fi] Connected. IP: "));
    Serial.println(WiFi.localIP());

    configTime(3 * 3600, 0, "pool.ntp.org",
               "time.google.com", "time.cloudflare.com");
    lastBlynkAttempt = now - RETRY_INTERVAL_MS;
  }

  if (Blynk.connected()) {
    Blynk.run();
  } else if (now - lastBlynkAttempt >= RETRY_INTERVAL_MS) {
    lastBlynkAttempt = now;
    Serial.println(F("[BLYNK] Connecting..."));

    if (!Blynk.connect(2000)) {
      Serial.println(F("[BLYNK] Connection attempt failed"));
    }
  }
}

const char* networkStatus() {
  if (WiFi.status() != WL_CONNECTED) return "WiFi OFF  Blynk OFF";

  return Blynk.connected() ? "WiFi OK   Blynk OK" : "WiFi OK   Blynk OFF";
}

const char* getClockLineCompact() {
  static char line[28];
  const time_t now = time(nullptr);

  if (now <= 1672531200) {
    return WiFi.status() == WL_CONNECTED
      ? "Waiting for NTP time"
      : "NTP needs WiFi";
  }

  struct tm localTime;
  localtime_r(&now, &localTime);
  strftime(line, sizeof(line), "%a %m/%d/%y %H:%M:%S", &localTime);
  return line;
}

bool buttonPressed() {
  static bool last = false;
  static bool reported = false;
  static uint32_t changedAt = 0;
  const bool pressed = digitalRead(PIN_LATCH_RESET) == LOW;

  if (pressed != last) {
    last = pressed;
    changedAt = millis();
  }

  if (millis() - changedAt <= 30) return false;

  if (!pressed) {
    reported = false;
    return false;
  }

  if (reported) return false;

  reported = true;
  return true;
}

float rmsVolts(double sum, double sumSquares, uint32_t count) {
  const double mean = sum / count;
  const double variance = sumSquares / count - mean * mean;
  return sqrt(variance > 0.0 ? variance : 0.0) / 1000.0;
}

float measureRMS_amps(uint8_t pin, float ampsPerVolt, bool sampleVoltage) {
  constexpr uint32_t sampleCount = WINDOW_MS * SAMPLE_RATE_HZ / 1000;
  constexpr uint32_t stepUs = 1000000UL / SAMPLE_RATE_HZ;

  double currentSum = 0.0;
  double currentSumSquares = 0.0;
  double voltageSum = 0.0;
  double voltageSumSquares = 0.0;
  uint32_t voltageCount = 0;

  for (uint32_t i = 0; i < sampleCount; ++i) {
    const int currentMv = analogReadMilliVolts(pin);
    currentSum += currentMv;
    currentSumSquares += (double)currentMv * currentMv;

    if (sampleVoltage && i % VOLTAGE_SAMPLE_STRIDE == 0) {
      const uint32_t gapStart = micros();
      const int voltageMv = analogReadMilliVolts(PIN_ZMPT_ADC);

      voltageSum += voltageMv;
      voltageSumSquares += (double)voltageMv * voltageMv;
      ++voltageCount;

      const uint32_t elapsed = micros() - gapStart;
      if (elapsed < stepUs) delayMicroseconds(stepUs - elapsed);
    } else {
      delayMicroseconds(stepUs);
    }
  }

  if (voltageCount > 0) {
    lastVoltageAdcRms = rmsVolts(voltageSum, voltageSumSquares, voltageCount);
    voltageSampleReady = true;
  }

  const float amps =
    rmsVolts(currentSum, currentSumSquares, sampleCount) * ampsPerVolt;
  return amps < ARMED_MIN_A ? 0.0f : amps;
}

void updateCurrentTrip(float amps, float limit, bool inhibit,
                       uint32_t now, uint32_t& aboveSince, bool& latched) {
  if (inhibit || amps < limit) {
    aboveSince = 0;
    return;
  }

  if (aboveSince == 0) aboveSince = now;

  if (amps >= limit * (1.0f + FAST_TRIP_MARGIN) ||
      now - aboveSince >= TRIP_DWELL_MS) {
    latched = true;
  }
}

void drawCentered(const char* text, int y) {
  const int x = max(0, (128 - (int)u8g2.getStrWidth(text)) / 2);
  u8g2.drawStr(x, y, text);
}

void drawOLED(float a1, float a2, const char* alertLine) {
  u8g2.clearBuffer();

  if (alertLine) {
    u8g2.setDrawColor(1);
    u8g2.drawBox(0, 0, 128, 64);
    u8g2.setDrawColor(0);
    u8g2.setFont(u8g2_font_10x20_mr);

    if (strcmp(alertLine, "UNDER VOLTAGE") == 0) {
      drawCentered("UNDER", 30);
      drawCentered("VOLTAGE", 54);
    } else if (strcmp(alertLine, "OVER VOLTAGE") == 0) {
      drawCentered("OVER", 30);
      drawCentered("VOLTAGE", 54);
    } else {
      drawCentered(alertLine, 30);
      drawCentered("OVERLOAD", 54);
    }

    u8g2.setDrawColor(1);
  } else {
    char line[48];

    u8g2.setFont(u8g2_font_5x8_tr);
    drawCentered(networkStatus(), 8);
    drawCentered(getClockLineCompact(), 17);

    u8g2.setFont(u8g2_font_6x12_tr);
    snprintf(line, sizeof(line), "OUT: %5.2f A [%s]",
             a1, uiActive1 ? "TRIP" : "OK");
    u8g2.drawStr(0, 29, line);

    snprintf(line, sizeof(line), "LGT: %5.2f A [%s]",
             a2, uiActive2 ? "TRIP" : "OK");
    u8g2.drawStr(0, 40, line);

    if (voltageSampleReady && AC_VOLTS_PER_ADC_VOLT > 0.0f) {
      snprintf(line, sizeof(line), "AC: %5.1f V RMS", mainsVolts());
    } else {
      snprintf(line, sizeof(line), "AC: ---.- V RMS");
    }
    u8g2.drawStr(0, 51, line);

    u8g2.setFont(u8g2_font_5x8_tr);
    snprintf(line, sizeof(line), "LIMIT: %.2fA / %.2fA",
             CT1_TRIP_A, CT2_TRIP_A);
    u8g2.drawStr(0, 62, line);
  }

  u8g2.sendBuffer();
}

void setup() {
  pinMode(PIN_RELAY1_IND, OUTPUT);
  pinMode(PIN_RELAY2_IND, OUTPUT);
  digitalWrite(PIN_RELAY1_IND, LOW);
  digitalWrite(PIN_RELAY2_IND, LOW);

  pinMode(PIN_LATCH_RESET, INPUT_PULLUP);
  pinMode(PIN_LED_ALARM, OUTPUT);
  digitalWrite(PIN_LED_ALARM, LOW);

  pinMode(PIN_BUZZER, OUTPUT);
  noTone(PIN_BUZZER);

  SPI.begin(PIN_OLED_SCK, -1, PIN_OLED_MOSI, PIN_OLED_CS);
  u8g2.begin();
  u8g2.setContrast(255);

  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_7x13B_tr);
  drawCentered("Over-Current System", 16);
  u8g2.setFont(u8g2_font_6x12_tr);
  u8g2.drawStr(0, 32, "Wi-Fi + Blynk + NTP");
  u8g2.drawStr(0, 46, "Clear: BTN GPIO9->GND");
  u8g2.sendBuffer();

  analogSetPinAttenuation(PIN_ZMPT_ADC, ADC_11db);
  Serial.begin(115200);
  startNetwork();

  uiTimer.setInterval(LED_BLINK_MS, pushBlinkToBlynk);
  sendTimer.setInterval(1000, pushMeasurements);
  bootMs = millis();
}

void loop() {
  uiTimer.run();
  sendTimer.run();

  if (buttonPressed()) {
    clearTripLatches();
  }

  lastA1 = measureRMS_amps(PIN_CT1_ADC, CT1_AMPS_PER_VOLT, false);
  lastA2 = measureRMS_amps(PIN_CT2_ADC, CT2_AMPS_PER_VOLT, true);

  const uint32_t now = millis();
  const bool inhibit = now - bootMs < STARTUP_INHIBIT_MS;
  const bool over1 = lastA1 >= CT1_TRIP_A;
  const bool over2 = lastA2 >= CT2_TRIP_A;

  updateCurrentTrip(lastA1, CT1_TRIP_A, inhibit, now, aboveLimitSince1, latched1);
  updateCurrentTrip(lastA2, CT2_TRIP_A, inhibit, now, aboveLimitSince2, latched2);

  const bool voltageValid =
    !inhibit && voltageSampleReady && AC_VOLTS_PER_ADC_VOLT > 0.0f;
  const float volts = mainsVolts();

  if (voltageValid && volts < underVoltageLimit) {
    underVoltageLatched = true;
  }

  if (voltageValid && volts > overVoltageLimit) {
    overVoltageLatched = true;
  }

  const bool voltageTrip = underVoltageLatched || overVoltageLatched;
  uiActive1 = latched1 || voltageTrip;
  uiActive2 = latched2 || voltageTrip;
  digitalWrite(PIN_RELAY1_IND, uiActive1 ? HIGH : LOW);
  digitalWrite(PIN_RELAY2_IND, uiActive2 ? HIGH : LOW);

  const bool active1 = over1 || latched1;
  const bool active2 = over2 || latched2;
  const bool currentAlarm = active1 || active2;

  uiAlarm = currentAlarm || voltageTrip;
  setBuzzer(buzzerEnabled && uiAlarm);

  static bool oledAlarmWasActive = false;

  if (!uiAlarm) {
    blinkOn = false;
    altFlip = false;
  } else if (!oledAlarmWasActive) {
    blinkOn = true;
    lastBlink = now;
  } else if (now - lastBlink >= OLED_BLINK_MS) {
    blinkOn = !blinkOn;
    lastBlink = now;

    if (blinkOn && active1 && active2) {
      altFlip = !altFlip;
    }
  }

  oledAlarmWasActive = uiAlarm;

  const char* alertLine = nullptr;

  if (blinkOn) {
    if (overVoltageLatched) {
      alertLine = "OVER VOLTAGE";
    } else if (underVoltageLatched) {
      alertLine = "UNDER VOLTAGE";
    } else if (currentAlarm) {
      if (active1 && active2) {
        alertLine = altFlip ? "LIGHTING" : "OUTLET";
      } else {
        alertLine = active1 ? "OUTLET" : "LIGHTING";
      }
    }
  }

  drawOLED(lastA1, lastA2, alertLine);
  serviceNetwork();
}

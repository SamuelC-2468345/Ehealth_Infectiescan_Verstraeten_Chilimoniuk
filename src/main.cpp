#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_ADS1X15.h>
#include "config.h"
#include "diagnostics.h"

Adafruit_ADS1115 ads;
bool adsOk = false;

// Basislijn-temperatuur (wordt automatisch vastgelegd bij eerste stabiele contact,
// of handmatig gereset door 'b' te typen in de Serial Monitor)
bool  hasBaseline   = false;
float baselineTempC = 0.0f;

// Zet de felle ingebouwde LED op GPIO 8 uit
void turnOffOnboardLed() {
  rgbLedWrite(PIN_ONBOARD_LED, 0, 0, 0);
  delayMicroseconds(80);
  pinMode(PIN_ONBOARD_LED, OUTPUT);
  digitalWrite(PIN_ONBOARD_LED, HIGH);
}

// Leest de temperatuur uit de MAX30205 (2 bytes uit register 0x00)
bool readMax30205Temp(float &tempC) {
  Wire.beginTransmission(MAX30205_I2C_ADDR);
  Wire.write(MAX30205_REG_TEMP);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(MAX30205_I2C_ADDR, static_cast<uint8_t>(2)) != 2) return false;

  uint8_t msb = Wire.read();
  uint8_t lsb = Wire.read();
  int16_t raw = static_cast<int16_t>((static_cast<uint16_t>(msb) << 8) | lsb);
  tempC = raw * MAX30205_TEMP_LSB;
  return true;
}

// Leest de gemiddelde spanning op ADS1115 kanaal V_A+ (A0)
float readFlexiForceVolts() {
  int32_t sum = 0;
  for (uint8_t i = 0; i < FLEXIFORCE_SAMPLES; i++) {
    sum += ads.readADC_SingleEnded(ADS1115_CH_FLEXIFORCE);
  }
  int16_t rawAvg = static_cast<int16_t>(sum / FLEXIFORCE_SAMPLES);
  return ads.computeVolts(rawAvg);
}

void printMeasurement(const Measurement &m) {
  Serial.printf(
    "T=%5.2f°C (dT=%+5.2f°C, geldig=%s) | Druk=%4.2fV (%5.1f%%, R=%.1fkΩ) | [%d] %s\n",
    m.tempC,
    m.hasBaseline ? m.deltaTempC : 0.0f,
    m.tempValid ? "JA " : "NEE",
    m.pressureV,
    m.pressurePct,
    m.fsrKOhm,
    static_cast<int>(m.status),
    statusToLabel(m.status)
  );

  // Toon extra adviesregel zodra er iets afwijkt
  if (m.status != BandageStatus::OK) {
    Serial.printf("   -> %s\n", statusToAdvice(m.status));
  }
}

void setup() {
  turnOffOnboardLed();

  Serial.begin(115200);
  delay(2000);

  Serial.println("\n==============================================================");
  Serial.println("  Stap 3: Slim Drukverband - Infectie- & Drukdiagnose (LIVE)");
  Serial.println("==============================================================");

  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Wire.setClock(100000);

  // MAX30205 in continue meetmodus
  Wire.beginTransmission(MAX30205_I2C_ADDR);
  Wire.write(MAX30205_REG_CONFIG);
  Wire.write(0x00);
  if (Wire.endTransmission() == 0) {
    Serial.printf("[OK] MAX30205 op 0x%02X\n", MAX30205_I2C_ADDR);
  } else {
    Serial.printf("[FOUT] MAX30205 niet bereikbaar op 0x%02X!\n", MAX30205_I2C_ADDR);
  }

  // ADS1115 op 0x48 (+/- 6.144V bereik)
  if (ads.begin(ADS1115_I2C_ADDR, &Wire)) {
    ads.setGain(GAIN_TWOTHIRDS);
    adsOk = true;
    Serial.printf("[OK] ADS1115 op 0x%02X (V_A+)\n", ADS1115_I2C_ADDR);
  } else {
    Serial.printf("[FOUT] ADS1115 niet bereikbaar op 0x%02X!\n", ADS1115_I2C_ADDR);
  }

  Serial.println("\nDrempelwaarden:");
  Serial.printf("  Verband los  : < %.2f V\n", PRESSURE_LOOSE_V);
  Serial.printf("  Druk OK      : %.2f V .. %.2f V\n", PRESSURE_LOOSE_V, PRESSURE_HIGH_V);
  Serial.printf("  Te strak     : > %.2f V\n", PRESSURE_HIGH_V);
  Serial.printf("  Infectie     : dT >= %+.1f °C (bij goede druk)\n", TEMP_INFECTION_DELTA_C);
  Serial.printf("  Doorbloeding : dT <= %+.1f °C (bij te hoge druk)\n", TEMP_PERFUSION_DELTA_C);
  Serial.println("\nTip: leg matige druk aan om automatisch de basislijn T0 te zetten,");
  Serial.println("     of stuur 'b' via Serial Monitor om de basislijn opnieuw te zetten.\n");
}

void loop() {
  // Check of de gebruiker 'b' stuurde om de basislijn te resetten
  while (Serial.available() > 0) {
    char c = static_cast<char>(Serial.read());
    if (c == 'b' || c == 'B') {
      hasBaseline = false;
      Serial.println(">>> Basislijn gereset! Volgende stabiele meting wordt nieuwe T0.");
    }
  }

  float tempC = NAN;
  if (!readMax30205Temp(tempC) || !adsOk) {
    Serial.println("[FOUT] Kan sensoren niet uitlezen.");
    delay(SAMPLE_INTERVAL_MS);
    return;
  }

  float pressureV = readFlexiForceVolts();

  // Leg automatisch basislijn T0 vast zodra het verband voor het eerst goed (OK druk) zit
  if (!hasBaseline && pressureV >= PRESSURE_LOOSE_V && pressureV <= PRESSURE_HIGH_V) {
    baselineTempC = tempC;
    hasBaseline   = true;
    Serial.printf(">>> Basislijn vastgelegd: T0 = %.2f °C\n", baselineTempC);
  }

  Measurement m{};
  m.tempC         = tempC;
  m.baselineTempC = baselineTempC;
  m.hasBaseline   = hasBaseline;
  m.deltaTempC    = hasBaseline ? (tempC - baselineTempC) : 0.0f;
  m.pressureV     = pressureV;
  m.pressurePct   = computePressurePercent(pressureV);
  m.fsrKOhm       = computeFsrResistanceKOhm(pressureV);
  m.tempValid     = (pressureV >= PRESSURE_LOOSE_V);
  m.status        = evaluateBandageStatus(pressureV, m.deltaTempC, hasBaseline);

  printMeasurement(m);
  delay(SAMPLE_INTERVAL_MS);
}

#pragma once
#include <Arduino.h>

// ============================================================================
// Hardware pinout - ESP32-C3 SuperMini op het UHasselt groene bordje
// ============================================================================
constexpr uint8_t PIN_I2C_SDA     = 6; // I2C Data  (I2C-3V3 header)
constexpr uint8_t PIN_I2C_SCL     = 7; // I2C Clock (I2C-3V3 header)
constexpr uint8_t PIN_ONBOARD_LED = 8; // Ingebouwde LED op ESP32-C3 SuperMini

// ============================================================================
// I2C-adressen (bevestigd via I2C-scan op GPIO 6 & 7)
// ============================================================================
constexpr uint8_t ADS1115_I2C_ADDR  = 0x48; // 16-bit ADC op het groene bordje
constexpr uint8_t MAX30205_I2C_ADDR = 0x49; // Klinische temperatuursensor

// ============================================================================
// MAX30205 Temperatuursensor registers
// ============================================================================
constexpr uint8_t MAX30205_REG_TEMP   = 0x00;
constexpr uint8_t MAX30205_REG_CONFIG = 0x01;
constexpr float   MAX30205_TEMP_LSB   = 0.00390625f; // 2^-8 °C per bit

// ============================================================================
// FlexiForce kalibratie op ADS1115 (klem VDD -> FlexiForce -> V_A+)
// ============================================================================
constexpr uint8_t ADS1115_CH_FLEXIFORCE = 0;       // V_A+ = kanaal 0 op ADS1115
constexpr uint8_t FLEXIFORCE_SAMPLES    = 10;      // Gemiddelde over 10 metingen
constexpr float   FSR_SUPPLY_V          = 5.00f;   // Voedingsspanning VDD op linker klem
constexpr float   FSR_PULLDOWN_KOHM     = 38.6f;   // Gemeten weerstand op het bordje (kOhm)

// Gemeten kalibratiepunten uit jullie live druktest:
constexpr float   PRESSURE_ZERO_V       = 0.53f;   // Geen druk (los)
constexpr float   PRESSURE_LOOSE_V      = 1.00f;   // Onder deze waarde = verband los / slecht contact
constexpr float   PRESSURE_HIGH_V       = 3.20f;   // Boven deze waarde = verband te strak
constexpr float   PRESSURE_MAX_V        = 3.70f;   // Gemeten sterke druk (100% schaal)

// ============================================================================
// Klinische drempelwaarden voor infectie- & doorbloedingsdetectie
// ============================================================================
// Delta T = T_wond - T_basislijn
constexpr float   TEMP_INFECTION_DELTA_C =  1.0f;  // +1.0 °C stijging bij goede druk -> mogelijke infectie
constexpr float   TEMP_PERFUSION_DELTA_C = -0.8f;  // -0.8 °C daling bij te hoge druk -> verminderde doorbloeding

// Meetinterval (ms)
constexpr uint32_t SAMPLE_INTERVAL_MS   = 1000;

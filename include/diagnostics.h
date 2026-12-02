#pragma once
#include <Arduino.h>

// Numerieke codes zijn straks ideaal voor Grafana kleur-alerts!
enum class BandageStatus : uint8_t {
  OK             = 0, // Druk goed, temperatuur stabiel
  INFECTION_RISK = 1, // Druk goed, T stijgt (+1.0 °C) -> mogelijke infectie
  TOO_TIGHT      = 2, // Druk te hoog, T nog stabiel -> verband iets losser maken
  PERFUSION_RISK = 3, // Druk te hoog EN T daalt (-0.8 °C) -> risico op verminderde doorbloeding
  LOOSE_BANDAGE  = 4  // Druk te laag -> slecht contact, temperatuurmeting onbetrouwbaar
};

struct Measurement {
  float         tempC;         // Gemeten temperatuur (°C)
  float         baselineTempC; // Referentietemperatuur bij aanleggen (°C)
  float         deltaTempC;    // Verschil t.o.v. basislijn (°C)
  bool          hasBaseline;   // Is er al een geldige basislijn vastgelegd?
  bool          tempValid;     // False als het verband los zit (slecht thermisch contact)

  float         pressureV;     // Gemeten spanning op V_A+ (V)
  float         pressurePct;   // Geschaalde druk 0..100 %
  float         fsrKOhm;       // Berekende weerstand van de FlexiForce (kOhm)

  BandageStatus status;
};

// Hulpfuncties (uitgewerkt in src/diagnostics.cpp)
float         computePressurePercent(float volts);
float         computeFsrResistanceKOhm(float volts);
BandageStatus evaluateBandageStatus(float pressureV, float deltaTempC, bool hasBaseline);
const char*   statusToLabel(BandageStatus status);
const char*   statusToAdvice(BandageStatus status);

#include "diagnostics.h"
#include "config.h"

// Zet de gemeten spanning (0.53V .. 3.70V) om naar een nette 0..100% schaal
float computePressurePercent(float volts) {
  float pct = ((volts - PRESSURE_ZERO_V) / (PRESSURE_MAX_V - PRESSURE_ZERO_V)) * 100.0f;
  return constrain(pct, 0.0f, 100.0f);
}

// Berekent de weerstand van de FlexiForce uit de spanningsdeler:
// R_fsr = R_pulldown * (V_dd - V_out) / V_out
float computeFsrResistanceKOhm(float volts) {
  if (volts <= 0.05f) return 9999.0f; // Praktisch open circuit
  if (volts >= FSR_SUPPLY_V - 0.05f) return 0.1f;
  return FSR_PULLDOWN_KOHM * (FSR_SUPPLY_V - volts) / volts;
}

// De kernlogica van het slimme drukverband: combineert druk + temperatuurverandering
BandageStatus evaluateBandageStatus(float pressureV, float deltaTempC, bool hasBaseline) {
  // 1. Eerst checken of het verband überhaupt goed aanligt
  if (pressureV < PRESSURE_LOOSE_V) {
    return BandageStatus::LOOSE_BANDAGE;
  }

  // 2. Druk te hoog? Check of temperatuur ook al daalt (doorbloeding!)
  if (pressureV > PRESSURE_HIGH_V) {
    if (hasBaseline && deltaTempC <= TEMP_PERFUSION_DELTA_C) {
      return BandageStatus::PERFUSION_RISK;
    }
    return BandageStatus::TOO_TIGHT;
  }

  // 3. Druk is OK -> check op lokale temperatuurstijging (mogelijke infectie)
  if (hasBaseline && deltaTempC >= TEMP_INFECTION_DELTA_C) {
    return BandageStatus::INFECTION_RISK;
  }

  // 4. Alles binnen veilige grenzen
  return BandageStatus::OK;
}

const char* statusToLabel(BandageStatus status) {
  switch (status) {
    case BandageStatus::OK:             return "OK";
    case BandageStatus::INFECTION_RISK: return "MOGELIJKE_INFECTIE";
    case BandageStatus::TOO_TIGHT:      return "TE_STRAK";
    case BandageStatus::PERFUSION_RISK: return "VERMINDERDE_DOORBLOEDING";
    case BandageStatus::LOOSE_BANDAGE:  return "VERBAND_LOS_ONBETROUWBAAR";
    default:                            return "ONBEKEND";
  }
}

const char* statusToAdvice(BandageStatus status) {
  switch (status) {
    case BandageStatus::OK:
      return "Druk en temperatuur normaal.";
    case BandageStatus::INFECTION_RISK:
      return "ALARM: T stijgt bij goede druk -> verband openen & wond inspecteren!";
    case BandageStatus::TOO_TIGHT:
      return "WAARSCHUWING: Druk te hoog -> verband iets losser maken.";
    case BandageStatus::PERFUSION_RISK:
      return "ALARM: Te strak + T daalt -> direct losser maken (doorbloeding)!";
    case BandageStatus::LOOSE_BANDAGE:
      return "INFO: Verband los -> IR/huidcontact slecht, temperatuur onbetrouwbaar.";
    default:
      return "";
  }
}

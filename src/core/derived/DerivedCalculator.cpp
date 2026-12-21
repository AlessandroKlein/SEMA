#include "core/derived/DerivedCalculator.hpp"

#include <Arduino.h>
#include <math.h>

#include "core/Time.hpp"

namespace sema {

namespace {

// ---- Helpers básicos ----

float dewPoint(float tC, float rh) {
  const float a = 17.27f;
  const float b = 237.7f;
  const float gamma = a * tC / (b + tC) + logf(rh / 100.0f);
  return b * gamma / (a - gamma);
}

float heatIndexC(float tC, float rh) {
  const float tF = tC * 9.0f / 5.0f + 32.0f;
  const float hi = -42.379f + 2.04901523f * tF + 10.14333127f * rh -
                   0.22475541f * tF * rh - 0.00683783f * tF * tF -
                   0.05481717f * rh * rh + 0.00122874f * tF * tF * rh +
                   0.00085282f * tF * rh * rh - 0.00000199f * tF * tF * rh * rh;
  return (hi - 32.0f) * 5.0f / 9.0f;
}

float windChillC(float tC, float windMs) {
  const float tF = tC * 9.0f / 5.0f + 32.0f;
  const float vMph = windMs * 2.23694f;
  if (tF > 50.0f || vMph < 3.0f) {
    return tC;  // fuera de rango: no aplica
  }
  const float wc = 35.74f + 0.6215f * tF - 35.75f * powf(vMph, 0.16f) +
                   0.4275f * tF * powf(vMph, 0.16f);
  return (wc - 32.0f) * 5.0f / 9.0f;
}

float qnh(float pressureHpa, float altitudeM, float tC) {
  return pressureHpa * powf(1.0f + 0.0065f * altitudeM / (tC + 273.15f), 5.257f);
}

float vpd(float tC, float rh) {
  const float es = 0.6108f * expf(17.27f * tC / (tC + 237.3f));  // kPa
  return es * (1.0f - rh / 100.0f);
}

float aqiFromPm25(float pm25) {
  struct BP { float lo, hi, aqiLo, aqiHi; };
  static const BP bps[] = {
      {0.0f, 12.0f, 0.0f, 50.0f},       {12.1f, 35.4f, 51.0f, 100.0f},
      {35.5f, 55.4f, 101.0f, 150.0f},   {55.5f, 150.4f, 151.0f, 200.0f},
      {150.5f, 250.4f, 201.0f, 300.0f}, {250.5f, 350.4f, 301.0f, 400.0f},
      {350.5f, 500.4f, 401.0f, 500.0f},
  };
  for (const BP& bp : bps) {
    if (pm25 <= bp.hi) {
      return bp.aqiLo + (bp.aqiHi - bp.aqiLo) * (pm25 - bp.lo) / (bp.hi - bp.lo);
    }
  }
  return 500.0f;
}

float barometricAltitude(float pressureHpa) {
  return 44330.0f * (1.0f - powf(pressureHpa / 1013.25f, 1.0f / 5.255f));
}

// ---- Nuevas fórmulas derivadas ----

// Humedad absoluta (g/m³) a partir de T (°C) y RH (%)
float absoluteHumidity(float tC, float rh) {
  const float es = 0.6108f * expf(17.27f * tC / (tC + 237.3f));  // kPa
  const float e = es * (rh / 100.0f);  // presión de vapor (kPa)
  // AH = 2167 * e(kPa) / (T + 273.15)  [g/m³]
  return 2167.0f * e / (tC + 273.15f);
}

// Ratio de mezcla (g/kg) a partir de T, RH, P (hPa)
float mixingRatio(float tC, float rh, float pHpa) {
  const float es = 0.6108f * expf(17.27f * tC / (tC + 237.3f));  // kPa
  const float e = es * (rh / 100.0f);  // kPa
  const float p = pHpa / 10.0f;  // kPa
  // w = 0.622 * e / (p - e)  [kg/kg]
  const float w = 0.622f * e / (p - e);
  return w * 1000.0f;  // g/kg
}

// Entalpía (kJ/kg) a partir de T, RH, P
float enthalpy(float tC, float rh, float pHpa) {
  const float w = mixingRatio(tC, rh, pHpa) / 1000.0f;  // kg/kg
  // h = 1.006 * T + w * (2501 + 1.86 * T)  [kJ/kg]
  return 1.006f * tC + w * (2501.0f + 1.86f * tC);
}

// Humidex (índice de humedad canadiense)
float humidex(float tC, float rh) {
  const float es = 0.6108f * expf(17.27f * tC / (tC + 237.3f));  // kPa
  const float e = es * (rh / 100.0f);  // kPa
  // H = T + 0.5555 * (e * 10 - 10)  [°C]  (e en hPa = kPa*10)
  return tC + 0.5555f * (e * 10.0f - 10.0f);
}

// THI (Temperature-Humidity Index)
float thi(float tC, float rh) {
  // THI = 0.8*T + RH/100*(T - 14.4) + 46.4
  return 0.8f * tC + (rh / 100.0f) * (tC - 14.4f) + 46.4f;
}

// Sensación térmica australiana (Steadman apparent temperature)
float apparentTemperature(float tC, float rh, float windMs) {
  const float es = 0.6108f * expf(17.27f * tC / (tC + 237.3f));
  const float e = es * (rh / 100.0f);  // kPa
  // AT = T + 0.33 * e*10 - 0.7 * wind - 4.0  [°C]
  return tC + 0.33f * e * 10.0f - 0.7f * windMs - 4.0f;
}

// UVI desde VEML6075 (UVA/UVB en cuentas compensadas del sensor)
float uviFromVeml6075(float uva, float uvb) {
  // Aproximación VEML6075: UVI = (UVA * 0.001461 + UVB * 0.002591) / 2
  return (uva * 0.001461f + uvb * 0.002591f) / 2.0f;
}

// ---- Quality propagation ----
base::Quality deriveQuality(const std::vector<base::Measurement>& raw,
                            const char* m1, const char* m2 = nullptr,
                            const char* m3 = nullptr) {
  base::Quality q = base::Quality::Valid;
  for (const auto& m : raw) {
    if (m.measurement == m1 || (m2 && m.measurement == m2) || (m3 && m.measurement == m3)) {
      if (m.quality > q) q = m.quality;
    }
  }
  return q;
}

// ---- Emit con quality ----
void emit(std::vector<base::Measurement>& out, const char* measurement, float value,
          const char* unit, base::Quality q = base::Quality::Valid) {
  base::Measurement m;
  m.sensorId = "DERIVED";
  m.channelId = measurement;
  m.measurement = measurement;
  m.value = value;
  m.unit = unit;
  m.quality = q;
  m.timestamp = base::nowEpoch();
  out.push_back(m);
}

bool hasRaw(const std::vector<base::Measurement>& raw, const char* measurement) {
  for (const base::Measurement& m : raw) {
    if (m.measurement == measurement && m.quality == base::Quality::Valid) {
      return true;
    }
  }
  return false;
}

// 16 posiciones de la veleta WH-SP-WD: 8 resistencias directas + 8 en paralelo.
void windVanePositions(const base::SystemConfig& sys, float angles[16],
                       uint16_t adcVals[16]) {
  for (int i = 0; i < 8; ++i) {
    const float rd = sys.weather.windResistors[i];
    angles[2 * i] = i * 45.0f;
    adcVals[2 * i] =
        (uint16_t)lroundf(4095.0f * rd / (rd + sys.weather.windRpull));

    const float rn = sys.weather.windResistors[(i + 1) % 8];
    const float rp = (rd * rn) / (rd + rn);
    angles[2 * i + 1] = i * 45.0f + 22.5f;
    adcVals[2 * i + 1] =
        (uint16_t)lroundf(4095.0f * rp / (rp + sys.weather.windRpull));
  }
}

}  // namespace

float DerivedCalculator::windVaneRawAngle(uint16_t adc, const base::SystemConfig& sys) {
  float angles[16];
  uint16_t adcVals[16];
  windVanePositions(sys, angles, adcVals);

  int best = 0;
  uint32_t bestDiff = 0xFFFFFFFFu;
  for (int i = 0; i < 16; ++i) {
    const uint32_t d = (uint32_t)abs((int)adc - (int)adcVals[i]);
    if (d < bestDiff) {
      bestDiff = d;
      best = i;
    }
  }
  return angles[best];
}

float DerivedCalculator::windDirection(uint16_t adc, const base::SystemConfig& sys) {
  float a = windVaneRawAngle(adc, sys) - sys.weather.windNorthOffset;
  while (a < 0.0f) a += 360.0f;
  while (a >= 360.0f) a -= 360.0f;
  return a;
}

float DerivedCalculator::convertUnit(float value, const String& measurement,
                                     const String& unit, bool imperial,
                                     String& outUnit) {
  outUnit = unit;
  if (!imperial) {
    return value;
  }
  if (measurement == "temperature" || measurement == "dew_point" ||
      measurement == "heat_index" || measurement == "wind_chill" ||
      measurement == "apparent_temperature" || measurement == "humidex" ||
      measurement == "thi") {
    outUnit = "degF";
    return value * 9.0f / 5.0f + 32.0f;
  }
  if (measurement == "pressure" || measurement == "qnh") {
    outUnit = "inHg";
    return value / 33.8639f;
  }
  if (measurement == "wind_speed" || measurement == "wind_gust") {
    outUnit = "mph";
    return value * 2.23694f;
  }
  if (measurement == "rain" || measurement == "precipitation" ||
      measurement == "rain_accumulated") {
    outUnit = "in";
    return value / 25.4f;
  }
  if (measurement == "rain_rate") {
    outUnit = "in/h";
    return value / 25.4f;
  }
  if (measurement == "barometric_altitude") {
    outUnit = "ft";
    return value * 3.28084f;
  }
  if (measurement == "light") {
    outUnit = "fc";
    return value / 10.764f;  // lux → foot-candles
  }
  if (measurement == "solar_radiation") {
    outUnit = "BTU/ft2/h";
    return value * 0.316998f;  // W/m² → BTU/ft²/h
  }
  if (measurement == "absolute_humidity") {
    outUnit = "gr/ft3";
    return value * 0.436996f;  // g/m³ → gr/ft³
  }
  if (measurement == "mixing_ratio") {
    outUnit = "gr/lb";
    return value * 7.000f;  // g/kg → gr/lb
  }
  if (measurement == "enthalpy") {
    outUnit = "BTU/lb";
    return value * 0.429923f;  // kJ/kg → BTU/lb
  }
  if (measurement == "wind_direction") {
    outUnit = "deg";
    return value;
  }
  if (measurement == "co2" || measurement == "eco2") {
    outUnit = "ppm";
    return value;
  }
  if (measurement == "pm25" || measurement == "pm10") {
    outUnit = "ug/m3";
    return value;
  }
  if (measurement == "tvoc") {
    outUnit = "ppb";
    return value;
  }
  if (measurement == "uva" || measurement == "uvb") {
    outUnit = "count";
    return value;
  }
  if (measurement == "uvi") {
    outUnit = "index";
    return value;
  }
  if (measurement == "lightning_distance") {
    outUnit = "mi";
    return value / 1.60934f;
  }
  if (measurement == "vpd") {
    outUnit = "kPa";
    return value;
  }
  if (measurement == "aqi") {
    outUnit = "index";
    return value;
  }
  return value;
}

void DerivedCalculator::compute(const std::vector<base::Measurement>& raw,
                                std::vector<base::Measurement>& out,
                                const String& units) {
  const bool imperial = (units == "imperial");

  // --- Extrae las magnitudes crudas disponibles (sensor encendido). ---
  float t = NAN, rh = NAN, p = NAN, wind = NAN, rain = NAN, pm25 = NAN, pm10 = NAN;
  float uva = NAN, uvb = NAN, solar = NAN;
  for (const base::Measurement& m : raw) {
    if (m.quality != base::Quality::Valid) continue;
    if (m.measurement == "temperature" && isnan(t)) t = m.value;
    else if (m.measurement == "humidity" && isnan(rh)) rh = m.value;
    else if (m.measurement == "pressure" && isnan(p)) p = m.value;
    else if (m.measurement == "wind_speed" && isnan(wind)) wind = m.value;
    else if (m.measurement == "rain" && isnan(rain)) rain = m.value;
    else if (m.measurement == "pm25" && isnan(pm25)) pm25 = m.value;
    else if (m.measurement == "pm10" && isnan(pm10)) pm10 = m.value;
    else if (m.measurement == "uva" && isnan(uva)) uva = m.value;
    else if (m.measurement == "uvb" && isnan(uvb)) uvb = m.value;
    else if (m.measurement == "solar_radiation" && isnan(solar)) solar = m.value;
  }

  String u;
  
  // --- Magnitudes derivadas básicas (t + rh) ---
  if (!isnan(t) && !isnan(rh)) {
    const base::Quality q = deriveQuality(raw, "temperature", "humidity");
    emit(out, "dew_point", convertUnit(dewPoint(t, rh), "dew_point", "degC", imperial, u), u.c_str(), q);
    emit(out, "heat_index", convertUnit(heatIndexC(t, rh), "heat_index", "degC", imperial, u), u.c_str(), q);
    emit(out, "vpd", vpd(t, rh), "kPa", q);
    
    // Humedad absoluta (g/m³)
    emit(out, "absolute_humidity", convertUnit(absoluteHumidity(t, rh), "absolute_humidity", "g/m3", imperial, u), u.c_str(), q);
    
    // Humidex
    emit(out, "humidex", convertUnit(humidex(t, rh), "humidex", "degC", imperial, u), u.c_str(), q);
    
    // THI
    emit(out, "thi", convertUnit(thi(t, rh), "thi", "index", imperial, u), u.c_str(), q);
  }
  
  // --- t + wind ---
  if (!isnan(t) && !isnan(wind)) {
    const base::Quality q = deriveQuality(raw, "temperature", "wind_speed");
    emit(out, "wind_chill", convertUnit(windChillC(t, wind), "wind_chill", "degC", imperial, u), u.c_str(), q);
  }
  
  // --- p + t ---
  if (!isnan(p) && !isnan(t)) {
    const base::Quality q = deriveQuality(raw, "pressure", "temperature");
    emit(out, "qnh", convertUnit(qnh(p, sys_.weather.altitude, t), "qnh", "hPa", imperial, u), u.c_str(), q);
    emit(out, "barometric_altitude", convertUnit(barometricAltitude(p), "barometric_altitude", "m", imperial, u), u.c_str(), q);
  }
  
  // --- t + rh + p ---
  if (!isnan(t) && !isnan(rh) && !isnan(p)) {
    const base::Quality q = deriveQuality(raw, "temperature", "humidity", "pressure");
    // Ratio de mezcla (g/kg)
    emit(out, "mixing_ratio", convertUnit(mixingRatio(t, rh, p), "mixing_ratio", "g/kg", imperial, u), u.c_str(), q);
    // Entalpía (kJ/kg)
    emit(out, "enthalpy", convertUnit(enthalpy(t, rh, p), "enthalpy", "kJ/kg", imperial, u), u.c_str(), q);
  }
  
  // --- t + rh + wind ---
  if (!isnan(t) && !isnan(rh) && !isnan(wind)) {
    const base::Quality q = deriveQuality(raw, "temperature", "humidity", "wind_speed");
    // Sensación térmica australiana (Steadman)
    emit(out, "apparent_temperature", convertUnit(apparentTemperature(t, rh, wind), "apparent_temperature", "degC", imperial, u), u.c_str(), q);
  }
  
  // --- UVI desde VEML6075 ---
  if (!isnan(uva) && !isnan(uvb)) {
    const base::Quality q = deriveQuality(raw, "uva", "uvb");
    emit(out, "uvi", convertUnit(uviFromVeml6075(uva, uvb), "uvi", "index", imperial, u), u.c_str(), q);
  }
  
  // --- AQI ---
  if (!isnan(pm25)) {
    const base::Quality q = deriveQuality(raw, "pm25");
    emit(out, "aqi", aqiFromPm25(pm25), "index", q);
  }

  // --- Tasa de lluvia y acumulado (PCNT con channel "rain", mm). ---
  // FIX: rainTotal_ debe acumular solo el incremento, no el valor total
  if (!isnan(rain) && hasRaw(raw, "rain")) {
    const base::Quality q = deriveQuality(raw, "rain");
    // Calcular incremento desde la última lectura
    if (rain >= lastRainRaw_) {
      rainTotal_ += (rain - lastRainRaw_);  // Solo el incremento
    }
    lastRainRaw_ = rain;
    
    const uint32_t ts = base::nowEpoch();
    float rate = 0.0f;
    if (lastRainTs_ != 0 && ts > lastRainTs_) {
      rate = (rain - lastRainRaw_) / ((ts - lastRainTs_) / 3600.0f);  // mm/h
    }
    lastRainTs_ = ts;
    
    emit(out, "rain_rate", convertUnit(rate, "rain_rate", "mm/h", imperial, u), u.c_str(), q);
    emit(out, "rain_accumulated", convertUnit(rainTotal_, "rain_accumulated", "mm", imperial, u), u.c_str(), q);
  }

  // --- Dirección de viento (veleta WH-SP-WD por tabla de resistencias). ---
  if (sys_.weather.windDirectionPin != 0) {
    const uint16_t adc = analogRead(sys_.weather.windDirectionPin);
    emit(out, "wind_direction", windDirection(adc, sys_), "deg", base::Quality::Valid);
  }
}

}  // namespace sema
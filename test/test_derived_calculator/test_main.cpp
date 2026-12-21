// =============================================================================
// SEMA — Tests unitarios para DerivedCalculator
// =============================================================================
// Ejecutar con: pio test -e <env>

#include <Arduino.h>
#include "core/derived/DerivedCalculator.hpp"
#include "core/Measurement.hpp"
#include "core/ConfigManager.hpp"

using namespace sema;
using namespace base;

void test_dew_point() {
  DerivedCalculator calc;
  std::vector<Measurement> raw, out;
  
  raw.push_back({"", "EXT", "temperature", "temperature", 25.0, "degC", Quality::Valid, 1, 1000});
  raw.push_back({"", "EXT", "humidity", "humidity", 60.0, "percent", Quality::Valid, 1, 1000});
  
  SystemConfig sys{};
  sys.weather.altitude = 100.0f;
  calc.configure(sys);
  calc.compute(raw, out, "metric");
  
  float dp = NAN;
  for (auto& m : out) if (m.measurement == "dew_point") dp = m.value;
  
  // Dew point at 25°C, 60% RH ≈ 16.7°C
  assert(!isnan(dp));
  assert(fabs(dp - 16.7) < 0.5);
  Serial.println("✓ test_dew_point passed");
}

void test_heat_index() {
  DerivedCalculator calc;
  std::vector<Measurement> raw, out;
  
  raw.push_back({"", "EXT", "temperature", "temperature", 30.0, "degC", Quality::Valid, 1, 1000});
  raw.push_back({"", "EXT", "humidity", "humidity", 70.0, "percent", Quality::Valid, 1, 1000});
  
  SystemConfig sys{};
  sys.weather.altitude = 100.0f;
  calc.configure(sys);
  calc.compute(raw, out, "metric");
  
  float hi = NAN;
  for (auto& m : out) if (m.measurement == "heat_index") hi = m.value;
  
  assert(!isnan(hi));
  // Heat index at 30°C, 70% RH ≈ 33-34°C
  assert(hi > 32.0 && hi < 36.0);
  Serial.println("✓ test_heat_index passed");
}

void test_wind_chill() {
  DerivedCalculator calc;
  std::vector<Measurement> raw, out;
  
  raw.push_back({"", "EXT", "temperature", "temperature", 10.0, "degC", Quality::Valid, 1, 1000});
  raw.push_back({"", "EXT", "wind_speed", "wind_speed", 5.0, "m/s", Quality::Valid, 1, 1000});
  
  SystemConfig sys{};
  sys.weather.altitude = 100.0f;
  calc.configure(sys);
  calc.compute(raw, out, "metric");
  
  float wc = NAN;
  for (auto& m : out) if (m.measurement == "wind_chill") wc = m.value;
  
  assert(!isnan(wc));
  // Wind chill at 10°C, 5 m/s ≈ 7-8°C
  assert(wc < 10.0 && wc > 5.0);
  Serial.println("✓ test_wind_chill passed");
}

void test_qnh() {
  DerivedCalculator calc;
  std::vector<Measurement> raw, out;
  
  raw.push_back({"", "EXT", "pressure", "pressure", 980.0, "hPa", Quality::Valid, 1, 1000});
  raw.push_back({"", "EXT", "temperature", "temperature", 20.0, "degC", Quality::Valid, 1, 1000});
  
  SystemConfig sys{};
  sys.weather.altitude = 100.0f;
  calc.configure(sys);
  calc.compute(raw, out, "metric");
  
  float qnh_val = NAN;
  for (auto& m : out) if (m.measurement == "qnh") qnh_val = m.value;
  
  assert(!isnan(qnh_val));
  // QNH at 100m, 980 hPa, 20°C = 991.477 hPa (standard atmosphere).
  assert(fabs(qnh_val - 991.477f) < 0.01f);
  Serial.println("✓ test_qnh passed");
}

void test_absolute_humidity() {
  DerivedCalculator calc;
  std::vector<Measurement> raw, out;
  
  raw.push_back({"", "EXT", "temperature", "temperature", 25.0, "degC", Quality::Valid, 1, 1000});
  raw.push_back({"", "EXT", "humidity", "humidity", 60.0, "percent", Quality::Valid, 1, 1000});
  
  SystemConfig sys{};
  sys.weather.altitude = 100.0f;
  calc.configure(sys);
  calc.compute(raw, out, "metric");
  
  float ah = NAN;
  for (auto& m : out) if (m.measurement == "absolute_humidity") ah = m.value;
  
  assert(!isnan(ah));
  // AH at 25°C, 60% RH ≈ 13.7 g/m³
  assert(ah > 12.0 && ah < 15.0);
  Serial.println("✓ test_absolute_humidity passed");
}

void test_mixing_ratio() {
  DerivedCalculator calc;
  std::vector<Measurement> raw, out;
  
  raw.push_back({"", "EXT", "temperature", "temperature", 25.0, "degC", Quality::Valid, 1, 1000});
  raw.push_back({"", "EXT", "humidity", "humidity", 60.0, "percent", Quality::Valid, 1, 1000});
  raw.push_back({"", "EXT", "pressure", "pressure", 1013.25, "hPa", Quality::Valid, 1, 1000});
  
  SystemConfig sys{};
  sys.weather.altitude = 100.0f;
  calc.configure(sys);
  calc.compute(raw, out, "metric");
  
  float mr = NAN;
  for (auto& m : out) if (m.measurement == "mixing_ratio") mr = m.value;
  
  assert(!isnan(mr));
  // Mixing ratio at 25°C, 60% RH, 1013 hPa ≈ 12 g/kg
  assert(mr > 10.0 && mr < 14.0);
  Serial.println("✓ test_mixing_ratio passed");
}

void test_enthalpy() {
  DerivedCalculator calc;
  std::vector<Measurement> raw, out;
  
  raw.push_back({"", "EXT", "temperature", "temperature", 25.0, "degC", Quality::Valid, 1, 1000});
  raw.push_back({"", "EXT", "humidity", "humidity", 60.0, "percent", Quality::Valid, 1, 1000});
  raw.push_back({"", "EXT", "pressure", "pressure", 1013.25, "hPa", Quality::Valid, 1, 1000});
  
  SystemConfig sys{};
  sys.weather.altitude = 100.0f;
  calc.configure(sys);
  calc.compute(raw, out, "metric");
  
  float h = NAN;
  for (auto& m : out) if (m.measurement == "enthalpy") h = m.value;
  
  assert(!isnan(h));
  // Enthalpy at 25°C, 60% RH ≈ 58 kJ/kg
  assert(h > 50.0 && h < 70.0);
  Serial.println("✓ test_enthalpy passed");
}

void test_humidex() {
  DerivedCalculator calc;
  std::vector<Measurement> raw, out;
  
  raw.push_back({"", "EXT", "temperature", "temperature", 30.0, "degC", Quality::Valid, 1, 1000});
  raw.push_back({"", "EXT", "humidity", "humidity", 70.0, "percent", Quality::Valid, 1, 1000});
  
  SystemConfig sys{};
  sys.weather.altitude = 100.0f;
  calc.configure(sys);
  calc.compute(raw, out, "metric");
  
  float hx = NAN;
  for (auto& m : out) if (m.measurement == "humidex") hx = m.value;
  
  assert(!isnan(hx));
  // Humidex at 30°C, 70% RH ≈ 41°C
  assert(hx > 38.0 && hx < 45.0);
  Serial.println("✓ test_humidex passed");
}

void test_thi() {
  DerivedCalculator calc;
  std::vector<Measurement> raw, out;
  
  raw.push_back({"", "EXT", "temperature", "temperature", 25.0, "degC", Quality::Valid, 1, 1000});
  raw.push_back({"", "EXT", "humidity", "humidity", 60.0, "percent", Quality::Valid, 1, 1000});
  
  SystemConfig sys{};
  sys.weather.altitude = 100.0f;
  calc.configure(sys);
  calc.compute(raw, out, "metric");
  
  float thi_val = NAN;
  for (auto& m : out) if (m.measurement == "thi") thi_val = m.value;
  
  assert(!isnan(thi_val));
  // THI at 25°C, 60% RH ≈ 71
  assert(thi_val > 68.0 && thi_val < 75.0);
  Serial.println("✓ test_thi passed");
}

void test_apparent_temperature() {
  DerivedCalculator calc;
  std::vector<Measurement> raw, out;
  
  raw.push_back({"", "EXT", "temperature", "temperature", 25.0, "degC", Quality::Valid, 1, 1000});
  raw.push_back({"", "EXT", "humidity", "humidity", 60.0, "percent", Quality::Valid, 1, 1000});
  raw.push_back({"", "EXT", "wind_speed", "wind_speed", 3.0, "m/s", Quality::Valid, 1, 1000});
  
  SystemConfig sys{};
  sys.weather.altitude = 100.0f;
  calc.configure(sys);
  calc.compute(raw, out, "metric");
  
  float at = NAN;
  for (auto& m : out) if (m.measurement == "apparent_temperature") at = m.value;
  
  assert(!isnan(at));
  // Apparent temp at 25°C, 60% RH, 3 m/s ≈ 24-25°C
  assert(at > 22.0 && at < 27.0);
  Serial.println("✓ test_apparent_temperature passed");
}

void test_uvi_from_veml6075() {
  DerivedCalculator calc;
  std::vector<Measurement> raw, out;
  
  raw.push_back({"", "EXT", "uva", "uva", 1000.0, "count", Quality::Valid, 1, 1000});
  raw.push_back({"", "EXT", "uvb", "uvb", 500.0, "count", Quality::Valid, 1, 1000});
  
  SystemConfig sys{};
  sys.weather.altitude = 100.0f;
  calc.configure(sys);
  calc.compute(raw, out, "metric");
  
  float uvi = NAN;
  for (auto& m : out) if (m.measurement == "uvi") uvi = m.value;
  
  assert(!isnan(uvi));
  // UVI from 1000 UVA counts and 500 UVB counts = 1.37825.
  assert(fabs(uvi - 1.37825f) < 0.00001f);
  Serial.println("✓ test_uvi_from_veml6075 passed");
}

void test_rain_accumulation() {
  DerivedCalculator calc;
  std::vector<Measurement> raw, out;
  
  SystemConfig sys{};
  sys.weather.altitude = 100.0f;
  calc.configure(sys);
  
  // Primera lectura: 0 mm
  raw.clear();
  raw.push_back({"", "RG", "rain", "rain", 0.0, "mm", Quality::Valid, 1, 1000});
  calc.compute(raw, out, "metric");
  
  float acc = NAN;
  for (auto& m : out) if (m.measurement == "rain_accumulated") acc = m.value;
  assert(fabs(acc - 0.0) < 0.01);
  
  // Segunda: 0.2 mm (incremento 0.2)
  raw.clear();
  raw.push_back({"", "RG", "rain", "rain", 0.2, "mm", Quality::Valid, 1, 1001});
  calc.compute(raw, out, "metric");
  
  acc = NAN;
  for (auto& m : out) if (m.measurement == "rain_accumulated") acc = m.value;
  assert(fabs(acc - 0.2) < 0.01);
  
  // Tercera: 0.5 mm (incremento 0.3, total 0.5)
  raw.clear();
  raw.push_back({"", "RG", "rain", "rain", 0.5, "mm", Quality::Valid, 1, 1002});
  calc.compute(raw, out, "metric");
  
  acc = NAN;
  for (auto& m : out) if (m.measurement == "rain_accumulated") acc = m.value;
  assert(fabs(acc - 0.5) < 0.01);
  
  // Cuarta: 0.5 mm (sin cambio)
  raw.clear();
  raw.push_back({"", "RG", "rain", "rain", 0.5, "mm", Quality::Valid, 1, 1003});
  calc.compute(raw, out, "metric");
  
  acc = NAN;
  for (auto& m : out) if (m.measurement == "rain_accumulated") acc = m.value;
  assert(fabs(acc - 0.5) < 0.01);
  
  // Quinta: 1.0 mm (incremento 0.5, total 1.0)
  raw.clear();
  raw.push_back({"", "RG", "rain", "rain", 1.0, "mm", Quality::Valid, 1, 1004});
  calc.compute(raw, out, "metric");
  
  acc = NAN;
  for (auto& m : out) if (m.measurement == "rain_accumulated") acc = m.value;
  assert(fabs(acc - 1.0) < 0.01);
  
  Serial.println("✓ test_rain_accumulation passed");
}

void test_convert_unit_imperial() {
  String u;
  
  // Temperature
  float f = DerivedCalculator::convertUnit(25.0, "temperature", "degC", true, u);
  assert(fabs(f - 77.0) < 0.1);
  assert(u == "degF");
  
  // Dew point
  f = DerivedCalculator::convertUnit(10.0, "dew_point", "degC", true, u);
  assert(fabs(f - 50.0) < 0.1);
  assert(u == "degF");
  
  // Pressure
  f = DerivedCalculator::convertUnit(1013.25, "pressure", "hPa", true, u);
  assert(fabs(f - 29.92) < 0.05);
  assert(u == "inHg");
  
  // Wind speed
  f = DerivedCalculator::convertUnit(10.0, "wind_speed", "m/s", true, u);
  assert(fabs(f - 22.37) < 0.1);
  assert(u == "mph");
  
  // Rain
  f = DerivedCalculator::convertUnit(25.4, "rain", "mm", true, u);
  assert(fabs(f - 1.0) < 0.01);
  assert(u == "in");
  
  // Rain accumulated
  f = DerivedCalculator::convertUnit(50.8, "rain_accumulated", "mm", true, u);
  assert(fabs(f - 2.0) < 0.01);
  assert(u == "in");
  
  // Rain rate
  f = DerivedCalculator::convertUnit(10.0, "rain_rate", "mm/h", true, u);
  assert(fabs(f - 0.394) < 0.01);
  assert(u == "in/h");
  
  // Barometric altitude
  f = DerivedCalculator::convertUnit(100.0, "barometric_altitude", "m", true, u);
  assert(fabs(f - 328.08) < 0.1);
  assert(u == "ft");
  
  // Light (lux -> fc)
  f = DerivedCalculator::convertUnit(1000.0, "light", "lux", true, u);
  assert(fabs(f - 92.9) < 1.0);
  assert(u == "fc");
  
  // Absolute humidity (g/m³ -> gr/ft³)
  f = DerivedCalculator::convertUnit(10.0, "absolute_humidity", "g/m3", true, u);
  assert(fabs(f - 4.37) < 0.1);
  assert(u == "gr/ft3");
  
  // Mixing ratio (g/kg -> gr/lb)
  f = DerivedCalculator::convertUnit(10.0, "mixing_ratio", "g/kg", true, u);
  assert(fabs(f - 70.0) < 1.0);
  assert(u == "gr/lb");
  
  // Enthalpy (kJ/kg -> BTU/lb)
  f = DerivedCalculator::convertUnit(50.0, "enthalpy", "kJ/kg", true, u);
  assert(fabs(f - 21.5) < 0.5);
  assert(u == "BTU/lb");
  
  // Apparent temperature
  f = DerivedCalculator::convertUnit(25.0, "apparent_temperature", "degC", true, u);
  assert(fabs(f - 77.0) < 0.1);
  assert(u == "degF");
  
  // Humidex
  f = DerivedCalculator::convertUnit(35.0, "humidex", "degC", true, u);
  assert(fabs(f - 95.0) < 0.1);
  assert(u == "degF");
  
  // THI (degC -> degF)
  f = DerivedCalculator::convertUnit(70.0, "thi", "degC", true, u);
  assert(fabs(f - 158.0) < 0.1);
  assert(u == "degF");
  
  // Wind direction (no conversion)
  f = DerivedCalculator::convertUnit(180.0, "wind_direction", "deg", true, u);
  assert(fabs(f - 180.0) < 0.1);
  assert(u == "deg");
  
  // CO2 (no conversion)
  f = DerivedCalculator::convertUnit(400.0, "co2", "ppm", true, u);
  assert(fabs(f - 400.0) < 0.1);
  assert(u == "ppm");
  
  // PM25 (no conversion)
  f = DerivedCalculator::convertUnit(10.0, "pm25", "ug/m3", true, u);
  assert(fabs(f - 10.0) < 0.1);
  assert(u == "ug/m3");
  
  // TVOC (no conversion)
  f = DerivedCalculator::convertUnit(100.0, "tvoc", "ppb", true, u);
  assert(fabs(f - 100.0) < 0.1);
  assert(u == "ppb");
  
  // UVA/UVB (no conversion)
  f = DerivedCalculator::convertUnit(1.0, "uva", "count", true, u);
  assert(fabs(f - 1.0) < 0.1);
  assert(u == "count");
  
  // UVI (no conversion)
  f = DerivedCalculator::convertUnit(5.0, "uvi", "index", true, u);
  assert(fabs(f - 5.0) < 0.1);
  assert(u == "index");
  
  // Lightning distance (km -> mi)
  f = DerivedCalculator::convertUnit(10.0, "lightning_distance", "km", true, u);
  assert(fabs(f - 6.21) < 0.1);
  assert(u == "mi");
  
  Serial.println("✓ test_convert_unit_imperial passed");
}

void test_quality_propagation() {
  DerivedCalculator calc;
  std::vector<Measurement> raw, out;
  
  // Good quality inputs
  raw.push_back({"", "EXT", "temperature", "temperature", 25.0, "degC", Quality::Valid, 1, 1000});
  raw.push_back({"", "EXT", "humidity", "humidity", 60.0, "percent", Quality::Valid, 1, 1000});
  
  SystemConfig sys{};
  sys.weather.altitude = 100.0f;
  calc.configure(sys);
  calc.compute(raw, out, "metric");
  
  for (auto& m : out) {
    // All derived from Valid inputs should be Valid
    if (m.measurement != "rain" && m.measurement != "rain_rate" && m.measurement != "rain_accumulated" && m.measurement != "wind_direction") {
      assert(m.quality == Quality::Valid);
    }
  }
  
  // Test with Stale input (propagates worst quality)
  raw.clear();
  raw.push_back({"", "EXT", "temperature", "temperature", 25.0, "degC", Quality::Stale, 1, 1000});
  raw.push_back({"", "EXT", "humidity", "humidity", 60.0, "percent", Quality::Valid, 1, 1000});
  
  out.clear();
  calc.compute(raw, out, "metric");
  
  for (auto& m : out) {
    if (m.measurement == "dew_point" || m.measurement == "heat_index" || m.measurement == "absolute_humidity" || m.measurement == "humidex" || m.measurement == "thi") {
      // Should propagate worst quality
      assert(m.quality == Quality::Stale);
    }
  }
  
  Serial.println("✓ test_quality_propagation passed");
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("=== Running DerivedCalculator Tests ===");
  
  test_dew_point();
  test_heat_index();
  test_wind_chill();
  test_qnh();
  test_absolute_humidity();
  test_mixing_ratio();
  test_enthalpy();
  test_humidex();
  test_thi();
  test_apparent_temperature();
  test_uvi_from_veml6075();
  test_rain_accumulation();
  test_convert_unit_imperial();
  test_quality_propagation();
  
  Serial.println("=== ALL TESTS PASSED ===");
}

void loop() {
  delay(1000);
}
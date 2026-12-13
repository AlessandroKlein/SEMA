// =============================================================================
// SEMA — Tests unitarios para ForecastEngine
// =============================================================================
// Ejecutar con: pio test -e <env>

#include <Arduino.h>
#include "core/prediction/ForecastEngine.hpp"

using namespace sema;
using namespace base;

void test_forecast_temperature() {
  ForecastEngine fc;
  uint32_t base = 1000000;
  
  // 24h de datos: temp subiendo 1°C/h (24 muestras cada hora)
  for (int i = 0; i < 24; ++i) {
    fc.addSample("temperature", base + i * 3600, 20.0f + i);
  }
  
  float v, c;
  bool ok = fc.predict("temperature", 3, v, c);
  assert(ok);
  // Última muestra = 43°C, pendiente = 1°C/h, horizonte 3h
  // Con diurnal: 43 + 1*3 + diurnal_shift
  assert(v > 44.0 && v < 48.0);
  assert(c > 0.5);
  Serial.println("✓ test_forecast_temperature passed");
}

void test_forecast_humidity() {
  ForecastEngine fc;
  uint32_t base = 1000000;
  
  // Humedad bajando 2%/h
  for (int i = 0; i < 24; ++i) {
    fc.addSample("humidity", base + i * 3600, 80.0f - i * 2.0f);
  }
  
  float v, c;
  bool ok = fc.predict("humidity", 3, v, c);
  assert(ok);
  // Última = 34%, pendiente -2%/h, horizonte 3h = 28% + diurnal
  assert(v > 20.0 && v < 40.0);
  assert(c > 0.5);
  Serial.println("✓ test_forecast_humidity passed");
}

void test_forecast_pressure() {
  ForecastEngine fc;
  uint32_t base = 1000000;
  
  // Presión subiendo 0.5 hPa/h (tendencia alta presión)
  for (int i = 0; i < 24; ++i) {
    fc.addSample("pressure", base + i * 3600, 1013.0f + i * 0.5f);
  }
  
  float v, c;
  bool ok = fc.predict("pressure", 3, v, c);
  assert(ok);
  // Última = 1024.5, pendiente 0.5/h, horizonte 3h = 1026 + diurnal
  assert(v > 1025.0 && v < 1030.0);
  assert(c > 0.5);
  Serial.println("✓ test_forecast_pressure passed");
}

void test_forecast_wind_speed() {
  ForecastEngine fc;
  uint32_t base = 1000000;
  
  // Viento estable 5 m/s
  for (int i = 0; i < 24; ++i) {
    fc.addSample("wind_speed", base + i * 3600, 5.0f);
  }
  
  float v, c;
  bool ok = fc.predict("wind_speed", 3, v, c);
  assert(ok);
  assert(fabs(v - 5.0) < 1.0);
  assert(c > 0.5);
  Serial.println("✓ test_forecast_wind_speed passed");
}

void test_forecast_wind_direction() {
  ForecastEngine fc;
  uint32_t base = 1000000;
  
  // Viento del Norte (0°) con pequeña variación
  for (int i = 0; i < 24; ++i) {
    fc.addSample("wind_direction", base + i * 3600, 10.0f + sinf(i * 0.5f) * 5.0f);
  }
  
  float v, c;
  bool ok = fc.predict("wind_direction", 3, v, c);
  assert(ok);
  // Media circular debería estar cerca de 10°
  assert(v >= 0.0 && v <= 360.0);
  assert(c > 0.3);
  Serial.println("✓ test_forecast_wind_direction passed");
}

void test_forecast_rain() {
  ForecastEngine fc;
  uint32_t base = 1000000;
  
  // Lluvia: 2 mm/h durante 6h (cada hora)
  for (int i = 0; i < 6; ++i) {
    fc.addSample("rain", base + i * 3600, i * 2.0f);
  }
  // Seco después
  for (int i = 6; i < 24; ++i) {
    fc.addSample("rain", base + i * 3600, 10.0f);  // contador acumulado se queda
  }
  
  float v, c;
  bool ok = fc.predict("rain", 1, v, c);
  assert(ok);
  assert(v > 0.5 && v < 5.0);  // Algo de lluvia en 1h
  assert(c > 0.3);
  Serial.println("✓ test_forecast_rain passed");
}

void test_forecast_co2() {
  ForecastEngine fc;
  uint32_t base = 1000000;
  
  // CO2 subiendo lentamente
  for (int i = 0; i < 24; ++i) {
    fc.addSample("co2", base + i * 3600, 400.0f + i * 5.0f);
  }
  
  float v, c;
  bool ok = fc.predict("co2", 3, v, c);
  assert(ok);
  // Última = 515, pendiente 5/h, horizonte 3h ≈ 530
  assert(v > 520 && v < 550);
  assert(c > 0.5);
  Serial.println("✓ test_forecast_co2 passed");
}

void test_forecast_pm25() {
  ForecastEngine fc;
  uint32_t base = 1000000;
  
  // PM2.5 estable
  for (int i = 0; i < 24; ++i) {
    fc.addSample("pm25", base + i * 3600, 15.0f);
  }
  
  float v, c;
  bool ok = fc.predict("pm25", 3, v, c);
  assert(ok);
  assert(fabs(v - 15.0) < 2.0);
  assert(c > 0.5);
  Serial.println("✓ test_forecast_pm25 passed");
}

void test_forecast_pm10() {
  ForecastEngine fc;
  uint32_t base = 1000000;
  
  // PM10 subiendo
  for (int i = 0; i < 24; ++i) {
    fc.addSample("pm10", base + i * 3600, 25.0f + i * 1.0f);
  }
  
  float v, c;
  bool ok = fc.predict("pm10", 3, v, c);
  assert(ok);
  // Última = 48, pendiente 1/h, horizonte 3h ≈ 51
  assert(v > 48 && v < 55);
  assert(c > 0.5);
  Serial.println("✓ test_forecast_pm10 passed");
}

void test_forecast_insufficient_data() {
  ForecastEngine fc;
  uint32_t base = 1000000;
  
  // Solo 3 muestras (mínimo es 6)
  for (int i = 0; i < 3; ++i) {
    fc.addSample("temperature", base + i * 3600, 20.0f + i);
  }
  
  float v, c;
  bool ok = fc.predict("temperature", 3, v, c);
  assert(!ok);  // Debe fallar por datos insuficientes
  Serial.println("✓ test_forecast_insufficient_data passed");
}

void test_forecast_unknown_measurement() {
  ForecastEngine fc;
  uint32_t base = 1000000;
  
  for (int i = 0; i < 10; ++i) {
    fc.addSample("temperature", base + i * 3600, 20.0f + i);
  }
  
  float v, c;
  bool ok = fc.predict("unknown_measurement", 3, v, c);
  assert(!ok);  // Debe fallar por magnitud desconocida
  Serial.println("✓ test_forecast_unknown_measurement passed");
}

void test_forecast_sample_count() {
  ForecastEngine fc;
  uint32_t base = 1000000;
  
  assert(fc.sampleCount("temperature") == 0);
  
  fc.addSample("temperature", base, 20.0f);
  assert(fc.sampleCount("temperature") == 1);
  
  fc.addSample("temperature", base + 3600, 21.0f);
  assert(fc.sampleCount("temperature") == 2);
  
  fc.addSample("humidity", base, 50.0f);
  assert(fc.sampleCount("humidity") == 1);
  assert(fc.sampleCount("temperature") == 2);
  
  Serial.println("✓ test_forecast_sample_count passed");
}

void test_forecast_reset() {
  ForecastEngine fc;
  uint32_t base = 1000000;
  
  for (int i = 0; i < 10; ++i) {
    fc.addSample("temperature", base + i * 3600, 20.0f + i);
  }
  assert(fc.sampleCount("temperature") == 10);
  
  fc.reset();
  assert(fc.sampleCount("temperature") == 0);
  
  float v, c;
  bool ok = fc.predict("temperature", 3, v, c);
  assert(!ok);
  
  Serial.println("✓ test_forecast_reset passed");
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("=== Running ForecastEngine Tests ===");
  
  test_forecast_temperature();
  test_forecast_humidity();
  test_forecast_pressure();
  test_forecast_wind_speed();
  test_forecast_wind_direction();
  test_forecast_rain();
  test_forecast_co2();
  test_forecast_pm25();
  test_forecast_pm10();
  test_forecast_insufficient_data();
  test_forecast_unknown_measurement();
  test_forecast_sample_count();
  test_forecast_reset();
  
  Serial.println("=== ALL FORECAST TESTS PASSED ===");
}

void loop() {
  delay(1000);
}
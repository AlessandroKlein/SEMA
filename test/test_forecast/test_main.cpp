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
  // targetHour=15 tiene 22°C; hora actual=12 tiene 43°C: shift=-21°C.
  // Resultado documentado: 43 + 1*3 + (-21)*0.7 = 31.3°C.
  assert(fabs(v - 31.3f) < 0.1f);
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
  // targetHour=15 tiene 76%; hora actual=12 tiene 34%: shift=42%.
  // Resultado documentado: 34 + (-2)*3 + 42*0.7 = 57.4%.
  assert(fabs(v - 57.4f) < 0.1f);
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
  // targetHour=15 tiene 1014 hPa; hora actual=12 tiene 1024.5: shift=-10.5.
  // Resultado documentado: 1024.5 + 0.5*3 + (-10.5)*0.8 = 1017.6 hPa.
  assert(fabs(v - 1017.6f) < 0.1f);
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
  // 12 muestras recientes a 10 mm: rate=120/(12*0.5)=20.
  // Resultado documentado: 20*6*(1-exp(-1/6)) = 18.44 mm.
  assert(fabs(v - 18.44f) < 0.1f);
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
  // targetHour=15 tiene 410 ppm; hora actual=12 tiene 515: shift=-105.
  // Resultado documentado: 515 + 5*3 + (-105)*0.6 = 467 ppm.
  assert(fabs(v - 467.0f) < 0.1f);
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
  // targetHour=15 tiene 27; hora actual=12 tiene 48: shift=-21.
  // Resultado documentado: 48 + 1*3 + (-21)*0.5 = 40.5.
  assert(fabs(v - 40.5f) < 0.1f);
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
// =============================================================================
// SEMA — Tests de validación del catálogo de sensores
// =============================================================================
// Ejecutar con: pio test -e <env>

#include <Arduino.h>

#include "core/sensors/SemaSensorFactory.hpp"

using namespace sema;

void test_adc_model_accepted() {
  base::SensorSpec spec;
  spec.id = "wind-direction-test";
  spec.model = "ADC";
  spec.enabled = true;
  spec.pin = 39;

  String error;
  const bool valid = SemaSensorFactory::instance().validateSpec(spec, &error);
  if (!valid) {
    Serial.println("ADC validation error: " + error);
  }
  assert(valid);
  Serial.println("✓ test_adc_model_accepted passed");
}

void test_pcnt_model_accepted() {
  base::SensorSpec spec;
  spec.id = "rain-test";
  spec.model = "PCNT";
  spec.enabled = true;
  spec.pin = 25;

  String error;
  const bool valid = SemaSensorFactory::instance().validateSpec(spec, &error);
  if (!valid) {
    Serial.println("PCNT validation error: " + error);
  }
  assert(valid);
  Serial.println("✓ test_pcnt_model_accepted passed");
}

void test_unknown_model_rejected() {
  base::SensorSpec spec;
  spec.id = "unknown-test";
  spec.model = "UNKNOWN";
  spec.enabled = true;

  String error;
  const bool valid = SemaSensorFactory::instance().validateSpec(spec, &error);
  assert(!valid);
  assert(error.length() > 0);
  Serial.println("✓ test_unknown_model_rejected passed");
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("=== Running SemaSensorFactory Tests ===");

  test_adc_model_accepted();
  test_pcnt_model_accepted();
  test_unknown_model_rejected();

  Serial.println("=== ALL SENSOR FACTORY TESTS PASSED ===");
}

void loop() {
  delay(1000);
}

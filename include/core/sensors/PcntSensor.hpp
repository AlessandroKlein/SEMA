#pragma once

#include <cstdint>

#include "core/sensors/Sensor.hpp"

// =============================================================================
// SEMA — base::Sensor de conteo de pulsos (PCNT)
// =============================================================================
// D-0051 / README §21. Usa el contador de pulsos hardware del ESP32 para medir
// pluviómetros de cangilón, anemómetros, etc. value = pulsos · scale.
// Implementación por software (interrupts) como fallback cuando PCNT hardware no disponible.

namespace sema {

class PcntSensor : public base::Sensor {
public:
  PcntSensor(const char* id, uint8_t pin, const char* channel,
             const char* unit, float scale, uint8_t pcntUnit = 0,
             uint32_t debounceUs = 1000);  // debounce en microsegundos (default 1ms)

  const char* id() const override;
  const char* model() const override;
  const char* interface() const override;

  bool begin() override;
  uint8_t measure(base::Measurement out[], uint8_t max) override;
  bool healthy() const override;

  void setDebounceUs(uint32_t us) { debounceUs_ = us; }
  uint32_t debounceUs() const { return debounceUs_; }

private:
  const char* id_;
  uint8_t pin_;
  const char* channel_;
  const char* unit_;
  float scale_;
  uint8_t pcntUnit_;
  uint32_t debounceUs_;  // debounce en microsegundos
  bool ok_ = false;
  uint32_t sequence_ = 0;
  volatile uint32_t pulseCount_ = 0;
  volatile uint32_t lastPulseTime_ = 0;
};

}  // namespace sema

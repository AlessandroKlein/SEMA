#pragma once

#include <cstdint>

#include "core/sensors/Sensor.hpp"

// =============================================================================
// SEMA — base::Sensor analógico genérico (ADC interno)
// =============================================================================
// D-0051 / README §32-33, §37. Lee un pin ADC y aplica escala/offset (D-0055),
// p. ej. batería con divisor resistivo.

namespace sema {

class AdcSensor : public base::Sensor {
public:
  AdcSensor(const char* id, uint8_t pin, const char* channel,
            const char* unit, float scale, float offset,
            uint8_t samples = 16,
            const String& filterConfig = "");  // JSON config: {"type":"moving_average","window":5}

  const char* id() const override;
  const char* model() const override;
  const char* interface() const override;

  bool begin() override;
  uint8_t measure(base::Measurement out[], uint8_t max) override;
  bool healthy() const override;

  void setSamples(uint8_t n) { samples_ = n; }
  uint8_t samples() const { return samples_; }
  void setFilterConfig(const String& config) { filterConfig_ = config; }
  const String& filterConfig() const { return filterConfig_; }

private:
  const char* id_;
  uint8_t pin_;
  const char* channel_;
  const char* unit_;
  float scale_;
  float offset_;
  uint8_t samples_;  // número de muestras para promedio
  String filterConfig_;  // JSON config de filtro
  bool ok_ = false;
  uint32_t sequence_ = 0;
  
  // Buffer para moving average
  float movingAvgBuffer_[32];
  uint8_t movingAvgIndex_ = 0;
  uint8_t movingAvgCount_ = 0;
  uint8_t movingAvgWindow_ = 0;
};

}  // namespace sema

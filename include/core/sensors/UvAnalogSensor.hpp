#pragma once

#include "core/sensors/Sensor.hpp"

namespace sema {

// =============================================================================
// SEMA — Sensor UV Analógico Genérico (S12SD, GUVA-S12SD, ML8511, etc.)
// =============================================================================
// Convierte voltaje del ADC a índice UV o W/m² según calibración.
// Fórmula típica: UV Index = (Vout - Voffset) * Sensitivity
// Para GUVA-S12SD: 0.1 V = 0 UV Index, ~2.8V = 11+ UV Index
// Sensibilidad típica: 0.1 V por UV Index (configurable por scale/offset)

class UvAnalogSensor : public Sensor {
public:
  UvAnalogSensor(const char* id, uint8_t pin, float scale = 10.0f, float offset = -1.0f)
      : id_(id), pin_(pin), scale_(scale), offset_(offset) {}

  const char* id() const override { return id_; }
  const char* model() const override { return "UV_ANALOG"; }
  const char* interface() const override { return "ADC"; }

  bool begin() override {
    analogReadResolution(12);
    analogSetAttenuation(ADC_11db);  // Rango 0-3.3V aprox
    ok_ = true;
    return ok_;
  }

  bool healthy() const override { return ok_; }

  uint8_t measure(Measurement out[], uint8_t max) override {
    if (!ok_ || max < 2) return 0;

    const int raw = analogRead(pin_);
    const float voltage = raw * (3.3f / 4095.0f);
    const float uvIndex = (voltage + offset_) * scale_;
    const float uvWatts = uvIndex * 25.0f;  // Aprox: 1 UV Index = 25 mW/m²
    const uint32_t ts = nowEpoch();

    uint8_t n = 0;

    out[n].sensorId = id_;
    out[n].channelId = "uv_index";
    out[n].measurement = "uv_index";
    out[n].value = uvIndex;
    out[n].unit = "index";
    out[n].quality = Quality::Valid;
    out[n].sequence = ++sequence_;
    out[n].timestamp = ts;
    ++n;

    out[n].sensorId = id_;
    out[n].channelId = "uv_watts";
    out[n].measurement = "uv_watts";
    out[n].value = uvWatts;
    out[n].unit = "mW/m2";
    out[n].quality = Quality::Valid;
    out[n].sequence = ++sequence_;
    out[n].timestamp = ts;
    ++n;

    return n;
  }

private:
  const char* id_;
  uint8_t pin_;
  float scale_;
  float offset_;
  bool ok_ = false;
  uint32_t sequence_ = 0;
};

}  // namespace sema
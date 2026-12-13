#pragma once

#include <cstdint>
#include <vector>
#include <cmath>
#include <limits>

#include "core/prediction/IForecast.hpp"  // from ESP32-Base (include/ is in search path)

// =============================================================================
// SEMA — Motor de Pronóstico Avanzado (ForecastEngine)
// =============================================================================
// Implementa base::IForecast con 9 magnitudes y algoritmos mejorados.
// =============================================================================

namespace sema {

class ForecastEngine : public base::IForecast {
public:
  ForecastEngine();
  ~ForecastEngine() override = default;

  // IForecast interface
  void addSample(const char* measurement, uint32_t ts, float value) override;
  bool predict(const char* measurement, uint32_t horizonHours,
               float& value, float& confidence) override;
  void reset() override;
  uint8_t sampleCount(const char* measurement) const override;
  bool saveState() override;
  bool loadState() override;

  // Configuración
  void setEnabled(bool enabled) { enabled_ = enabled; }
  bool isEnabled() const { return enabled_; }

private:
  static constexpr uint8_t kMaxMagnitudes = 9;
  static constexpr uint8_t kMaxSamples = 64;
  static constexpr uint8_t kDiurnalBins = 24;
  static constexpr uint8_t kMinSamples = 6;
  static constexpr uint32_t kMinHorizon = 1;
  static constexpr uint32_t kMaxHorizon = 24;

  // Índices de magnitudes (deben coincidir con base::ForecastMeasurement)
  enum class Mag : uint8_t {
    Temperature = 0,
    Humidity,
    Pressure,
    WindSpeed,
    WindDirection,
    Rain,
    CO2,
    PM25,
    PM10,
    Count
  };

  struct Sample {
    uint32_t ts;
    float value;
  };

  struct Series {
    Sample ring[kMaxSamples];
    uint8_t head = 0;
    uint8_t count = 0;
    void clear() { head = 0; count = 0; }
    void push(uint32_t ts, float value);
    bool get(uint8_t idx, Sample& out) const;  // idx: 0 = oldest
  };

  struct DiurnalBin {
    float sum = 0.0f;
    uint16_t count = 0;
    void clear() { sum = 0.0f; count = 0; }
    void add(float value) { sum += value; count++; }
    float mean() const { return count > 0 ? sum / count : std::numeric_limits<float>::quiet_NaN(); }
  };

  // Modelo por magnitud
  struct Model {
    Series series;
    DiurnalBin diurnal[kDiurnalBins];
    float residualVariance = 0.0f;
    uint16_t nResiduals = 0;
    void clear();
  };

  Model models_[static_cast<uint8_t>(Mag::Count)];
  bool enabled_ = true;

  // Helpers
  static Mag toMag(const char* name);
  static const char* toString(Mag m);
  static uint8_t hourOfDay(uint32_t ts);
  bool trend(const Series& s, float& slope, float& intercept) const;
  void updateDiurnal(Mag mag, uint32_t ts, float value);
  void updateResiduals(Mag mag, float predicted, float actual);
  float confidenceFromVariance(float variance, uint8_t samples, uint32_t horizonHours) const;
  
  // Modelos específicos por magnitud
  bool predictTemperature(uint32_t horizonHours, float& value, float& confidence);
  bool predictHumidity(uint32_t horizonHours, float& value, float& confidence);
  bool predictPressure(uint32_t horizonHours, float& value, float& confidence);
  bool predictWindSpeed(uint32_t horizonHours, float& value, float& confidence);
  bool predictWindDirection(uint32_t horizonHours, float& value, float& confidence);
  bool predictRain(uint32_t horizonHours, float& value, float& confidence);
  bool predictCO2(uint32_t horizonHours, float& value, float& confidence);
  bool predictPM(uint32_t horizonHours, float& value, float& confidence);  // PM25/PM10
};

}  // namespace sema
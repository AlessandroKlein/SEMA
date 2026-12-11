#include "core/sensors/AdcSensor.hpp"

#include <Arduino.h>
#include <ArduinoJson.h>

namespace sema {

AdcSensor::AdcSensor(const char* id, uint8_t pin, const char* channel,
                     const char* unit, float scale, float offset,
                     uint8_t samples,
                     const String& filterConfig)
    : id_(id), pin_(pin), channel_(channel), unit_(unit), scale_(scale), offset_(offset), samples_(samples), filterConfig_(filterConfig) {
  // Parsear filterConfig JSON si existe
  if (filterConfig_.length() > 0) {
    DynamicJsonDocument doc(256);
    DeserializationError err = deserializeJson(doc, filterConfig_);
    if (!err) {
      const char* type = doc["type"] | "";
      if (strcmp(type, "moving_average") == 0) {
        movingAvgWindow_ = doc["window"] | 5;
        if (movingAvgWindow_ > 32) movingAvgWindow_ = 32;
        if (movingAvgWindow_ < 2) movingAvgWindow_ = 2;
      }
    }
  }
}

const char* AdcSensor::id() const { return id_; }
const char* AdcSensor::model() const { return "ESP32-ADC"; }
const char* AdcSensor::interface() const { return "ADC"; }

bool AdcSensor::begin() {
  analogReadResolution(12);
  ok_ = true;
  return ok_;
}

bool AdcSensor::healthy() const { return ok_; }

uint8_t AdcSensor::measure(base::Measurement out[], uint8_t max) {
  if (!ok_ || max < 1) {
    return 0;
  }

  // Promedio de múltiples lecturas para reducir ruido
  uint32_t sum = 0;
  for (uint8_t i = 0; i < samples_; ++i) {
    sum += analogRead(pin_);
  }
  float raw = static_cast<float>(sum) / samples_;

  // Aplicar moving average si está configurado
  if (movingAvgWindow_ > 0) {
    movingAvgBuffer_[movingAvgIndex_] = raw;
    movingAvgIndex_ = (movingAvgIndex_ + 1) % movingAvgWindow_;
    if (movingAvgCount_ < movingAvgWindow_) {
      movingAvgCount_++;
    }
    
    float maSum = 0;
    for (uint8_t i = 0; i < movingAvgCount_; ++i) {
      maSum += movingAvgBuffer_[i];
    }
    raw = maSum / movingAvgCount_;
  }

  const float value = raw * scale_ + offset_;
  const uint32_t ts = base::nowEpoch();

  out[0].sensorId = id_;
  out[0].channelId = channel_;
  out[0].measurement = channel_;
  out[0].value = value;
  out[0].unit = unit_;
  out[0].quality = base::Quality::Valid;
  out[0].sequence = ++sequence_;
  out[0].timestamp = ts;
  return 1;
}

}  // namespace sema

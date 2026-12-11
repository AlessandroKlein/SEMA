#include "core/sensors/PcntSensor.hpp"

#include <Arduino.h>

namespace sema {

PcntSensor::PcntSensor(const char* id, uint8_t pin, const char* channel,
                       const char* unit, float scale, uint8_t pcntUnit,
                       uint32_t debounceUs)
    : id_(id), pin_(pin), channel_(channel), unit_(unit), scale_(scale), pcntUnit_(pcntUnit), debounceUs_(debounceUs) {}

const char* PcntSensor::id() const { return id_; }
const char* PcntSensor::model() const { return "PCNT"; }
const char* PcntSensor::interface() const { return "GPIO"; }

bool PcntSensor::begin() {
  // Contador de pulsos por software (interrupts) - fallback cuando PCNT hardware no disponible
  // Para frecuencias altas (>1kHz) se recomienda PCNT hardware (driver ESP-IDF)
  pinMode(pin_, INPUT_PULLUP);
  pulseCount_ = 0;
  lastPulseTime_ = 0;
  
  // Attach interrupt para flanco descendente (pulso activo en LOW típico)
  attachInterruptArg(pin_, [](void* arg) {
    PcntSensor* self = static_cast<PcntSensor*>(arg);
    uint32_t now = micros();
    // Debounce configurable: ignorar pulsos muy cercanos
    if (now - self->lastPulseTime_ > self->debounceUs_) {
      self->pulseCount_++;
      self->lastPulseTime_ = now;
    }
  }, this, FALLING);
  
  ok_ = true;
  return ok_;
}

bool PcntSensor::healthy() const { return ok_; }

uint8_t PcntSensor::measure(base::Measurement out[], uint8_t max) {
  if (!ok_ || max < 1) {
    return 0;
  }

  // Leer y resetear contador atómicamente
  uint32_t count = 0;
  noInterrupts();
  count = pulseCount_;
  pulseCount_ = 0;
  interrupts();

  const float value = count * scale_;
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

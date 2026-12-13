#pragma once

// Include ESP32-Base's SensorFactory.hpp which defines base::IDomainSensorFactory etc.
// The file is at include/core/sensors/SensorFactory.hpp in ESP32-Base (namespace base).
#include "core/sensors/SensorFactory.hpp"
#include "core/sensors/SensorFlags.hpp"

namespace sema {

class SemaSensorFactory : public base::IDomainSensorFactory {
public:
  static SemaSensorFactory& instance() {
    static SemaSensorFactory inst;
    return inst;
  }
  
  base::Sensor* create(const base::SensorSpec& spec) override;
  const base::SensorModelInfo* getModelCatalog(uint8_t& count) const override;
  bool validateSpec(const base::SensorSpec& spec, String* errorOut) const override;
  bool validateSensorGroup(const std::vector<base::SensorSpec>& specs, String* errorOut) const override;

private:
  SemaSensorFactory() = default;
  static const base::SensorModelInfo kModelCatalog[];
  static const uint8_t kModelCount;
};

}  // namespace sema
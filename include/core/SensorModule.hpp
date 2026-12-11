#pragma once

#include <core/Module.hpp>
#include <core/SemaCore.hpp>

// =============================================================================
// SEMA — Módulo de Sensores
// =============================================================================

namespace sema {

class SensorModule : public base::Module {
public:
  explicit SensorModule(base::SemaCore& core) : core_(core) {}

  const char* id() const override { return "sensors"; }
  const char* version() const override { return "1.0.0"; }

  bool install() override {
    // Inicializar hardware de sensores si es necesario
    return true;
  }

  bool configure() override {
    // Aplicar configuración de sensores
    core_.applySensors();
    return true;
  }

  void loop() override {
    // Leer sensores periódicamente (el scheduler ya lo hace en SemaCore)
    // Este módulo puede hacer procesamiento adicional aquí
  }

private:
  base::SemaCore& core_;
};

}  // namespace sema
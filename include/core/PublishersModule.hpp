#pragma once

#include <core/Module.hpp>
#include <core/SemaCore.hpp>

// =============================================================================
// SEMA — Módulo de Publicadores
// =============================================================================

namespace sema {

class PublishersModule : public base::Module {
public:
  explicit PublishersModule(base::SemaCore& core) : core_(core) {}

  const char* id() const override { return "publishers"; }
  const char* version() const override { return "1.0.0"; }

  bool install() override {
    return true;
  }

  bool configure() override {
    core_.applyPublishers();
    return true;
  }

  void loop() override {
    // Procesar cola de publicación asíncrona
    core_.publishers().processQueue();
  }

private:
  base::SemaCore& core_;
};

}  // namespace sema
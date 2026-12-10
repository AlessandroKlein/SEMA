#include "core/Watchdog.hpp"

#include "esp_task_wdt.h"

namespace sema {

bool Watchdog::begin(uint32_t timeoutSeconds) {
  // API nueva ESP-IDF v5.x: usa estructura de configuración
  esp_task_wdt_config_t twdt_config = {
    .timeout_ms = static_cast<uint32_t>(timeoutSeconds * 1000),
    .idle_core_mask = (1 << 0) | (1 << 1),  // supervisar ambos cores
    .trigger_panic = true
  };
  
  const esp_err_t err = esp_task_wdt_init(&twdt_config);
  if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
    return false;
  }
  started_ = (esp_task_wdt_add(NULL) == ESP_OK);
  return started_;
}

void Watchdog::feed() {
  if (started_) {
    esp_task_wdt_reset();
  }
}

}  // namespace sema

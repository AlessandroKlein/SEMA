#pragma once

// =============================================================================
// SEMA — Board Profile (D-0050) — pines fijos para PCB personalizada
// =============================================================================
// Define los pines por defecto del catálogo de sensores. Para una PCB propia:
//
//   1. Poné `SEMA_FIXED_HARDWARE` en `1`.
//      → deshabilita la configuración de pines por web: el catálogo `sensors[]`
//        de la configuración se ignora y se usa el catálogo fijo de abajo.
//   2. Ajustá los pines (`SEMA_PIN_*`) a tu diseño.
//
// Con `SEMA_FIXED_HARDWARE = 0` (por defecto) los pines son configurables desde
// la web; los `SEMA_PIN_*` solo se usan como fallback cuando la config no define
// sensores.
// =============================================================================

// 0 = pines configurables desde la web (por defecto).
// 1 = pines fijos (catálogo de sensores NO tomado de la config web).
#ifndef SEMA_FIXED_HARDWARE
#define SEMA_FIXED_HARDWARE 0
#endif

// Pines por defecto del catálogo fijo (fallback para configuración web).
#ifndef SEMA_PIN_I2C_SDA
#define SEMA_PIN_I2C_SDA 21
#endif

#ifndef SEMA_PIN_I2C_SCL
#define SEMA_PIN_I2C_SCL 22
#endif

#ifndef SEMA_PIN_ONEWIRE
#define SEMA_PIN_ONEWIRE 27  // DS18B20 en GPIO27 (RTC GPIO)
#endif

#ifndef SEMA_PIN_BATTERY_ADC
#define SEMA_PIN_BATTERY_ADC 34
#endif

// --- Pines adicionales para PCB personalizada W5500 (fallback web) ---
#ifndef SEMA_PIN_MQ7_ADC
#define SEMA_PIN_MQ7_ADC 34      // MQ-7 (CO) - ADC1_CH6
#endif

#ifndef SEMA_PIN_S12SD_ADC
#define SEMA_PIN_S12SD_ADC 35    // S12SD (UV analógico) - ADC1_CH7
#endif

#ifndef SEMA_PIN_PMS5003_RX
#define SEMA_PIN_PMS5003_RX 15   // PMS5003 RX
#endif

#ifndef SEMA_PIN_PMS5003_TX
#define SEMA_PIN_PMS5003_TX 2    // PMS5003 TX (con pull-up)
#endif

#ifndef SEMA_PIN_PMS5003_RESET
#define SEMA_PIN_PMS5003_RESET 2 // PMS5003 Reset
#endif

#ifndef SEMA_PIN_WIND_SPEED
#define SEMA_PIN_WIND_SPEED 36   // WH-SP-WS01 velocidad (PCNT)
#endif

#ifndef SEMA_PIN_WIND_DIR
#define SEMA_PIN_WIND_DIR 26     // WH-SP-WD dirección (ADC)
#endif

#ifndef SEMA_PIN_RAIN
#define SEMA_PIN_RAIN 25         // WH-SP-RG pluviómetro (PCNT)
#endif
